#pragma execution_character_set("utf-8")
#include "cnc12dossier.h"
#include <QDir>
#include <QFileInfo>
#include "tooldatabase.h"
#include "unites.h"

// mm par unité de CNC12 (25,4 si la machine est réglée en pouces)
static double kCncMm() { return (Unites::uniteCnc12() == 20) ? Unites::MM_PAR_POUCE : 1.0; }
#include "centroidbridgewrapper.h"

#ifdef WITH_CENTROID_API
#include "CentroidWrapper.h"
#endif

#include <QJsonDocument>
#include <QJsonArray>
#include <QStandardPaths>
#include <QDateTime>
#include <QCoreApplication>
#include <QDirIterator>
#include <QFile>
#include <QDebug>
#include <algorithm>
#include <cmath>
#include <cstring>

// ═══════════════════════════════════════════════════════════════
//  ToolData — JSON + helpers
// ═══════════════════════════════════════════════════════════════
QJsonObject ToolData::toJson() const
{
    QJsonObject o;
    o["T"]           = T;
    o["description"] = description;
    o["toolType"]    = (int)toolType;
    o["Routil"]      = Routil;
    o["Long"]        = Long;
    o["Ltotale"]     = Ltotale;
    o["Lu"]          = Lu;
    o["Lcoupe"]      = Lcoupe;
    o["LsousPince"]  = LsousPince;
    o["Routil2"]     = Routil2;
    o["REpaulement"] = REpaulement;
    o["rayonQueue"]  = rayonQueue;
    if (!profil.isEmpty()) {
        QJsonArray pa;
        for (const QPointF &q : profil) pa.append(QJsonArray{q.x(), q.y()});
        o["profil"] = pa;
    }
    o["rayonGorge"]  = rayonGorge;
    o["AnglePointe"] = AnglePointe;
    o["rayonPointe"] = rayonPointe;
    o["nbDents"]     = nbDents;
    o["nbFilets"]    = nbFilets;
    o["angleRampe"]  = angleRampe;
    o["pitch"]       = pitch;
    o["DL"]          = DL;
    o["DR"]          = DR;
    o["jaugeMode"]   = jaugeMode;
    o["jaugeValeur"] = jaugeValeur;
    // Coupe (30/12/2026) : matière, plaquettes
    o["matiere"]         = matiere;
    o["plaquettes"]      = plaquettes;
    o["plaqDesignation"] = plaqDesignation;
    o["plaqNuance"]      = plaqNuance;
    o["angleAttaque"]    = angleAttaque;
    // Offsets Centroid
    o["HNumber"]     = HNumber;
    o["DNumber"]     = DNumber;
    o["spindleSpeed"]= spindleSpeed;
    o["spindleDir"]  = spindleDir;
    o["coolant"]     = coolant;
    o["bin"]         = bin;
    return o;
}

ToolData ToolData::fromJson(const QJsonObject &o)
{
    ToolData d;
    d.T           = o["T"].toInt();
    d.description = o["description"].toString();
    d.toolType    = (ToolType)o["toolType"].toInt(1); // défaut Fraise4T
    d.Routil      = o["Routil"].toDouble();
    d.Long        = o["Long"].toDouble();
    // Garde-fou anti-corruption : un rayon/longueur hors plage physique
    // (mémoire Centroid non initialisée → valeurs en 1e+26) est ramené à 0.
    if (!std::isfinite(d.Routil) || d.Routil < 0 || d.Routil > 500.0) d.Routil = 0.0;
    if (!std::isfinite(d.Long)   || d.Long   < 0 || d.Long   > 2000.0) d.Long  = 0.0;
    d.Ltotale     = o["Ltotale"].toDouble();
    if (!std::isfinite(d.Ltotale) || d.Ltotale < 0 || d.Ltotale > 2000.0) d.Ltotale = 0.0;
    d.Lu          = o["Lu"].toDouble();
    d.Lcoupe      = o["Lcoupe"].toDouble();
    d.LsousPince  = o["LsousPince"].toDouble();
    d.Routil2     = o["Routil2"].toDouble();
    d.REpaulement = o["REpaulement"].toDouble();
    d.rayonQueue  = o["rayonQueue"].toDouble();
    for (const QJsonValue &v : o["profil"].toArray()) {
        const QJsonArray a = v.toArray();
        if (a.size() >= 2) d.profil << QPointF(a[0].toDouble(), a[1].toDouble());
    }
    d.rayonGorge  = o["rayonGorge"].toDouble();
    d.AnglePointe = o["AnglePointe"].toDouble();
    d.rayonPointe = o["rayonPointe"].toDouble();
    d.nbDents     = o["nbDents"].toInt(0);
    d.nbFilets    = qMax(1, o["nbFilets"].toInt(1));
    d.angleRampe  = o["angleRampe"].toDouble(15.0);
    d.pitch       = o["pitch"].toDouble();
    d.DL          = o["DL"].toDouble();
    d.DR          = o["DR"].toDouble();
    d.jaugeMode   = qBound(0, o["jaugeMode"].toInt(0), 3);
    d.jaugeValeur = o["jaugeValeur"].toDouble();
    d.matiere         = o["matiere"].toString();
    d.plaquettes      = o["plaquettes"].toBool(false);
    d.plaqDesignation = o["plaqDesignation"].toString();
    d.plaqNuance      = o["plaqNuance"].toString();
    d.angleAttaque    = o["angleAttaque"].toDouble(90.0);
    d.HNumber     = o["HNumber"].toInt();
    d.DNumber     = o["DNumber"].toInt();
    d.spindleSpeed= o["spindleSpeed"].toInt();
    d.spindleDir  = o["spindleDir"].toInt();
    d.coolant     = o["coolant"].toInt();
    d.bin         = o["bin"].toInt();
    // Compat ancienne version (Vc/Fz ignorés)
    return d;
}

QString ToolData::toolTypeName(ToolType t)
{
    switch (t) {
    case Fraise2T:  return "Fraise 2T";
    case Fraise4T:  return "Fraise 4T";
    case Foret:     return "Foret";
    case Torique:   return "Torique";
    case Boule:     return "Boule";
    case Conique:   return "Conique";
    case Taraud:    return "Taraud";
    case Alesoir:   return "Alésoir";
    case FraiseFileter: return "Fraise à fileter";
    default:        return "Autre";
    }
}

// ─────────────────────────────────────────────────────────────
//  toolTypeIcon — chemin de l'icône PNG associée au type d'outil.
//  Les fichiers PNG sont à placer sous le préfixe :/tools/ du .qrc.
//  La liste des noms attendus est dans icons/tool_icons_list.txt.
// ─────────────────────────────────────────────────────────────
QString ToolData::toolTypeIcon(ToolType t)
{
    switch (t) {
    case Fraise2T:  return ":/tools/fraise_2t.png";
    case Fraise4T:  return ":/tools/fraise_4t.png";
    case Foret:     return ":/tools/foret.png";
    case Torique:   return ":/tools/torique.png";
    case Boule:     return ":/tools/boule.png";
    case Conique:   return ":/tools/conique.png";
    case Taraud:    return ":/tools/taraud.png";
    case Alesoir:   return ":/tools/alesoir.png";
    case FraiseFileter: return ":/tools/fraise_fileter.png";
    default:        return ":/tools/autre.png";
    }
}

QStringList ToolData::toolTypeNames()
{
    return {"Fraise 2T","Fraise 4T","Foret","Torique",
            "Boule","Conique","Taraud","Alésoir","Fraise à fileter","Autre"};
}

ToolData::ToolType ToolData::toolTypeFromIndex(int i)
{
    static const ToolType map[] = {
        Fraise2T, Fraise4T, Foret, Torique,
        Boule, Conique, Taraud, Alesoir, FraiseFileter, Autre
    };
    if (i >= 0 && i < 10) return map[i];
    return Autre;
}

int ToolData::toolTypeToIndex(ToolType t)
{
    static const ToolType map[] = {
        Fraise2T, Fraise4T, Foret, Torique,
        Boule, Conique, Taraud, Alesoir, FraiseFileter, Autre
    };
    for (int i = 0; i < 10; ++i)
        if (map[i] == t) return i;
    return 9; // Autre
}

// ═══════════════════════════════════════════════════════════════
//  ToolDatabase
// ═══════════════════════════════════════════════════════════════
ToolDatabase& ToolDatabase::instance()
{
    static ToolDatabase db;
    return db;
}

QString ToolDatabase::fichierCommun()
{
    const QString dossier = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/EazyNC";
    const QString cible = dossier + "/tools.json";
    if (QFile::exists(cible)) return cible;
    QDir().mkpath(dossier);
    // Nombre d'outils vraiment renseignés (rayon ou longueur) d'un tools.json
    auto note = [](const QString &p) -> int {
        QFile f(p);
        if (!f.open(QIODevice::ReadOnly)) return -1;
        const QJsonArray a = QJsonDocument::fromJson(f.readAll()).object().value("tools").toArray();
        int n = 0;
        for (const QJsonValue &v : a) {
            const QJsonObject o = v.toObject();
            if (o.value("Routil").toDouble() > 0 || o.value("Lu").toDouble() > 0 || o.value("Long").toDouble() > 0) ++n;
        }
        return n;
    };
    // Candidats : à côté du programme, puis les dossiers voisins (autres versions
    // dézippées au même endroit, par ex. sur le Bureau)
    QStringList cand;
    const QDir app(QCoreApplication::applicationDirPath());
    cand << app.filePath("tools.json");
    // Dossiers fouillés : celui qui contient le programme, le Bureau, les
    // Téléchargements, les Documents et la racine de chaque disque. Dans
    // chacun, les sous-dossiers dont le nom contient « eazy » (les versions
    // dézippées) et leur sous-dossier debug (compilation).
    QStringList racines;
    { QDir parent = app; parent.cdUp(); racines << parent.absolutePath(); }
    racines << QStandardPaths::writableLocation(QStandardPaths::DesktopLocation)
            << QStandardPaths::writableLocation(QStandardPaths::DownloadLocation)
            << QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    for (const QFileInfo &d : QDir::drives()) racines << d.absolutePath();
    racines.removeDuplicates();
    for (const QString &r : racines) {
        if (r.isEmpty()) continue;
        const bool parentApp = (r == racines.first());
        for (const QFileInfo &fi : QDir(r).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if (!parentApp && !fi.fileName().contains("eazy", Qt::CaseInsensitive)) continue;
            for (const QString &sous : {QStringLiteral("/tools.json"), QStringLiteral("/debug/tools.json")}) {
                const QString p = fi.absoluteFilePath() + sous;
                if (QFile::exists(p)) cand << p;
            }
            // D:\EazyNC\build\<kit>\debug\tools.json (dossier de développement)
            for (const QFileInfo &k : QDir(fi.absoluteFilePath() + "/build").entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                const QString p = k.absoluteFilePath() + "/debug/tools.json";
                if (QFile::exists(p)) cand << p;
            }
        }
    }
    cand.removeDuplicates();
    QString best; int nb = 0; QDateTime dBest;
    for (const QString &p : cand) {
        const int n = note(p);
        const QDateTime d = QFileInfo(p).lastModified();
        if (n > nb || (n == nb && n > 0 && d > dBest)) { best = p; nb = n; dBest = d; }
    }
    if (!best.isEmpty() && QFile::copy(best, cible)) {
        QFile::setPermissions(cible, QFile::permissions(cible) | QFileDevice::WriteOwner);
        qInfo() << "[ToolDatabase] table d'outils reprise de" << best << ":" << nb << "outils";
    }
    return cible;
}

void ToolDatabase::init(CentroidBridgeWrapper *bridge, const QString &jsonPath)
{
    m_bridge   = bridge;
    m_jsonPath = jsonPath;
}

void ToolDatabase::load()
{
    m_tools.clear();
    m_jaugeEnvoyee.clear();          // CNC12 a pu redémarrer : tout revérifier
    loadFromCentroid();
    loadFromJson();
    // CNC12 n'accepte que T1…T200 : les outils au-delà sont retirés du tools.json
    const int avant = m_tools.size();
    m_tools.erase(std::remove_if(m_tools.begin(), m_tools.end(),
                                 [](const ToolData &d){ return d.T < 1 || d.T > MAX_TOOLS; }), m_tools.end());
    if (m_tools.size() != avant) {
        qInfo() << "[ToolDatabase]" << (avant - m_tools.size()) << "outil(s) au-delà de T" << MAX_TOOLS << "supprimé(s)";
        sortByT();
        save();
    }
    sortByT();
    envoyerJauges();                 // CNC12 connu : points de jauge à jour
    if (onChanged) onChanged();
}

void ToolDatabase::sortByT()
{
    std::sort(m_tools.begin(), m_tools.end(),
              [](const ToolData &a, const ToolData &b){ return a.T < b.T; });
}

// ReturnCode::SUCCESS de l'API Centroid depuis CNC12 v5.4x
static constexpr int CNC_OK = 30;

bool ToolDatabase::cnc12Connecte() const
{
    return m_bridge && m_bridge->isLoaded();
}

// Lecture de la table CNC12 en un seul appel (GetToolLibrary).
// CNC12 est maître de la hauteur H (mesurée par la macro M6) et des numéros H / D.
void ToolDatabase::loadFromCentroid()
{
#ifdef WITH_CENTROID_API
    if (!cnc12Connecte()) return;
    QVector<CNC_ToolInfo> lib(MAX_TOOLS + 1);
    int n = 0;
    const int rc = CNC_Tool_GetLibrary(lib.data(), lib.size(), &n);
    if (rc != CNC_OK) {
        qWarning() << "[ToolDatabase] GetToolLibrary rc=" << rc
                   << (rc == -2 ? QString::fromLocal8Bit(lib[0].description) : QString());
        return;
    }
    auto plausible = [](double v, double maxAbs) { return std::isfinite(v) && std::fabs(v) <= maxAbs; };
    // Réparation : un outil décrit dont le numéro H ou D est tombé à 0 (D000)
    // perd sa hauteur / son diamètre. Convention de la table : H = D = T.
    {
        int repares = 0;
        for (int i = 0; i < n; ++i) {
            CNC_ToolInfo &c = lib[i];
            if (c.number < 1 || c.number > MAX_TOOLS) continue;
            if (QString::fromLocal8Bit(c.description).trimmed().isEmpty()) continue;
            bool fait = false;
            if (c.h_number <= 0 && CNC_Tool_SetToolHNumber(c.number, c.number) == CNC_OK) { c.h_number = c.number; fait = true; }
            if (c.d_number <= 0 && CNC_Tool_SetToolDNumber(c.number, c.number) == CNC_OK) { c.d_number = c.number; fait = true; }
            if (fait) { ++repares; qInfo() << "[ToolDatabase] T" << c.number << ": numero H/D remis a" << c.number; }
        }
        if (repares > 0) {
            CNC_Tool_Save();
            // relire pour avoir les bonnes valeurs de hauteur / diamètre
            int n2 = 0;
            if (CNC_Tool_GetLibrary(lib.data(), lib.size(), &n2) == CNC_OK) n = n2;
        }
    }
    for (int i = 0; i < n; ++i) {
        const CNC_ToolInfo &c = lib[i];
        if (c.number < 1 || c.number > MAX_TOOLS) continue;
        ToolData d;
        d.T = c.number;
        d.description = QString::fromLocal8Bit(c.description).trimmed();
        // CNC12 donne ses valeurs dans l'unité de la machine : pouces si elle est en pouces
        const double kCnc = (Unites::uniteCnc12() == 20) ? Unites::MM_PAR_POUCE : 1.0;
        d.Long   = plausible(c.height_offset * kCnc, 2000.0) ? c.height_offset * kCnc : 0.0;
        d.Routil = plausible(c.diameter_offset * kCnc, 500.0) ? c.diameter_offset * kCnc / 2.0 : 0.0;
        d.HNumber = c.h_number;
        d.DNumber = c.d_number;
        d.spindleSpeed = c.spindle_speed;
        d.spindleDir   = c.spindle_direction;
        d.coolant      = c.coolant;
        d.bin          = c.bin;
        if (d.description.isEmpty() && d.Routil <= 0 && d.Long == 0.0) continue;   // outil vide
        m_tools << d;
    }
    qInfo() << "[ToolDatabase] CNC12 :" << m_tools.size() << "outils lus";
#endif
}

void ToolDatabase::loadFromJson()
{
    // Premier lancement sur un PC SANS CNC12 (programmation au bureau,
    // essai) : table d'outils de départ copiée depuis tools-exemple.json
    // livré avec EazyNC. Jamais avec CNC12 installé : la table de la
    // machine reste la seule référence.
    if (!m_jsonPath.isEmpty() && !QFile::exists(m_jsonPath) && !QDir(Cnc12::dossier()).exists()) {
        const QString ex = QCoreApplication::applicationDirPath() + QStringLiteral("/tools-exemple.json");
        if (QFile::exists(ex) && QFile::copy(ex, m_jsonPath)) {
            QFile::setPermissions(m_jsonPath, QFile::permissions(m_jsonPath) | QFileDevice::WriteOwner);
            qInfo() << "[ToolDatabase] table d'outils d'exemple copiée :" << ex;
        }
    }
    QFile f(m_jsonPath);
    if (!f.open(QIODevice::ReadOnly)) return;
    QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!doc.isObject()) return;
    mergeJson(doc.object());
}

void ToolDatabase::mergeJson(const QJsonObject &root)
{
    QJsonArray arr = root["tools"].toArray();
    for (const QJsonValue &v : arr) {
        QJsonObject o = v.toObject();
        int T = o["T"].toInt();
        if (T < 1) continue;

        ToolData *td = toolByT(T);
        if (!td) {
            ToolData d = ToolData::fromJson(o);
            // Migration ancien format : DL/DR contenaient longueur/rayon Centroid
            // Si Long=0 et DL ressemble à une longueur outil (>5mm) → migrer vers Long
            if (d.Long <= 0 && d.DL > 5.0) {
                d.Long = d.DL;
                d.DL   = 0.0;
            }
            // Si Routil=0 et DR ressemble à un rayon outil (>0.5mm) → migrer vers Routil
            if (d.Routil <= 0 && d.DR > 0.5) {
                d.Routil = d.DR;
                d.DR     = 0.0;
            }
            m_tools << d;
            continue;
        }
        // Fusionner champs EazyNC (ne pas écraser offsets Centroid)
        td->toolType    = (ToolData::ToolType)o["toolType"].toInt((int)td->toolType);
        // Garde-fou : un Routil/Long lu depuis le JSON peut être corrompu
        // (anciennes sessions, mémoire Centroid non initialisée → 1e+26).
        // On ne ré-applique que des valeurs physiquement plausibles.
        auto plausible = [](double v, double maxAbs) {
            return std::isfinite(v) && v > 0 && v <= maxAbs;
        };
        if (plausible(o["Routil"].toDouble(), 500.0))
            td->Routil = o["Routil"].toDouble();
        // Long : prendre la valeur Centroid (chargée via loadFromCentroid) en priorité
        // Ne pas écraser Long depuis JSON si Centroid l'a déjà renseigné
        if (td->Long <= 0 && plausible(o["Long"].toDouble(), 2000.0))
            td->Long = o["Long"].toDouble();
        // Champs EazyNC : c'est l'utilisateur qui les saisit dans le
        // formulaire, donc le JSON fait FOI et écrase toujours (même 0).
        // Ne pas conditionner à "> 0" : sinon, effacer un champ (le mettre
        // à 0) ne serait jamais persisté et l'ancienne valeur reviendrait.
        td->Ltotale     = o["Ltotale"].toDouble(td->Ltotale);
        td->Lu          = o["Lu"].toDouble(td->Lu);
        td->Lcoupe      = o["Lcoupe"].toDouble(td->Lcoupe);
        td->LsousPince  = o["LsousPince"].toDouble(td->LsousPince);
        td->Routil2     = o["Routil2"].toDouble(td->Routil2);
        td->REpaulement = o["REpaulement"].toDouble(td->REpaulement);
        td->rayonQueue  = o["rayonQueue"].toDouble(td->rayonQueue);
        td->profil.clear();
        for (const QJsonValue &v : o["profil"].toArray()) {
            const QJsonArray a = v.toArray();
            if (a.size() >= 2) td->profil << QPointF(a[0].toDouble(), a[1].toDouble());
        }
        td->rayonGorge  = o["rayonGorge"].toDouble(td->rayonGorge);
        td->AnglePointe = o["AnglePointe"].toDouble(td->AnglePointe);
        td->rayonPointe = o["rayonPointe"].toDouble(td->rayonPointe);
        td->nbDents     = o["nbDents"].toInt(td->nbDents);
        td->nbFilets    = qMax(1, o["nbFilets"].toInt(td->nbFilets));
        td->angleRampe  = o["angleRampe"].toDouble(td->angleRampe);
        td->pitch       = o["pitch"].toDouble(td->pitch);
        td->jaugeMode   = qBound(0, o["jaugeMode"].toInt(td->jaugeMode), 3);
        td->jaugeValeur = o["jaugeValeur"].toDouble(td->jaugeValeur);
        td->matiere         = o["matiere"].toString(td->matiere);
        td->plaquettes      = o["plaquettes"].toBool(td->plaquettes);
        td->plaqDesignation = o["plaqDesignation"].toString(td->plaqDesignation);
        td->plaqNuance      = o["plaqNuance"].toString(td->plaqNuance);
        td->angleAttaque    = o["angleAttaque"].toDouble(td->angleAttaque);
        // DL/DR : correcteurs delta — seulement si petites valeurs (< 5mm)
        // Les grandes valeurs dans l'ancien JSON = longueur/rayon outil mal placés → ignorer
        double jsonDL = o["DL"].toDouble(0.0);
        double jsonDR = o["DR"].toDouble(0.0);
        if (qAbs(jsonDL) < 5.0) td->DL = jsonDL;  // correcteur delta longueur
        if (qAbs(jsonDR) < 5.0) td->DR = jsonDR;  // correcteur delta rayon
        // Nom : le JSON (saisi par l'utilisateur) fait foi s'il est présent.
        if (o.contains("description")) {
            QString jsonNom = o["description"].toString();
            if (!jsonNom.isEmpty() || td->description.isEmpty())
                td->description = jsonNom;
        }
    }
}

void ToolDatabase::save()
{
    sortByT();
    QJsonArray arr;
    for (const ToolData &d : m_tools)
        if (!d.isEmpty()) arr << d.toJson();
    QJsonObject root;
    root["tools"] = arr;

    // Diagnostic : si le chemin est vide, on le signale clairement
    // (sinon l'écriture échoue silencieusement et les modifs sont perdues).
    if (m_jsonPath.isEmpty()) {
        qWarning() << "[ToolDatabase::save] ERREUR : m_jsonPath VIDE — "
                      "rien n'est sauvegardé ! init() n'a pas été appelé ?";
        return;
    }
    QFile f(m_jsonPath);
    if (!f.open(QIODevice::WriteOnly)) {
        qWarning() << "[ToolDatabase::save] ERREUR : impossible d'écrire"
                   << m_jsonPath << ":" << f.errorString();
        return;
    }
    qint64 n = f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    qInfo() << "[ToolDatabase::save] OK :" << arr.size() << "outils écrits dans"
            << m_jsonPath << "(" << n << "octets )";
}

ToolData* ToolDatabase::toolByT(int T)
{
    for (ToolData &d : m_tools) if (d.T == T) return &d;
    return nullptr;
}
ToolData* ToolDatabase::ensureTool(int T)
{
    if (T < 1 || T > MAX_TOOLS) return nullptr;            // hors table CNC12
    if (ToolData *d = toolByT(T)) return d;
    ToolData n; n.T = T;
    m_tools.append(n);
    sortByT();
    return toolByT(T);
}
const ToolData* ToolDatabase::toolByT(int T) const
{
    for (const ToolData &d : m_tools) if (d.T == T) return &d;
    return nullptr;
}

// EazyNC -> CNC12 : seulement le nom (20 car.) et le diamètre D, puis Save.
// La hauteur H n'est JAMAIS écrite : c'est la macro M6 de CNC12 qui la mesure.
bool ToolDatabase::writeToolToCentroid(const ToolData &tool)
{
#ifdef WITH_CENTROID_API
    if (!cnc12Connecte() || tool.T < 1) return false;
    const int T = tool.T;
    bool ok = true;
    const QByteArray desc = tool.description.left(20).toLocal8Bit();
    ok &= (CNC_Tool_SetDescriptionInfo(T, desc.constData()) == CNC_OK);
    ok &= (CNC_Tool_SetToolDiameterOffsetAmount(T, tool.Routil * 2.0 / kCncMm()) == CNC_OK);   // unité de CNC12
    ok &= (CNC_Tool_Save() == CNC_OK);
    ok &= envoyerJauge(tool);
    if (!ok) qWarning() << "[ToolDatabase] écriture CNC12 T" << T << "incomplète";
    return ok;
#else
    Q_UNUSED(tool); return false;
#endif
}

// Toute la table EazyNC -> CNC12 (EazyNC dirige noms et diamètres).
// BurstMode : CNC12 ne sauvegarde pas après chaque commande, un seul Save à la fin.
int ToolDatabase::envoyerToutACnc12()
{
#ifdef WITH_CENTROID_API
    if (!cnc12Connecte()) return 0;
    CNC_SetBurstMode(1);
    int n = 0;
    for (const ToolData &t : m_tools) {
        if (t.T < 1) continue;
        const QByteArray desc = t.description.left(20).toLocal8Bit();
        bool ok = CNC_Tool_SetDescriptionInfo(t.T, desc.constData()) == CNC_OK;
        ok &= CNC_Tool_SetToolDiameterOffsetAmount(t.T, t.Routil * 2.0 / kCncMm()) == CNC_OK;
        if (ok) ++n;
        else qWarning() << "[ToolDatabase] envoi T" << t.T << "échoué";
    }
    CNC_SetBurstMode(0);
    if (CNC_Tool_Save() != CNC_OK) qWarning() << "[ToolDatabase] CNC_Tool_Save échoué";
    m_jaugeEnvoyee.clear();          // on renvoie tout, relu depuis CNC12
    envoyerJauges();
    qInfo() << "[ToolDatabase]" << n << "outils envoyés à CNC12";
    return n;
#else
    return 0;
#endif
}

// ═══════════════════════════════════════════════════════════════
//  Point de jauge -> CNC12 (#149100 + T)
//  Relu après écriture : on ne compte l'outil envoyé que si CNC12
//  renvoie bien la valeur. Cache pour ne pas répéter les appels API.
// ═══════════════════════════════════════════════════════════════
bool ToolDatabase::envoyerJauge(const ToolData &tool)
{
    if (!cnc12Connecte() || tool.T < 1 || tool.T > MAX_TOOLS) return false;
    // décalage dans l'unité de CNC12 (lu par la macro M6)
    const double v = (Unites::uniteCnc12() == 20) ? std::round(tool.decalageJauge() / Unites::MM_PAR_POUCE * 10000.0) / 10000.0
                                                   : std::round(tool.decalageJauge() * 1000.0) / 1000.0;
    const int var = VAR_JAUGE + tool.T;
    auto it = m_jaugeEnvoyee.constFind(tool.T);
    if (it != m_jaugeEnvoyee.constEnd() && std::abs(it.value() - v) < 1e-6) return true;
    double actuel = m_bridge->variableSysteme(var, -1.0);
    if (std::abs(actuel - v) > 1e-6) {
        if (!m_bridge->ecrireVariable(var, v)) {
            qWarning() << "[ToolDatabase] jauge T" << tool.T << ": ecriture #" << var << "refusee";
            return false;
        }
        actuel = m_bridge->variableSysteme(var, -1.0);
    }
    const bool ok = std::abs(actuel - v) < 1e-6;
    if (ok) m_jaugeEnvoyee[tool.T] = v;
    else qWarning() << "[ToolDatabase] jauge T" << tool.T << ": #" << var << "=" << actuel << "au lieu de" << v;
    return ok;
}

int ToolDatabase::envoyerJauges()
{
    if (!cnc12Connecte()) return 0;
    int n = 0;
    for (const ToolData &t : m_tools)
        if (envoyerJauge(t)) ++n;
    return n;
}


// ═══════════════════════════════════════════════════════════════
//  Profil d'outil depuis un STL
// ═══════════════════════════════════════════════════════════════
QVector<QPointF> profilOutilDepuisStl(const QString &chemin, QString *erreur)
{
    auto echec = [&](const QString &m) { if (erreur) *erreur = m; return QVector<QPointF>(); };
    QFile f(chemin);
    if (!f.open(QIODevice::ReadOnly)) return echec(QString::fromUtf8("Impossible d'ouvrir ") + chemin);
    const QByteArray b = f.readAll();
    QVector<double> v;   // x,y,z à la suite
    bool binaire = false;
    if (b.size() >= 84) {
        quint32 n = 0; memcpy(&n, b.constData() + 80, 4);
        if (qint64(84) + qint64(n) * 50 == b.size()) binaire = true;
    }
    if (binaire) {
        quint32 n = 0; memcpy(&n, b.constData() + 80, 4);
        v.reserve(int(n) * 9);
        for (quint32 i = 0; i < n; ++i) {
            const char *p = b.constData() + 84 + i * 50 + 12;
            for (int k = 0; k < 9; ++k) { float x; memcpy(&x, p + 4 * k, 4); v << x; }
        }
    } else {
        const QList<QByteArray> lignes = b.split('\n');
        for (const QByteArray &l0 : lignes) {
            const QByteArray l = l0.trimmed();
            if (!l.startsWith("vertex")) continue;
            const QList<QByteArray> t = l.simplified().split(' ');
            if (t.size() >= 4) v << t[1].toDouble() << t[2].toDouble() << t[3].toDouble();
        }
    }
    const int nv = v.size() / 3;
    if (nv < 9) return echec(QString::fromUtf8("STL vide ou illisible"));
    double mn[3] = {1e30, 1e30, 1e30}, mx[3] = {-1e30, -1e30, -1e30};
    for (int i = 0; i < nv; ++i) for (int k = 0; k < 3; ++k) {
        mn[k] = qMin(mn[k], v[3 * i + k]); mx[k] = qMax(mx[k], v[3 * i + k]);
    }
    int ax = 0;
    for (int k = 1; k < 3; ++k) if (mx[k] - mn[k] > mx[ax] - mn[ax]) ax = k;
    const int a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
    const double c1 = 0.5 * (mn[a1] + mx[a1]), c2 = 0.5 * (mn[a2] + mx[a2]);
    const double L = mx[ax] - mn[ax];
    // rayon max par tranche de hauteur (0.01 mm)
    const double pas = 0.01;
    const int nb = int(L / pas) + 1;
    QVector<double> rmax(nb + 1, -1.0);
    for (int i = 0; i < nv; ++i) {
        const double h = v[3 * i + ax] - mn[ax];
        const double r = std::hypot(v[3 * i + a1] - c1, v[3 * i + a2] - c2);
        const int k = qBound(0, int(std::lround(h / pas)), nb);
        rmax[k] = qMax(rmax[k], r);
    }
    // pointe = bout le plus fin
    double rBas = 0, rHaut = 0;
    for (int k = 0; k <= nb && k * pas < 0.2; ++k) rBas = qMax(rBas, rmax[k]);
    for (int k = nb; k >= 0 && (nb - k) * pas < 0.2; --k) rHaut = qMax(rHaut, rmax[k]);
    const bool inverse = rBas > rHaut;
    QVector<QPointF> pts;
    for (int k = 0; k <= nb; ++k) {
        const int kk = inverse ? nb - k : k;
        if (rmax[kk] < 0) continue;
        pts << QPointF(k * pas, rmax[kk]);
    }
    if (pts.size() < 2) return echec(QString::fromUtf8("Profil introuvable"));
    // enveloppe : le rayon ne diminue jamais en montant (ce qui est plus haut
    // et plus large protège ce qui est dessous : forme sûre)
    double rc = 0;
    for (QPointF &q : pts) { rc = qMax(rc, q.y()); q.setY(rc); }
    // simplification : on garde les cassures
    QVector<QPointF> s;
    s << pts.first();
    for (int i = 1; i + 1 < pts.size(); ++i) {
        const QPointF &a = s.last(), &m = pts[i], &c = pts[i + 1];
        const double dx = c.x() - a.x(), dy = c.y() - a.y();
        const double ll = std::hypot(dx, dy);
        const double ecart = ll > 1e-9 ? std::fabs((m.x() - a.x()) * dy - (m.y() - a.y()) * dx) / ll : 0.0;
        if (ecart > 0.002) s << m;
    }
    s << pts.last();
    if (erreur) erreur->clear();
    return s;
}
