#include "donneescoupe.h"
#include <QStandardItemModel>
#include "dossiers.h"
#include "defautsprogramme.h"
#include "spinsigne.h"
#include "Ncfileparser.h"
#include "progression.h"
#include "calculdialog.h"
#include <QThread>
#include <QCryptographicHash>
#include <QDateTime>
#include "cycles/usinage3dgenerator.h"
#include "cycles/fraisagefiletgenerator.h"
#include "blkmodele3d.h"
#include "insertnceditor.h"
#include <algorithm>
#pragma execution_character_set("utf-8")
#include "programmepage.h"
#include <QRadioButton>
#include <QButtonGroup>
#include "pointfile.h"
#include "pointfileeditordialog.h"
#include "pntfilebrowserdialog.h"
#include "cadviewwidget.h"
#include "cadimporter.h"
#include "contour3d.h"
#include "translator.h"
#include "unites.h"
#include "contoureditor.h"
#include "pocherectgenerator.h"   // architecture Strategy : cycle poche rect
#include "surfacagegenerator.h"   // cycle surfaçage (233)
#include "rainuregenerator.h"     // cycle rainure droite
#include "tenonrectgenerator.h"   // cycle tenon rectangulaire (256)
#include "rainurecircgenerator.h" // cycle rainure circulaire (254)
#include "pochecircgenerator.h"   // architecture Strategy : cycle poche circ
#include "contourgenerator.h"
#include "pochecontourgenerator.h"
#include "tooldatabase.h"     // architecture Strategy : cycle contournage
#include "percagegenerator.h"     // architecture Strategy : cycle percage
#include "helpanimwidget.h"
#include "usinage3deditor.h"         // dessins d'aide animés
#include "fraisagetrougenerator.h" // architecture Strategy : cycle fraisage de trou

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QTabWidget>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QFrame>
#include <QScrollArea>
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QFileDialog>
#include <QDir>
#include <QPolygonF>
#include <QLineF>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <cmath>
#include <QJsonArray>
#include <QSignalBlocker>
#include <QDebug>
#include <QThreadPool>
#include <QPainter>
#include <QApplication>
#include <QDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QSvgRenderer>
#include <QMutex>
#include <QAtomicInt>
#include "crashhandler.h"
#include "eazyfiledialog.h"
#include "cadview3d.h"
#include <QSplitter>
#include <QShortcut>
#include <QSettings>
#include <QPushButton>

// ═══════════════════════════════════════════════════════════════
//  Sérialisation JSON PocheData / TrouData
// ═══════════════════════════════════════════════════════════════
// ─────────────────────────────────────────────────────────────
//  Saut de bride « M » : Z max machine. Pendant la génération, le plan
//  de saut de bride vaut Z_MACHINE (cote repère) ; à la fin, chaque
//  mouvement vers cette cote devient « G53 G0 Z0 » (en haut de la course,
//  quelle que soit l'origine pièce). X/Y/F éventuels sur la même ligne
//  passent sur la ligne suivante, après la remontée.
// ─────────────────────────────────────────────────────────────
static constexpr double Z_MACHINE = 9999.0;
static void zMaxMachine(QVector<GCodeLine> &lines)
{
    static const QRegularExpression reZ(R"(\bZ\s*9999(?:\.0*)?(?![\d.]))");
    static const QRegularExpression reMot(R"(\b([A-FH-Z])\s*-?\d)", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression reG01(R"(\bG0?[01]\b)", QRegularExpression::CaseInsensitiveOption);
    QVector<GCodeLine> out;
    out.reserve(lines.size() + 16);
    auto dernierCode = [&]() -> QString {
        for (int k = out.size() - 1; k >= 0; --k)
            if (out[k].type != GCodeLine::Comment && out[k].type != GCodeLine::Blank && !out[k].code.trimmed().isEmpty())
                return out[k].code.section('(', 0, 0).trimmed();
        return QString();
    };
    for (const GCodeLine &l : std::as_const(lines)) {
        if (l.type == GCodeLine::Comment || l.type == GCodeLine::Blank) { out << l; continue; }
        const QString code = l.code.section('(', 0, 0);
        if (!code.contains(reZ) || code.contains("G53", Qt::CaseInsensitive)) { out << l; continue; }
        QString reste = code;
        reste.remove(reZ);
        GCodeLine h = l;
        h.type = GCodeLine::Rapid;
        h.code = "G53 G0 Z0";
        if (h.comment.isEmpty()) h.comment = "Saut de bride : Z max machine";
        if (dernierCode() != "G53 G0 Z0") out << h;           // pas deux remontées de suite
        if (reste.contains(reMot)) {                         // X, Y, F... : ligne suivante
            GCodeLine r = l;
            reste = reste.simplified();
            if (!reste.contains(reG01) && reste.contains(QRegularExpression(R"(\b[XY]\s*-?\d)", QRegularExpression::CaseInsensitiveOption)))
                reste = "G0 " + reste;
            r.code = reste;
            r.comment.clear();
            out << r;
        }
    }
    lines = out;
}

// ─────────────────────────────────────────────────────────────
//  decalerZ — Z départ d'un bloc (surface ≠ 0) : tous les Z du bloc
//  sont décalés de dz (approche, passes, fond…), sauf le plan de saut
//  de bride qui reste absolu (sécurité). Pour les cycles de perçage
//  (G73/G81/G82/G83) le plan R suit aussi. Les arcs « R » ne bougent pas.
// ─────────────────────────────────────────────────────────────
static void decalerZ(QVector<GCodeLine> &lines, int depuis, double dz, double zSautBride, double zAbs2 = qQNaN())
{
    if (std::fabs(dz) < 1e-9) return;
    static const QRegularExpression reZ(R"(\bZ\s*(-?\d+(?:\.\d*)?))");
    static const QRegularExpression reR(R"(\bR\s*(-?\d+(?:\.\d*)?))");
    static const QRegularExpression reCycle(R"(\bG(?:73|74|8[1-9])\b)");
    static const QRegularExpression reG53(R"(\bG53\b)");
    auto fmt = [](double v){ QString s = QString::number(v, 'f', 4);
        while (s.contains('.') && (s.endsWith('0'))) s.chop(1); if (s.endsWith('.')) s.chop(1);
        return s == "-0" ? QString("0") : s; };
    for (int i = qMax(0, depuis); i < lines.size(); ++i) {
        GCodeLine &l = lines[i];
        if (l.type == GCodeLine::Comment) {
            // commentaires « Passe … Z=-3.0 » : même décalage, sinon ils
            // annoncent un Z différent de celui réellement usiné
            static const QRegularExpression reZeq(R"(\bZ=(-?\d+(?:\.\d*)?))");
            for (QString *t : {&l.code, &l.comment}) {
                if (!t->contains("Z=")) continue;
                QString r; int last = 0;
                auto it = reZeq.globalMatch(*t);
                while (it.hasNext()) {
                    const auto m = it.next();
                    r += t->mid(last, m.capturedStart() - last) + "Z=" + QString::number(m.captured(1).toDouble() + dz, 'f', 1);
                    last = m.capturedEnd();
                }
                r += t->mid(last); *t = r;
            }
            continue;
        }
        if (l.type == GCodeLine::Blank || l.code.isEmpty()) continue;
        if (l.code.contains(reG53)) continue;
        QString s = l.code;
        auto decale = [&](const QRegularExpression &re, QChar lettre) {
            QString r; int last = 0;
            auto it = re.globalMatch(s);
            while (it.hasNext()) {
                const auto m = it.next();
                const double v = m.captured(1).toDouble();
                r += s.mid(last, m.capturedStart() - last);
                if (lettre == 'Z' && (std::fabs(v - zSautBride) < 1e-6 || (!std::isnan(zAbs2) && std::fabs(v - zAbs2) < 1e-6)))
                    r += m.captured(0);   // saut de bride / Z liaison : absolus
                else r += QString(lettre) + fmt(v + dz);
                last = m.capturedEnd();
            }
            r += s.mid(last);
            s = r;
        };
        decale(reZ, 'Z');
        if (s.contains(reCycle)) decale(reR, 'R');
        l.code = s;
    }
}

static QJsonObject pocheToJson(const PocheData &d)
{
    QJsonObject o;
    o["toolRef"]        = d.toolRef;
    o["toolByName"]     = d.toolByName;
    o["spindleVal"]     = d.spindleVal;
    o["spindleByVc"]    = d.spindleByVc;
    o["descenteVal"]    = d.descenteVal;
    o["descenteMode"]   = d.descenteMode;
    o["pendulVal"]      = d.pendulVal;
    o["pendulMode"]     = d.pendulMode;
    o["avanceVal"]      = d.avanceVal;
    o["avanceMode"]     = d.avanceMode;
    o["fonctionM1"]     = d.fonctionM1;
    o["fonctionM2"]     = d.fonctionM2;
    o["DL"]             = d.DL;
    o["DR"]             = d.DR;
    o["Routil2"]            = d.Routil2;
    o["brocheCW"]       = d.brocheCW;
    o["isCirculaire"]   = d.isCirculaire;
    o["longueur"]       = d.longueur;
    o["largeur"]        = d.largeur;
    o["rayonAngle"]     = d.rayonAngle;
    o["diametre"]       = d.diametre;
    o["profondeur"]     = d.profondeur;
    o["profPasse"]      = d.profPasse;
    o["surepLat"]       = d.surepLat;
    o["surepProf"]      = d.surepProf;
    o["passeFinition"]  = d.passeFinition;
    o["surepFinLat"]    = d.surepFinLat;
    o["surepFinProf"]   = d.surepFinProf;
    o["avanceFin"]      = d.avanceFinition;
    o["rayonEntreeSortie"] = d.rayonEntreeSortie;
    o["avanceFinMode"]  = d.avanceFinMode;
    o["posAngulaire"]   = d.posAngulaire;
    o["positionPoche"]  = d.positionPoche;
    o["fichierPoints"]  = d.fichierPoints;
    o["approche"]       = d.approche;
    o["sautBride"]      = d.sautBride;
    o["zLiaison"]       = d.zLiaison;
    o["avanceLiaison"]  = d.avanceLiaison;
    o["origine"]        = d.origine;
    o["origineDefinie"] = d.origineDefinie;
    o["approcheLocal"]      = d.approcheLocal;
    o["sautBrideLocal"]     = d.sautBrideLocal;
    o["sautBrideInc"]       = d.sautBrideInc;
    o["sautBrideMachine"]   = d.sautBrideMachine;
    o["zLiaisonLocal"]      = d.zLiaisonLocal;
    o["entreSautBride"]     = d.entreSautBride;
    o["avanceLiaisonLocal"] = d.avanceLiaisonLocal;
    o["origineLocal"]       = d.origineLocal;
    o["recouvrement"]   = d.recouvrement;
    o["surfStrategie"]  = d.surfStrategie;
    o["surfLimites"]    = d.surfLimites;
    o["surfApprocheLat"]= d.surfApprocheLat;
    o["rainMode"]       = d.rainMode;
    o["rainCoteOuvert"] = d.rainCoteOuvert;
    o["rainRef"]        = d.rainRef;
    o["rainApprocheLat"]= d.rainApprocheLat;
    o["tenBrutL"]       = d.tenBrutL;
    o["tenBrutW"]       = d.tenBrutW;
    o["tenApprocheLat"] = d.tenApprocheLat;
    o["tenAngleType"]   = d.tenAngleType;
    o["tenApproche"]    = d.tenApproche;
    o["rcOuverture"]    = d.rcOuverture;
    o["rcIncrement"]    = d.rcIncrement;
    o["rcNombre"]       = d.rcNombre;
    o["rcRef"]          = d.rcRef;
    o["posG0"]          = d.positionnementG0;
    o["positionnementF"]= d.positionnementF;
    o["modeFraisage"]   = d.modeFraisage;
    o["modePlongee"]    = d.modePlongee;
    o["modeUsin"]       = d.modeUsin;
    // ── Position ─────────────────────────────────────────
    o["positionMode"]   = d.positionMode;
    o["posX"]           = d.posX;
    o["posY"]           = d.posY;
    o["posZ"]           = d.posZ;
    o["ligneP1X"]       = d.ligneP1X;
    o["ligneP1Y"]       = d.ligneP1Y;
    o["ligneP2X"]       = d.ligneP2X;   // Z départ
    o["ligneP2Y"]       = d.ligneP2Y;   // Pas
    o["ligneNbPts"]     = d.ligneNbPts;
    o["grilleOX"]       = d.grilleOX;
    o["grilleOY"]       = d.grilleOY;
    o["grilleOZ"]       = d.grilleOZ;
    o["grillePasX"]     = d.grillePasX;
    o["grillePasY"]     = d.grillePasY;
    o["grilleNbX"]      = d.grilleNbX;
    o["grilleNbY"]      = d.grilleNbY;
    o["cercleCX"]       = d.cercleCX;
    o["cercleCY"]       = d.cercleCY;
    o["cercleRayon"]    = d.cercleRayon;
    o["cercleZ"]        = d.cercleZ;
    o["cercleNbPts"]    = d.cercleNbPts;
    o["cercleAngDep"]   = d.cercleAngDep;
    o["cercleAngInc"]   = d.cercleAngInc;
    // Tableau de points X/Y/Z/Angle
    QJsonArray ptArr;
    for (const PocheData::TableauPoint &p : d.tableauPts)
        ptArr.append(QJsonObject{{"x",p.x},{"y",p.y},{"z",p.z}});
    o["tableauPts"]     = ptArr;
    return o;
}

static PocheData pocheFromJson(const QJsonObject &o)
{
    PocheData d;
    d.toolRef          = o["toolRef"].toString();
    d.toolByName       = o["toolByName"].toBool();
    d.spindleVal       = o["spindleVal"].toDouble();
    d.spindleByVc      = o["spindleByVc"].toBool();
    d.descenteVal      = o["descenteVal"].toDouble();
    d.descenteMode     = o["descenteMode"].toInt();
    d.pendulVal        = o["pendulVal"].toDouble();
    d.pendulMode       = o["pendulMode"].toInt();
    d.avanceVal        = o["avanceVal"].toDouble();
    d.avanceMode       = o["avanceMode"].toInt();
    d.fonctionM1       = o["fonctionM1"].toString();
    d.fonctionM2       = o["fonctionM2"].toString();
    d.DL               = o["DL"].toDouble();
    d.DR               = o["DR"].toDouble();
    d.Routil2              = o.contains("Routil2") ? o["Routil2"].toDouble() : o["DR2"].toDouble();  // rétro-compat
    d.brocheCW         = o["brocheCW"].toBool(true);
    d.isCirculaire     = o["isCirculaire"].toBool();
    d.longueur         = o["longueur"].toDouble();
    d.largeur          = o["largeur"].toDouble();
    d.rayonAngle       = o["rayonAngle"].toDouble();
    d.diametre         = o["diametre"].toDouble();
    d.profondeur       = o["profondeur"].toDouble();
    d.profPasse        = o["profPasse"].toDouble(2.0);
    d.surepLat         = o["surepLat"].toDouble();
    d.surepProf        = o["surepProf"].toDouble();
    d.passeFinition    = o["passeFinition"].toDouble();
    d.surepFinLat      = o["surepFinLat"].toDouble(0.0);
    d.surepFinProf     = o["surepFinProf"].toDouble(0.0);
    d.avanceFinition   = o["avanceFin"].toDouble();
    d.rayonEntreeSortie = o["rayonEntreeSortie"].toDouble();
    d.avanceFinMode    = o["avanceFinMode"].toInt();
    d.posAngulaire     = o["posAngulaire"].toDouble();
    d.positionPoche    = o["positionPoche"].toInt(5);
    d.fichierPoints    = o["fichierPoints"].toString();
    d.approche         = o["approche"].toDouble(2.0);
    d.sautBride        = o["sautBride"].toDouble(50.0);
    d.zLiaison         = o["zLiaison"].toDouble(5.0);
    d.avanceLiaison    = o["avanceLiaison"].toDouble(0.0);
    d.origine          = o["origine"].toInt(0);
    d.origineDefinie   = o["origineDefinie"].toBool(false);
    // Drapeaux "valeur locale" (true = modifié, ignore BLK FORM)
    d.approcheLocal      = o["approcheLocal"].toBool(false);
    d.sautBrideLocal     = o["sautBrideLocal"].toBool(false);
    d.sautBrideInc       = o["sautBrideInc"].toBool(false);
    d.sautBrideMachine   = o["sautBrideMachine"].toBool(false);
    d.zLiaisonLocal      = o["zLiaisonLocal"].toBool(false);
    d.entreSautBride     = o["entreSautBride"].toBool(false);
    d.avanceLiaisonLocal = o["avanceLiaisonLocal"].toBool(false);
    d.origineLocal       = o["origineLocal"].toBool(false);
    d.recouvrement     = o["recouvrement"].toInt(75);
    d.surfStrategie    = o["surfStrategie"].toInt(0);
    d.surfLimites      = o["surfLimites"].toInt(0);
    d.surfApprocheLat  = o["surfApprocheLat"].toDouble(2.0);
    d.rainMode         = o["rainMode"].toInt(0);
    d.rainCoteOuvert   = o["rainCoteOuvert"].toInt(1);
    d.rainRef          = o["rainRef"].toInt(3);
    d.rainApprocheLat  = o["rainApprocheLat"].toDouble(2.0);
    d.tenBrutL         = o["tenBrutL"].toDouble(0.0);
    d.tenBrutW         = o["tenBrutW"].toDouble(0.0);
    d.tenApprocheLat   = o["tenApprocheLat"].toDouble(2.0);
    d.tenAngleType     = o["tenAngleType"].toInt(0);
    d.tenApproche      = o["tenApproche"].toInt(2);
    d.rcOuverture      = o["rcOuverture"].toDouble(90.0);
    d.rcIncrement      = o["rcIncrement"].toDouble(0.0);
    d.rcNombre         = o["rcNombre"].toInt(1);
    d.rcRef            = o["rcRef"].toInt(0);
    d.positionnementG0 = o["posG0"].toBool(true);
    d.positionnementF  = o["positionnementF"].toDouble();
    d.modeFraisage     = o["modeFraisage"].toInt();
    d.modePlongee      = o["modePlongee"].toInt();
    d.modeUsin         = o["modeUsin"].toInt(0);   // 0=ébauche+fin, 1=ébauche seule, 2=fin seule
    // ── Position ─────────────────────────────────────────
    // défaut 0 (point unique) pour compatibilité vieux .enc sans cette clé
    d.positionMode     = o.contains("positionMode") ? o["positionMode"].toInt() : 0;
    d.posX             = o["posX"].toDouble();
    d.posY             = o["posY"].toDouble();
    d.posZ             = o["posZ"].toDouble();
    d.ligneP1X         = o["ligneP1X"].toDouble();
    d.ligneP1Y         = o["ligneP1Y"].toDouble();
    d.ligneP2X         = o["ligneP2X"].toDouble();
    d.ligneP2Y         = o["ligneP2Y"].toDouble();
    d.ligneNbPts       = o["ligneNbPts"].toInt(1);
    d.grilleOX         = o["grilleOX"].toDouble();
    d.grilleOY         = o["grilleOY"].toDouble();
    d.grilleOZ         = o["grilleOZ"].toDouble();
    d.grillePasX       = o["grillePasX"].toDouble();
    d.grillePasY       = o["grillePasY"].toDouble();
    d.grilleNbX        = o["grilleNbX"].toInt(1);
    d.grilleNbY        = o["grilleNbY"].toInt(1);
    d.cercleCX         = o["cercleCX"].toDouble();
    d.cercleCY         = o["cercleCY"].toDouble();
    d.cercleRayon      = o["cercleRayon"].toDouble();
    d.cercleZ          = o["cercleZ"].toDouble();
    d.cercleNbPts      = o["cercleNbPts"].toInt(4);
    d.cercleAngDep     = o["cercleAngDep"].toDouble();
    d.cercleAngInc     = o["cercleAngInc"].toDouble(90.0);
    // Tableau de points X/Y/Z/Angle
    d.tableauPts.clear();
    for (const QJsonValue &v : o["tableauPts"].toArray()) {
        QJsonObject p = v.toObject();
        PocheData::TableauPoint tp;
        tp.x = p["x"].toDouble(); tp.y = p["y"].toDouble(); tp.z = p["z"].toDouble();
        d.tableauPts << tp;
    }
    if (d.tableauPts.isEmpty())
        d.tableauPts = QVector<PocheData::TableauPoint>(10);
    return d;
}

static QJsonObject trouToJson(const TrouData &d)
{
    QJsonObject o;
    o["toolRef"]        = d.toolRef;
    o["toolByName"]     = d.toolByName;
    o["spindleVal"]     = d.spindleVal;
    o["spindleByVc"]    = d.spindleByVc;
    o["descenteVal"]    = d.descenteVal;
    o["descenteMode"]   = d.descenteMode;
    o["fonctionM1"]     = d.fonctionM1;
    o["fonctionM2"]     = d.fonctionM2;
    o["DL"]             = d.DL;
    o["DR"]             = d.DR;
    o["brocheCW"]       = d.brocheCW;
    o["diametre"]       = d.diametre;
    o["profondeur"]     = d.profondeur;
    o["traversant"]     = d.traversant;
    o["cycle"]          = d.cycle;
    o["degagement"]     = d.degagement;
    o["profPasse"]           = d.profPasse;
    o["reductionPasse"]      = d.reductionPasse;
    o["passeMin"]            = d.passeMin;
    o["profBriseCopeaux"]    = d.profBriseCopeaux;
    o["retraitBriseCopeaux"] = d.retraitBriseCopeaux;
    o["avancePlongee"]       = d.avancePlongee;
    o["avancePrepos"]        = d.avancePrepos;
    o["avanceRetrait"]       = d.avanceRetrait;
    o["tempoFond"]           = d.tempoFond;
    o["tarTaraud"]           = d.tarTaraud;
    o["tarPas"]              = d.tarPas;
    o["tarGauche"]           = d.tarGauche;
    o["tarPasse"]            = d.tarPasse;
    o["approche"]       = d.approche;
    o["sautBride"]      = d.sautBride;
    o["zLiaison"]       = d.zLiaison;
    o["avanceLiaison"]  = d.avanceLiaison;
    o["origine"]        = d.origine;
    o["origineDefinie"] = d.origineDefinie;
    o["approcheLocal"]      = d.approcheLocal;
    o["sautBrideLocal"]     = d.sautBrideLocal;
    o["sautBrideInc"]       = d.sautBrideInc;
    o["sautBrideMachine"]   = d.sautBrideMachine;
    o["zLiaisonLocal"]      = d.zLiaisonLocal;
    o["entreSautBride"]     = d.entreSautBride;
    o["avanceLiaisonLocal"] = d.avanceLiaisonLocal;
    o["origineLocal"]       = d.origineLocal;
    o["posG0"]          = d.positionnementG0;
    o["positionnementF"]= d.positionnementF;
    o["fichierPoints"]  = d.fichierPoints;
    // ── Positions ──────────────────────────────────────────
    o["positionMode"]   = d.positionMode;
    o["posX"]           = d.posX;       o["posY"]     = d.posY;     o["posZ"] = d.posZ;
    {
        QJsonArray tab;
        for (const auto &p : d.tableauPts) tab.append(QJsonObject{{"x", p.x}, {"y", p.y}, {"z", p.z}});
        o["tableauPts"] = tab;
    }
    o["grilleOZ"]       = d.grilleOZ;   o["cercleZ"]  = d.cercleZ;
    o["ligneP1X"]       = d.ligneP1X;   o["ligneP1Y"] = d.ligneP1Y;
    o["ligneP2X"]       = d.ligneP2X;   o["ligneP2Y"] = d.ligneP2Y;
    o["ligneNbPts"]     = d.ligneNbPts;
    o["grilleOX"]       = d.grilleOX;   o["grilleOY"]  = d.grilleOY;
    o["grillePasX"]     = d.grillePasX; o["grillePasY"] = d.grillePasY;
    o["grilleNbX"]      = d.grilleNbX;  o["grilleNbY"]  = d.grilleNbY;
    o["cercleCX"]       = d.cercleCX;   o["cercleCY"]   = d.cercleCY;
    o["cercleRayon"]    = d.cercleRayon;
    o["cercleNbPts"]    = d.cercleNbPts;
    o["cercleAngDep"]   = d.cercleAngDep;
    o["cercleAngFin"]   = d.cercleAngFin;
    return o;
}

static TrouData trouFromJson(const QJsonObject &o)
{
    TrouData d;
    d.toolRef          = o["toolRef"].toString();
    d.toolByName       = o["toolByName"].toBool();
    d.spindleVal       = o["spindleVal"].toDouble();
    d.spindleByVc      = o["spindleByVc"].toBool();
    d.descenteVal      = o["descenteVal"].toDouble();
    d.descenteMode     = o["descenteMode"].toInt();
    d.fonctionM1       = o["fonctionM1"].toString();
    d.fonctionM2       = o["fonctionM2"].toString();
    d.DL               = o["DL"].toDouble();
    d.DR               = o["DR"].toDouble();
    d.brocheCW         = o["brocheCW"].toBool(true);
    d.diametre         = o["diametre"].toDouble(10.0);
    d.profondeur       = o["profondeur"].toDouble(20.0);
    d.traversant       = o["traversant"].toBool();
    d.cycle            = o["cycle"].toInt();
    d.degagement       = o["degagement"].toDouble(3.0);
    d.profPasse           = o["profPasse"].toDouble(0.0);
    d.reductionPasse      = o["reductionPasse"].toDouble(0.0);
    d.passeMin            = o["passeMin"].toDouble(0.0);
    d.profBriseCopeaux    = o["profBriseCopeaux"].toDouble(0.0);
    d.retraitBriseCopeaux = o["retraitBriseCopeaux"].toDouble(0.2);
    d.avancePlongee       = o["avancePlongee"].toDouble(0.0);
    d.avancePrepos        = o["avancePrepos"].toDouble(0.0);
    d.avanceRetrait       = o["avanceRetrait"].toDouble(0.0);
    d.tempoFond           = o["tempoFond"].toDouble(0.0);
    d.tarTaraud           = o["tarTaraud"].toString();
    d.tarPas              = o["tarPas"].toDouble(0.0);
    d.tarGauche           = o["tarGauche"].toBool(false);
    d.tarPasse            = o["tarPasse"].toDouble(0.0);
    d.approche         = o["approche"].toDouble(2.0);
    d.sautBride        = o["sautBride"].toDouble(50.0);
    d.zLiaison         = o["zLiaison"].toDouble(5.0);
    d.avanceLiaison    = o["avanceLiaison"].toDouble(0.0);
    d.origine          = o["origine"].toInt(0);
    d.origineDefinie   = o["origineDefinie"].toBool(false);
    d.approcheLocal      = o["approcheLocal"].toBool(false);
    d.sautBrideLocal     = o["sautBrideLocal"].toBool(false);
    d.sautBrideInc       = o["sautBrideInc"].toBool(false);
    d.sautBrideMachine   = o["sautBrideMachine"].toBool(false);
    d.zLiaisonLocal      = o["zLiaisonLocal"].toBool(false);
    d.entreSautBride     = o["entreSautBride"].toBool(false);
    d.avanceLiaisonLocal = o["avanceLiaisonLocal"].toBool(false);
    d.origineLocal       = o["origineLocal"].toBool(false);
    d.positionnementG0 = o["posG0"].toBool(true);
    d.positionnementF  = o["positionnementF"].toDouble();
    d.fichierPoints    = o["fichierPoints"].toString();
    // ── Positions ──────────────────────────────────────────
    d.positionMode  = o["positionMode"].toInt(0);
    d.posX          = o["posX"].toDouble();       d.posY      = o["posY"].toDouble();
    d.posZ          = o["posZ"].toDouble();
    d.tableauPts.clear();
    for (const QJsonValue &v : o["tableauPts"].toArray()) {
        const QJsonObject p = v.toObject();
        PocheData::TableauPoint tp; tp.x = p["x"].toDouble(); tp.y = p["y"].toDouble(); tp.z = p["z"].toDouble();
        d.tableauPts << tp;
    }
    d.grilleOZ      = o["grilleOZ"].toDouble();   d.cercleZ   = o["cercleZ"].toDouble();
    d.ligneP1X      = o["ligneP1X"].toDouble();   d.ligneP1Y  = o["ligneP1Y"].toDouble();
    d.ligneP2X      = o["ligneP2X"].toDouble();   d.ligneP2Y  = o["ligneP2Y"].toDouble();
    d.ligneNbPts    = o["ligneNbPts"].toInt(2);
    d.grilleOX      = o["grilleOX"].toDouble();   d.grilleOY  = o["grilleOY"].toDouble();
    d.grillePasX    = o["grillePasX"].toDouble();  d.grillePasY= o["grillePasY"].toDouble();
    d.grilleNbX     = o["grilleNbX"].toInt(1);    d.grilleNbY = o["grilleNbY"].toInt(1);
    d.cercleCX      = o["cercleCX"].toDouble();   d.cercleCY  = o["cercleCY"].toDouble();
    d.cercleRayon   = o["cercleRayon"].toDouble();
    d.cercleNbPts   = o["cercleNbPts"].toInt(4);
    d.cercleAngDep  = o["cercleAngDep"].toDouble();
    d.cercleAngFin  = o["cercleAngFin"].toDouble(360.0);
    return d;
}

// ═══════════════════════════════════════════════════════════════
//  Sérialisation JSON ContourData
// ═══════════════════════════════════════════════════════════════
static QJsonObject contourToJson(const ContourData &d)
{
    QJsonObject o;
    o["toolRef"]        = d.toolRef;
    o["toolByName"]     = d.toolByName;
    o["spindleVal"]     = d.spindleVal;
    o["spindleByVc"]    = d.spindleByVc;
    o["descenteVal"]    = d.descenteVal;
    o["descenteMode"]   = d.descenteMode;
    o["pendulVal"]      = d.pendulVal;
    o["pendulMode"]     = d.pendulMode;
    o["avanceVal"]      = d.avanceVal;
    o["avanceMode"]     = d.avanceMode;
    o["avanceFinition"] = d.avanceFinition;
    o["avanceFinMode"]  = d.avanceFinMode;
    o["fonctionM1"]     = d.fonctionM1;
    o["fonctionM2"]     = d.fonctionM2;
    o["DL"]             = d.DL;
    o["DR"]             = d.DR;
    o["Routil2"]        = d.Routil2;
    o["brocheCW"]       = d.brocheCW;
    o["modeUsin"]       = d.modeUsin;
    o["modeContour"]    = d.modeContour;
    o["profondeur"]     = d.profondeur;
    o["profPasse"]      = d.profPasse;
    o["surepLat"]       = d.surepLat;
    o["surepProf"]      = d.surepProf;
    o["passeFinition"]  = d.passeFinition;
    o["modeFraisage"]   = d.modeFraisage;
    o["modePlongee"]    = d.modePlongee;
    o["approche"]       = d.approche;
    o["sautBride"]      = d.sautBride;
    o["zLiaison"]       = d.zLiaison;
    o["avanceLiaison"]  = d.avanceLiaison;
    o["origine"]        = d.origine;
    o["origineDefinie"] = d.origineDefinie;
    o["approcheLocal"]      = d.approcheLocal;
    o["sautBrideLocal"]     = d.sautBrideLocal;
    o["sautBrideInc"]       = d.sautBrideInc;
    o["sautBrideMachine"]   = d.sautBrideMachine;
    o["zLiaisonLocal"]      = d.zLiaisonLocal;
    o["entreSautBride"]     = d.entreSautBride;
    o["avanceLiaisonLocal"] = d.avanceLiaisonLocal;
    o["origineLocal"]       = d.origineLocal;
    o["correctionFraise"] = d.correctionFraise;
    o["positionOutil"]    = d.positionOutil;
    // ── Nouveaux champs : plongée + entrée/sortie matière ────
    o["plongeeRapide"]  = d.plongeeRapide;
    o["typeEntree"]     = d.typeEntree;
    o["paramEntree"]    = d.paramEntree;
    o["angleApproche"]  = d.angleApproche;
    o["distAux"]        = d.distAux;
    o["typeSortie"]     = d.typeSortie;
    o["paramSortie"]    = d.paramSortie;
    o["contourName"]    = d.contourName;
    o["contourFile"]    = d.contourFile;
    if (d.estStep()) o["step"] = d.step;
    o["origineX"]       = d.origineX;
    o["origineY"]       = d.origineY;
    o["origineZ"]       = d.origineZ;
    // ── Mode usinage + stratégies ébauche/finition ───────────
    o["stepOverPct"]         = d.stepOverPct;
    o["strategieFinition"]   = d.strategieFinition;
    o["nbPassesFinition"]    = d.nbPassesFinition;
    o["toolRefEbauche"]      = d.toolRefEbauche;
    o["toolRefEbaucheByName"]= d.toolRefEbaucheByName;
    // ── Poche de contour ─────────────────────────────────────
    o["typeCycle"]     = d.typeCycle;
    o["traceSimple"]   = d.traceSimple;
    o["surepFin"]      = d.surepFin;
    o["correction"]    = d.correction;
    {
        QJsonArray arr;
        for (const PocEntry &e : d.pocList) {
            QJsonObject j;
            j["file"] = e.file; j["ilot"] = e.ilot;
            j["profondeur"] = e.profondeur; j["zDepart"] = e.zDepart;
            arr.append(j);
        }
        o["pocList"] = arr;
    }
    o["pocPlongee"]    = d.pocPlongee;
    o["entreeDefinie"] = d.entreeDefinie;
    o["entreeX"]       = d.entreeX;
    o["entreeY"]       = d.entreeY;
    return o;
}

static ContourData contourFromJson(const QJsonObject &o)
{
    ContourData d;
    d.toolRef       = o["toolRef"].toString();
    d.toolByName    = o["toolByName"].toBool();
    d.spindleVal    = o["spindleVal"].toDouble();
    d.spindleByVc   = o["spindleByVc"].toBool();
    d.descenteVal   = o["descenteVal"].toDouble();
    d.descenteMode  = o["descenteMode"].toInt();
    d.pendulVal     = o["pendulVal"].toDouble();
    d.pendulMode    = o["pendulMode"].toInt();
    d.avanceVal     = o["avanceVal"].toDouble();
    d.avanceMode    = o["avanceMode"].toInt();
    d.avanceFinition= o["avanceFinition"].toDouble();
    d.avanceFinMode = o["avanceFinMode"].toInt();
    d.fonctionM1    = o["fonctionM1"].toString();
    d.fonctionM2    = o["fonctionM2"].toString();
    d.DL            = o["DL"].toDouble();
    d.DR            = o["DR"].toDouble();
    d.Routil2       = o["Routil2"].toDouble();
    d.brocheCW      = o["brocheCW"].toBool(true);
    d.modeUsin      = o["modeUsin"].toInt(0);
    d.modeContour   = o["modeContour"].toInt(0);
    d.profondeur    = o["profondeur"].toDouble(10.0);
    d.profPasse     = o["profPasse"].toDouble(3.0);
    d.surepLat      = o["surepLat"].toDouble(0.2);
    d.surepProf     = o["surepProf"].toDouble(0.0);
    d.passeFinition = o["passeFinition"].toDouble();
    d.modeFraisage  = o["modeFraisage"].toInt(0);
    d.modePlongee   = o["modePlongee"].toInt(0);
    d.approche      = o["approche"].toDouble(2.0);
    d.sautBride     = o["sautBride"].toDouble(50.0);
    d.zLiaison      = o["zLiaison"].toDouble(5.0);
    d.avanceLiaison = o["avanceLiaison"].toDouble(0.0);
    d.origine       = o["origine"].toInt(0);
    d.origineDefinie = o["origineDefinie"].toBool(false);
    d.approcheLocal      = o["approcheLocal"].toBool(false);
    d.sautBrideLocal     = o["sautBrideLocal"].toBool(false);
    d.sautBrideInc       = o["sautBrideInc"].toBool(false);
    d.sautBrideMachine   = o["sautBrideMachine"].toBool(false);
    d.zLiaisonLocal      = o["zLiaisonLocal"].toBool(false);
    d.entreSautBride     = o["entreSautBride"].toBool(false);
    d.avanceLiaisonLocal = o["avanceLiaisonLocal"].toBool(false);
    d.origineLocal       = o["origineLocal"].toBool(false);
    d.correctionFraise = o["correctionFraise"].toInt(40);
    d.positionOutil    = o["positionOutil"].toInt(0);
    // ── Nouveaux champs : plongée + entrée/sortie matière ────
    d.plongeeRapide = o["plongeeRapide"].toBool(true);
    // Ancien réglage « Plongée G0 » (onglet PM) -> choix F-rapide de l'avance de descente
    if (d.plongeeRapide && d.descenteMode != 4 && !o.contains("traceSimple")) d.descenteMode = 4;
    d.plongeeRapide = (d.descenteMode == 4);
    d.typeEntree    = o["typeEntree"].toInt(0);
    d.paramEntree   = o["paramEntree"].toDouble(5.0);
    d.angleApproche = o["angleApproche"].toDouble(90.0);
    d.distAux       = o["distAux"].toDouble(d.paramEntree);   // anciens .enc : la longueur d'entrée
    d.typeSortie    = o["typeSortie"].toInt(0);
    d.paramSortie   = o["paramSortie"].toDouble(5.0);
    d.contourName   = o["contourName"].toString();
    d.contourFile   = o["contourFile"].toString();
    d.step          = o["step"].toObject();
    d.origineX      = o["origineX"].toDouble();
    d.origineY      = o["origineY"].toDouble();
    d.origineZ      = o["origineZ"].toDouble();
    // ── Mode usinage + stratégies ébauche/finition ───────────
    d.stepOverPct         = o["stepOverPct"].toInt(60);
    d.strategieFinition   = o["strategieFinition"].toInt(0);
    d.nbPassesFinition    = o["nbPassesFinition"].toInt(1);
    d.toolRefEbauche      = o["toolRefEbauche"].toString();
    d.toolRefEbaucheByName= o["toolRefEbaucheByName"].toBool(false);
    // ── Poche de contour ─────────────────────────────────────
    d.typeCycle     = o["typeCycle"].toInt(0);
    d.traceSimple   = o["traceSimple"].toBool(false);
    d.surepFin      = o["surepFin"].toDouble(0.0);
    d.correction    = o["correction"].toDouble(0.0);
    for (const auto &v : o["ilotFiles"].toArray()) d.ilotFiles << v.toString();
    for (const auto &v : o["pocList"].toArray()) {
        const QJsonObject j = v.toObject();
        PocEntry e;
        e.file = j["file"].toString(); e.ilot = j["ilot"].toBool();
        e.profondeur = j["profondeur"].toDouble(10.0); e.zDepart = j["zDepart"].toDouble(0.0);
        d.pocList << e;
    }
    // Ancien format (contour + liste d'ilots) -> liste
    if (d.pocList.isEmpty() && d.typeCycle == 1 && !d.contourFile.isEmpty()) {
        PocEntry p; p.file = d.contourFile; p.profondeur = d.profondeur; d.pocList << p;
        for (const QString &f : d.ilotFiles) { PocEntry e; e.file = f; e.ilot = true; e.profondeur = d.profondeur; d.pocList << e; }
    }
    d.pocPlongee    = o["pocPlongee"].toInt(1);
    d.entreeDefinie = o["entreeDefinie"].toBool(false);
    d.entreeX       = o["entreeX"].toDouble();
    d.entreeY       = o["entreeY"].toDouble();
    return d;
}


// ═══════════════════════════════════════════════════════════════
//  Sérialisation JSON FraisageTrouData
// ═══════════════════════════════════════════════════════════════
static QJsonObject fraisageTrouToJson(const FraisageTrouData &d)
{
    QJsonObject o;
    o["toolRef"]=d.toolRef; o["toolByName"]=d.toolByName;
    o["spindleVal"]=d.spindleVal; o["spindleByVc"]=d.spindleByVc;
    o["brocheCW"]=d.brocheCW;
    o["descenteVal"]=d.descenteVal; o["descenteMode"]=d.descenteMode;
    o["avanceVal"]=d.avanceVal; o["avanceMode"]=d.avanceMode;
    o["fonctionM1"]=d.fonctionM1; o["fonctionM2"]=d.fonctionM2;
    o["diametreFini"]=d.diametreFini; o["diametreAvant"]=d.diametreAvant;
    o["profondeur"]=d.profondeur; o["zSurface"]=d.zSurface;
    o["pasHelicoidal"]=d.pasHelicoidal; o["angleRampeMaxi"]=d.angleRampeMaxi;
    o["surepLat"]=d.surepLat; o["passeFinition"]=d.passeFinition;
    o["posX"]=d.posX; o["posY"]=d.posY; o["posZ"]=d.posZ;
    o["positionMode"]=d.positionMode;
    o["fichierPoints"]=d.fichierPoints;
    o["ligneP1X"]=d.ligneP1X; o["ligneP1Y"]=d.ligneP1Y;
    o["ligneP2X"]=d.ligneP2X; o["ligneP2Y"]=d.ligneP2Y;
    o["ligneNbPts"]=d.ligneNbPts;
    o["grilleOX"]=d.grilleOX; o["grilleOY"]=d.grilleOY; o["grilleOZ"]=d.grilleOZ;
    o["grillePasX"]=d.grillePasX; o["grillePasY"]=d.grillePasY;
    o["grilleNbX"]=d.grilleNbX; o["grilleNbY"]=d.grilleNbY;
    o["cercleCX"]=d.cercleCX; o["cercleCY"]=d.cercleCY; o["cercleZ"]=d.cercleZ;
    o["cercleRayon"]=d.cercleRayon; o["cercleNbPts"]=d.cercleNbPts;
    o["cercleAngDep"]=d.cercleAngDep; o["cercleAngInc"]=d.cercleAngInc;
    {
        QJsonArray arr;
        for (const auto &tp : d.tableauPts) {
            QJsonObject po; po["x"]=tp.x; po["y"]=tp.y; po["z"]=tp.z;
            arr.append(po);
        }
        o["tableauPts"] = arr;
    }
    o["approche"]=d.approche; o["sautBride"]=d.sautBride;
    o["zLiaison"]=d.zLiaison; o["avanceLiaison"]=d.avanceLiaison;
    o["approcheLocal"]=d.approcheLocal; o["sautBrideLocal"]=d.sautBrideLocal; o["sautBrideInc"]=d.sautBrideInc; o["sautBrideMachine"]=d.sautBrideMachine;
    o["zLiaisonLocal"]=d.zLiaisonLocal; o["avanceLiaisonLocal"]=d.avanceLiaisonLocal;
    o["origine"]=d.origine; o["origineDefinie"]=d.origineDefinie;
    o["origineLocal"]=d.origineLocal;
    o["modeFraisage"]=d.modeFraisage; o["modeFin"]=d.modeFin;
    o["descenteFinDirecte"]=d.descenteFinDirecte;
    o["filNom"]=d.filNom; o["filPas"]=d.filPas; o["filGauche"]=d.filGauche;
    o["filMode"]=d.filMode; o["filNbFilets"]=d.filNbFilets; o["filAvApproche"]=d.filAvApproche;
    o["filChProf"]=d.filChProf; o["filChDecal"]=d.filChDecal; o["filChAvance"]=d.filChAvance;
    return o;
}
static FraisageTrouData fraisageTrouFromJson(const QJsonObject &o)
{
    FraisageTrouData d;
    d.toolRef=o["toolRef"].toString(); d.toolByName=o["toolByName"].toBool();
    d.spindleVal=o["spindleVal"].toDouble(); d.spindleByVc=o["spindleByVc"].toBool();
    d.brocheCW=o["brocheCW"].toBool(true);
    d.descenteVal=o["descenteVal"].toDouble(0.05); d.descenteMode=o["descenteMode"].toInt(2);
    d.avanceVal=o["avanceVal"].toDouble(0.08); d.avanceMode=o["avanceMode"].toInt(2);
    d.fonctionM1=o["fonctionM1"].toString(); d.fonctionM2=o["fonctionM2"].toString();
    d.diametreFini=o["diametreFini"].toDouble(45.0); d.diametreAvant=o["diametreAvant"].toDouble(10.0);
    d.profondeur=o["profondeur"].toDouble(15.0); d.zSurface=o["zSurface"].toDouble();
    d.pasHelicoidal=o["pasHelicoidal"].toDouble(1.5); d.angleRampeMaxi=o["angleRampeMaxi"].toDouble(30.0);
    d.surepLat=o["surepLat"].toDouble(); d.passeFinition=o["passeFinition"].toDouble();
    d.posX=o["posX"].toDouble(); d.posY=o["posY"].toDouble(); d.posZ=o["posZ"].toDouble();
    d.positionMode=o["positionMode"].toInt(0);
    d.fichierPoints=o["fichierPoints"].toString();
    d.ligneP1X=o["ligneP1X"].toDouble(); d.ligneP1Y=o["ligneP1Y"].toDouble();
    d.ligneP2X=o["ligneP2X"].toDouble(); d.ligneP2Y=o["ligneP2Y"].toDouble();
    d.ligneNbPts=o["ligneNbPts"].toInt(1);
    d.grilleOX=o["grilleOX"].toDouble(); d.grilleOY=o["grilleOY"].toDouble(); d.grilleOZ=o["grilleOZ"].toDouble();
    d.grillePasX=o["grillePasX"].toDouble(); d.grillePasY=o["grillePasY"].toDouble();
    d.grilleNbX=o["grilleNbX"].toInt(1); d.grilleNbY=o["grilleNbY"].toInt(1);
    d.cercleCX=o["cercleCX"].toDouble(); d.cercleCY=o["cercleCY"].toDouble(); d.cercleZ=o["cercleZ"].toDouble();
    d.cercleRayon=o["cercleRayon"].toDouble(); d.cercleNbPts=o["cercleNbPts"].toInt(4);
    d.cercleAngDep=o["cercleAngDep"].toDouble(); d.cercleAngInc=o["cercleAngInc"].toDouble(90.0);
    {
        d.tableauPts.clear();
        QJsonArray arr = o["tableauPts"].toArray();
        for (const auto &v : arr) {
            QJsonObject po = v.toObject();
            FraisageTrouData::TableauPoint tp;
            tp.x = po["x"].toDouble(); tp.y = po["y"].toDouble(); tp.z = po["z"].toDouble();
            d.tableauPts << tp;
        }
        if (d.tableauPts.size() < 10) d.tableauPts.resize(10);
    }
    d.approche=o["approche"].toDouble(2.0); d.sautBride=o["sautBride"].toDouble(50.0);
    d.zLiaison=o["zLiaison"].toDouble(5.0); d.avanceLiaison=o["avanceLiaison"].toDouble();
    d.approcheLocal=o["approcheLocal"].toBool(); d.sautBrideLocal=o["sautBrideLocal"].toBool(); d.sautBrideInc=o["sautBrideInc"].toBool(); d.sautBrideMachine=o["sautBrideMachine"].toBool();
    d.zLiaisonLocal=o["zLiaisonLocal"].toBool(); d.avanceLiaisonLocal=o["avanceLiaisonLocal"].toBool();
    d.origine=o["origine"].toInt(); d.origineDefinie=o["origineDefinie"].toBool();
    d.origineLocal=o["origineLocal"].toBool();
    d.modeFraisage=o["modeFraisage"].toInt(); d.modeFin=o["modeFin"].toInt();
    d.descenteFinDirecte=o["descenteFinDirecte"].toBool(false);
    d.filNom=o["filNom"].toString(); d.filPas=o["filPas"].toDouble(1.5); d.filGauche=o["filGauche"].toBool();
    d.filMode=o["filMode"].toInt(1); d.filNbFilets=o["filNbFilets"].toInt(1); d.filAvApproche=o["filAvApproche"].toDouble();
    d.filChProf=o["filChProf"].toDouble(); d.filChDecal=o["filChDecal"].toDouble(); d.filChAvance=o["filChAvance"].toDouble();
    return d;
}

// ═══════════════════════════════════════════════════════════════
//  Helper interne : construire le G-code depuis m_blocks
// ═══════════════════════════════════════════════════════════════
// ─────────────────────────────────────────────────────────────────
//  clearDirectPositionFields — vide les anciens champs Point/Ligne/
//  Grille/Cercle/Tableau du bloc lui-même. Appelée dès qu'un fichier
//  .pnt est associé, pour éviter que les deux systèmes coexistent
//  (données fantômes visibles dans l'onglet Position alors que le
//  fichier est la seule source réellement utilisée par le générateur).
// ─────────────────────────────────────────────────────────────────
static void clearDirectPositionFields(FraisageTrouData &d)
{
    d.positionMode = 0;
    d.posX = d.posY = d.posZ = 0;
    d.tableauPts.fill(FraisageTrouData::TableauPoint{});
    d.ligneP1X = d.ligneP1Y = d.ligneP2X = d.ligneP2Y = 0;
    d.ligneNbPts = 1;
    d.grilleOX = d.grilleOY = d.grilleOZ = 0;
    d.grillePasX = d.grillePasY = 0;
    d.grilleNbX = d.grilleNbY = 1;
    d.cercleCX = d.cercleCY = d.cercleZ = 0;
    d.cercleRayon = 0;
    d.cercleAngDep = 0; d.cercleAngInc = 90;
    d.cercleNbPts = 4;
}

// ── Saisie en pouces : les blocs restent en mm, l'éditeur affiche des pouces ──
//  pourEditeur : données (mm) → éditeur (unité affichée)
//  depuisEditeur : JSON produit par l'éditeur (unité affichée) → mm
static PocheData pourEditeur(const PocheData &d)
{ return Unites::pouces() ? pocheFromJson(Unites::convertirBloc(pocheToJson(d), true)) : d; }
static TrouData pourEditeur(const TrouData &d)
{ return Unites::pouces() ? trouFromJson(Unites::convertirBloc(trouToJson(d), true)) : d; }
static ContourData pourEditeur(const ContourData &d)
{ return Unites::pouces() ? contourFromJson(Unites::convertirBloc(contourToJson(d), true)) : d; }
static FraisageTrouData pourEditeur(const FraisageTrouData &d)
{ return Unites::pouces() ? fraisageTrouFromJson(Unites::convertirBloc(fraisageTrouToJson(d), true)) : d; }
// enPouces = unité dans laquelle le bloc a été affiché (pas celle d'aujourd'hui :
// si l'unité change dans la Configuration, le bloc ouvert s'enregistre encore juste)
static QJsonObject depuisEditeur(const QJsonObject &o, bool enPouces, const QJsonObject &ancienMm)
{ return Unites::convertirBloc(o, false, enPouces, &ancienMm); }

// ── Sortie en pouces (Configuration → Unités) ───────────────────
//  Tout est calculé en mm ; en pouces, le G-code est converti ici :
//  cotes X Y Z I J K R Q ÷ 25,4 (4 décimales), F en pouces/min,
//  G21 → G20, et lignes de brut « :::: X- = … » (lues par CNC12).
//  Rien ne change dans les commentaires entre parenthèses ni après « ; ».
static QString pouce(double mm, int dec)
{
    QString t = QString::number(mm / Unites::MM_PAR_POUCE, 'f', dec);
    if (t.contains('.')) { while (t.endsWith('0')) t.chop(1); if (t.endsWith('.')) t += '0'; }
    if (t == "-0.0") t = "0.0";
    return t;
}
static void convertirPouces(QVector<GCodeLine> &lines)
{
    static const QRegularExpression reBrut(R"(=\s*(-?\d+(?:\.\d+)?))");
    static const QRegularExpression reG21(R"(\bG0*21\b)");
    static const QRegularExpression reG68(R"(\bG68\b)");
    for (GCodeLine &l : lines) {
        if (l.type == GCodeLine::Comment || l.type == GCodeLine::Blank || l.code.isEmpty()) continue;
        if (l.code.contains(QLatin1String("::::"))) {            // brut au format Intercon
            QString out; int p = 0;
            auto it = reBrut.globalMatch(l.code);
            while (it.hasNext()) {
                const auto m = it.next();
                out += l.code.mid(p, m.capturedStart(1) - p) + pouce(m.captured(1).toDouble(), 4);
                p = m.capturedEnd(1);
            }
            l.code = out + l.code.mid(p);
            continue;
        }
        const QString &c = l.code;
        const bool g68 = reG68.match(c).hasMatch();             // R = angle de rotation
        QString out; int k = 0; const int n = c.size(); int prof = 0;
        while (k < n) {
            const QChar ch = c[k];
            if (ch == '(') { ++prof; out += ch; ++k; continue; }
            if (ch == ')') { if (prof) --prof; out += ch; ++k; continue; }
            if (ch == ';' && !prof) { out += c.mid(k); break; }
            const QChar u = ch.toUpper();
            const bool lettre = !prof && u.isLetter() && (k == 0 || !c[k - 1].isLetter());
            const bool longueur = QStringLiteral("XYZIJKQ").contains(u) || (u == 'R' && !g68);
            if (lettre && (longueur || u == 'F')) {
                int a = k + 1; while (a < n && c[a] == ' ') ++a;
                int b = a; if (b < n && (c[b] == '-' || c[b] == '+')) ++b;
                while (b < n && (c[b].isDigit() || c[b] == '.')) ++b;
                bool ok = false; const double v = c.mid(a, b - a).toDouble(&ok);
                if (b > a && ok) {
                    out += c.mid(k, a - k) + pouce(v, 4);
                    k = b; continue;
                }
            }
            out += ch; ++k;
        }
        l.code = out;
        if (reG21.match(l.code).hasMatch()) {
            l.code.replace(reG21, QStringLiteral("G20"));
            if (l.comment.contains(QLatin1String("millim"), Qt::CaseInsensitive)) l.comment = QStringLiteral("Unites : pouces");
        }
    }
}

// ── Commentaires du G-code dans la langue de l'utilisateur ──────
//  Tous les textes entre parenthèses et les commentaires des lignes
//  passent par le dictionnaire (rien à faire en français).
static void traduireGCode(QVector<GCodeLine> &lines)
{
    if (Translator::instance().estFrancais()) return;
    static const QRegularExpression reParen(R"(\(([^()]*)\))");
    static const QRegularExpression reBloc(R"(^(\s*)==\s*BLOC\s+(\d+)\s*:\s*([^:]*?)\s*:\s*(.*?)\s*==(\s*)$)");
    auto trad = [](const QString &s) -> QString {
        static const QRegularExpression reOp(R"(^(\s*)---\s*Operation\s+(\d+)/(\d+)\s*:\s*(.*?)\s*---(\s*)$)");
        const auto mo = reOp.match(s);
        if (mo.hasMatch())                              // opération 3D (lue par la page Exécution)
            return QString("%1--- Operation %2/%3 : %4 ---%5").arg(mo.captured(1), mo.captured(2), mo.captured(3),
                                                                  trf(mo.captured(4)), mo.captured(5));
        const auto mb = reBloc.match(s);
        if (mb.hasMatch())                              // en-tête de bloc (lu par la page Exécution)
            return QString("%1== %2 %3 : %4 : %5 ==%6").arg(mb.captured(1), trf("BLOC"), mb.captured(2),
                                                         trf(mb.captured(3)), trf(mb.captured(4)), mb.captured(5));
        const QString t = s.trimmed();
        if (t.isEmpty()) return s;
        const QString tt = trf(t);
        if (tt == t) return s;
        const int i = s.indexOf(t);
        return s.left(i) + tt + s.mid(i + t.size());
    };
    for (GCodeLine &l : lines) {
        if (!l.comment.isEmpty()) l.comment = trad(l.comment);
        if (l.code.contains('(')) {
            QString out; int pos = 0;
            auto it = reParen.globalMatch(l.code);
            while (it.hasNext()) {
                const auto m = it.next();
                out += l.code.mid(pos, m.capturedStart(1) - pos) + trad(m.captured(1));
                pos = m.capturedEnd(1);
            }
            l.code = out + l.code.mid(pos);
        }
    }
}

static QVector<GCodeLine> buildGCode(const QVector<BlockData> &blocks,
                                     const QString &baseName)
{
    GCodeEngine engine;

    // ══════════════════════════════════════════════════════════
    //  Lire les paramètres généraux du BLK FORM (hérités par les blocs)
    //  Le premier bloc BlkForm détermine les valeurs globales
    //  AVANT generateProgram() : m25RetourOrigine doit être connu
    //  pour écrire le bon en-tête (M25 ou G28).
    // ══════════════════════════════════════════════════════════
    bool    gOrigineDefinie = false;
    int     gOrigine        = 0;
    double  gZSautBride     = 50.0;
    bool    gZSautBrideInc  = false;   // I : au-dessus du Z départ de chaque bloc
    bool    gZSautBrideMachine = false;  // M : saut de bride en Z max machine (G53 Z0)
    double  gZLiaison       = 5.0;
    double  gZApproche      = 2.0;
    double  gAvanceLiaison  = 0.0;
    bool    gM25RetourOrigine = true;
    // ── Dimensions du brut BLK FORM (utilisees par l'ebauche contour) ──
    QJsonObject gModele3D;                       // modèle 3D + origine figée du BLK FORM
    QVector<GCodeLine> avantExt;                 // programme .nc fait avant (autre logiciel)
    bool    gBlkValid       = false;
    double  gBlkXmin        = 0, gBlkXmax = 0;
    double  gMartyr         = 0.3;       // plateau martyr : descente sous le brut
    bool    gMartyrLimite   = true;      // false = profondeurs comme programmées
    double  gBlkZmin        = -1e9;      // dessous du brut (BLK FORM)
    // Usinage qui atteint le dessous du brut : on descend du martyr en plus
    // (la matière disparaît, pas de peau au fond). Renvoie la profondeur.
    auto avecMartyr = [&](double zDep, double prof, QVector<GCodeLine> &out, int id) {
        if (!gMartyrLimite || gBlkZmin < -1e8) return prof;
        if (zDep - prof > gBlkZmin + 0.001) return prof;             // ne traverse pas
        const double p2 = (zDep - gBlkZmin) + gMartyr;
        GCodeLine c; c.type = GCodeLine::Comment;
        c.comment = QString("Traverse le brut : profondeur %1 -> %2 (martyr %3 mm)")
                        .arg(prof, 0, 'f', 2).arg(p2, 0, 'f', 2).arg(gMartyr, 0, 'f', 2);
        c.code = "( " + c.comment + " )"; c.blockId = id;
        out << c;
        return p2;
    };
    double  gBlkYmin        = 0, gBlkYmax = 0;
    double  gBlkZmax        = 0;      // dessus du brut (Z+ du BLK FORM)
    for (const BlockData &b : std::as_const(blocks)) {
        if (b.type == BlockType::BlkForm && !b.data.isEmpty()) {
            gOrigineDefinie = b.data["origineDefinie"].toBool(false);
            gOrigine        = b.data["origine"].toInt(0);
            gZSautBride     = b.data["zSautBride"].toDouble(50.0);
            gZSautBrideInc  = b.data["zSautBrideInc"].toBool(false);
            gZSautBrideMachine = b.data["zSautBrideMachine"].toBool(false);
            gZLiaison       = b.data["zLiaison"].toDouble(5.0);
            gZApproche      = b.data["zApproche"].toDouble(2.0);
            gAvanceLiaison  = b.data["avanceLiaison"].toDouble(0.0);
            gM25RetourOrigine = b.data["m25RetourOrigine"].toBool(true);
            gModele3D       = b.data["modele3d"].toObject();
            {   // usinage fait avant par un autre logiciel : rejoué pour la matière restante
                avantExt.clear();
                const QString fa = gModele3D["avantNc"].toString();
                QFile f(fa);
                if (!fa.isEmpty() && f.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    QTextStream ts(&f);
                    while (!ts.atEnd()) {
                        GCodeLine l; l.type = GCodeLine::Other; l.code = ts.readLine();
                        const QString u = l.code.trimmed().toUpper();
                        if (u.startsWith("M30") || u.startsWith("M2 ") || u == "M2" || u.startsWith("%")) continue;
                        avantExt << l;
                    }
                }
            }
            gMartyr         = qMax(0.0, b.data["martyr"].toDouble(0.3));
            gMartyrLimite   = b.data["martyrMode"].toString() == "limite";   // case « Limiter les profondeurs »
            DonneesCoupe::setMatierePieceCourante(b.data["matierePiece"].toString());
            gBlkZmin        = b.data["zMinus"].toDouble(-1e9);
            gBlkXmin        = b.data["xMinus"].toDouble(0);
            gBlkXmax        = b.data["xPlus"].toDouble(0);
            gBlkYmin        = b.data["yMinus"].toDouble(0);
            gBlkYmax        = b.data["yPlus"].toDouble(0);
            gBlkZmax        = b.data["zPlus"].toDouble(0);
            gBlkValid       = (gBlkXmax > gBlkXmin) && (gBlkYmax > gBlkYmin);
            break;
        }
    }

    QVector<GCodeLine> lines = engine.generateProgram(baseName, gM25RetourOrigine);

    // Écrire la ligne G54-G59 si case cochée
    // (construction directe car line()/blank() sont privés dans GCodeEngine)
    if (gOrigineDefinie) {
        static const char* origines[] = {"G54","G55","G56","G57","G58","G59"};
        GCodeLine gl;
        gl.type    = GCodeLine::Other;
        gl.code    = origines[qBound(0, gOrigine, 5)];
        gl.comment = "Origine piece";
        lines << gl;
        GCodeLine blk;
        blk.type = GCodeLine::Blank;
        lines << blk;
    }

    // Bloc ignoré : on l'écrit dans le G-code au lieu de le sauter en
    // silence (sinon l'opération disparaît sans que personne le voie).
    auto skipNote = [&lines](const BlockData &bk, const QString &why) {
        GCodeLine c;
        c.type    = GCodeLine::Comment;
        c.comment = QString("!! BLOC %1 - %2 IGNORE : %3 !!").arg(bk.id).arg(bk.name.toUpper(), why);
        c.code    = "( " + c.comment + " )";
        lines << c;
    };
    // Saut de bride en I : cote absolue = Z départ du bloc + valeur
    // Saut de bride en M : Z max machine. Cote repère Z_MACHINE pendant la
    // génération, remplacée à la fin par « G53 G0 Z0 » (voir zMaxMachine()).
    auto sautBrideAbs = [](double val, bool inc, bool machine, double zDep){
        return machine ? Z_MACHINE : (inc ? zDep + val : val); };
    // Z entre deux positions d'un même bloc : le Z de liaison, jamais sous
    // le dessus du brut ni sous le Z départ + approche ; NaN = rester au
    // saut de bride (option « brides » du bloc, ou liaison pas plus basse).
    auto zDepMaxDe = [](int mode, double posZ, double ligneZ, double grilleZ, double cercleZ, const auto &tab) {
        switch (mode) {
        case 0: return posZ; case 1: return ligneZ; case 2: return grilleZ; case 3: return cercleZ;
        case 4: { double z = 0; bool p = true; for (const auto &tp : tab) { z = p ? tp.z : qMax(z, tp.z); p = false; } return z; }
        default: return 0.0;
        }
    };
    auto calcZEntre = [&](bool entreSB, double zLiaison, double approche, double zDepMax, double sautBrideAbsolu) {
        if (entreSB) return qQNaN();
        const double z = qMax(zLiaison, qMax(gBlkZmax, zDepMax) + approche);
        if (sautBrideAbsolu < Z_MACHINE - 1.0 && z >= sautBrideAbsolu - 1e-6) return qQNaN();
        return z;
    };
    Progression::nbBlocs = int(blocks.size());
    int iBloc = 0;
    // Poches contour deja ebauchees plus haut : liste de contours -> outil
    QHash<QString, QPair<QString, int>> pocEbauchees;
    // Contours deja usines plus haut : (fichier, outil) -> surepaisseur laissee
    struct ContourFait { QString fichier; QString outil; double surep; };
    QVector<ContourFait> contoursFaits;
    auto normT = [](QString t) { t = t.trimmed().toUpper(); if (t.startsWith('T')) t = t.mid(1); return t; };
    double zFace = 0.0;   // fond du dressage de face déjà fait (surfaçage plus haut)
    for (const BlockData &b : std::as_const(blocks)) {
        Progression::bloc = ++iBloc; Progression::typeBloc = int(b.type);
        if (b.type == BlockType::Titre) {        // titre de chapitre : un repère, aucun usinage
            QString t = b.data["titre"].toString(b.name).trimmed();
            t.replace(':', ' ').replace('(', '[').replace(')', ']');
            GCodeLine bl; bl.type = GCodeLine::Blank; lines << bl;
            GCodeLine c; c.type = GCodeLine::Comment; c.blockId = b.id;
            c.comment = QString("== CHAPITRE : %1 ==").arg(t.isEmpty() ? QStringLiteral("SANS TITRE") : t.toUpper());
            c.code = "( " + c.comment + " )";
            lines << c;
            continue;
        }
        if (b.type == BlockType::Surfacage && !b.data.isEmpty()) {
            const PocheData pd = pocheFromJson(b.data);
            double z0 = 0.0;
            switch (pd.positionMode) {
            case 0: z0 = pd.posZ; break;
            case 1: z0 = pd.ligneP2X; break;
            case 2: z0 = pd.grilleOZ; break;
            case 3: z0 = pd.cercleZ; break;
            default: break;
            }
            zFace = qMin(zFace, z0 - std::fabs(pd.profondeur));
        }
        Progression::phase = 0; Progression::etape = 0; Progression::nbEtapes = 0;
        if (Progression::annuler) break;
        // Repère de bloc : la page Exécution découpe le programme avec
        if (b.type != BlockType::BlkForm) {
            QString t;
            switch (b.type) {
            case BlockType::PocheRect: case BlockType::Poche: t = "POCHE RECT."; break;
            case BlockType::PocheCirc:      t = "POCHE CIRC."; break;
            case BlockType::Percage: case BlockType::Trou: t = "PERCAGE"; break;
            case BlockType::PercageDebourr: t = "PERCAGE DEBOURRAGE"; break;
            case BlockType::Pointage:       t = "POINTAGE"; break;
            case BlockType::Taraudage:      t = "TARAUDAGE"; break;
            case BlockType::Alesage:        t = "ALESAGE"; break;
            case BlockType::Contour:        t = b.data["traceSimple"].toBool(false) ? "CONTOUR" : "DETOURAGE"; break;
            case BlockType::PocheContour:   t = "POCHE CONTOUR"; break;
            case BlockType::FraisageTrou:   t = "FRAISAGE TROU"; break;
            case BlockType::FraisageFilet:    t = "FRAISAGE FILET INT."; break;
            case BlockType::FraisageFiletExt: t = "FRAISAGE FILET EXT."; break;
            case BlockType::Surfacage:      t = "SURFACAGE"; break;
            case BlockType::Rainure:        t = "RAINURE"; break;
            case BlockType::RainureCirc:    t = "RAINURE CIRC."; break;
            case BlockType::TenonRect:      t = "TENON RECT."; break;
            case BlockType::TenonCirc:      t = "TENON CIRC."; break;
            case BlockType::Usinage3D:      t = "USINAGE 3D"; break;
            case BlockType::InsertNc:       t = "INSERTION NC"; break;
            default:                        t = "BLOC"; break;
            }
            GCodeLine c;
            c.type    = GCodeLine::Comment;
            c.comment = QString("== BLOC %1 : %2 : %3 ==").arg(b.id).arg(t, QString(b.name).replace(':', ' ').replace('(', '[').replace(')', ']'));
            c.code    = "( " + c.comment + " )";
            lines << c;
            const QString note = b.data["note"].toString().trimmed();
            if (!note.isEmpty()) {                // annotation du bloc
                GCodeLine n; n.type = GCodeLine::Comment; n.blockId = b.id;
                n.comment = QString("Note : %1").arg(QString(note).replace('(', '[').replace(')', ']'));
                n.code = "( " + n.comment + " )";
                lines << n;
            }
        }
        qDebug() << "[buildGCode] bloc id=" << b.id << "name=" << b.name
                 << "type=" << (int)b.type << "data.isEmpty=" << b.data.isEmpty();
        if (b.type == BlockType::BlkForm) {
            if (!b.data.isEmpty()) {
                lines << engine.generateBlkForm(b.data, b.id);
            }
        } else if (b.type == BlockType::InsertNc) {
            QString resume, err;
            const QStringList ins = InsertNcEditor::lignes(b.data, &resume, &err);
            if (!err.isEmpty() || ins.isEmpty()) { skipNote(b, err.isEmpty() ? QStringLiteral("fichier vide") : err); continue; }
            auto ajoute = [&](const QString &code, GCodeLine::Type ty) {
                GCodeLine l; l.type = ty; l.code = code; l.blockId = b.id;
                if (ty == GCodeLine::Comment) {          // la sortie écrit « ( comment ) »
                    QString t = code.trimmed();
                    if (t.startsWith('(')) t.remove(0, 1);
                    if (t.endsWith(')')) t.chop(1);
                    l.comment = t.trimmed();
                }
                lines << l;
            };
            ajoute("( Insertion : " + QString(resume).replace("<br>", " - ").replace('(', '[').replace(')', ']') + " )", GCodeLine::Comment);
            for (const QString &l : ins) ajoute(l, l.trimmed().startsWith('(') ? GCodeLine::Comment : GCodeLine::Other);
            // état modal remis comme EazyNC l'attend pour les blocs suivants
            ajoute("G90 G17 G40 G80 G94", GCodeLine::Other);
            ajoute("( Fin de l'insertion )", GCodeLine::Comment);
            continue;
        } else if (b.type == BlockType::Poche
                   || b.type == BlockType::PocheRect
                   || b.type == BlockType::PocheCirc
                   || b.type == BlockType::Rainure
                   || b.type == BlockType::RainureCirc
                   || b.type == BlockType::TenonRect
                   || b.type == BlockType::TenonCirc
                   || b.type == BlockType::Surfacage) {
            if (b.data.isEmpty()) { skipNote(b, "aucune donnee"); continue; }
            if (b.type == BlockType::Rainure || b.type == BlockType::RainureCirc) {   // rainures droite / circulaire
                PocheData d = pocheFromJson(b.data);
                if (d.profondeur <= 0 || d.profPasse <= 0) { skipNote(b, "profondeur ou passe nulle"); continue; }
                if (!d.approcheLocal)      d.approche      = gZApproche;
                if (!d.sautBrideLocal)   { d.sautBride     = gZSautBride; d.sautBrideInc = gZSautBrideInc; d.sautBrideMachine = gZSautBrideMachine; }
                {
                    double zDep = 0.0;
                    switch (d.positionMode) {
                    case 0: zDep = d.posZ; break;
                    case 1: zDep = d.ligneP2X; break;
                    case 2: zDep = d.grilleOZ; break;
                    case 3: zDep = d.cercleZ; break;
                    case 4: { bool p = true; for (const auto &tp : d.tableauPts) { zDep = p ? tp.z : qMax(zDep, tp.z); p = false; } break; }
                    default: break;
                    }
                    d.sautBride = sautBrideAbs(d.sautBride, d.sautBrideInc, d.sautBrideMachine, zDep);
                }
                if (!d.zLiaisonLocal)      d.zLiaison      = gZLiaison;
                if (!d.avanceLiaisonLocal) d.avanceLiaison = gAvanceLiaison;
                d.zEntre = calcZEntre(d.entreSautBride, d.zLiaison, d.approche,
                                      zDepMaxDe(d.positionMode, d.posZ, d.ligneP2X, d.grilleOZ, d.cercleZ, d.tableauPts), d.sautBride);
                if (b.type == BlockType::RainureCirc) { RainureCircGenerator gen(d); lines << gen.generate(b.id); }
                else                                  { RainureGenerator gen(d);     lines << gen.generate(b.id); }
                continue;
            }
            if (b.type == BlockType::Surfacage) {           // cycle 233 : rectangle, limites, stratégies
                PocheData d = pocheFromJson(b.data);
                if (d.profondeur <= 0 || d.profPasse <= 0) { skipNote(b, "profondeur ou passe nulle"); continue; }
                if (!d.approcheLocal)      d.approche      = gZApproche;
                if (!d.sautBrideLocal)   { d.sautBride     = gZSautBride; d.sautBrideInc = gZSautBrideInc; d.sautBrideMachine = gZSautBrideMachine; }
                {
                    double zDep = 0.0;
                    switch (d.positionMode) {
                    case 0: zDep = d.posZ; break;
                    case 1: zDep = d.ligneP2X; break;
                    case 2: zDep = d.grilleOZ; break;
                    case 3: zDep = d.cercleZ; break;
                    case 4: { bool p = true; for (const auto &tp : d.tableauPts) { zDep = p ? tp.z : qMax(zDep, tp.z); p = false; } break; }
                    default: break;
                    }
                    d.sautBride = sautBrideAbs(d.sautBride, d.sautBrideInc, d.sautBrideMachine, zDep);
                }
                if (!d.zLiaisonLocal)      d.zLiaison      = gZLiaison;
                if (!d.avanceLiaisonLocal) d.avanceLiaison = gAvanceLiaison;
                d.zEntre = calcZEntre(d.entreSautBride, d.zLiaison, d.approche,
                                      zDepMaxDe(d.positionMode, d.posZ, d.ligneP2X, d.grilleOZ, d.cercleZ, d.tableauPts), d.sautBride);
                SurfacageGenerator gen(d);
                lines << gen.generate(b.id);
                continue;
            }
            if (b.type == BlockType::TenonRect) {           // cycle 256 : brut autour du tenon
                PocheData d = pocheFromJson(b.data);
                d.isCirculaire = false;
                if (d.profondeur <= 0 || d.profPasse <= 0) { skipNote(b, "profondeur ou passe nulle"); continue; }
                if (!d.approcheLocal)      d.approche      = gZApproche;
                if (!d.sautBrideLocal)   { d.sautBride     = gZSautBride; d.sautBrideInc = gZSautBrideInc; d.sautBrideMachine = gZSautBrideMachine; }
                d.sautBride = sautBrideAbs(d.sautBride, d.sautBrideInc, d.sautBrideMachine,
                                           zDepMaxDe(d.positionMode, d.posZ, d.ligneP2X, d.grilleOZ, d.cercleZ, d.tableauPts));
                if (!d.zLiaisonLocal)      d.zLiaison      = gZLiaison;
                if (!d.avanceLiaisonLocal) d.avanceLiaison = gAvanceLiaison;
                d.zEntre = calcZEntre(d.entreSautBride, d.zLiaison, d.approche,
                                      zDepMaxDe(d.positionMode, d.posZ, d.ligneP2X, d.grilleOZ, d.cercleZ, d.tableauPts), d.sautBride);
                TenonRectGenerator gen(d);
                lines << gen.generate(b.id);
                continue;
            }
            PocheData d = pocheFromJson(b.data);
            // Forcer le type selon le bloc
            if (b.type == BlockType::PocheCirc
                || b.type == BlockType::RainureCirc
                || b.type == BlockType::TenonCirc)
                d.isCirculaire = true;
            else if (b.type == BlockType::PocheRect
                     || b.type == BlockType::Rainure
                     || b.type == BlockType::TenonRect
                     || b.type == BlockType::Surfacage)
                d.isCirculaire = false;
            if (d.profondeur <= 0 || d.profPasse <= 0) {
                skipNote(b, "profondeur ou passe nulle"); continue;
            }
            // Héritage BLK FORM : injecter les valeurs globales si non modifiées localement
            if (!d.approcheLocal)      d.approche      = gZApproche;
            if (!d.sautBrideLocal)   { d.sautBride     = gZSautBride; d.sautBrideInc = gZSautBrideInc; d.sautBrideMachine = gZSautBrideMachine; }
            {
                double zDep = 0.0;   // Z départ selon le mode de position
                switch (d.positionMode) {
                case 0: zDep = d.posZ; break;
                case 1: zDep = d.ligneP2X; break;
                case 2: zDep = d.grilleOZ; break;
                case 3: zDep = d.cercleZ; break;
                case 4: { bool p = true; for (const auto &tp : d.tableauPts) { zDep = p ? tp.z : qMax(zDep, tp.z); p = false; } break; }
                default: break;
                }
                d.sautBride = sautBrideAbs(d.sautBride, d.sautBrideInc, d.sautBrideMachine, zDep);
                d.profondeur = avecMartyr(zDep, d.profondeur, lines, b.id);
            }
            if (!d.zLiaisonLocal)      d.zLiaison      = gZLiaison;
            if (!d.avanceLiaisonLocal) d.avanceLiaison = gAvanceLiaison;
            d.zEntre = calcZEntre(d.entreSautBride, d.zLiaison, d.approche,
                                  zDepMaxDe(d.positionMode, d.posZ, d.ligneP2X, d.grilleOZ, d.cercleZ, d.tableauPts), d.sautBride);
            // ── Architecture Strategy : un generateur par cycle ──
            //  Poche rectangulaire -> PocheRectGenerator
            //  Poche circulaire    -> PocheCircGenerator
            if (!d.isCirculaire) {
                PocheRectGenerator gen(d);
                lines << gen.generate(b.id);
            } else {
                PocheCircGenerator gen(d);
                lines << gen.generate(b.id);
            }
        } else if (b.type == BlockType::Trou
                   || b.type == BlockType::Percage
                   || b.type == BlockType::PercageDebourr
                   || b.type == BlockType::Pointage
                   || b.type == BlockType::Taraudage
                   || b.type == BlockType::Alesage) {
            if (b.data.isEmpty()) { skipNote(b, "aucune donnee"); continue; }
            TrouData td = trouFromJson(b.data);
            // Héritage BLK FORM : injecter les valeurs globales si non modifiées localement
            if (!td.approcheLocal)      td.approche      = gZApproche;
            if (!td.sautBrideLocal)   { td.sautBride     = gZSautBride; td.sautBrideInc = gZSautBrideInc; td.sautBrideMachine = gZSautBrideMachine; }
            if (!td.zLiaisonLocal)      td.zLiaison      = gZLiaison;
            if (!td.avanceLiaisonLocal) td.avanceLiaison = gAvanceLiaison;
            qDebug() << "[buildGCode] Trou id=" << b.id
                     << "prof=" << td.profondeur << "diam=" << td.diametre;
            if (td.profondeur <= 0) {
                skipNote(b, "profondeur nulle"); continue;
            }
            if (td.toolRef.trimmed().isEmpty()) {          // sinon « T M6 » / « G43 H » sans numéro
                skipNote(b, "aucun outil choisi"); continue;
            }
            PercageData d;
            // ── Outil ──────────────────────────────────────────────────
            d.toolRef          = td.toolRef;
            d.toolByName       = td.toolByName;
            d.spindleVal       = td.spindleVal;
            d.spindleByVc      = td.spindleByVc;
            d.fonctionM1       = td.fonctionM1;
            d.fonctionM2       = td.fonctionM2;
            d.DL               = td.DL;
            d.DR               = td.DR;
            d.brocheCW         = td.brocheCW;
            // ── Avance : descenteVal = avance de perçage ───────────────
            d.avancePerc       = td.descenteVal;
            d.avanceMode       = td.descenteMode;
            // ── Géométrie ──────────────────────────────────────────────
            d.diametreTrou     = td.diametre;    // diamètre du trou à percer
            d.diametreOutil    = td.DR * 2.0;    // diamètre outil depuis correcteur (rayon→diam)
            d.profondeur       = td.profondeur;
            d.traversant       = td.traversant;
            d.cycle            = td.cycle;
            d.degagement       = td.degagement;
            d.profPasse           = td.profPasse;
            d.reductionPasse      = td.reductionPasse;
            d.passeMin            = td.passeMin;
            d.profBriseCopeaux    = td.profBriseCopeaux;
            d.retraitBriseCopeaux = td.retraitBriseCopeaux;
            d.avancePlongee       = td.avancePlongee;
            d.avancePrepos        = td.avancePrepos;
            d.avanceRetrait       = td.avanceRetrait;
            d.tempoFond           = td.tempoFond;
            d.pasTaraud           = td.tarPas;
            d.taraudGauche        = td.tarGauche;
            d.taraudPasse         = td.tarPasse;
            d.taraudNom           = td.tarTaraud;
            d.approche         = td.approche;
            {
                double zDep = 0.0;   // même Z départ que plus bas (decalerZ)
                switch (td.positionMode) {
                case 0: zDep = td.posZ; break;
                case 1: zDep = td.ligneP2X; break;
                case 2: zDep = td.grilleOZ; break;
                case 3: zDep = td.cercleZ; break;
                case 4: { bool p = true; for (const auto &tp : td.tableauPts) { zDep = p ? tp.z : qMax(zDep, tp.z); p = false; } break; }
                default: break;
                }
                d.sautBride    = sautBrideAbs(td.sautBride, td.sautBrideInc, td.sautBrideMachine, zDep);
                d.profondeur   = avecMartyr(zDep, d.profondeur, lines, b.id);
            }
            d.zEntre = calcZEntre(td.entreSautBride, td.zLiaison, td.approche,
                                  zDepMaxDe(td.positionMode, td.posZ, td.ligneP2X, td.grilleOZ, td.cercleZ, td.tableauPts), d.sautBride);
            d.positionnementG0 = td.positionnementG0;
            d.positionnementF  = td.positionnementF;
            // ── Positions ──────────────────────────────────────────────
            d.positionMode     = td.positionMode;
            d.fichierPoints    = td.fichierPoints;
            d.ligneP1X         = td.ligneP1X;    d.ligneP1Y = td.ligneP1Y;
            d.ligneP2X         = td.ligneP2X;    d.ligneP2Y = td.ligneP2Y;
            d.ligneNbPts       = td.ligneNbPts;
            d.grilleOX         = td.grilleOX;    d.grilleOY  = td.grilleOY;
            d.grillePasX       = td.grillePasX;  d.grillePasY= td.grillePasY;
            d.grilleNbX        = td.grilleNbX;   d.grilleNbY = td.grilleNbY;
            d.cercleCX         = td.cercleCX;    d.cercleCY  = td.cercleCY;
            d.cercleRayon      = td.cercleRayon;
            d.cercleNbPts      = td.cercleNbPts;
            d.cercleAngDep     = td.cercleAngDep;
            d.cercleAngFin     = td.cercleAngFin;
            // ── Mode : tous ces blocs sont du perçage au foret ────────
            //  Le champ d.cycle porte le type de cycle :
            //   0 = simple (G81), 1 = brise-copeaux (G73), 2 = débourrage (G83)
            d.mode = PercageData::Foret;
            if (b.type == BlockType::PercageDebourr)
                d.cycle = 2;   // bloc dédié débourrage -> G83
            if (b.type == BlockType::Taraudage)
                d.cycle = 3;   // taraudage G84 / G74 (jamais G83 : casse le taraud)
            if (b.type == BlockType::Alesage)  d.cycle = 4;   // alésage à l'alésoir -> G85
            if (b.type == BlockType::Pointage) d.cycle = 5;   // pointage -> G82 (tempo au fond)
            if (b.type == BlockType::Percage && (d.cycle == 4 || d.cycle == 5)) d.cycle = 0;
            // Point : X/Y saisis (avant : ignorés, perçage en X0 Y0)
            d.posX = td.posX; d.posY = td.posY;
            // Tableau (2 à 10 positions, saisies au Sommaire ou dans l'onglet Position)
            for (const auto &tp : td.tableauPts) d.tableauPts << QPointF(tp.x, tp.y);
            // ── Architecture Strategy : cycle perçage ──
            PercageGenerator gen(d);
            const int debut = lines.size();
            lines << gen.generate(b.id);
            // Z départ selon le mode de position (Point / Ligne / Grille / Cercle)
            {
                double zDep = 0.0;
                switch (td.positionMode) {
                case 0: zDep = td.posZ; break;
                case 1: zDep = td.ligneP2X; break;      // Ligne : « Z départ »
                case 2: zDep = td.grilleOZ; break;
                case 3: zDep = td.cercleZ; break;
                case 4: { bool p = true; for (const auto &tp : td.tableauPts) { zDep = p ? tp.z : qMax(zDep, tp.z); p = false; } break; }
                default: break;
                }
                if (!td.fichierPoints.isEmpty()) zDep = (td.positionMode == 0 ? td.posZ : zDep);
                decalerZ(lines, debut, zDep, d.sautBride, d.zEntre);
            }
        } else if (estFraisageTrou(b.type)) {
            if (b.data.isEmpty()) { skipNote(b, "aucune donnee"); continue; }
            FraisageTrouData ftd = fraisageTrouFromJson(b.data);
            if (!ftd.approcheLocal)      ftd.approche      = gZApproche;
            if (!ftd.sautBrideLocal)   { ftd.sautBride     = gZSautBride; ftd.sautBrideInc = gZSautBrideInc; ftd.sautBrideMachine = gZSautBrideMachine; }
            ftd.sautBride = sautBrideAbs(ftd.sautBride, ftd.sautBrideInc, ftd.sautBrideMachine, ftd.zSurface);
            if (ftd.profondeur > 0) ftd.profondeur = avecMartyr(ftd.zSurface, ftd.profondeur, lines, b.id);
            if (!ftd.zLiaisonLocal)      ftd.zLiaison      = gZLiaison;
            if (!ftd.avanceLiaisonLocal) ftd.avanceLiaison = gAvanceLiaison;
            if (ftd.profondeur <= 0) { skipNote(b, "profondeur nulle"); continue; }
            if (estFraisageFilet(b.type)) {
                FraisageFiletGenerator gen(ftd, b.type == BlockType::FraisageFiletExt);
                lines << gen.generate(b.id);
            } else {
                FraisageTrouGenerator gen(ftd);
                lines << gen.generate(b.id);
            }
        } else if (b.type == BlockType::Usinage3D) {
            if (b.data["fichier"].toString().isEmpty() && gModele3D["fichier"].toString().isEmpty()) { skipNote(b, "aucun fichier 3D choisi"); continue; }
            // Origine figée dans le BLK FORM : elle s'impose au bloc
            QJsonObject dd = b.data;
            if (!gModele3D["verrou"].toBool() || gModele3D["fichier"].toString().isEmpty()) {
                skipNote(b, "origine non figee dans le BLK FORM (Modele 3D)"); continue;
            }
            {
                dd["fichier"] = gModele3D["fichier"];
                for (const char *k : {"orient", "origMode", "origPoint", "origRef3", "origPos", "origRef", "origZ", "brutMode", "brutSx", "brutSy",
                                      "brutZp", "brutZm", "brutL", "brutW", "brutH", "brutZal"})
                    if (gModele3D.contains(QString::fromLatin1(k)))
                    dd[QString::fromLatin1(k)] = gModele3D[QString::fromLatin1(k)];
            }
            Usinage3DGenerator gen(dd, gZApproche, gZSautBrideMachine ? Z_MACHINE : gZSautBride);
            gen.setAvant(avantExt.isEmpty() ? lines : avantExt + lines);   // matière restante : tout ce qui est usiné avant
            lines << gen.generate(b.id);
            continue;
        } else if (b.type == BlockType::Contour || b.type == BlockType::PocheContour) {
            if (b.data.isEmpty()) { skipNote(b, "aucun contour defini"); continue; }
            ContourData cd = contourFromJson(b.data);
            qDebug() << "[buildGCode] Contour id=" << b.id
                     << "name=" << cd.contourName
                     << "file=" << cd.contourFile
                     << "prof=" << cd.profondeur;
            if (cd.estStep()) {                  // Contournage 3D : contour pris sur le STEP du BLK FORM
                const Contour3D::Repere rep3 = Contour3D::repere(gModele3D);
                if (!rep3.ok) { skipNote(b, rep3.erreur); continue; }
                QString err;
                cd.contourFile = Contour3D::ecrireCnt(rep3, cd.step, QString("contour3d_%1").arg(b.id), &err);
                if (cd.contourFile.isEmpty()) { skipNote(b, err); continue; }
            }
            if (cd.contourFile.isEmpty()) {
                skipNote(b, "aucun contour dessine");
                continue;
            }
            // Héritage BLK FORM
            if (!cd.approcheLocal)      cd.approche      = gZApproche;
            if (!cd.sautBrideLocal)   { cd.sautBride     = gZSautBride; cd.sautBrideInc = gZSautBrideInc; cd.sautBrideMachine = gZSautBrideMachine; }
            cd.sautBride = sautBrideAbs(cd.sautBride, cd.sautBrideInc, cd.sautBrideMachine, cd.origineZ);
            if (!cd.zLiaisonLocal)      cd.zLiaison      = gZLiaison;
            if (!cd.avanceLiaisonLocal) cd.avanceLiaison = gAvanceLiaison;
            // ── Brut BLK FORM (necessaire pour l'ebauche adaptative) ──
            cd.blkValid = gBlkValid;
            cd.blkXmin  = gBlkXmin;
            cd.blkXmax  = gBlkXmax;
            cd.blkYmin  = gBlkYmin;
            cd.blkYmax  = gBlkYmax;
            // Contour hors du brut : on le signale dans le G-code
            if (gBlkValid) {
                ContourFile cfv;
                if (cfv.load(cd.contourFile) && cfv.resolve().closed()) {   // ouvert : sortir du brut est normal
                    double x0=1e30, x1=-1e30, y0=1e30, y1=-1e30;
                    for (const auto &s : cfv.toSegments(64))
                        for (const QPointF &q : s.pts) {
                            x0 = qMin(x0, q.x()); x1 = qMax(x1, q.x());
                            y0 = qMin(y0, q.y()); y1 = qMax(y1, q.y());
                        }
                    QStringList hors;
                    if (x0 < gBlkXmin - 0.01) hors << QString("X- %1").arg(gBlkXmin - x0, 0, 'f', 3);
                    if (x1 > gBlkXmax + 0.01) hors << QString("X+ %1").arg(x1 - gBlkXmax, 0, 'f', 3);
                    if (y0 < gBlkYmin - 0.01) hors << QString("Y- %1").arg(gBlkYmin - y0, 0, 'f', 3);
                    if (y1 > gBlkYmax + 0.01) hors << QString("Y+ %1").arg(y1 - gBlkYmax, 0, 'f', 3);
                    if (!hors.isEmpty()) {
                        GCodeLine w;
                        w.type    = GCodeLine::Comment;
                        w.comment = QString("!! ATTENTION : CONTOUR %1 HORS DU BRUT (%2 mm) !!")
                                        .arg(cd.contourName.toUpper(), hors.join(", "));
                        w.code    = "( " + w.comment + " )";
                        lines << w;
                    }
                }
            }
            // Bloc Contour avec pre-evidement : surepaisseur laissee par le
            // bloc de la grosse fraise (meme contour, plus haut)
            if (b.type == BlockType::Contour && cd.traceSimple && !cd.toolRefEbauche.trimmed().isEmpty()) {
                const QString fic = QFileInfo(cd.contourFile).fileName().toLower();
                const QString te  = normT(cd.toolRefEbauche);
                for (int k = contoursFaits.size() - 1; k >= 0; --k)
                    if (contoursFaits[k].fichier == fic && contoursFaits[k].outil == te) {
                        cd.precTrouve = true; cd.surepPrecedente = contoursFaits[k].surep; break;
                    }
            }
            if (b.type == BlockType::Contour)
                contoursFaits.append({QFileInfo(cd.contourFile).fileName().toLower(), normT(cd.toolRef), cd.surepLat});
            cd.profondeur = avecMartyr(cd.origineZ, cd.profondeur, lines, b.id);
            // ── Architecture Strategy : cycle contournage ──
            const int debut = lines.size();
            if (b.type == BlockType::PocheContour) {
                cd.typeCycle = 1;
                // Finition d'une poche deja ebauchee par un outil plus gros sans
                // « Outil d'ebauche » : la matiere qu'il n'a pas pu atteindre
                // (coins, couloirs etroits) resterait -> on previent.
                QStringList sig;
                for (const PocEntry &pe : cd.pocList)
                    sig << QString("%1|%2|%3|%4").arg(QFileInfo(pe.file).fileName().toLower())
                                                 .arg(pe.ilot).arg(pe.profondeur).arg(pe.zDepart);
                const QString cle = sig.join(";");
                auto rayonDe = [](const QString &ref) {
                    QString t = ref.trimmed(); if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
                    bool ok = false; const int ti = t.toInt(&ok);
                    const ToolData *td = (ok && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr;
                    return td ? td->Routil : 0.0;
                };
                if (cd.modeUsin == 2 && cd.toolRefEbauche.trimmed().isEmpty() && pocEbauchees.contains(cle)) {
                    const auto eb = pocEbauchees.value(cle);
                    if (rayonDe(eb.first) > rayonDe(cd.toolRef) + 1e-6) {
                        QString tEb = eb.first.trimmed(); if (!tEb.startsWith('T', Qt::CaseInsensitive)) tEb = "T" + tEb;
                        GCodeLine w;
                        w.type    = GCodeLine::Comment;
                        w.comment = QString("!! ATTENTION : poche ebauchee par %1 (bloc %2) mais \"Outil d'ebauche\" vide : "
                                            "la matiere que %1 n'a pas pu atteindre ne sera pas reprise -> mettre %1 !!")
                                        .arg(tEb).arg(eb.second);
                        w.code    = "( " + w.comment + " )";
                        lines << w;
                    }
                }
                if (!cle.isEmpty() && (cd.modeUsin == 0 || cd.modeUsin == 1))
                    pocEbauchees.insert(cle, qMakePair(cd.toolRef, iBloc));
                cd.zMatiere = zFace;
                PocheContourGenerator gen(cd);
                const QVector<GCodeLine> avantPoc = avantExt.isEmpty() ? QVector<GCodeLine>() : avantExt + lines;
                gen.setAvant(avantExt.isEmpty() ? &lines : &avantPoc);   // matière déjà enlevée avant
                lines << gen.generate(b.id);
            } else {
                ContourGenerator gen(cd);
                lines << gen.generate(b.id);
            }
            // Poche de contour : chaque ligne de la liste porte déjà son propre
            // Z départ (absolu) -> ne pas décaler une 2e fois tout le bloc.
            if (!(b.type == BlockType::PocheContour && !cd.pocList.isEmpty()))
                decalerZ(lines, debut, cd.origineZ, cd.sautBride);   // Z départ du contour
        }
    }
    lines << engine.generateEndProgram(0, gM25RetourOrigine);

    // Même outil que l'opération précédente : pas de « T.. M6 ».
    // Le M6 appelle la macro de changement d'outil, qui irait palper l'outil
    // pour rien ; le G43 H, la broche (S, M3) et les avances restent écrits.
    {
        static const QRegularExpression reTM6(R"(^\s*T(\d+)\s+M0*6\b)", QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression reX(R"(\bX\s*(-?\d*\.?\d+))", QRegularExpression::CaseInsensitiveOption);
        static const QRegularExpression reY(R"(\bY\s*(-?\d*\.?\d+))", QRegularExpression::CaseInsensitiveOption);
        QString enBroche;
        for (int i = 0; i < lines.size(); ++i) {
            GCodeLine &l = lines[i];
            if (l.type == GCodeLine::Comment || l.type == GCodeLine::Blank) continue;
            const QRegularExpressionMatch m = reTM6.match(l.code);
            if (!m.hasMatch()) continue;
            if (m.captured(1) == enBroche) {
                const int bid = l.blockId;
                l.type    = GCodeLine::Comment;
                l.comment = QString("T%1 deja en broche : pas de changement d'outil").arg(enBroche);
                l.code    = "( " + l.comment + " )";
                // Sans le M6, rien ne garantit où est l'outil (un programme inséré
                // peut finir au-dessus du palpeur) : Z en haut machine, puis XY du
                // premier point du bloc, AVANT toute descente.
                QString px, py;
                for (int j = i + 1; j < lines.size() && j < i + 400; ++j) {
                    const GCodeLine &n = lines[j];
                    if (n.type == GCodeLine::Comment || n.type == GCodeLine::Blank) continue;
                    const QString c = n.code.section('(', 0, 0);
                    if (c.contains("G53", Qt::CaseInsensitive)) continue;
                    const auto mx = reX.match(c), my = reY.match(c);
                    if (mx.hasMatch() && my.hasMatch()) { px = mx.captured(1); py = my.captured(1); break; }
                }
                GCodeLine a; a.type = GCodeLine::Other; a.blockId = bid; a.code = "G53 G0 Z0";
                QVector<GCodeLine> aj{a};
                if (!px.isEmpty()) { GCodeLine b2 = a; b2.code = "G0 X" + px + " Y" + py; aj << b2; }
                for (int k = 0; k < aj.size(); ++k) lines.insert(i + 1 + k, aj[k]);
                i += aj.size();
            } else {
                enBroche = m.captured(1);
            }
        }
    }
    // Point de jauge : la macro M6 lit le décalage du palpage dans CNC12
    // (#149100+T). On s'assure qu'il est à jour pour les outils appelés.
    {
        static const QRegularExpression reTM6(R"(^\s*T(\d+)\s+M0*6\b)", QRegularExpression::CaseInsensitiveOption);
        ToolDatabase &db = ToolDatabase::instance();
        for (const GCodeLine &l : lines) {
            if (l.type == GCodeLine::Comment || l.type == GCodeLine::Blank) continue;
            const QRegularExpressionMatch m = reTM6.match(l.code);
            if (!m.hasMatch()) continue;
            if (const ToolData *td = db.toolByT(m.captured(1).toInt())) db.envoyerJauge(*td);
        }
    }
    zMaxMachine(lines);
    if (Unites::pouces()) convertirPouces(lines);
    traduireGCode(lines);
    return lines;
}

// ─────────────────────────────────────────────────────────────
//  importCadFile — import DXF/STEP/IGES → ContourEditor
// ─────────────────────────────────────────────────────────────
void ProgrammePage::importCadFile(const QString &cadPath)
{
    // Même convertisseur que le gestionnaire de fichiers (calques, origine,
    // chaînage, Export .cnt / .pnt). Le fichier exporté va directement dans
    // le bloc courant. (Avant : une fenêtre simplifiée, sans origine, qui
    // fusionnait tout en un seul contour aux coordonnées brutes du DXF.)
    const bool blocContour = m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && (m_blocks[m_currentIndex].type == BlockType::Contour
            || m_blocks[m_currentIndex].type == BlockType::PocheContour);
    QDialog dlg(this);
    dlg.setWindowTitle(QString::fromUtf8("Convertisseur CAO — ") + QFileInfo(cadPath).fileName());
    dlg.installEventFilter(new SansEchap(&dlg));
    auto *dlgLay = new QVBoxLayout(&dlg);
    dlgLay->setContentsMargins(2, 2, 2, 2);
    dlgLay->setSpacing(2);
    auto *lblInstr = new QLabel(blocContour
        ? QString::fromUtf8("1. Origine  →  2. Choisir / chaîner le contour  →  3. Export .cnt : le contour est mis dans le bloc")
        : QString::fromUtf8("1. Origine  →  2. Choisir les trous ou points  →  3. Export .pnt : les positions sont mises dans le bloc"));
    lblInstr->setStyleSheet("color:#FFFF77;background:#1a1a2e;padding:6px;font-size:11pt;font-weight:bold;");
    dlgLay->addWidget(lblInstr);
    auto *cadView = new CadViewWidget(&dlg);
    dlgLay->addWidget(cadView, 1);
    QString cntPath, pntPath;
    connect(cadView, &CadViewWidget::cntExported, &dlg, [&](const QString &p){
        if (!blocContour) return;
        cntPath = p; dlg.accept();
    });
    connect(cadView, &CadViewWidget::pntExported, &dlg, [&](const QString &p){
        if (blocContour) return;
        pntPath = p; dlg.accept();
    });
    dlg.resize(1200, 760);
    cadView->loadFile(cadPath);
    dlg.setWindowState(Qt::WindowMaximized);
    dlg.exec();

    // Positions -> bloc (perçage, poches, fraisage de trou)
    if (!pntPath.isEmpty() && m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) {
        BlockData &b = m_blocks[m_currentIndex];
        if (estFraisageTrou(b.type)) {
            FraisageTrouData ftd = b.data.isEmpty() ? FraisageTrouData{} : fraisageTrouFromJson(b.data);
            clearDirectPositionFields(ftd);
            ftd.fichierPoints = pntPath;
            b.data = fraisageTrouToJson(ftd);
            m_editor->loadFraisageTrou(pourEditeur(ftd));
        } else {
            m_editor->setPointFile(pntPath);
        }
        saveCurrentBlock();
        return;
    }
    if (cntPath.isEmpty()) return;
    const QString name = QFileInfo(cntPath).completeBaseName();

    // ── 5. Mémoriser dans le bloc courant (sans déclencher dataChanged) ──
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && (m_blocks[m_currentIndex].type == BlockType::Contour
            || m_blocks[m_currentIndex].type == BlockType::PocheContour)) {
        m_editor->blockSignals(true);
        m_editor->setContourFile(cntPath, name);
        m_editor->blockSignals(false);
        saveCurrentBlock();
    }

    // ── 6. Pas de réouverture de l'éditeur : le contour validé dans le
    //       convertisseur est déjà enregistré et inscrit dans le bloc.
}

// ─────────────────────────────────────────────────────────────
//  Helper interne : écrire le .nc dans C:/cncm/
// ─────────────────────────────────────────────────────────────
static void writeNcFile(const QVector<GCodeLine> &lines, const QString &encPath)
{
    if (encPath.isEmpty()) return;
    QString dir      = QFileInfo(encPath).absolutePath();
    QString baseName = QFileInfo(encPath).baseName();
    QString ncPath   = dir + "/" + baseName + ".nc";

    QFile nc(ncPath);
    if (nc.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&nc);
        out.setEncoding(QStringConverter::Latin1);
        out << GCodeEngine::toText(lines);
        nc.close();
        qDebug() << "[EazyNC] .nc écrit :" << ncPath;
    } else {
        qDebug() << "[EazyNC] ERREUR écriture .nc :" << nc.errorString();
    }
}

// ─────────────────────────────────────────────────────────────
//  writeContourSubFiles — DEPRECATED depuis refonte inline
//
//  Anciennement : écrivait un sous-fichier .cnc par contour avec
//  la géométrie pure. Maintenant tout est inline dans le NC
//  principal (calculé par Clipper côté EazyNC), donc plus de
//  sous-fichier .cnc à générer.
//
//  La fonction est conservée comme NO-OP pour ne pas casser
//  l'appelant. Elle peut être supprimée définitivement après
//  vérification que rien d'autre n'en dépend.
// ─────────────────────────────────────────────────────────────
static void writeContourSubFiles(const QVector<BlockData> &blocks,
                                  const QString &encPath)
{
    Q_UNUSED(blocks);
    Q_UNUSED(encPath);
    // Plus de sous-fichier .cnc — tout est inline dans le NC.
}

// Token global : chaque saveEncFile incrémente le token.
// La lambda de thread ne s'exécute que si le token n'a pas changé.
static QAtomicInt s_ncWriteToken{0};

// ═══════════════════════════════════════════════════════════════
//  BlkFormWidget
// ═══════════════════════════════════════════════════════════════
class DroSpinBox : public QDoubleSpinBox
{
public:
    explicit DroSpinBox(QWidget *p = nullptr) : QDoubleSpinBox(p)
    { setProperty("isDroSpinBox", true); }
    QLineEdit* le() { return lineEdit(); }
};

static DroSpinBox* makeDro(double val, double lo, double hi)
{
    auto *sb = new DroSpinBox;
    sb->setDecimals(3); sb->setRange(lo, hi); sb->setSingleStep(0.1);
    sb->setProperty("longueur", true);           // cote sans suffixe : 4 décimales en pouces
    sb->setValue(val); sb->setButtonSymbols(QAbstractSpinBox::NoButtons);
    sb->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    sb->setFixedHeight(64); sb->setMinimumWidth(200);
    sb->setStyleSheet(
        "QDoubleSpinBox {"
        "  background:#FFFFFF; color:#0000FF;"
        "  border:2px solid #A0A0A0; border-radius:6px;"
        "  font-family:\"IBM Plex Mono\",\"Consolas\",monospace;"
        "  font-size:21pt; font-weight:700; padding:8px 16px;"
        "}"
        "QDoubleSpinBox:focus { border:2px solid #00AA00; background:#F4FFF0; }");
    return sb;
}

static QLabel* makeAxisLabel(const QString &text)
{
    auto *lbl = new QLabel(text);
    lbl->setAlignment(Qt::AlignCenter);
    // Couleur par axe : rouge X, vert Y, bleu Z (convention machine-outil)
    QString col = "#404040";
    if      (text == "X") col = "#CC3333";
    else if (text == "Y") col = "#2E9A2E";
    else if (text == "Z") col = "#3366CC";
    lbl->setStyleSheet(QString(
                           "QLabel { color:%1; font-size:28pt; font-weight:900;"
                           " font-family:\"Arial Black\",\"Arial\",sans-serif;"
                           " letter-spacing:2px; }").arg(col));
    lbl->setFixedWidth(64);
    return lbl;
}

// ═══════════════════════════════════════════════════════════════
//  BrutPreviewWidget — schéma 3D de la pièce avec cotes et origine
//  Dessiné directement en QPainter (pas de SVG)
// ═══════════════════════════════════════════════════════════════
class BrutPreviewWidget : public QWidget
{
public:
    enum HighlightFace { NoHighlight, Xmin, Xmax, Ymin, Ymax, Zmin, Zmax };

    explicit BrutPreviewWidget(QWidget *parent = nullptr) : QWidget(parent) {
        setMinimumHeight(320);
        setStyleSheet("background:transparent;");
    }
    void setDimensions(double xm, double xp, double ym, double yp, double zm, double zp) {
        m_xm = xm; m_xp = xp; m_ym = ym; m_yp = yp; m_zm = zm; m_zp = zp;
        update();
    }
    void setHighlight(HighlightFace f) {
        if (m_highlight != f) { m_highlight = f; update(); }
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);

        const int W = width(), H = height();
        p.fillRect(rect(), QColor("#EBEBEB"));

        const double lx = m_xp - m_xm;
        const double ly = m_yp - m_ym;
        const double lz = m_zp - m_zm;
        if (lx < 0.01 || ly < 0.01 || lz < 0.01) {
            p.setPen(QColor("#808080"));
            p.drawText(rect(), Qt::AlignCenter, "Dimensions invalides");
            return;
        }

        // ── Projection isométrique ───────────────────────────
        const double ang = 30.0 * M_PI / 180.0;
        const double cx = std::cos(ang), sy = std::sin(ang);
        auto proj = [&](double x, double y, double z) -> QPointF {
            // X vers la droite-bas, Y+ vers la droite-haut (vers le fond de la machine) :
            // vue de l'avant-droite, comme les faces dessinées plus bas (avant = Y−)
            return QPointF( x * cx + y * cx,
                           -z      + (x * sy - y * sy));
        };

        // ══════════════════════════════════════════════════════
        //  DESSINER UN CUBE AVEC SPLIT À LA POSITION m_highlight
        //  On dessine 2 sous-cubes empilés :
        //   - Sous-cube INFÉRIEUR (partie non sélectionnée) : GRIS
        //   - Sous-cube SUPÉRIEUR (partie sélectionnée)     : BLEU
        //  Chaque sous-cube a ses 3 faces visibles peintes,
        //  dans l\'ordre du peintre (du plus loin au plus proche)
        // ══════════════════════════════════════════════════════

        // Déterminer le "split" selon le highlight
        // On sépare le cube en 2 volumes : A (non highlighted) + B (highlighted)
        struct Vol { double xm,xp,ym,yp,zm,zp; };
        Vol volA{m_xm,m_xp,m_ym,m_yp,m_zm,m_zp};
        Vol volB{0,0,0,0,0,0};
        bool hasB = false;

        if (m_highlight != NoHighlight) {
            volA = {m_xm,m_xp,m_ym,m_yp,m_zm,m_zp};
            volB = {m_xm,m_xp,m_ym,m_yp,m_zm,m_zp};
            switch (m_highlight) {
            case Xmin:
                if (m_xm < 0 && 0 < m_xp) { volA.xm=0; volB.xp=0; hasB=true; }
                break;
            case Xmax:
                if (m_xm < 0 && 0 < m_xp) { volA.xp=0; volB.xm=0; hasB=true; }
                break;
            case Ymin:
                if (m_ym < 0 && 0 < m_yp) { volA.ym=0; volB.yp=0; hasB=true; }
                break;
            case Ymax:
                if (m_ym < 0 && 0 < m_yp) { volA.yp=0; volB.ym=0; hasB=true; }
                break;
            case Zmin:
                if (m_zm < 0 && 0 < m_zp) { volA.zm=0; volB.zp=0; hasB=true; }
                break;
            case Zmax:
                if (m_zm < 0 && 0 < m_zp) { volA.zp=0; volB.zm=0; hasB=true; }
                break;
            default: break;
            }
        }

        // Calcul de la bounding box pour scale (utilise le cube entier)
        QPointF allCorners[8] = {
            proj(m_xm, m_ym, m_zm), proj(m_xp, m_ym, m_zm),
            proj(m_xp, m_yp, m_zm), proj(m_xm, m_yp, m_zm),
            proj(m_xm, m_ym, m_zp), proj(m_xp, m_ym, m_zp),
            proj(m_xp, m_yp, m_zp), proj(m_xm, m_yp, m_zp)
        };
        double minX = allCorners[0].x(), maxX = minX;
        double minY = allCorners[0].y(), maxY = minY;
        for (int i = 1; i < 8; i++) {
            minX = qMin(minX, allCorners[i].x()); maxX = qMax(maxX, allCorners[i].x());
            minY = qMin(minY, allCorners[i].y()); maxY = qMax(maxY, allCorners[i].y());
        }
        const int margin = 70;
        double sx_scale = (W - 2 * margin) / (maxX - minX);
        double sy_scale = (H - 2 * margin) / (maxY - minY);
        double s = qMin(sx_scale, sy_scale);
        double ox = (W - s * (minX + maxX)) / 2.0;
        double oy = (H - s * (minY + maxY)) / 2.0;
        auto toScreen = [&](QPointF pt){ return QPointF(ox + s*pt.x(), oy + s*pt.y()); };

        const QColor edge(40, 40, 40);

        // ── Lambda pour dessiner un volume avec sa couleur ──
        //  Dessine les 6 faces dans l\'ordre du peintre (arrière → avant)
        //  pour que les faces internes (visibles quand 2 volumes se touchent)
        //  soient correctement peintes.
        auto drawVolume = [&](const Vol &v, const QColor &faceColor){
            if (v.xp - v.xm < 1e-6 || v.yp - v.ym < 1e-6 || v.zp - v.zm < 1e-6)
                return;
            QPointF C[8];
            C[0] = toScreen(proj(v.xm, v.ym, v.zm));
            C[1] = toScreen(proj(v.xp, v.ym, v.zm));
            C[2] = toScreen(proj(v.xp, v.yp, v.zm));
            C[3] = toScreen(proj(v.xm, v.yp, v.zm));
            C[4] = toScreen(proj(v.xm, v.ym, v.zp));
            C[5] = toScreen(proj(v.xp, v.ym, v.zp));
            C[6] = toScreen(proj(v.xp, v.yp, v.zp));
            C[7] = toScreen(proj(v.xm, v.yp, v.zp));

            p.setPen(QPen(edge, 1.5));
            p.setBrush(faceColor);

            // Ordre du peintre : faces arrières d\'abord, faces avant ensuite
            // En iso 30° caméra avant-droite-haut :
            //   Arrière (Y+) : 3-2-6-7
            //   Gauche  (X-) : 0-3-7-4
            //   Dessous (Z-) : 0-1-2-3
            //   Avant   (Y-) : 0-1-5-4
            //   Droite  (X+) : 1-2-6-5
            //   Dessus  (Z+) : 4-5-6-7
            QPolygonF back;   back   << C[3] << C[2] << C[6] << C[7]; p.drawPolygon(back);
            QPolygonF left;   left   << C[0] << C[3] << C[7] << C[4]; p.drawPolygon(left);
            QPolygonF bottom; bottom << C[0] << C[1] << C[2] << C[3]; p.drawPolygon(bottom);
            QPolygonF front;  front  << C[0] << C[1] << C[5] << C[4]; p.drawPolygon(front);
            QPolygonF right;  right  << C[1] << C[2] << C[6] << C[5]; p.drawPolygon(right);
            QPolygonF top;    top    << C[4] << C[5] << C[6] << C[7]; p.drawPolygon(top);
        };

        // ══════════════════════════════════════════════════════
        //  ORDRE DE DESSIN selon le type de highlight
        //  Le volume situé "derrière" doit être dessiné en premier
        // ══════════════════════════════════════════════════════
        const QColor grayFill ( 155, 170, 190);  // gris moyen (plein)
        const QColor blueFill (  80, 160, 255);  // bleu (plein)

        if (!hasB) {
            // Pas de highlight ou origine hors plage : dessiner le cube entier en gris
            drawVolume(volA, grayFill);
        } else {
            // Déterminer lequel dessiner en premier (le plus loin = celui derrière)
            // En iso 30° caméra en avant-haut-droite :
            //   - Plus petit X, plus grand Y, plus petit Z = plus loin
            // Ici on compare les centres des 2 volumes
            auto center = [](const Vol &v){
                return QVector3D((v.xm+v.xp)/2, (v.ym+v.yp)/2, (v.zm+v.zp)/2);
            };
            QVector3D cA = center(volA), cB = center(volB);
            // Distance à la caméra (plus = plus loin)
            // Caméra regarde vers -X+Y-Z approximativement
            auto depth = [](const QVector3D &c){
                return -c.x() + c.y() - c.z();
            };
            bool aFirst = depth(cA) > depth(cB);

            if (aFirst) {
                drawVolume(volA, grayFill);
                drawVolume(volB, blueFill);
            } else {
                drawVolume(volB, blueFill);
                drawVolume(volA, grayFill);
            }
        }

        // ══════════════════════════════════════════════════════
        //  Passe finale : redessiner toutes les arêtes du grand cube
        //  + arête de séparation au plan de coupe (pour bien voir
        //  la ligne entre zone bleue et zone grise)
        // ══════════════════════════════════════════════════════
        {
            QPointF GC[8] = {
                toScreen(proj(m_xm, m_ym, m_zm)), toScreen(proj(m_xp, m_ym, m_zm)),
                toScreen(proj(m_xp, m_yp, m_zm)), toScreen(proj(m_xm, m_yp, m_zm)),
                toScreen(proj(m_xm, m_ym, m_zp)), toScreen(proj(m_xp, m_ym, m_zp)),
                toScreen(proj(m_xp, m_yp, m_zp)), toScreen(proj(m_xm, m_yp, m_zp))
            };
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(edge, 1.5));
            // 4 arêtes du dessous
            p.drawLine(GC[0], GC[1]); p.drawLine(GC[1], GC[2]);
            p.drawLine(GC[2], GC[3]); p.drawLine(GC[3], GC[0]);
            // 4 arêtes du dessus
            p.drawLine(GC[4], GC[5]); p.drawLine(GC[5], GC[6]);
            p.drawLine(GC[6], GC[7]); p.drawLine(GC[7], GC[4]);
            // 4 arêtes verticales
            p.drawLine(GC[0], GC[4]); p.drawLine(GC[1], GC[5]);
            p.drawLine(GC[2], GC[6]); p.drawLine(GC[3], GC[7]);

            // ── Arêtes du plan de coupe (entre bleu et gris) ──
            if (hasB) {
                auto drawSeg3D = [&](double x1,double y1,double z1,
                                     double x2,double y2,double z2){
                    p.drawLine(toScreen(proj(x1,y1,z1)),
                               toScreen(proj(x2,y2,z2)));
                };
                // Pour chaque type de highlight, on trace les 4 arêtes
                // du rectangle interne du plan de coupe
                switch (m_highlight) {
                case Xmin: case Xmax: {
                    // Plan X=0 dans le cube : rectangle (0, ym..yp, zm..zp)
                    drawSeg3D(0, m_ym, m_zm, 0, m_yp, m_zm);
                    drawSeg3D(0, m_yp, m_zm, 0, m_yp, m_zp);
                    drawSeg3D(0, m_yp, m_zp, 0, m_ym, m_zp);
                    drawSeg3D(0, m_ym, m_zp, 0, m_ym, m_zm);
                    break;
                }
                case Ymin: case Ymax: {
                    // Plan Y=0 : rectangle (xm..xp, 0, zm..zp)
                    drawSeg3D(m_xm, 0, m_zm, m_xp, 0, m_zm);
                    drawSeg3D(m_xp, 0, m_zm, m_xp, 0, m_zp);
                    drawSeg3D(m_xp, 0, m_zp, m_xm, 0, m_zp);
                    drawSeg3D(m_xm, 0, m_zp, m_xm, 0, m_zm);
                    break;
                }
                case Zmin: case Zmax: {
                    // Plan Z=0 : rectangle (xm..xp, ym..yp, 0)
                    drawSeg3D(m_xm, m_ym, 0, m_xp, m_ym, 0);
                    drawSeg3D(m_xp, m_ym, 0, m_xp, m_yp, 0);
                    drawSeg3D(m_xp, m_yp, 0, m_xm, m_yp, 0);
                    drawSeg3D(m_xm, m_yp, 0, m_xm, m_ym, 0);
                    break;
                }
                default: break;
                }
            }
        }

        // ══════════════════════════════════════════════════════
        //  Origine + triade
        // ══════════════════════════════════════════════════════
        bool originInside = (0 >= m_xm - 0.01 && 0 <= m_xp + 0.01 &&
                             0 >= m_ym - 0.01 && 0 <= m_yp + 0.01 &&
                             0 >= m_zm - 0.01 && 0 <= m_zp + 0.01);
        double oxOri = originInside ? qBound(m_xm, 0.0, m_xp) : (m_xm + m_xp)/2;
        double oyOri = originInside ? qBound(m_ym, 0.0, m_yp) : (m_ym + m_yp)/2;
        QPointF origin = toScreen(proj(oxOri, oyOri, m_zp));

        p.setBrush(QColor(255, 51, 51));
        p.setPen(QPen(QColor(255, 255, 255), 1.8));
        p.drawEllipse(origin, 7, 7);
        p.setPen(QColor(0, 0, 0));
        QFont f = p.font(); f.setBold(true); f.setPointSize(9); p.setFont(f);
        p.drawText(origin + QPointF(12, -8), "X0 Y0 Z0");

        double axisLen = qMax(lx, qMax(ly, lz)) * 0.18;
        auto drawAxis = [&](QPointF from, QPointF to, const QColor &col, const QString &label){
            p.setPen(QPen(col, 2.8));
            p.drawLine(from, to);
            QLineF l(from, to);
            double a = std::atan2(l.dy(), l.dx());
            QPointF tip = to;
            QPointF a1(tip.x() - 12*std::cos(a - 0.4),
                       tip.y() - 12*std::sin(a - 0.4));
            QPointF a2(tip.x() - 12*std::cos(a + 0.4),
                       tip.y() - 12*std::sin(a + 0.4));
            p.setBrush(col);
            QPolygonF arrow; arrow << tip << a1 << a2;
            p.drawPolygon(arrow);
            p.setPen(col);
            QFont af = p.font(); af.setBold(true); af.setPointSize(12); p.setFont(af);
            p.drawText(tip + QPointF(8, 4), label);
        };
        drawAxis(origin, toScreen(proj(oxOri + axisLen, oyOri, m_zp)),
                 QColor(204, 51, 51), "X+");
        drawAxis(origin, toScreen(proj(oxOri, oyOri + axisLen, m_zp)),
                 QColor(46, 154, 46), "Y+");
        drawAxis(origin, toScreen(proj(oxOri, oyOri, m_zp + axisLen)),
                 QColor(51, 102, 204), "Z+");

        // ══════════════════════════════════════════════════════
        //  Cotes numériques
        // ══════════════════════════════════════════════════════
        // Recalculer les 8 sommets du grand cube à l\'écran pour positionner les cotes
        QPointF S[8];
        for (int i = 0; i < 8; i++) S[i] = toScreen(allCorners[i]);

        QFont cf = p.font(); cf.setPointSize(10); cf.setBold(true); p.setFont(cf);
        p.setPen(QColor(48, 48, 48));
        QPointF pX = (S[0] + S[1]) / 2.0 + QPointF(-35, 30);
        // 27/12/2026 : cotes dans l'unité de saisie (pouces : 3 décimales)
        const bool po = Unites::pouces();
        auto cv = [po](double mm) { return po ? mm / Unites::MM_PAR_POUCE : mm; };
        const int dec = po ? 3 : 1;
        const QString un = po ? QStringLiteral(" in") : QStringLiteral(" mm");
        p.drawText(pX, QString("X = %1").arg(cv(lx), 0, 'f', dec) + un);
        QPointF pY = (S[1] + S[2]) / 2.0 + QPointF(16, 6);
        p.drawText(pY, QString("Y = %1").arg(cv(ly), 0, 'f', dec) + un);
        QPointF pZ = (S[0] + S[4]) / 2.0 + QPointF(-82, 6);
        p.drawText(pZ, QString("Z = %1").arg(cv(lz), 0, 'f', dec) + un);

        QFont vf = p.font(); vf.setPointSize(9); vf.setBold(true); p.setFont(vf);
        auto drawCote = [&](QPointF pt, const QString &lbl, double val, HighlightFace f) {
            bool hi = (m_highlight == f);
            p.setPen(hi ? QColor(26, 127, 238) : QColor(80, 80, 80));
            p.drawText(pt, QString("%1 = %2").arg(lbl).arg(cv(val), 0, 'f', dec));
        };
        drawCote((S[0] + S[3]) / 2.0 + QPointF(-70, 2),  "X-", m_xm, Xmin);
        drawCote((S[1] + S[2]) / 2.0 + QPointF(14, 22),  "X+", m_xp, Xmax);
        drawCote((S[0] + S[1]) / 2.0 + QPointF(-35, 50), "Y-", m_ym, Ymin);
        drawCote((S[3] + S[2]) / 2.0 + QPointF(-35, -10),"Y+", m_yp, Ymax);
        drawCote(S[0] + QPointF(-32, 16),                "Z-", m_zm, Zmin);
        drawCote(S[4] + QPointF(-32, -6),                "Z+", m_zp, Zmax);
    }

private:
    double m_xm = -5,  m_xp = 200;
    double m_ym = -5,  m_yp = 150;
    double m_zm = -50, m_zp = 0;
    HighlightFace m_highlight = NoHighlight;
};

// Bouton « I » (incrémental), même aspect partout
static QPushButton* boutonI(const QString &tip)
{
    auto *b = new QPushButton("I");
    b->setCheckable(true);
    b->setFixedSize(48, 48);
    b->setFocusPolicy(Qt::NoFocus);
    b->setToolTip(tip);
    b->setStyleSheet("QPushButton{background:#FFFFFF;color:#555555;border:2px solid #A0A0A0;border-radius:6px;"
                     "font-size:15pt;font-weight:bold;}"
                     "QPushButton:checked{background:#E08A00;color:#FFFFFF;border-color:#B06A00;}");
    return b;
}

BlkFormWidget::BlkFormWidget(QWidget *parent) : QWidget(parent) { setupUi(); }

void BlkFormWidget::setupUi()
{
    setStyleSheet("QWidget {background:#D6D6D6;}");
    auto *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0,0,0,0); mainLay->setSpacing(0);

    m_tabs = new QTabWidget;
    m_tabs->setStyleSheet(
        "QTabWidget::pane{border:none;background:#D6D6D6;}"
        "QTabBar::tab{background:#BEBEBE;color:#404040;padding:10px 22px;"
        "  font-size:10pt;font-weight:600;border:none;min-width:140px;}"
        "QTabBar::tab:selected{background:#D6D6D6;color:#0000FF;"
        "  border-bottom:2px solid #0000FF;}"
        "QTabBar::tab:hover:!selected{background:#CCCCCC;}"
        );
    m_tabs->addTab(buildDimensionsTab(), "📐  Dimensions");
    m_tabs->addTab(buildParamsTab(),     "⚙️  Paramètres");
    // Onglet Modèle 3D : STEP + origine + brut, puis origine FIGÉE
    m_modele = new BlkModele3DWidget;
    {
        auto *defil = new QScrollArea;
        defil->setWidgetResizable(true);
        defil->setFrameShape(QFrame::NoFrame);
        defil->setWidget(m_modele);
        m_tabs->addTab(defil, "🧊  Modèle 3D");
    }
    connect(m_modele, &BlkModele3DWidget::dataChanged, this, &BlkFormWidget::dataChanged);
    connect(m_modele, &BlkModele3DWidget::brutCalcule, this,
            [this](double xm, double xp, double ym, double yp, double zm, double zp){
                setValues(xm, xp, ym, yp, zm, zp);
                emit dataChanged();
            });
    connect(m_modele, &BlkModele3DWidget::verrouChange, this, [this](bool v){
        // origine figée : les dimensions du brut ne se tapent plus à la main
        for (QDoubleSpinBox *s : {m_xMinus, m_xPlus, m_yMinus, m_yPlus, m_zMinus, m_zPlus})
            if (s) s->setEnabled(!v);
        if (m_lblVerrouBrut) m_lblVerrouBrut->setVisible(v);
    });
    mainLay->addWidget(m_tabs);
}

QJsonObject BlkFormWidget::modele3D() const { return m_modele ? m_modele->donnees() : QJsonObject(); }
void BlkFormWidget::setModele3D(const QJsonObject &d)
{
    if (!m_modele) return;
    m_modele->charger(d);
    for (QDoubleSpinBox *s : {m_xMinus, m_xPlus, m_yMinus, m_yPlus, m_zMinus, m_zPlus})
        if (s) s->setEnabled(!m_modele->verrouille());
    if (m_lblVerrouBrut) m_lblVerrouBrut->setVisible(m_modele->verrouille());
}

QWidget* BlkFormWidget::buildDimensionsTab()
{
    auto *page = new QWidget;
    auto *mainLay = new QVBoxLayout(page);
    mainLay->setContentsMargins(40, 32, 40, 32); mainLay->setSpacing(24);

    // ── Titre ─────────────────────────────────────────────────
    auto *title = new QLabel("DÉFINITION DU BRUT");
    title->setStyleSheet(
        "color:#303030;font-size:12pt;font-weight:bold;letter-spacing:2px;");
    mainLay->addWidget(title);

    auto *sub = new QLabel("Dimensions du brut et origine pièce (X0 Y0 Z0).");
    sub->setStyleSheet("color:#606060;font-size:10pt;");
    mainLay->addWidget(sub);

    auto *sep = new QFrame; sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("QFrame{background:#A0A0A0;}"); sep->setFixedHeight(2);
    mainLay->addWidget(sep);

    // Origine 3D figée : on dit POURQUOI les cotes ne se tapent plus
    m_lblVerrouBrut = new QLabel(QString::fromUtf8(
        "🔒  Brut figé par le modèle 3D (origine figée) : ces cotes ne se tapent plus ici.\n"
        "Pour les changer : onglet « Modèle 3D » → « Débloquer », puis refiger."));
    m_lblVerrouBrut->setStyleSheet("color:#8A5A00;background:#FFF4D6;border:1px solid #E0B040;"
                                   "border-radius:4px;padding:6px 10px;font-size:10pt;font-weight:bold;");
    m_lblVerrouBrut->setVisible(false);
    mainLay->addWidget(m_lblVerrouBrut);

    // ── Entêtes colonnes ──────────────────────────────────────
    auto *grid = new QGridLayout; grid->setSpacing(18);
    grid->setColumnStretch(2, 1); grid->setColumnStretch(4, 1);

    auto makeColHdr = [](const QString &t){
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#505050;font-size:10pt;"
                         "font-weight:bold;letter-spacing:1px;");
        l->setAlignment(Qt::AlignCenter); return l;
    };
    grid->addWidget(makeColHdr("AXE"),           0, 0);
    grid->addWidget(makeColHdr("−  valeur min"), 0, 1, 1, 2);
    grid->addWidget(makeColHdr("+  valeur max"), 0, 3, 1, 2);

    // ── Spinboxes ─────────────────────────────────────────────
    m_xMinus = makeDro( -5.0,-9999.999,9999.999); m_xPlus = makeDro(200.0,-9999.999,9999.999);
    m_yMinus = makeDro( -5.0,-9999.999,9999.999); m_yPlus = makeDro(150.0,-9999.999,9999.999);
    m_zMinus = makeDro(-50.0,-9999.999,9999.999); m_zPlus = makeDro(  0.0,-9999.999,9999.999);

    auto connectPrefix = [this](QDoubleSpinBox *sb){
        connect(sb, qOverload<double>(&QDoubleSpinBox::valueChanged),
                this, [this,sb](double){ updatePlusPrefix(sb); emit dataChanged(); });
        updatePlusPrefix(sb);
    };
    connectPrefix(m_xPlus); connectPrefix(m_yPlus); connectPrefix(m_zPlus);
    for (QDoubleSpinBox *sb : {m_xMinus, m_yMinus, m_zMinus})
        connect(sb, qOverload<double>(&QDoubleSpinBox::valueChanged),
                this, [this](double){ emit dataChanged(); });

    // ── Signes − et + (gros et colorés) ──────────────────────
    auto makeSign = [](const QString &t, bool isPlus){
        auto *l = new QLabel(t);
        QString col = isPlus ? "#2E9A2E" : "#CC3333";
        l->setStyleSheet(QString(
                             "color:%1; font-size:26pt; font-weight:900;").arg(col));
        l->setAlignment(Qt::AlignCenter); l->setFixedWidth(32);
        return l;
    };

    grid->addWidget(makeAxisLabel("X"), 1, 0);
    grid->addWidget(makeSign("−", false), 1, 1);
    grid->addWidget(m_xMinus, 1, 2);
    grid->addWidget(makeSign("+", true), 1, 3);
    grid->addWidget(m_xPlus, 1, 4);

    grid->addWidget(makeAxisLabel("Y"), 2, 0);
    grid->addWidget(makeSign("−", false), 2, 1);
    grid->addWidget(m_yMinus, 2, 2);
    grid->addWidget(makeSign("+", true), 2, 3);
    grid->addWidget(m_yPlus, 2, 4);

    grid->addWidget(makeAxisLabel("Z"), 3, 0);
    grid->addWidget(makeSign("−", false), 3, 1);
    grid->addWidget(m_zMinus, 3, 2);
    grid->addWidget(makeSign("+", true), 3, 3);
    grid->addWidget(m_zPlus, 3, 4);

    // I sur la valeur max : on tape la dimension du brut depuis le min
    // (comme le point MAX du BLK FORM de la TNC, absolu ou incrémental)
    for (int k = 0; k < 3; ++k) {
        m_incPlus[k] = boutonI(QString::fromUtf8("I : la valeur max est la dimension du brut\n(comptée depuis la valeur min)"));
        grid->addWidget(m_incPlus[k], k + 1, 5);
        connect(m_incPlus[k], &QPushButton::toggled, this, [this, k](bool on){
            // Bascule de l'affichage : absolu <-> dimension, même brut
            QDoubleSpinBox *mx = spPlus(k), *mn = spMinus(k);
            const QSignalBlocker bl(mx);
            mx->setValue(on ? mx->value() - mn->value() : mn->value() + mx->value());
            updatePlusPrefix(mx);
            emit dataChanged();
        });
    }

    mainLay->addLayout(grid);

    // ── Matière de la pièce (30/12/2026) : propose les données de coupe
    //    (softkey « Données de coupe » sur S et F dans les blocs)
    {
        auto *row = new QHBoxLayout;
        auto *lbl = new QLabel(QString::fromUtf8("Matière de la pièce"));
        lbl->setStyleSheet("color:#303030;font-size:11pt;font-weight:bold;");
        m_cbMatiere = new QComboBox;
        m_cbMatiere->setMinimumWidth(320);
        m_cbMatiere->setStyleSheet("font-size:11pt;padding:4px;");
        m_cbMatiere->addItem(QString::fromUtf8("— non renseignée —"), QString());
        QString groupe;
        for (const auto &m : DonneesCoupe::matieresPiece()) {
            if (m.groupe != groupe) {
                groupe = m.groupe;
                m_cbMatiere->addItem(QString::fromUtf8("── %1 ──").arg(DonneesCoupe::nomGroupe(groupe)));
                if (auto *mod = qobject_cast<QStandardItemModel*>(m_cbMatiere->model()))
                    if (auto *it = mod->item(m_cbMatiere->count() - 1)) it->setEnabled(false);
            }
            m_cbMatiere->addItem(trf(m.nom), m.code);
        }
        connect(m_cbMatiere, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){
            DonneesCoupe::setMatierePieceCourante(matierePiece());
            emit dataChanged();
        });
        row->addWidget(lbl);
        row->addSpacing(12);
        row->addWidget(m_cbMatiere);
        row->addStretch(1);
        mainLay->addLayout(row);
    }

    // ── Note explicative ──────────────────────────────────────
    auto *noteBox = new QFrame;
    noteBox->setStyleSheet(
        "QFrame{background:rgba(86,212,78,0.12);"
        "border:1px solid rgba(86,212,78,0.4);border-radius:6px;}");
    auto *noteLay = new QHBoxLayout(noteBox); noteLay->setContentsMargins(18, 14, 18, 14);
    auto *noteText = new QLabel(
        "ℹ  L\'origine pièce X0 Y0 Z0 correspond à X−=0, Y−=0, Z+=0.\n"
        "    Valeurs négatives = dans la matière (Z−), positives = au-dessus (Z+).");
    noteText->setStyleSheet("color:#2A6B2A;font-size:10pt;border:none;background:transparent;");
    noteText->setWordWrap(true);
    noteLay->addWidget(noteText);
    mainLay->addWidget(noteBox);

    mainLay->addStretch();

    for (QDoubleSpinBox *sb : {m_xMinus,m_xPlus,m_yMinus,m_yPlus,m_zMinus,m_zPlus})
        sb->installEventFilter(this);

    return page;
}

QWidget* BlkFormWidget::buildParamsTab()
{
    auto *page = new QWidget;
    auto *mainLay = new QVBoxLayout(page);
    mainLay->setContentsMargins(40, 32, 40, 32); mainLay->setSpacing(20);

    auto *title = new QLabel("PARAMÈTRES GÉNÉRAUX");
    title->setStyleSheet(
        "color:#303030;font-size:12pt;font-weight:bold;letter-spacing:2px;");
    mainLay->addWidget(title);

    auto *sub = new QLabel("Ces valeurs sont héritées par défaut par tous les blocs qui suivent.\n"
                           "Un bloc peut redéfinir sa propre valeur localement (badge rouge).");
    sub->setStyleSheet("color:#606060;font-size:10pt;");
    mainLay->addWidget(sub);

    auto *sep = new QFrame; sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("QFrame{background:#A0A0A0;}"); sep->setFixedHeight(2);
    mainLay->addWidget(sep);

    // ── Style commun spinboxes ────────────────────────────────
    auto styleSpin = [](QDoubleSpinBox *sb){
        sb->setRange(-9999.999, 9999.999);
        sb->setDecimals(3);
        sb->setSingleStep(0.5);
        sb->setAlignment(Qt::AlignRight);
        sb->setMinimumWidth(160);
        sb->setFixedHeight(48);
        sb->setStyleSheet(
            "QDoubleSpinBox{background:#FFFFFF;color:#0000FF;"
            "  border:2px solid #A0A0A0;border-radius:6px;padding:6px 12px;"
            "  font-family:\"IBM Plex Mono\",\"Consolas\",monospace;"
            "  font-size:15pt;font-weight:700;}"
            "QDoubleSpinBox:focus{border:2px solid #00AA00;background:#F4FFF0;}");
    };

    auto makeLabel = [](const QString &t){
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#303030;font-size:11pt;font-weight:600;");
        return l;
    };

    auto makeBadgeG = [](const QString &tip){
        auto *b = new QLabel("G");
        b->setToolTip(tip);
        b->setFixedSize(26, 26);
        b->setAlignment(Qt::AlignCenter);
        b->setStyleSheet(
            "QLabel{background:#00AA00;color:#FFFFFF;"
            "  font-weight:bold;font-size:12pt;"
            "  border-radius:13px;}");
        return b;
    };

    auto *grid = new QGridLayout; grid->setSpacing(18);
    grid->setColumnStretch(1,1);

    // ══════════════════════════════════════════════════════════
    //  Ligne 1 : Numéro d\'origine (avec case à cocher)
    //  Si décochée → pas de G54-G59 écrit dans le G-code
    // ══════════════════════════════════════════════════════════
    m_chkDefineOrigin = new QCheckBox("Définir");
    m_chkDefineOrigin->setChecked(false);
    m_chkDefineOrigin->setStyleSheet(
        "QCheckBox{color:#303030;font-size:11pt;font-weight:600;padding-right:8px;}"
        "QCheckBox::indicator{width:22px;height:22px;}"
        "QCheckBox::indicator:unchecked{background:#FFFFFF;"
        "  border:2px solid #808080;border-radius:4px;}"
        "QCheckBox::indicator:checked{background:#00AA00;"
        "  border:2px solid #00AA00;border-radius:4px;}");

    m_cbOrigine = new QComboBox;
    m_cbOrigine->addItems({"G54", "G55", "G56", "G57", "G58", "G59"});
    m_cbOrigine->setEnabled(false);  // désactivé tant que case non cochée
    m_cbOrigine->setFixedHeight(40);
    m_cbOrigine->setMinimumWidth(100);
    m_cbOrigine->setStyleSheet(
        "QComboBox{background:#FFFFFF;color:#0000FF;"
        "  border:2px solid #A0A0A0;border-radius:6px;padding:4px 12px;"
        "  font-family:\"IBM Plex Mono\",\"Consolas\",monospace;"
        "  font-size:13pt;font-weight:700;}"
        "QComboBox:disabled{background:#E8E8E8;color:#A0A0A0;border:2px solid #C0C0C0;}"
        "QComboBox:focus{border:2px solid #00AA00;}"
        "QComboBox::drop-down{width:24px;}");
    connect(m_cbOrigine, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int){ emit dataChanged(); });

    connect(m_chkDefineOrigin, &QCheckBox::toggled, this, [this](bool on){
        m_cbOrigine->setEnabled(on);
        emit dataChanged();
    });

    auto *hOrig = new QHBoxLayout;
    hOrig->setContentsMargins(0,0,0,0); hOrig->setSpacing(16);
    hOrig->addWidget(m_chkDefineOrigin);
    hOrig->addWidget(m_cbOrigine);
    hOrig->addStretch();

    grid->addWidget(makeLabel("Numéro d\'origine"), 0, 0);
    grid->addLayout(hOrig,                           0, 1);
    grid->addWidget(makeBadgeG("Hérité par tous les blocs\nDécocher = ne pas écrire G54-G59 dans le G-code"), 0, 2);

    // ══════════════════════════════════════════════════════════
    //  Ligne 2 : Z saut de bride
    // ══════════════════════════════════════════════════════════
    m_spZSautBride = new QDoubleSpinBox; styleSpin(m_spZSautBride);
    m_spZSautBride->setValue(50.0);
    m_spZSautBride->setSuffix(" mm");
    connect(m_spZSautBride, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });

    m_iSautBride = boutonI(QString::fromUtf8("I : saut de bride au-dessus du Z départ de chaque bloc\n(sinon : cote Z absolue)"));
    connect(m_iSautBride, &QPushButton::toggled, this, [this](bool on){
        if (on && m_mSautBride) { const QSignalBlocker b(m_mSautBride); m_mSautBride->setChecked(false); }
        if (m_spZSautBride) m_spZSautBride->setEnabled(!zSautBrideMachine());
        emit dataChanged(); });
    // M : saut de bride en Z max machine (G53 Z0), pour une course Z courte :
    // la cote tapée est ignorée, l'outil monte en haut de la course.
    m_mSautBride = boutonI(QString::fromUtf8("M : saut de bride en Z max machine (G53 Z0)\n"
                                             "en haut de la course Z, quelle que soit l'origine pièce"));
    m_mSautBride->setText("M");
    connect(m_mSautBride, &QPushButton::toggled, this, [this](bool on){
        if (on && m_iSautBride) { const QSignalBlocker b(m_iSautBride); m_iSautBride->setChecked(false); }
        if (m_spZSautBride) m_spZSautBride->setEnabled(!on);
        emit dataChanged(); });
    auto *sbWrap = new QWidget;
    auto *sbLay  = new QHBoxLayout(sbWrap); sbLay->setContentsMargins(0,0,0,0); sbLay->setSpacing(8);
    sbLay->addWidget(m_spZSautBride, 1); sbLay->addWidget(m_iSautBride); sbLay->addWidget(m_mSautBride);
    grid->addWidget(makeLabel("Z saut de bride"), 1, 0);
    grid->addWidget(sbWrap,                       1, 1);
    grid->addWidget(makeBadgeG("Z haut pour déplacements sécurisés au-dessus des brides"), 1, 2);

    // ══════════════════════════════════════════════════════════
    //  Ligne 3 : Z liaison (nouveau)
    // ══════════════════════════════════════════════════════════
    m_spZLiaison = new QDoubleSpinBox; styleSpin(m_spZLiaison);
    m_spZLiaison->setValue(5.0);
    m_spZLiaison->setSuffix(" mm");
    connect(m_spZLiaison, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });

    grid->addWidget(makeLabel("Z liaison"), 2, 0);
    grid->addWidget(m_spZLiaison,           2, 1);
    grid->addWidget(makeBadgeG("Z intermédiaire entre usinages sans obstacle\n(plus bas que saut de bride → plus rapide)"), 2, 2);

    // ══════════════════════════════════════════════════════════
    //  Ligne 4 : Z approche
    // ══════════════════════════════════════════════════════════
    m_spZApproche = new QDoubleSpinBox; styleSpin(m_spZApproche);
    m_spZApproche->setValue(2.0);
    m_spZApproche->setSuffix(" mm");
    connect(m_spZApproche, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });

    grid->addWidget(makeLabel("Z approche"), 3, 0);
    grid->addWidget(m_spZApproche,           3, 1);
    grid->addWidget(makeBadgeG("Z juste au-dessus de la matière avant plongée"), 3, 2);

    // ══════════════════════════════════════════════════════════
    //  Ligne 5 : Avance de liaison
    // ══════════════════════════════════════════════════════════
    m_spAvanceLiaison = new QDoubleSpinBox; styleSpin(m_spAvanceLiaison);
    m_spAvanceLiaison->setRange(0.0, 99999.0);
    m_spAvanceLiaison->setDecimals(0);
    m_spAvanceLiaison->setValue(0.0);
    m_spAvanceLiaison->setSuffix(" mm/min");
    m_spAvanceLiaison->setSpecialValueText("G0 (rapide)");
    connect(m_spAvanceLiaison, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });

    grid->addWidget(makeLabel("Avance de liaison"), 4, 0);
    grid->addWidget(m_spAvanceLiaison,              4, 1);
    grid->addWidget(makeBadgeG("Vitesse pour les déplacements entre usinages\n(0 = G0 rapide)"), 4, 2);

    // ══════════════════════════════════════════════════════════
    //  Ligne 6 : Retour Z début/fin de programme — M25 ou G28
    //  M25 = M-fonction Centroid, force un retour Z au point de
    //  référence machine AVANT tout — perturbe l'affichage du
    //  chemin outil dans le viewer CNC12 (le cône apparaît hors
    //  du bloc matière). G28 = même mouvement mais en G-code
    //  standard (comme le post-processeur Fusion 360/Centroid,
    //  option "Safe Retracts: G28") — correctement interprété
    //  par le viewer.
    // ══════════════════════════════════════════════════════════
    m_rbM25Origine = new QRadioButton("M25 (origine machine)");
    m_rbM25Parking = new QRadioButton("G28 (point de référence)");
    const QString rbStyle =
        "QRadioButton{color:#303030;font-size:10pt;font-weight:600;}"
        "QRadioButton::indicator{width:20px;height:20px;}"
        "QRadioButton::indicator:unchecked{background:#FFFFFF;"
        "  border:2px solid #808080;border-radius:10px;}"
        "QRadioButton::indicator:checked{background:#00AA00;"
        "  border:2px solid #00AA00;border-radius:10px;}";
    m_rbM25Origine->setStyleSheet(rbStyle);
    m_rbM25Parking->setStyleSheet(rbStyle);
    m_rbM25Origine->setChecked(true);
    auto *bgM25 = new QButtonGroup(this);
    bgM25->addButton(m_rbM25Origine, 0);
    bgM25->addButton(m_rbM25Parking, 1);
    connect(m_rbM25Origine, &QRadioButton::toggled, this, [this](bool){ emit dataChanged(); });
    connect(m_rbM25Parking, &QRadioButton::toggled, this, [this](bool){ emit dataChanged(); });

    auto *hM25 = new QHBoxLayout;
    hM25->setContentsMargins(0,0,0,0); hM25->setSpacing(16);
    hM25->addWidget(m_rbM25Origine);
    hM25->addWidget(m_rbM25Parking);
    hM25->addStretch();

    // ══════════════════════════════════════════════════════════
    //  Ligne 7 : plateau martyr — un usinage qui atteint le dessous du
    //  brut descend de cette valeur de plus : la matière disparaît
    //  (pas de peau au fond), la fraise entre un peu dans le martyr.
    // ══════════════════════════════════════════════════════════
    m_spMartyr = new QDoubleSpinBox; styleSpin(m_spMartyr);
    m_spMartyr->setRange(0.0, 100.0);
    m_spMartyr->setDecimals(2);
    m_spMartyr->setSingleStep(0.1);
    m_spMartyr->setValue(0.3);
    m_spMartyr->setSuffix(" mm");
    connect(m_spMartyr, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });
    // 01/01/2027 (Jb) : le logiciel ne décide pas à la place de l'utilisateur.
    // Par défaut les profondeurs partent telles que programmées ; la limite
    // sous le brut est un choix. Le martyr peut être dessiné en simulation.
    m_cbProfLimite = new QCheckBox(TRF("Limiter les profondeurs au dessous du brut +"));
    m_cbProfLimite->setStyleSheet("QCheckBox{color:#303030;font-size:11pt;}");
    connect(m_cbProfLimite, &QCheckBox::toggled, this, [this](bool on){
        if (m_spMartyr) m_spMartyr->setEnabled(on);
        emit dataChanged();
    });
    m_spMartyr->setEnabled(false);
    auto *hLim = new QHBoxLayout; hLim->setContentsMargins(0,0,0,0); hLim->setSpacing(8);
    hLim->addWidget(m_cbProfLimite); hLim->addWidget(m_spMartyr); hLim->addStretch();
    grid->addWidget(makeLabel("Plateau martyr"), 6, 0);
    grid->addLayout(hLim,                        6, 1);
    grid->addWidget(makeBadgeG("Décoché : la profondeur tapée part telle quelle.\n"
                               "Coché : un usinage qui traverse le brut est ramené au dessous\n"
                               "du brut + cette valeur (0 = pile au dessous du brut)."), 6, 2);

    m_cbMartyrVoir = new QCheckBox(TRF("Afficher le martyr dans la simulation, épaisseur"));
    m_cbMartyrVoir->setStyleSheet("QCheckBox{color:#303030;font-size:11pt;}");
    m_spMartyrEp = new QDoubleSpinBox; styleSpin(m_spMartyrEp);
    m_spMartyrEp->setRange(0.1, 500.0);
    m_spMartyrEp->setDecimals(2);
    m_spMartyrEp->setValue(10.0);
    m_spMartyrEp->setSuffix(" mm");
    m_spMartyrEp->setEnabled(false);
    connect(m_cbMartyrVoir, &QCheckBox::toggled, this, [this](bool on){
        m_spMartyrEp->setEnabled(on);
        if (m_cbMartyrCourses) m_cbMartyrCourses->setEnabled(on);
        for (QDoubleSpinBox *sp : m_spMartyrPos) if (sp) sp->setEnabled(on && !m_cbMartyrCourses->isChecked());
        emit dataChanged(); });
    connect(m_spMartyrEp, qOverload<double>(&QDoubleSpinBox::valueChanged),
            this, [this](double){ emit dataChanged(); });
    auto *hVoir = new QHBoxLayout; hVoir->setContentsMargins(0,0,0,0); hVoir->setSpacing(8);
    hVoir->addWidget(m_cbMartyrVoir); hVoir->addWidget(m_spMartyrEp); hVoir->addStretch();
    grid->addWidget(makeLabel("Martyr (simulation)"), 7, 0);
    grid->addLayout(hVoir,                            7, 1);
    grid->addWidget(makeBadgeG("Plaque dessinée sous le brut : on voit l'outil entrer dedans.\n"
                               "Alerte si l'outil la traverse (il irait dans la table)."), 7, 2);

    // Place du martyr sur la table (repère machine)
    auto petitSpin = [](double mini, double maxi, double val, bool signe = false) {
        QDoubleSpinBox *sp = signe ? new SpinSigne : new QDoubleSpinBox;
        sp->setRange(mini, maxi); sp->setDecimals(2); sp->setValue(val); sp->setSuffix(" mm");
        sp->setMinimumWidth(110);
        sp->setStyleSheet("QDoubleSpinBox{background:#FFFFFF;color:#0000FF;border:2px solid #A0A0A0;"
                          "border-radius:6px;padding:3px 6px;font-size:11pt;font-weight:700;}");
        return sp;
    };
    m_cbMartyrCourses = new QCheckBox(TRF("Remplir toute la zone de travail de CNC12"));
    m_cbMartyrCourses->setStyleSheet("QCheckBox{color:#303030;font-size:11pt;}");
    m_spMartyrPos[0] = petitSpin(-5000, 5000, 0, true);    // signe toujours affiché
    m_spMartyrPos[1] = petitSpin(-5000, 5000, 0, true);
    m_spMartyrPos[2] = petitSpin(-10000, 10000, 600, true);    // dimensions signées depuis le coin
    m_spMartyrPos[3] = petitSpin(-10000, 10000, -400, true);
    auto *gPos = new QGridLayout; gPos->setContentsMargins(0,0,0,0); gPos->setHorizontalSpacing(8); gPos->setVerticalSpacing(4);
    auto lblP = [](const QString &t){ auto *l = new QLabel(t); l->setStyleSheet("color:#303030;font-size:10pt;"); return l; };
    gPos->addWidget(m_cbMartyrCourses, 0, 0, 1, 4);
    gPos->addWidget(lblP(TRF("Coin du martyr X")), 1, 0); gPos->addWidget(m_spMartyrPos[0], 1, 1);
    gPos->addWidget(lblP(TRF("Y")), 1, 2);                   gPos->addWidget(m_spMartyrPos[1], 1, 3);
    gPos->addWidget(lblP(TRF("Dimension X (+/−)")), 2, 0);          gPos->addWidget(m_spMartyrPos[2], 2, 1);
    gPos->addWidget(lblP(TRF("Dimension Y (+/−)")), 2, 2);           gPos->addWidget(m_spMartyrPos[3], 2, 3);
    gPos->setColumnStretch(4, 1);
    auto majPos = [this]{
        const bool on = m_cbMartyrVoir->isChecked();
        m_cbMartyrCourses->setEnabled(on);
        for (QDoubleSpinBox *sp : m_spMartyrPos) sp->setEnabled(on && !m_cbMartyrCourses->isChecked());
    };
    connect(m_cbMartyrCourses, &QCheckBox::toggled, this, [this, majPos](bool){ majPos(); emit dataChanged(); });
    for (QDoubleSpinBox *sp : m_spMartyrPos)
        connect(sp, qOverload<double>(&QDoubleSpinBox::valueChanged), this, [this](double){ emit dataChanged(); });
    majPos();
    grid->addWidget(makeLabel("Place du martyr"), 8, 0);
    grid->addLayout(gPos,                         8, 1);
    grid->addWidget(makeBadgeG("Un coin du martyr depuis l'origine machine (G53), puis ses\n"
                               "dimensions avec leur sens : + ou − en X, + ou − en Y depuis ce coin.\n"
                               "Exemple : coin X+500 Y-200, dimensions X+600 Y-500.\n"
                               "Sans la machine (origine pièce inconnue), la simulation le centre sous le brut."), 8, 2);

    grid->addWidget(makeLabel("Retour Z prog."), 5, 0);
    grid->addLayout(hM25,                        5, 1);
    grid->addWidget(makeBadgeG("M25 : sécurité machine réelle, mais affichage\n"
                               "chemin outil décalé dans le viewer CNC12.\n"
                               "G28 : même mouvement, viewer correct\n"
                               "(comme Fusion 360 \"Safe Retracts: G28\")."), 5, 2);

    mainLay->addLayout(grid);
    mainLay->addStretch();

    return page;
}

bool BlkFormWidget::eventFilter(QObject *obj, QEvent *event)
{
    // ── FocusIn sur un des 6 spinboxes → signal pour highlight 3D ──
    if (event->type() == QEvent::FocusIn) {
        int face = 0;
        if      (obj == m_xMinus) face = 1;  // Xmin
        else if (obj == m_xPlus ) face = 2;  // Xmax
        else if (obj == m_yMinus) face = 3;  // Ymin
        else if (obj == m_yPlus ) face = 4;  // Ymax
        else if (obj == m_zMinus) face = 5;  // Zmin
        else if (obj == m_zPlus ) face = 6;  // Zmax
        if (face > 0) emit axisFieldFocused(face);
    }
    else if (event->type() == QEvent::FocusOut) {
        // Petit délai via signal 0 pour laisser un autre champ prendre le focus
        // avant de désactiver le highlight — sinon il clignote
        QTimer::singleShot(50, this, [this]{
            auto *w = QApplication::focusWidget();
            if (w != m_xMinus && w != m_xPlus &&
                w != m_yMinus && w != m_yPlus &&
                w != m_zMinus && w != m_zPlus)
                emit axisFieldFocused(0);
        });
    }
    if (event->type() == QEvent::KeyPress) {
        auto *widget = qobject_cast<QDoubleSpinBox*>(obj);
        if (widget && widget->property("isDroSpinBox").toBool()) {
            auto *sb = static_cast<DroSpinBox*>(widget);
            auto *ke = static_cast<QKeyEvent*>(event);
            // Point ou virgule : toujours le séparateur décimal du champ
            // (en français la virgule ; avant, le « . » était refusé et
            // -32.5 devenait -325)
            if (ke->key() == Qt::Key_Period || ke->key() == Qt::Key_Comma) {
                const QString dp = sb->locale().decimalPoint();
                QLineEdit *le = sb->le();
                const QString sel = le->selectedText(), txt = le->text();
                if (sel == txt || txt.trimmed().isEmpty() || txt.trimmed() == "+" || txt.trimmed() == "-") {
                    const QString signe = txt.trimmed().startsWith('-') && sel != txt ? QString("-") : QString();
                    le->setText(signe + "0" + dp); le->setCursorPosition(le->text().size()); return true;
                }
                QString sansSel = txt; if (!sel.isEmpty()) sansSel.remove(le->selectionStart(), sel.size());
                if (sansSel.contains(dp)) return true;          // déjà une décimale
                le->insert(dp);
                return true;
            }
        }
    }
    return QWidget::eventFilter(obj, event);
}

void BlkFormWidget::updatePlusPrefix(QDoubleSpinBox *sb)
{
    // (pas de lettre « I » dans le champ : elle gênait la sélection à la saisie,
    //  le bouton I orange suffit)
    QString p = (sb->value()>0.0) ? "+" : " ";
    if(sb->prefix()!=p) sb->setPrefix(p);
}

QDoubleSpinBox* BlkFormWidget::spPlus(int k)  const { return k == 0 ? m_xPlus  : k == 1 ? m_yPlus  : m_zPlus; }
QDoubleSpinBox* BlkFormWidget::spMinus(int k) const { return k == 0 ? m_xMinus : k == 1 ? m_yMinus : m_zMinus; }
bool BlkFormWidget::incPlus(int k) const { return k >= 0 && k < 3 && m_incPlus[k] && m_incPlus[k]->isChecked(); }
void BlkFormWidget::setIncPlus(int k, bool inc)
{
    if (k < 0 || k > 2 || !m_incPlus[k]) return;
    const double abs = spPlus(k)->value() + (incPlus(k) ? spMinus(k)->value() : 0.0);
    { const QSignalBlocker b(m_incPlus[k]); m_incPlus[k]->setChecked(inc); }
    const QSignalBlocker b2(spPlus(k));
    spPlus(k)->setValue(inc ? abs - spMinus(k)->value() : abs);
    updatePlusPrefix(spPlus(k));
}
bool BlkFormWidget::zSautBrideInc() const { return m_iSautBride && m_iSautBride->isChecked(); }
void BlkFormWidget::setZSautBrideInc(bool inc)
{ if (m_iSautBride) { const QSignalBlocker b(m_iSautBride); m_iSautBride->setChecked(inc); } }
bool BlkFormWidget::zSautBrideMachine() const { return m_mSautBride && m_mSautBride->isChecked(); }
void BlkFormWidget::setZSautBrideMachine(bool m)
{
    if (m_mSautBride) { const QSignalBlocker b(m_mSautBride); m_mSautBride->setChecked(m); }
    if (m_spZSautBride) m_spZSautBride->setEnabled(!m);
}

// ── Accesseurs Dimensions (valeurs absolues, même si saisies en I) ──
double BlkFormWidget::xMinus() const { return m_xMinus->value(); }
double BlkFormWidget::xPlus()  const { return m_xPlus->value() + (incPlus(0) ? m_xMinus->value() : 0.0); }
double BlkFormWidget::yMinus() const { return m_yMinus->value(); }
double BlkFormWidget::yPlus()  const { return m_yPlus->value() + (incPlus(1) ? m_yMinus->value() : 0.0); }
double BlkFormWidget::zMinus() const { return m_zMinus->value(); }
double BlkFormWidget::zPlus()  const { return m_zPlus->value() + (incPlus(2) ? m_zMinus->value() : 0.0); }

void BlkFormWidget::setValues(double xm,double xp,double ym,double yp,double zm,double zp)
{
    // valeurs absolues : affichées en dimension si le I est actif
    m_xMinus->setValue(xm); m_yMinus->setValue(ym); m_zMinus->setValue(zm);
    m_xPlus->setValue(incPlus(0) ? xp - xm : xp);
    m_yPlus->setValue(incPlus(1) ? yp - ym : yp);
    m_zPlus->setValue(incPlus(2) ? zp - zm : zp);
}

// ── Accesseurs Paramètres Généraux ────────────────────────────
bool   BlkFormWidget::origineDefinie() const { return m_chkDefineOrigin && m_chkDefineOrigin->isChecked(); }
int    BlkFormWidget::origine()       const { return m_cbOrigine       ? m_cbOrigine->currentIndex() : 0; }
double BlkFormWidget::zSautBride()    const { return m_spZSautBride    ? m_spZSautBride->value()     : 50.0; }
double BlkFormWidget::zLiaison()      const { return m_spZLiaison      ? m_spZLiaison->value()       : 5.0; }
double BlkFormWidget::zApproche()     const { return m_spZApproche     ? m_spZApproche->value()      : 2.0; }
QString BlkFormWidget::matierePiece() const { return m_cbMatiere ? m_cbMatiere->currentData().toString() : QString(); }
void BlkFormWidget::setMatierePiece(const QString &code)
{
    if (!m_cbMatiere) return;
    const QSignalBlocker b(m_cbMatiere);
    const int i = m_cbMatiere->findData(code);
    m_cbMatiere->setCurrentIndex(i >= 0 ? i : 0);
    DonneesCoupe::setMatierePieceCourante(code);
}
double BlkFormWidget::martyr()        const { return m_spMartyr        ? m_spMartyr->value()         : 0.3; }
void   BlkFormWidget::setMartyr(double v)   { if (m_spMartyr) m_spMartyr->setValue(v); }
QString BlkFormWidget::martyrMode() const    { return (m_cbProfLimite && m_cbProfLimite->isChecked()) ? "limite" : "programme"; }
void   BlkFormWidget::setMartyrMode(const QString &m) {
    if (!m_cbProfLimite) return;
    m_cbProfLimite->setChecked(m == "limite");
    if (m_spMartyr) m_spMartyr->setEnabled(m == "limite");
}
bool   BlkFormWidget::martyrVoir() const     { return m_cbMartyrVoir && m_cbMartyrVoir->isChecked(); }
void   BlkFormWidget::setMartyrVoir(bool v)  { if (m_cbMartyrVoir) { m_cbMartyrVoir->setChecked(v); m_spMartyrEp->setEnabled(v); } }
double BlkFormWidget::martyrEp() const       { return m_spMartyrEp ? m_spMartyrEp->value() : 10.0; }
void   BlkFormWidget::setMartyrEp(double v)  { if (m_spMartyrEp) m_spMartyrEp->setValue(v); }
bool   BlkFormWidget::martyrCourses() const  { return m_cbMartyrCourses && m_cbMartyrCourses->isChecked(); }
void   BlkFormWidget::setMartyrCourses(bool v) {
    if (!m_cbMartyrCourses) return;
    m_cbMartyrCourses->setChecked(v);
    for (QDoubleSpinBox *sp : m_spMartyrPos) sp->setEnabled(martyrVoir() && !v);
}
double BlkFormWidget::martyrPos(int k) const { return (k >= 0 && k < 4 && m_spMartyrPos[k]) ? m_spMartyrPos[k]->value() : 0.0; }
void   BlkFormWidget::setMartyrPos(int k, double v) { if (k >= 0 && k < 4 && m_spMartyrPos[k]) m_spMartyrPos[k]->setValue(v); }
double BlkFormWidget::avanceLiaison() const { return m_spAvanceLiaison ? m_spAvanceLiaison->value()  : 0.0; }
bool   BlkFormWidget::m25RetourOrigine() const { return m_rbM25Origine ? m_rbM25Origine->isChecked() : true; }

void BlkFormWidget::setParamsGlobaux(bool origineDefinie, int origine,
                                     double zSautBride, double zLiaison,
                                     double zApproche,  double avanceLiaison,
                                     bool   m25RetourOrigine)
{
    if (m_chkDefineOrigin) m_chkDefineOrigin->setChecked(origineDefinie);
    if (m_cbOrigine)       m_cbOrigine->setCurrentIndex(qBound(0, origine, 5));
    if (m_cbOrigine)       m_cbOrigine->setEnabled(origineDefinie);
    if (m_spZSautBride)    m_spZSautBride->setValue(zSautBride);
    if (m_spZLiaison)      m_spZLiaison->setValue(zLiaison);
    if (m_spZApproche)     m_spZApproche->setValue(zApproche);
    if (m_spAvanceLiaison) m_spAvanceLiaison->setValue(avanceLiaison);
    if (m_rbM25Origine)    m_rbM25Origine->setChecked(m25RetourOrigine);
    if (m_rbM25Parking)    m_rbM25Parking->setChecked(!m25RetourOrigine);
}

// ═══════════════════════════════════════════════════════════════
//  ProgrammePage
// ═══════════════════════════════════════════════════════════════
ProgrammePage::ProgrammePage(QWidget *parent) : QWidget(parent)
{ setupUi(); newProgram(); }

void ProgrammePage::setupUi()
{
    CrashHandler::log("ProgrammePage::setupUi debut...");
    setStyleSheet("QWidget {background:#D6D6D6;}");
    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(0,0,0,0); lay->setSpacing(0);

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setHandleWidth(1);
    splitter->setStyleSheet("QSplitter::handle { background: rgba(0,0,0,0.14); }");

    // ── Gauche : liste blocs ─────────────────────────────────
    auto *leftPanel = new QWidget;
    m_leftPanel = leftPanel;
    leftPanel->setStyleSheet("background:#C8C8C8;border-right:1px solid #808080;");
    auto *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(0,0,0,0); leftLay->setSpacing(0);

    auto *hdr = new QLabel;
    m_lblTitre = hdr;
    hdr->setFixedHeight(36);
    hdr->setTextFormat(Qt::RichText);
    hdr->setStyleSheet("QLabel{background:#EAEAEA;color:#404040;padding-left:8px;}");
    leftLay->addWidget(hdr);
    majTitre();

    m_list = new QListWidget;
    m_list->installEventFilter(this);                 // flèche droite = entrer dans le bloc
    m_list->setStyleSheet(
        "QListWidget{background:#FFFFFF;border:none;outline:none;}"
        "QListWidget::item{"
        "  border-bottom:1px solid #D0D0D0;"
        "  border-left:3px solid transparent;"
        "  padding:10px 14px; color:#000000;"
        "  font-size:10pt;}"
        "QListWidget::item:hover{background:#EBEBEB;}"
        "QListWidget::item:selected{"
        "  background:#D6E8FF;"
        "  border-left:3px solid #0000FF; color:#0000FF;}");
    m_list->setFocusPolicy(Qt::StrongFocus);
    m_list->setIconSize(QSize(96, 59));
    leftLay->addWidget(m_list, 1);
    connect(m_list, &QListWidget::currentRowChanged, this, &ProgrammePage::onBlockSelected);
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *it){
        basculerChapitre(m_list->row(it));
    });
    connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem*){
        if (m_selectionMode) QTimer::singleShot(0, this, [this]{ updateSelectionHighlight(); });
    });

    // (Le cadre d'aide m_helpFrame est maintenant dans la 3ème colonne)

    // ── Droite : BlkFormWidget ou UnitEditor ─────────────────
    m_rightStack = new QStackedWidget;
    m_blkForm = new BlkFormWidget(this);
    m_editor  = new UnitEditor(this);
    // Sauvegarde automatique du bloc BlkForm lors d\'un changement
    connect(m_blkForm, &BlkFormWidget::dataChanged,
            this, &ProgrammePage::saveCurrentBlock);
    {   // BLK FORM dans une zone qui défile (sinon 906 px de haut mini :
        // la fenêtre dépassait l'écran et sortait du plein écran)
        auto *defilBlk = new QScrollArea;
        defilBlk->setWidget(m_blkForm);
        defilBlk->setWidgetResizable(true);
        defilBlk->setFrameShape(QFrame::NoFrame);
        defilBlk->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_rightStack->addWidget(defilBlk);  // index 0
    }
    // Éditeur dans une zone qui défile : avec les grands caractères,
    // les pages les plus longues (PM poche, PM fraisage trou) ne doivent
    // pas agrandir la fenêtre au-delà de l'écran (softkeys coupées).
    {
        auto *defil = new QScrollArea;
        defil->setWidget(m_editor);
        defil->setWidgetResizable(true);
        defil->setFrameShape(QFrame::NoFrame);
        defil->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_rightStack->addWidget(defil);  // index 1
    }
    {   // Usinage 3D : sa propre page de saisie
        m_u3d = new Usinage3DEditor;
        auto *defil3d = new QScrollArea;
        defil3d->setWidget(m_u3d);
        defil3d->setWidgetResizable(true);
        defil3d->setFrameShape(QFrame::NoFrame);
        defil3d->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_rightStack->addWidget(defil3d);  // index 2
    }
    {   // Insertion d'un programme .nc
        m_insNc = new InsertNcEditor;
        auto *defilNc = new QScrollArea;
        defilNc->setWidget(m_insNc);
        defilNc->setWidgetResizable(true);
        defilNc->setFrameShape(QFrame::NoFrame);
        defilNc->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        m_rightStack->addWidget(defilNc);  // index 3
        connect(m_insNc, &InsertNcEditor::dataChanged, this, [this]{ m_saveTimer->start(); marquerModifie(); });
    }
    {   // Titre de chapitre (articulation) : un texte, aucun usinage
        auto *pg = new QWidget;
        auto *v = new QVBoxLayout(pg);
        v->setContentsMargins(24, 20, 24, 20); v->setSpacing(10);
        auto *t = new QLabel(QString::fromUtf8("TITRE DE CHAPITRE"));
        t->setStyleSheet("QLabel{font-size:13pt;font-weight:bold;color:#1E241E;}");
        v->addWidget(t);
        auto *aide = new QLabel(QString::fromUtf8(
            "Le titre regroupe les blocs qui le suivent, jusqu'au titre suivant : comme un chapitre et ses "
            "paragraphes. Double-clic sur le titre dans la liste pour replier ou déplier le chapitre.\n"
            "Dans le G-code il sort en commentaire ( == CHAPITRE : … == ) et la page Exécution "
            "l'affiche pour retrouver ou relancer tout le chapitre."));
        aide->setWordWrap(true);
        aide->setStyleSheet("QLabel{font-size:9pt;color:#555;}");
        v->addWidget(aide);
        m_editTitre = new QLineEdit;
        m_editTitre->setPlaceholderText(QString::fromUtf8("ex. USINAGE DES M12"));
        m_editTitre->setStyleSheet("QLineEdit{font-size:14pt;font-weight:bold;padding:6px 8px;}");
        v->addWidget(m_editTitre);
        v->addStretch(1);
        connect(m_editTitre, &QLineEdit::textEdited, this, [this]{ m_saveTimer->start(); marquerModifie(); });
        m_rightStack->addWidget(pg);       // index 4
    }
    m_rightStack->setCurrentIndex(0);
    // Signal UnitEditor → ouvrir l'éditeur de contour
    connect(m_editor, &UnitEditor::openContourEditor,
            this, [this](const QString &path, const QString &name){
                // Ouvrir ContourEditor dans un dialog
                auto *dlg = new QDialog(this);
                dlg->setWindowTitle(QString("Éditeur de contour — %1").arg(
                    name.isEmpty() ? "Nouveau" : name));
                dlg->resize(1200, 700);
                auto *lay = new QVBoxLayout(dlg);
                lay->setContentsMargins(0,0,0,0);
                auto *editor = new ContourEditor(dlg);
                lay->addWidget(editor);
                // Transmettre les limites BlkForm
                double xm=-100, xp=100, ym=-60, yp=60;
                for (const BlockData &bl : std::as_const(m_blocks)) {
                    if (bl.type == BlockType::BlkForm && !bl.data.isEmpty()) {
                        xm = bl.data["xMinus"].toDouble(-100);
                        xp = bl.data["xPlus"].toDouble(100);
                        ym = bl.data["yMinus"].toDouble(-60);
                        yp = bl.data["yPlus"].toDouble(60);
                        break;
                    }
                }
                editor->setWorkArea(xm, xp, ym, yp);
                if (!path.isEmpty()) {
                    editor->loadFile(path);
                }
                if (!name.isEmpty()) editor->setContourName(name);
                if (path.isEmpty() && !name.isEmpty())        // nouveau contour : déjà nommé
                    editor->setFilePath(dossierDuProgramme() + "/" + name + ".cnt");
                // Boutons OK / Annuler
                auto *btnRow = new QHBoxLayout;
                auto *btnOk  = new QPushButton("✓  Sauvegarder et fermer");
                auto *btnAnn = new QPushButton("Annuler");
                btnOk->setDefault(false);     // ne pas capturer Enter
                btnOk->setAutoDefault(false);
                btnAnn->setDefault(false);
                btnAnn->setAutoDefault(false);
                // Bloquer la touche Enter/Return au niveau du dialog
                // pour ne pas fermer le dialog depuis les champs du ContourEditor
                // Filtre clavier sur le dialog : bloquer Enter/Return
                // pour ne pas déclencher accept() depuis les champs de saisie du ContourEditor
                struct DlgFilter : public QObject {
                    bool eventFilter(QObject *o, QEvent *e) override {
                        if (e->type() == QEvent::KeyPress) {
                            auto *ke = static_cast<QKeyEvent*>(e);
                            if (ke->key()==Qt::Key_Return || ke->key()==Qt::Key_Enter)
                                return true; // bloquer
                        }
                        return QObject::eventFilter(o, e);
                    }
                };
                dlg->installEventFilter(new DlgFilter());
                btnRow->addStretch(); btnRow->addWidget(btnAnn); btnRow->addWidget(btnOk);
                lay->addLayout(btnRow);
                connect(editor, &ContourEditor::contourChanged, dlg, [dlg]{ dlg->setProperty("modifie", true); });
                connect(btnAnn, &QPushButton::clicked, dlg, [this, dlg]{
                    if (dlg->property("modifie").toBool()
                        && QMessageBox::question(this, QString::fromUtf8("Éditeur de contour"),
                               QString::fromUtf8("Le contour a été modifié.\nFermer sans sauvegarder ?"),
                               QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
                        return;
                    dlg->reject();
                });
                connect(btnOk,  &QPushButton::clicked, this, [this, editor, dlg]{
                    // Demander un nom si pas encore défini
                    QString nm = editor->contourName();
                    if (nm.isEmpty()) {
                        bool ok;
                        nm = QInputDialog::getText(this, "Nom du contour",
                                                   "Nom du contour :", QLineEdit::Normal, "Contour_1", &ok);
                        if (!ok || nm.isEmpty()) return;
                        editor->setContourName(nm);
                    }
                    // Sauvegarder là où il a été nommé (sinon dans le dossier du programme)
                    QString path = editor->filePath();
                    if (path.isEmpty() || QFileInfo(path).completeBaseName() != nm)
                        path = dossierDuProgramme() + "/" + nm + ".cnt";
                    if (editor->save(path)) {
                        m_editor->setContourFile(path, nm);
                        saveCurrentBlock();
                    }
                    dlg->accept();
                });
                dlg->setWindowState(dlg->windowState() | Qt::WindowMaximized);
                dlg->exec();
                dlg->deleteLater();
            });

    // ── Signal "Fichier .cnt existant" depuis softkey Contour ──────
    connect(m_editor, &UnitEditor::openPointFile, this, [this]{
        if (m_currentIndex < 0 || m_currentIndex >= m_blocks.size()) return;
        BlockData &b = m_blocks[m_currentIndex];

        if (estFraisageTrou(b.type)) {
            // Ouvrir un fichier .pnt existant (potentiellement plusieurs
            // motifs combinés) — réutilisable entre blocs/cycles, comme
            // les .cnt. Le générateur lit directement ce fichier au
            // moment de produire le G-code (FraisageTrouGenerator::
            // computePositions) — pas besoin de dupliquer les points ici.
            QString dir = dossierDuProgramme();
            PntFileBrowserDialog browserDlg(this);
            QString path = browserDlg.chooseExisting(dir);
            if (path.isEmpty()) return;
            PointFile pf;
            if (!pf.load(path)) {
                QMessageBox::warning(this, "Fichier de points", "Impossible de lire : " + path);
                return;
            }
            FraisageTrouData ftd = b.data.isEmpty() ? FraisageTrouData{} : fraisageTrouFromJson(b.data);
            clearDirectPositionFields(ftd);
            ftd.fichierPoints = path;
            b.data = fraisageTrouToJson(ftd);
            m_editor->loadFraisageTrou(pourEditeur(ftd));
            saveCurrentBlock();
            return;
        }

        // Perçages et poches : même fichier .pnt réutilisable entre blocs.
        // Le chemin est rangé dans le bloc (champ « Modèle de points ») et
        // le générateur lit le fichier au moment de produire le G-code.
        if (b.type != BlockType::Contour && b.type != BlockType::PocheContour) {
            QString dir = dossierDuProgramme();
            PntFileBrowserDialog browserDlg(this);
            QString path = browserDlg.chooseExisting(dir);
            if (path.isEmpty()) return;
            PointFile pf;
            if (!pf.load(path)) {
                QMessageBox::warning(this, "Fichier de points", "Impossible de lire : " + path);
                return;
            }
            m_editor->setPointFile(path);
            saveCurrentBlock();
            return;
        }
        QString dir = dossierDuProgramme();
        QString path = EazyFileDialog::ouvrir(this, "Ouvrir contour .cnt", dir, {"cnt"}, "CNT");
        if (path.isEmpty()) return;
        QString name = QFileInfo(path).baseName();
        m_editor->blockSignals(true);
        m_editor->setContourFile(path, name);
        m_editor->blockSignals(false);
        saveCurrentBlock();
        // Ouvrir le ContourEditor avec ce fichier
        QMetaObject::invokeMethod(m_editor, "openContourEditor",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, path), Q_ARG(QString, name));
    });

    // ── Signal "Nouveau .cnt" depuis softkey Contour ─────────────
    connect(m_editor, &UnitEditor::createNewPointFile, this, [this]{
        if (m_currentIndex < 0 || m_currentIndex >= m_blocks.size()) return;
        BlockData &b = m_blocks[m_currentIndex];

        if (estFraisageTrou(b.type)) {
            // Ouvre l'éditeur de fichier de points (regroupe les 5
            // modèles, entrées combinables à volonté) — c'est LUI qui
            // demande le nom et enregistre le .pnt (bouton "Enregistrer").
            QString dir = dossierDuProgramme();
            const QString chemin = demanderNouveauFichier("Nouveau fichier de points", "Points", "pnt");
            if (chemin.isEmpty()) return;      // Annulé
            PointFile vierge; vierge.filePath = chemin; vierge.name = QFileInfo(chemin).completeBaseName();
            PointFileEditorDialog dlg(this);
            dlg.setPointFile(vierge);          // nom déjà donné : plus redemandé à l'enregistrement
            if (!dlg.runAndSave(dir)) return;  // Annulé
            PointFile pf = dlg.pointFile();

            FraisageTrouData ftd = b.data.isEmpty() ? FraisageTrouData{} : fraisageTrouFromJson(b.data);
            ftd.fichierPoints = pf.filePath;
            clearDirectPositionFields(ftd);
            b.data = fraisageTrouToJson(ftd);
            m_editor->loadFraisageTrou(pourEditeur(ftd));
            saveCurrentBlock();
            return;
        }

        if (b.type != BlockType::Contour && b.type != BlockType::PocheContour) {
            // Perçages et poches : nouveau .pnt via l'éditeur de points
            QString dir = dossierDuProgramme();
            const QString chemin = demanderNouveauFichier("Nouveau fichier de points", "Points", "pnt");
            if (chemin.isEmpty()) return;
            PointFile vierge; vierge.filePath = chemin; vierge.name = QFileInfo(chemin).completeBaseName();
            PointFileEditorDialog dlg(this);
            dlg.setPointFile(vierge);
            if (!dlg.runAndSave(dir)) return;
            m_editor->setPointFile(dlg.pointFile().filePath);
            saveCurrentBlock();
            return;
        }
        // Le nom est demandé ici, une seule fois (plus redemandé à la fermeture)
        const QString path = demanderNouveauFichier("Nouveau contour", "Contour", "cnt");
        if (path.isEmpty()) return;
        const QString nm = QFileInfo(path).completeBaseName();
        m_editor->blockSignals(true);
        m_editor->setContourFile(path, nm);
        m_editor->blockSignals(false);
        saveCurrentBlock();
        QMetaObject::invokeMethod(m_editor, "openContourEditor",
                                  Qt::QueuedConnection,
                                  Q_ARG(QString, ""), Q_ARG(QString, nm));
    });

    // ── Signal "Éditer" fichier de points (.pnt) — réouvre l'éditeur
    //  multi-modèles avec le contenu existant, puis réenregistre.
    connect(m_editor, &UnitEditor::editPointFile, this, [this](const QString &path){
        if (m_currentIndex < 0 || m_currentIndex >= m_blocks.size()) return;
        BlockData &b = m_blocks[m_currentIndex];
        if (b.type == BlockType::Contour || b.type == BlockType::PocheContour || b.type == BlockType::BlkForm) return;
        if (path.trimmed().isEmpty()) return;
        if (!estFraisageTrou(b.type)) {
            // Perçages et poches : modifier le .pnt (partagé avec les
            // autres opérations qui l'utilisent)
            PointFile pf;
            if (!pf.load(path)) {
                QMessageBox::warning(this, "Fichier de points", "Impossible de lire : " + path);
                return;
            }
            PointFileEditorDialog dlg(this);
            dlg.setPointFile(pf);
            if (dlg.exec() != QDialog::Accepted) return;
            pf = dlg.pointFile();
            pf.filePath = path;
            if (!pf.save(path)) {
                QMessageBox::warning(this, "Fichier de points", "Impossible d'écrire : " + path);
                return;
            }
            m_editor->setPointFile(path);
            saveCurrentBlock();
            return;
        }

        PointFile pf;
        if (!pf.load(path)) {
            QMessageBox::warning(this, "Fichier de points", "Impossible de lire : " + path);
            return;
        }
        PointFileEditorDialog dlg(this);
        dlg.setPointFile(pf);
        if (dlg.exec() != QDialog::Accepted) return;
        pf = dlg.pointFile();
        pf.filePath = path;
        if (!pf.save(path)) {
            QMessageBox::warning(this, "Fichier de points", "Impossible d'écrire : " + path);
            return;
        }

        FraisageTrouData ftd = b.data.isEmpty() ? FraisageTrouData{} : fraisageTrouFromJson(b.data);
        ftd.fichierPoints = path;
        b.data = fraisageTrouToJson(ftd);
        clearDirectPositionFields(ftd);
        m_editor->loadFraisageTrou(pourEditeur(ftd));
        saveCurrentBlock();
    });

    // dataChanged → save mémoire immédiat (fluide, zéro disque)
    // Signal DXF/STEP/IGES → ouvrir fichier + importer dans le ContourEditor actif
    connect(m_editor, &UnitEditor::openDxfImport, this, [this]{
        // Nouveau programme pas encore enregistré : on part du dossier des programmes CNC12
        QString dir2 = m_currentPath.isEmpty() ? dossierProgrammesDefaut()
                                               : QFileInfo(m_currentPath).absolutePath();
        // 2D : DXF seulement (le STEP va dans les blocs 3D, dont le Contournage 3D)
        QString path = EazyFileDialog::ouvrir(this, "Importer un DXF", dir2,
                                              {"dxf"}, "DXF");
        if (path.isEmpty()) return;
        importCadFile(path);
    });
    // Contournage 3D : choix du contour sur le STEP du BLK FORM
    connect(m_editor, &UnitEditor::openStepContour, this, [this]{
        QJsonObject m3;
        for (const BlockData &bb : std::as_const(m_blocks))
            if (bb.type == BlockType::BlkForm) { m3 = bb.data["modele3d"].toObject(); break; }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const Contour3D::Repere rep3 = Contour3D::repere(m3);
        QApplication::restoreOverrideCursor();
        if (!rep3.ok) {
            QMessageBox::warning(this, QString::fromUtf8("Contournage 3D"),
                rep3.erreur + QString::fromUtf8("\n\nMettez d'abord le STEP en place dans le BLK FORM (onglet Modèle 3D) et figez l'origine."));
            return;
        }
        ContourData cd = m_editor->saveContour();
        QJsonObject st = cd.step;
        if (!Contour3D::choisir(this, rep3, st)) return;
        double zDep = 0, prof = 0;
        Contour3D::zParDefaut(rep3, Contour3D::depuisJson(st["pts"].toArray()), zDep, prof);
        m_editor->setStepContour(st, Unites::aff(zDep), Unites::aff(prof));
        saveCurrentBlock();
    });
    // Poche de contour : contour pris sur le modèle 3D (STEP ou STL du BLK FORM)
    connect(m_editor, &UnitEditor::openStepPoche, this, [this]{
        QJsonObject m3;
        for (const BlockData &bb : std::as_const(m_blocks))
            if (bb.type == BlockType::BlkForm) { m3 = bb.data["modele3d"].toObject(); break; }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const Contour3D::Repere rep3 = Contour3D::repere(m3);
        QApplication::restoreOverrideCursor();
        if (!rep3.ok) {
            QMessageBox::warning(this, QString::fromUtf8("Poche depuis le modèle 3D"),
                rep3.erreur + QString::fromUtf8("\n\nMettez d'abord le modèle (STEP ou STL) dans le BLK FORM (onglet Modèle 3D) et figez l'origine."));
            return;
        }
        QJsonObject st; st["ferme"] = true;
        if (!Contour3D::choisir(this, rep3, st)) return;
        if (!st["ferme"].toBool(true)) {
            QMessageBox::warning(this, QString::fromUtf8("Poche depuis le modèle 3D"),
                                 QString::fromUtf8("Une poche demande un contour fermé."));
            return;
        }
        double zDep = 0, prof = 0;
        const QVector<QVector3D> pts = Contour3D::depuisJson(st["pts"].toArray());
        Contour3D::zParDefaut(rep3, pts, zDep, prof);
        zDep = std::round(zDep * 1e4) / 1e4; prof = std::round(prof * 1e4) / 1e4;
        // le contour est rangé à côté du programme (dossier <programme>_contours)
        const int n = m_editor->pocNombre() + 1;
        QString err;
        const QString tmp = Contour3D::ecrireCnt(rep3, st, QString("poche3d_%1").arg(n), &err);
        if (tmp.isEmpty()) { QMessageBox::warning(this, QString::fromUtf8("Poche depuis le modèle 3D"), err); return; }
        const QFileInfo fp(m_currentPath.isEmpty() ? dossierProgrammesDefaut() + "/programme.enc" : m_currentPath);
        const QString dos = fp.absolutePath() + "/" + fp.completeBaseName() + "_contours";
        QDir().mkpath(dos);
        const double zBas = zDep - prof;
        QString nom = QString("Z%1_%2").arg(zBas, 0, 'f', 2).arg(n);
        nom.replace('.', ',');
        QString dest = dos + "/" + nom + ".cnt";
        for (int k = 2; QFileInfo::exists(dest); ++k) dest = dos + "/" + nom + QString("_%1.cnt").arg(k);
        QFile::copy(tmp, dest);
        PocEntry e; e.file = dest;
        e.ilot = n > 1;                                // 1er = poche, suivants = îlots (modifiable)
        if (e.ilot) { e.zDepart = Unites::aff(zDep); e.profondeur = Unites::aff(prof); }   // éditeur : unité affichée
        else        { e.zDepart = 0.0;  e.profondeur = Unites::aff(prof); }
        m_editor->pocAjouter(e);
        if (e.ilot) {   // poche ouverte (brut) sans profondeur : elle prend celle de l'îlot
            QVector<PocEntry> l = m_editor->pocListe();
            if (!l.isEmpty() && !l.first().ilot && l.first().profondeur < 1e-6) {
                l.first().profondeur = Unites::aff(prof); m_editor->pocRemplacer(l);
            }
        }
        // Poche : les autres bords plats du même Z à l'intérieur (mèches, détails
        // détachés du fond...) sont des îlots -> proposés tout de suite
        if (pts.size() > 3) {
            const float zc = pts.first().z();
            // matière au-dessus du niveau juste à l'intérieur de la boucle ? (rayon vertical sur le maillage)
            auto zMaxEn = [&](double x, double y) {
                double zm = -1e30;
                const QVector<float> &M = rep3.doc.mesh;
                for (int t = 0; t + 17 < M.size(); t += 18) {
                    const float *m = M.constData() + t;
                    const double ax = m[0], ay = m[1], bx = m[6], by = m[7], cx = m[12], cy = m[13];
                    if (x < qMin(ax, qMin(bx, cx)) || x > qMax(ax, qMax(bx, cx)) || y < qMin(ay, qMin(by, cy)) || y > qMax(ay, qMax(by, cy))) continue;
                    const double dd = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
                    if (std::fabs(dd) < 1e-14) continue;
                    const double l1 = ((by - cy) * (x - cx) + (cx - bx) * (y - cy)) / dd;
                    const double l2 = ((cy - ay) * (x - cx) + (ax - cx) * (y - cy)) / dd;
                    const double l3 = 1 - l1 - l2;
                    if (l1 < 0 || l2 < 0 || l3 < 0) continue;
                    zm = qMax(zm, l1 * m[2] + l2 * m[8] + l3 * m[14]);
                }
                return zm;
            };
            auto matiereDessus = [&](const QVector<QVector3D> &bl) {
                double a = 0;
                for (int k = 0; k + 1 < bl.size(); ++k) a += bl[k].x() * bl[k+1].y() - bl[k+1].x() * bl[k].y();
                const double sg = a > 0 ? 1.0 : -1.0;                 // intérieur à gauche si trigo
                int ok = 0, n = 0;
                for (int k = 0; k + 1 < bl.size(); k += qMax(1, (bl.size() - 1) / 6)) {
                    double dx = bl[k+1].x() - bl[k].x(), dy = bl[k+1].y() - bl[k].y(); const double L = std::hypot(dx, dy);
                    if (L < 1e-6) continue; dx /= L; dy /= L;
                    const double px = (bl[k].x() + bl[k+1].x()) / 2 - dy * 0.3 * sg, py = (bl[k].y() + bl[k+1].y()) / 2 + dx * 0.3 * sg;
                    ++n; if (zMaxEn(px, py) > zc + 0.03) ++ok;
                }
                return n > 0 && ok * 2 > n;
            };
            QPolygonF poly; for (const QVector3D &q : pts) poly << QPointF(q.x(), q.y());
            QVector<QVector<QVector3D>> boucles;
            const QVector<float> &E = rep3.doc.edges3d;
            QVector<QVector3D> cur;
            auto finir = [&]{
                if (cur.size() >= 4 && (cur.first() - cur.last()).length() < 1e-4f) boucles << cur;
                cur.clear();
            };
            for (int i = 0; i + 5 < E.size(); i += 6) {
                const QVector3D a(E[i], E[i+1], E[i+2]), b(E[i+3], E[i+4], E[i+5]);
                if (!cur.isEmpty() && (cur.last() - a).length() > 1e-5f) finir();
                if (cur.isEmpty()) cur << a;
                cur << b;
                if ((cur.first() - b).length() < 1e-5f && cur.size() > 3) finir();
            }
            finir();
            QVector<QVector<QVector3D>> ilots;
            for (const QVector<QVector3D> &bl : boucles) {
                bool memeZ = true;
                for (const QVector3D &q : bl) if (std::fabs(q.z() - zc) > 0.02f) { memeZ = false; break; }
                if (!memeZ) continue;
                // pas la boucle choisie elle-même
                bool dedans = true;
                if (!e.ilot)      // poche choisie : les îlots sont dedans ; îlot choisi : tous ceux du niveau
                    for (int k = 0; k < bl.size(); k += qMax(1, bl.size() / 8))
                        if (!poly.containsPoint(QPointF(bl[k].x(), bl[k].y()), Qt::OddEvenFill)) { dedans = false; break; }
                auto mesure = [](const QVector<QVector3D> &v, double &L, QPointF &g) {
                    L = 0; double gx = 0, gy = 0;
                    for (int k = 1; k < v.size(); ++k) L += (v[k] - v[k - 1]).length();
                    for (const QVector3D &q : v) { gx += q.x(); gy += q.y(); }
                    g = QPointF(gx / v.size(), gy / v.size());
                };
                double L1, L2; QPointF g1, g2;
                mesure(bl, L1, g1); mesure(pts, L2, g2);
                const bool estLeChoix = std::fabs(L1 - L2) < 0.01 * L2 && QLineF(g1, g2).length() < 0.5;
                if (dedans && !estLeChoix && matiereDessus(bl)) ilots << bl;
            }
            if (!ilots.isEmpty() &&
                QMessageBox::question(this, QString::fromUtf8("Poche depuis le modèle 3D"),
                    QString::fromUtf8("%1 autre(s) contour(s) au même niveau avec de la matière au-dessus\n"
                                      "(mèches, autres parties du relief...).\n\nLes ajouter comme îlots ?").arg(ilots.size()))
                    == QMessageBox::Yes) {
                int m = m_editor->pocNombre() + 1;
                for (const QVector<QVector3D> &bl : ilots) {
                    QJsonObject si; si["ferme"] = true; si["pts"] = Contour3D::versJson(bl);
                    const QString t2 = Contour3D::ecrireCnt(rep3, si, QString("ilot3d_%1").arg(m), &err);
                    if (t2.isEmpty()) continue;
                    QString d2 = dos + "/" + nom + QString("_ilot%1.cnt").arg(m);
                    QFile::remove(d2);
                    QFile::copy(t2, d2);
                    PocEntry ei; ei.file = d2; ei.ilot = true; ei.zDepart = Unites::aff(zDep); ei.profondeur = Unites::aff(prof);
                    m_editor->pocAjouter(ei);
                    ++m;
                }
            }
        }
        saveCurrentBlock();
    });
    // Contour / détourage : contour pris sur le modèle 3D, rangé en .cnt à côté du
    // programme. Z départ = fond du dernier surfaçage placé avant (dressage de face),
    // sinon le dessus du brut ; profondeur jusqu'au niveau du contour choisi.
    connect(m_editor, &UnitEditor::contour3DDemande, this, [this]{
        QJsonObject m3;
        for (const BlockData &bb : std::as_const(m_blocks))
            if (bb.type == BlockType::BlkForm) { m3 = bb.data["modele3d"].toObject(); break; }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const Contour3D::Repere rep3 = Contour3D::repere(m3);
        QApplication::restoreOverrideCursor();
        const QString titre = QString::fromUtf8("Contour depuis le modèle 3D");
        if (!rep3.ok) {
            QMessageBox::warning(this, titre,
                rep3.erreur + QString::fromUtf8("\n\nMettez d'abord le modèle (STEP ou STL) dans le BLK FORM (onglet Modèle 3D) et figez l'origine."));
            return;
        }
        QJsonObject st; st["ferme"] = true;
        if (!Contour3D::choisir(this, rep3, st)) return;
        const QVector<QVector3D> pts = Contour3D::depuisJson(st["pts"].toArray());
        double zDep = 0, prof = 0;
        Contour3D::zParDefaut(rep3, pts, zDep, prof);
        const double zBas = zDep - prof;
        // dressage de face : fond du dernier surfaçage avant ce bloc
        for (int i = 0; i < m_currentIndex && i < m_blocks.size(); ++i) {
            const BlockData &bb = m_blocks[i];
            if (bb.type != BlockType::Surfacage || bb.data.isEmpty()) continue;
            const PocheData pd = pocheFromJson(bb.data);
            double z0 = 0.0;
            switch (pd.positionMode) {
            case 0: z0 = pd.posZ; break;
            case 1: z0 = pd.ligneP2X; break;
            case 2: z0 = pd.grilleOZ; break;
            case 3: z0 = pd.cercleZ; break;
            default: break;
            }
            const double zf = z0 - std::fabs(pd.profondeur);
            if (zf > zBas + 1e-3) zDep = zf;
        }
        zDep = std::round(zDep * 1e4) / 1e4;
        prof = std::round((zDep - zBas) * 1e4) / 1e4;
        QString err;
        const QString tmp = Contour3D::ecrireCnt(rep3, st, "contour3d", &err);
        if (tmp.isEmpty()) { QMessageBox::warning(this, titre, err); return; }
        const QFileInfo fp(m_currentPath.isEmpty() ? dossierProgrammesDefaut() + "/programme.enc" : m_currentPath);
        const QString dos = fp.absolutePath() + "/" + fp.completeBaseName() + "_contours";
        QDir().mkpath(dos);
        QString nom = QString("CONT_Z%1").arg(zBas, 0, 'f', 2);
        nom.replace('.', ',');
        // même boucle déjà rangée (autre bloc) -> même fichier : le contour de
        // finition retrouve ainsi l'ébauche (pré-évidement) faite sur ce fichier
        QByteArray neuf; { QFile f(tmp); if (f.open(QIODevice::ReadOnly)) neuf = f.readAll(); }
        QString dest;
        for (const QFileInfo &fi : QDir(dos).entryInfoList({nom + "*.cnt"}, QDir::Files)) {
            QFile f(fi.absoluteFilePath());
            if (!neuf.isEmpty() && f.open(QIODevice::ReadOnly) && f.readAll() == neuf) { dest = fi.absoluteFilePath(); break; }
        }
        if (dest.isEmpty()) {
            dest = dos + "/" + nom + ".cnt";
            for (int k = 2; QFileInfo::exists(dest); ++k) dest = dos + "/" + nom + QString("_%1.cnt").arg(k);
            QFile::copy(tmp, dest);
        }
        m_editor->setContourFile(dest, QFileInfo(dest).completeBaseName());
        m_editor->setZContour(Unites::aff(zDep), Unites::aff(prof));
        saveCurrentBlock();
    });
    // Poche de contour : poche ouverte = rectangle du brut agrandi de la moitié de l'outil + 1 mm
    connect(m_editor, &UnitEditor::pocheBrutDemande, this, [this]{
        QJsonObject m3;
        for (const BlockData &bb : std::as_const(m_blocks))
            if (bb.type == BlockType::BlkForm) { m3 = bb.data["modele3d"].toObject(); break; }
        QApplication::setOverrideCursor(Qt::WaitCursor);
        const Contour3D::Repere rep3 = Contour3D::repere(m3);
        QApplication::restoreOverrideCursor();
        if (!rep3.ok) { QMessageBox::warning(this, QString::fromUtf8("Poche ouverte"), rep3.erreur); return; }
        double rOutil = 4.0;
        {
            const ContourData cd = m_editor->saveContour();
            bool okT = false; const int t = cd.toolRef.trimmed().remove('T').toInt(&okT);
            if (okT) if (const ToolData *td = ToolDatabase::instance().toolByT(t)) if (td->Routil > 0) rOutil = td->Routil;
        }
        const double m = rOutil + 1.0;
        const double x0 = rep3.bMin[0] - m, x1 = rep3.bMax[0] + m, y0 = rep3.bMin[1] - m, y1 = rep3.bMax[1] + m, z = rep3.bMax[2];
        QVector<QVector3D> pts;
        for (const QPointF &q : {QPointF(x0, y0), QPointF(x1, y0), QPointF(x1, y1), QPointF(x0, y1), QPointF(x0, y0)})
            pts << rep3.orient.versModele(QVector3D(float(q.x()), float(q.y()), float(z)));
        QJsonObject st; st["ferme"] = true; st["pts"] = Contour3D::versJson(pts);
        QString err;
        const QString tmp = Contour3D::ecrireCnt(rep3, st, "brut", &err);
        if (tmp.isEmpty()) { QMessageBox::warning(this, QString::fromUtf8("Poche ouverte"), err); return; }
        const QFileInfo fp(m_currentPath.isEmpty() ? dossierProgrammesDefaut() + "/programme.enc" : m_currentPath);
        const QString dos = fp.absolutePath() + "/" + fp.completeBaseName() + "_contours";
        QDir().mkpath(dos);
        const QString dest = dos + "/BRUT_ouvert.cnt";
        QFile::remove(dest); QFile::copy(tmp, dest);
        QVector<PocEntry> l = m_editor->pocListe();
        PocEntry e; e.file = dest; e.ilot = false; e.zDepart = 0.0; e.profondeur = 0.0;
        // la poche ouverte passe en tête (les îlots suivent)
        l.prepend(e);
        for (int i = 1; i < l.size(); ++i) l[i].ilot = true;
        double pMax = 0; for (int i = 1; i < l.size(); ++i) pMax = qMax(pMax, l[i].profondeur);
        l.first().profondeur = pMax;
        m_editor->pocRemplacer(l);
        saveCurrentBlock();
    });
    m_saveTimer = new QTimer(this);
    m_saveTimer->setSingleShot(true);
    m_saveTimer->setInterval(30);
    connect(m_saveTimer, &QTimer::timeout, this, &ProgrammePage::saveCurrentBlock);
    connect(m_editor, &UnitEditor::dataChanged,   this, [this]{ m_saveTimer->start(); marquerModifie(); });
    connect(m_u3d, &Usinage3DEditor::dataChanged, this, [this]{ m_saveTimer->start(); marquerModifie(); });
    connect(m_u3d, &Usinage3DEditor::validerDemande, this, &ProgrammePage::validerBloc3D);
    connect(m_blkForm, &BlkFormWidget::dataChanged, this, [this]{ marquerModifie(); });
    connect(m_u3d, &Usinage3DEditor::helpRequested, this, &ProgrammePage::showHelp);
    // Usinage 3D → remplit le brut du BLK FORM (premier bloc BlkForm)
    connect(m_u3d, &Usinage3DEditor::remplirBlkForm, this, [this](const QJsonObject &lim){
        for (int i = 0; i < m_blocks.size(); ++i) {
            if (m_blocks[i].type != BlockType::BlkForm) continue;
            for (auto it = lim.begin(); it != lim.end(); ++it) m_blocks[i].data[it.key()] = it.value();
            if (auto *item = m_list->item(i)) item->setText(labelForBlock(m_blocks[i], i + 1));
            qDebug() << "[Usinage3D] BLK FORM rempli :" << lim;
            break;
        }
    });
    connect(m_editor, &UnitEditor::saveRequested, this, [this]{ m_saveTimer->start(); });
    // helpRequested → afficher le dessin d'aide
    connect(m_editor, &UnitEditor::helpRequested, this, &ProgrammePage::showHelp);

    // ── Colonne 3 : Cadre d'aide (dessins contextuels SVG) ──
    auto *helpPanel = new QWidget;
    helpPanel->setStyleSheet("QWidget {background:#EBEBEB;border-left:1px solid #808080;}");
    helpPanel->setMinimumWidth(200);  // minimum raisonnable, le stretch fait le reste
    auto *helpPanelLay = new QVBoxLayout(helpPanel);
    helpPanelLay->setContentsMargins(0,0,0,0); helpPanelLay->setSpacing(0);

    auto *helpHdr = new QLabel("  AIDE");
    helpHdr->setFixedHeight(36);
    helpHdr->setStyleSheet("QLabel{background:#EAEAEA;color:#404040;font-weight:bold;"
                           "font-size:6pt;font-weight:700;letter-spacing:3px;}");
    helpPanelLay->addWidget(helpHdr);

    m_helpFrame = new QFrame;
    m_helpFrame->setStyleSheet("QFrame{background:#EBEBEB;border:none;}");
    auto *helpLay = new QVBoxLayout(m_helpFrame);
    helpLay->setContentsMargins(8,8,8,8);
    helpLay->setSpacing(4);

    // Widget schéma pièce (affiché pour BlkForm)
    m_brutPreview = new BrutPreviewWidget;
    m_brutPreview->setVisible(false);
    helpLay->addWidget(m_brutPreview, 1);

    // Label image — prend tout l'espace disponible
    m_helpLabel = new QLabel;
    m_helpLabel->setAlignment(Qt::AlignCenter);
    m_helpLabel->setStyleSheet("background:transparent;");
    m_helpLabel->setWordWrap(true);
    m_helpLabel->setText("<span style='color:#808080;font-size:9pt;'>"
                         "Sélectionner un paramètre<br>pour voir l'aide</span>");
    helpLay->addWidget(m_helpLabel, 1);  // stretch=1 pour prendre la place

    // Dessin d'aide animé (remplace l'image fixe quand la clé a une animation)
    m_helpAnim = new HelpAnimWidget;
    m_helpAnim->setVisible(false);
    helpLay->addWidget(m_helpAnim, 1);

    // Label texte sous l'image
    m_helpTextLabel = new QLabel;
    m_helpTextLabel->setAlignment(Qt::AlignCenter);
    m_helpTextLabel->setWordWrap(true);
    m_helpTextLabel->setStyleSheet("color:#404040;font-size:10pt;font-weight:bold;background:transparent;");
    m_helpTextLabel->setVisible(false);
    helpLay->addWidget(m_helpTextLabel, 0);

    helpPanelLay->addWidget(m_helpFrame, 1);

    // Mettre à jour le schéma quand le BlkForm change
    if (m_blkForm) {
        connect(m_blkForm, &BlkFormWidget::dataChanged, this, [this]{
            if (m_brutPreview)
                m_brutPreview->setDimensions(
                    blkMm(m_blkForm->xMinus()), blkMm(m_blkForm->xPlus()),
                    blkMm(m_blkForm->yMinus()), blkMm(m_blkForm->yPlus()),
                    blkMm(m_blkForm->zMinus()), blkMm(m_blkForm->zPlus()));
        });
        // Highlight de la face correspondant au champ qui a le focus
        connect(m_blkForm, &BlkFormWidget::axisFieldFocused,
                this, [this](int face){
                    if (!m_brutPreview) return;
                    using H = BrutPreviewWidget::HighlightFace;
                    static const H tbl[7] = {H::NoHighlight, H::Xmin, H::Xmax,
                                             H::Ymin, H::Ymax, H::Zmin, H::Zmax};
                    if (face >= 0 && face <= 6) m_brutPreview->setHighlight(tbl[face]);
                });
    }

    // ── Assemblage splitter 3 colonnes : liste | éditeur | aide ──
    // ── 3 colonnes figées à 1/3 chacune (non redimensionnables) ──
    // On abandonne le splitter au profit d\'un simple QHBoxLayout avec stretch=1
    // pour chaque colonne → largeur identique et aucun handle de redimensionnement.
    splitter->deleteLater();

    auto *cols = new QHBoxLayout;
    cols->setContentsMargins(0,0,0,0);
    cols->setSpacing(0);
    // Colonne 3 : aide (tous les blocs) ou vue 3D (blocs 3D seulement)
    auto *panel3d = new QWidget;
    panel3d->setStyleSheet("QWidget{background:#EBEBEB;border-left:1px solid #808080;}");
    {
        auto *v3l = new QVBoxLayout(panel3d);
        v3l->setContentsMargins(0, 0, 0, 0); v3l->setSpacing(0);
        auto *barre = new QWidget; barre->setFixedHeight(36);
        barre->setStyleSheet("QWidget{background:#EAEAEA;border:none;}");
        auto *bl = new QHBoxLayout(barre); bl->setContentsMargins(8, 2, 6, 2);
        auto *t3 = new QLabel(QString::fromUtf8("clic : faces de l'opération"));
        t3->setStyleSheet("QLabel{color:#404040;font-size:7pt;font-weight:700;letter-spacing:2px;}");
        m_btnPlein = new QPushButton(QString::fromUtf8("⤢  Agrandir"));
        m_btnPlein->setCheckable(true);
        m_btnPlein->setStyleSheet("QPushButton{font-size:10pt;padding:3px 12px;background:#F4F4F4;border:1px solid #909090;}"
                                  "QPushButton:checked{background:#3070E0;color:white;}");
        bl->addWidget(m_u3d->barreFamilles(), 1);       // familles de cycles (opérations 3D)
        bl->addWidget(t3); bl->addWidget(m_btnPlein);
        v3l->addWidget(barre);
        m_vue3d = new CadView3D;
        v3l->addWidget(m_vue3d, 1);
        connect(m_btnPlein, &QPushButton::toggled, this, &ProgrammePage::pleinEcran3D);
        auto *echap = new QShortcut(QKeySequence(Qt::Key_Escape), panel3d);   // seulement dans la vue 3D
        echap->setContext(Qt::WidgetWithChildrenShortcut);
        connect(echap, &QShortcut::activated, this, [this]{ if (m_plein3D) pleinEcran3D(false); });
    }
    // Largeur mini explicite : sans elle, la barre de la vue 3D (familles de
    // cycles + Agrandir) imposait ~650 px à toute la colonne, même quand
    // c'est l'aide qui est affichée, et l'éditeur (BLK FORM) était coupé.
    panel3d->setMinimumWidth(320);
    m_col3 = new QStackedWidget;
    m_col3->addWidget(helpPanel);     // 0
    m_col3->addWidget(panel3d);       // 1
    m_u3d->setVue(m_vue3d);

    m_split3d = new QSplitter(Qt::Horizontal);
    m_split3d->setChildrenCollapsible(false);
    m_split3d->setHandleWidth(6);
    m_split3d->setStyleSheet("QSplitter::handle{background:#B8B8B8;} QSplitter::handle:hover{background:#3070E0;}");
    m_colEdit = new QWidget;
    {
        auto *v = new QVBoxLayout(m_colEdit);
        v->setContentsMargins(0, 0, 0, 0); v->setSpacing(0);
        m_ligneNote = new QWidget;
        m_ligneNote->setObjectName("ligneNote");
        m_ligneNote->setStyleSheet("QWidget#ligneNote{background:#FFF8D8;border-bottom:1px solid #D8CC8C;}");
        auto *h = new QHBoxLayout(m_ligneNote);
        h->setContentsMargins(10, 4, 10, 4); h->setSpacing(8);
        auto *l = new QLabel(QString::fromUtf8("Annotation"));
        l->setStyleSheet("QLabel{font-size:9pt;font-weight:bold;color:#7A6A10;background:transparent;}");
        m_editNote = new QLineEdit;
        m_editNote->setPlaceholderText(QString::fromUtf8("note libre sur ce bloc (bridage, outil à vérifier…) — sort en commentaire dans le G-code"));
        m_editNote->setStyleSheet("QLineEdit{font-size:10pt;background:#FFFFFF;border:1px solid #D8CC8C;border-radius:3px;padding:2px 6px;}");
        h->addWidget(l); h->addWidget(m_editNote, 1);
        connect(m_editNote, &QLineEdit::textEdited, this, [this]{ m_saveTimer->start(); marquerModifie(); });
        v->addWidget(m_ligneNote);
        v->addWidget(m_rightStack, 1);
    }
    m_split3d->addWidget(m_colEdit);
    m_split3d->addWidget(m_col3);
    m_split3d->setStretchFactor(0, 5);
    m_split3d->setStretchFactor(1, 4);
    connect(m_split3d, &QSplitter::splitterMoved, this, [this]{
        if (m_en3D) QSettings("EazyNC", "EazyNC").setValue("vue3d/largeurs", m_split3d->saveState());
    });

    cols->addWidget(leftPanel, 3);  // colonne 1 : liste blocs ~400px
    cols->addWidget(m_split3d, 9);  // colonnes 2 + 3 : éditeur | aide (ou vue 3D)
    lay->addLayout(cols);
    modeVue3D(false);
}

// ─────────────────────────────────────────────────────────────
//  showHelp — affiche le dessin SVG correspondant au paramètre
//  svgKey : nom de base sans extension (ex: "surep_lat")
//           cherché dans :/help/help_<key>.svg
// ─────────────────────────────────────────────────────────────
void ProgrammePage::showHelp(const QString &svgKey)
{
    if (!m_helpLabel || !m_helpFrame) return;

    static const QHash<QString,QString> tips = {
        {"longueur_largeur", "Longueur x Largeur de la poche (mm)"},
        {"diametre",         "Diametre de la poche (mm)"},
        {"profondeur",       "Profondeur totale depuis Z0 (mm)"},
        {"prof_passe",       "Profondeur par passe (mm)"},
        {"surep_lat",        "Surcote laterale pour la finition (mm)"},
        {"surep_fond",       "Surcote fond pour la finition (mm)"},
        {"surep_fin",        "Surep. finition (mm) : + laisse de la matiere, - enleve plus (correction de cote)"},
        {"rayon_angle",      "Rayon de coin (mm) - 0 = angle vif"},
        {"recouvrement",     "Recouvrement entre passes (%)"},
        {"mode_plongee",     "Mode de plongee : Helice / Rampe / Directe"},
        {"approche",         "Distance d approche au-dessus de Z0 (mm)"},
        {"mode_finition",    "Finition : passe au diametre nominal"},
        {"mode_ebauche",     "Ebauche : helice avec surep."},
        {"mode_eb_fin",      "Eb+Fin : ebauche puis finition"},
        // Motifs de positions (softkeys de l'onglet Position)
        {"sk_point",   "Point : une seule position X / Y"},
        {"sk_ligne",   "Ligne : positions regulierement espacees entre P1 et P2"},
        {"sk_grille",  "Grille : X/Y de depart, pas X / pas Y, nb de colonnes et de lignes"},
        {"sk_cercle",  "Cercle : centre, rayon, nb de positions, angles de depart et de fin"},
        {"sk_tableau", "Tableau : liste de positions saisies une par une"},
        // Dessins animés
        {"plongee_0",  "Helicoidale : descente en helice, la plus douce pour l'outil"},
        {"plongee_1",  "Rampe : descente en aller-retour selon l'angle de rampe de l'outil"},
        {"plongee_2",  "Directe : descente verticale, avance de plongee reduite"},
        {"fraisage_0", "En avalant : meilleur etat de surface, a privilegier"},
        {"fraisage_1", "En opposition : utile sur croute dure ou machine avec jeu"},
    };
    static const QHash<QString,QString> pngPaths = {
        {"mode_finition",  ":/unit/finition.png"},
        {"mode_ebauche",   ":/unit/ebauche.png"},
        {"mode_eb_fin",    ":/unit/ebauche finition.png"},
    };

    // Cacher l'animation si elle était affichée
    auto hideAnim = [this]() {
        if (m_helpAnim && m_helpAnim->isVisible()) {
            m_helpAnim->stop();
            m_helpAnim->setVisible(false);
            m_helpLabel->setVisible(true);
        }
    };

    // Helper : afficher image et/ou texte
    auto display = [this, hideAnim](const QPixmap &px, const QString &txt) {
        hideAnim();
        if (!px.isNull()) {
            int fw = m_helpLabel->width()  > 20 ? m_helpLabel->width()  : (m_helpFrame->width()  > 20 ? m_helpFrame->width()  - 16 : 380);
            int fh = m_helpLabel->height() > 20 ? m_helpLabel->height() : (m_helpFrame->height() > 20 ? m_helpFrame->height() - 60 : 280);
            m_helpLabel->setPixmap(px.scaled(fw, fh, Qt::KeepAspectRatio, Qt::SmoothTransformation));
            m_helpLabel->setText(QString());
        } else {
            m_helpLabel->setPixmap(QPixmap());
            m_helpLabel->setText(!txt.isEmpty()
                ? QString("<span style='color:#404040;font-size:10pt;'>%1</span>").arg(txt)
                : "<span style='color:#808080;font-size:9pt;'>Sélectionner un paramètre<br>pour voir l'aide</span>");
        }
        if (m_helpTextLabel) {
            bool showTxt = !px.isNull() && !txt.isEmpty();
            m_helpTextLabel->setVisible(showTxt);
            if (showTxt) m_helpTextLabel->setText(txt);
        }
    };

    // Cle vide -> reset (sauf BlkForm)
    if (svgKey.isEmpty()) {
        const bool isBlkForm = (m_currentIndex >= 0 &&
                                m_currentIndex < m_blocks.size() &&
                                m_blocks[m_currentIndex].type == BlockType::BlkForm);
        if (isBlkForm) return;
        display(QPixmap(), QString());
        return;
    }

    // Dessin animé (pas sur la page BLK FORM qui affiche le schéma de la pièce)
    // Variante selon le cycle : poche circulaire -> dessins ronds
    QString animKey = svgKey;
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && m_blocks[m_currentIndex].type == BlockType::PocheCirc) {
        if (animKey == "longueur_largeur") animKey = "diametre";
        // variante ronde si elle existe (surep_lat_circ, prof_passe_circ...)
        if (HelpAnimWidget::hasScene(animKey + "_circ")) animKey += "_circ";
    }
    // Poche contour : les champs du contournage montrent les dessins de poche
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && m_blocks[m_currentIndex].type == BlockType::PocheContour) {
        static const QHash<QString,QString> versPoche = {
            {"cnt_profondeur", "profondeur"}, {"cnt_passe", "prof_passe"},
            {"cnt_surep_lat", "surep_lat"},   {"cnt_passe_fin", "surep_lat"} };
        animKey = versPoche.value(animKey, animKey);
    }
    // Surfaçage : dessins propres au cycle (pas ceux de la poche)
    const bool estSurf = (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
                          && m_blocks[m_currentIndex].type == BlockType::Surfacage);
    if (estSurf) {
        static const QHash<QString,QString> versSurf = {
            {"longueur_largeur", "surf_cotes"},   {"profondeur", "surf_profondeur"},
            {"prof_passe", "surf_passe"},          {"surep_fond", "surf_surep_fond"},
            {"surep_lat", "surf_surep_lat"},       {"rayon_angle", "surf_rayon"},
            {"recouvrement", "surf_recouvrement"}, {"passe_fin", "surf_surep_lat"} };
        animKey = versSurf.value(animKey, animKey);
    }
    // Rainure : dessins propres (ouverte → l'outil traverse comme au surfaçage)
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && m_blocks[m_currentIndex].type == BlockType::Rainure) {
        const int mo = m_editor ? m_editor->save().rainMode : 0;
        if (animKey == "longueur_largeur") animKey = "rain_cotes";
        else if (animKey.startsWith("posang_")) animKey = "rain_angle";
        else if (animKey == "rain_app_lat") animKey = "surf_app_lat";
        else if (mo != 0) {
            static const QHash<QString,QString> versOuv = {
                {"profondeur", "surf_profondeur"}, {"prof_passe", "surf_passe"},
                {"surep_fond", "surf_surep_fond"}, {"recouvrement", "surf_recouvrement"} };
            animKey = versOuv.value(animKey, animKey);
        }
    }
    // Tenon rectangulaire : dessins propres (vue de dessus du brut et du tenon)
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && m_blocks[m_currentIndex].type == BlockType::TenonRect) {
        static const QHash<QString,QString> versTenon = {
            {"longueur_largeur", "ten_cotes"}, {"rayon_angle", "ten_cotes"},
            {"surep_lat", "ten_usinage"},      {"passe_fin", "ten_usinage"},
            {"recouvrement", "ten_usinage"},   {"mode_plongee", "ten_app_lat"},
            {"profondeur", "surf_profondeur"}, {"prof_passe", "surf_passe"},
            {"surep_fond", "surf_surep_fond"} };
        animKey = versTenon.value(animKey, animKey);
        if (animKey.startsWith("plongee_")) animKey = "ten_app_lat";
    }
    // Rainure circulaire : dessins propres
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && m_blocks[m_currentIndex].type == BlockType::RainureCirc) {
        if (animKey == "longueur_largeur") animKey = "rc_cotes";
        else if (animKey.startsWith("posang_")) animKey = "rc_angles";
        else if (animKey == "mode_plongee" || animKey.startsWith("plongee_")) animKey = "rc_usinage";
    }
    // Fraisage de filet : dessins propres (suffixe _ext pour l'extérieur)
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()
        && estFraisageFilet(m_blocks[m_currentIndex].type)) {
        const bool ext = m_blocks[m_currentIndex].type == BlockType::FraisageFiletExt;
        static const QHash<QString,QString> versFil = {
            {"ft_diam_fini", "fil_cotes"}, {"ft_profondeur", "fil_cotes"}, {"diametre", "fil_cotes"},
            {"profondeur", "fil_cotes"}, {"fraisage_0", "fil_sens_0"}, {"fraisage_1", "fil_sens_1"} };
        animKey = versFil.value(animKey, animKey);
        if (animKey.startsWith("fil_") && animKey != "fil_gauche" && animKey != "fil_chanfrein" && ext)
            animKey += "_ext";
    }
    static const QHash<QString,QString> tipsSurf = {
        {"fil_cotes",         "Ø nominal du filetage (M10 → 10), profondeur filetée et pas"},
        {"fil_cotes_ext",     "Ø nominal du filetage (M10 → 10), longueur filetée et pas"},
        {"fil_nb",            "Nombre de filets (dents) sur la hauteur de la fraise. 1 = hélice sur toute la profondeur"},
        {"fil_nb_ext",        "Nombre de filets (dents) sur la hauteur de la fraise. 1 = hélice sur toute la longueur"},
        {"fil_mode_0",        "Fraise à plusieurs filets aussi longue que le filetage : un seul tour d'hélice"},
        {"fil_mode_0_ext",    "Fraise à plusieurs filets aussi longue que le filetage : un seul tour d'hélice"},
        {"fil_mode_1",        "Fraise à un filet : une hélice continue sur toute la profondeur"},
        {"fil_mode_1_ext",    "Fraise à un filet : une hélice continue sur toute la longueur"},
        {"fil_mode_2",        "Fraise plus courte que le filetage : un tour, on décale du nombre de filets de la fraise, un tour…"},
        {"fil_mode_2_ext",    "Fraise plus courte que le filetage : un tour, on décale du nombre de filets de la fraise, un tour…"},
        {"fil_sens_0",        "En avalant (conseillé) : G3, la fraise part du fond et remonte (pas à droite)"},
        {"fil_sens_1",        "En opposition : G2, la fraise part du haut et descend (pas à droite)"},
        {"fil_sens_0_ext",    "En avalant (conseillé) : G2, la fraise part du haut et descend (pas à droite)"},
        {"fil_sens_1_ext",    "En opposition : G3, la fraise part du bas et remonte (pas à droite)"},
        {"fil_entree",        "Entrée en demi-cercle depuis le centre du trou, sortie de la même façon"},
        {"fil_entree_ext",    "Entrée en demi-cercle depuis l'extérieur du tenon, sortie de la même façon"},
        {"fil_gauche",        "Pas à gauche : même trajectoire, mais la fraise monte au lieu de descendre (et inversement)"},
        {"fil_chanfrein",     "Chanfrein en tête : un tour à cette profondeur, fraise rentrée du décalage vers la pièce. 0 = pas de chanfrein"},
        {"surf_cotes",        "1re cote (X) et 2e cote (Y) depuis le point de départ : le signe donne le sens (+ ou -)"},
        {"surf_profondeur",   "Profondeur à enlever depuis le dessus du brut (mm)"},
        {"surf_passe",        "Profondeur de chaque passe (mm)"},
        {"surf_surep_fond",   "Matière laissée au fond par l'ébauche, enlevée en finition (mm)"},
        {"surf_surep_lat",    "Matière laissée contre les parois par l'ébauche, enlevée en finition (mm)"},
        {"surf_rayon",        "Rayon dans l'angle entre deux parois (mm)"},
        {"surf_recouvrement", "Pas latéral entre lignes en % du diamètre outil"},
        {"surf_app_lat",      "Distance entre l'outil et la pièce au départ, côté libre (mm)"},
        {"ten_cotes",         "Longueur, largeur et rayon d'angle du tenon fini. Point de référence et angle comme la poche"},
        {"ten_brut",          "Longueur et largeur du brut, centré sur le tenon : la matière autour est enlevée"},
        {"ten_app_lat",       "Distance entre l'outil et le brut quand il descend : la descente se fait hors matière (mm)"},
        {"ten_usinage",       "Tours de l'extérieur vers le tenon, puis un tour de finition au profil fini"},
        {"surf_limites",      "Côtés avec paroi : l'outil s'arrête contre, et finit la paroi"},
        {"surf_strat_0",      "Aller-retour, décalage de ligne hors de la pièce"},
        {"surf_strat_1",      "Aller-retour, décalage de ligne au bord de la pièce"},
        {"surf_strat_2",      "Un seul sens, retour hors pièce en rapide"},
        {"surf_strat_3",      "Un seul sens, fin de ligne au bord, redescente toujours hors matière"},
        {"surf_strat_4",      "Escargot : boucles de l'extérieur vers le centre"},
        {"rain_cotes",        "Longueur de bout à bout et largeur de la rainure (bouts arrondis R = largeur/2)"},
        {"rain_mode_0",       "Rainure fermée : descente en rampe le long de l'axe, puis tours"},
        {"rain_mode_1",       "Ouverte d'un côté : descente hors matière devant le bout ouvert"},
        {"rain_mode_2",       "Ouverte des deux côtés : lignes traversantes, descente hors matière"},
        {"rain_ref",          "Point de référence sur l'axe : extrémités, centres des arrondis ou centre"},
        {"rain_angle",        "Rotation de la rainure autour du point de référence (degrés)"},
        {"rc_cotes",          "Ø du cercle qui passe au milieu de la rainure, et largeur de la rainure"},
        {"rc_ref",            "Point donné en X / Y : centre du cercle, centre d'un arrondi ou milieu de la rainure"},
        {"rc_angles",         "Angle de départ et angle d'ouverture, mesurés aux centres des arrondis (+ = sens trigo)"},
        {"rc_repet",          "Rainures répétées : chacune tournée de l'incrément autour du centre du cercle"},
        {"rc_usinage",        "Descente en rampe le long de l'arc, puis tours le long des flancs"},
        {"h_liaison",         "Z liaison : entre deux positions du même bloc, l'outil reste juste au-dessus de la pièce"},
        {"liaison_entre",     "Coché : entre deux positions, l'outil remonte au saut de bride (s'il y a une bride entre les deux)"},
    };
    if (m_helpAnim && HelpAnimWidget::hasScene(animKey)
        && !(m_brutPreview && m_brutPreview->isVisible())) {
        m_helpLabel->setVisible(false);
        m_helpAnim->setVisible(true);
        m_helpAnim->setScene(animKey);
        if (m_helpTextLabel) {
            const QString txt = tipsSurf.contains(animKey) ? tipsSurf.value(animKey) : tips.value(svgKey);
            m_helpTextLabel->setVisible(!txt.isEmpty());
            m_helpTextLabel->setText(txt);
        }
        return;
    }

    // Prefixe _png_ -> PNG par chemin direct
    if (svgKey.startsWith("_png_")) {
        display(QPixmap(svgKey.mid(5)), "");
        return;
    }

    // SVG d'aide
    const QString resPath = QString(":/help/icons/help_%1.svg").arg(svgKey);
    if (QFile::exists(resPath)) {
        QSvgRenderer renderer(resPath);
        if (renderer.isValid()) {
            int fw = m_helpFrame->width()  > 50 ? m_helpFrame->width()  - 24 : 400;
            int fh = m_helpFrame->height() > 50 ? m_helpFrame->height() - 80 : 300;
            QSize sz = renderer.defaultSize().isEmpty()
                       ? QSize(fw, fh)
                       : renderer.defaultSize().scaled(fw, fh, Qt::KeepAspectRatio);
            QPixmap px(sz); px.fill(Qt::transparent);
            QPainter p(&px);
            p.setRenderHint(QPainter::Antialiasing);
            renderer.render(&p); p.end();
            display(px, tips.value(svgKey, ""));
            return;
        }
    }

    // PNG par cle
    if (pngPaths.contains(svgKey)) {
        QPixmap px(pngPaths.value(svgKey));
        qDebug() << "[showHelp] PNG key=" << svgKey << "path=" << pngPaths.value(svgKey) << "null=" << px.isNull() << "size=" << px.size();
        display(px, tips.value(svgKey, ""));
        return;
    }

    // Texte seul
    const QString tip = tips.value(svgKey, QString(svgKey).replace("_"," "));
    display(QPixmap(), tip);
}

void ProgrammePage::newProgram()
{
    m_affichageBloc = false; setGcodeAJour(false);
    m_blocks.clear(); m_currentIndex=-1; m_nextId=1;
    m_currentPath.clear(); majTitre(); m_selectionMode=false; m_selectedRows.clear();
    BlockData blk; blk.id=m_nextId++; blk.type=BlockType::BlkForm; blk.name="BlkForm";
    blk.data = DefautsProgramme::blkForm();   // réglages par défaut (Configuration > Programmes)
    m_blocks.append(blk);
    refreshList(); m_list->setCurrentRow(0);
}

// ─────────────────────────────────────────────────────────────
//  saveCurrentBlock — MÉMOIRE SEULEMENT (pas d'écriture disque)
//  1. Sérialise le bloc courant en mémoire
//  2. Met à jour ExecutionPage via gCodeReady
// ─────────────────────────────────────────────────────────────
void ProgrammePage::saveCurrentBlock()
{
    struct AdapterUnites { ProgrammePage *p; ~AdapterUnites() {
        if (Unites::pouces()) QTimer::singleShot(0, p, [q = p]{ q->adapterUnites(); }); } } adapterApres{this};

    if (m_savingBlock) return;
    m_savingBlock = true;
    struct Guard { bool &b; ~Guard(){ b=false; } } g{m_savingBlock};

    qDebug() << "[saveCurrentBlock] index=" << m_currentIndex << "blocks.size=" << m_blocks.size();
    if (m_currentIndex < 0 || m_currentIndex >= m_blocks.size()) {
        qDebug() << "[saveCurrentBlock] SKIP index hors bornes";
        return;
    }
    BlockData &b = m_blocks[m_currentIndex];
    qDebug() << "[saveCurrentBlock] bloc id=" << b.id << "type=" << (int)b.type
             << "m_editor=" << (m_editor ? "ok" : "null")
             << "stackIdx=" << (m_rightStack ? m_rightStack->currentIndex() : -99);

    // ── 1. Sérialiser en mémoire ──────────────────────────────
    if (b.type == BlockType::BlkForm) {
        if (m_blkForm) {
            QJsonObject o;
            // Onglet 1 : Dimensions
            o["xMinus"]=m_blkForm->xMinus(); o["xPlus"]=m_blkForm->xPlus();
            o["yMinus"]=m_blkForm->yMinus(); o["yPlus"]=m_blkForm->yPlus();
            o["zMinus"]=m_blkForm->zMinus(); o["zPlus"]=m_blkForm->zPlus();
            // Onglet 2 : Paramètres généraux (hérités par les blocs)
            o["origineDefinie"]= m_blkForm->origineDefinie();
            o["origine"]       = m_blkForm->origine();
            o["zSautBride"]    = m_blkForm->zSautBride();
            o["zSautBrideInc"] = m_blkForm->zSautBrideInc();
            o["zSautBrideMachine"] = m_blkForm->zSautBrideMachine();
            o["xPlusInc"] = m_blkForm->incPlus(0);
            o["yPlusInc"] = m_blkForm->incPlus(1);
            o["zPlusInc"] = m_blkForm->incPlus(2);
            o["zLiaison"]      = m_blkForm->zLiaison();
            o["zApproche"]     = m_blkForm->zApproche();
            o["avanceLiaison"] = m_blkForm->avanceLiaison();
            o["m25RetourOrigine"] = m_blkForm->m25RetourOrigine();
            o["martyr"]        = m_blkForm->martyr();
            o["martyrMode"]    = m_blkForm->martyrMode();
            o["martyrVoir"]    = m_blkForm->martyrVoir();
            o["martyrEp"]      = m_blkForm->martyrEp();
            o["martyrCourses"] = m_blkForm->martyrCourses();
            o["martyrX"]       = m_blkForm->martyrPos(0);
            o["martyrY"]       = m_blkForm->martyrPos(1);
            o["martyrL"]       = m_blkForm->martyrPos(2);
            o["martyrW"]       = m_blkForm->martyrPos(3);
            o["matierePiece"]  = m_blkForm->matierePiece();
            o = depuisEditeur(o, m_pouceAffBlk, b.data);   // pouces affichés -> mm
            // Onglet 3 : modèle 3D + origine figée
            o["modele3d"] = m_blkForm->modele3D();
            b.data = o;
        }
    } else if (b.type == BlockType::Trou
               || b.type == BlockType::Percage
               || b.type == BlockType::PercageDebourr
               || b.type == BlockType::Pointage
               || b.type == BlockType::Taraudage
               || b.type == BlockType::Alesage) {
        if (m_editor && m_rightStack && m_rightStack->currentIndex() == 1) {
            TrouData td = m_editor->saveTrou();
            b.data = depuisEditeur(trouToJson(td), m_pouceAff, b.data);
        }
    } else if (b.type == BlockType::Titre) {
        if (m_editTitre && m_rightStack && m_rightStack->currentIndex() == 4) {
            const QString t = m_editTitre->text().trimmed();
            b.data["titre"] = t;
            b.name = t.isEmpty() ? QStringLiteral("Titre") : t;
        }
    } else if (b.type == BlockType::InsertNc) {
        if (m_insNc && m_rightStack && m_rightStack->currentIndex() == 3) {
            b.data = m_insNc->donnees();
            const QString f = QFileInfo(b.data["fichier"].toString()).completeBaseName();
            b.name = f.isEmpty() ? QStringLiteral("Insertion .nc") : f;
        }
    } else if (b.type == BlockType::Usinage3D) {
        if (m_u3d && m_rightStack && m_rightStack->currentIndex() == 2) {
            b.data = m_u3d->donnees();
            const QJsonArray ops = Usinage3DGenerator::operations(b.data);
            if (ops.size() == 1) b.name = Usinage3DGenerator::nomBloc(ops[0].toObject());
        }
    } else if (estFraisageTrou(b.type)) {
        if (m_editor && m_rightStack && m_rightStack->currentIndex() == 1) {
            FraisageTrouData ftd = m_editor->saveFraisageTrou();
            b.data = depuisEditeur(fraisageTrouToJson(ftd), m_pouceAff, b.data);
        }
    } else if (b.type == BlockType::Contour
               || b.type == BlockType::PocheContour) {
        if (m_editor && m_rightStack && m_rightStack->currentIndex() == 1) {
            ContourData cd = m_editor->saveContour();
            b.data = depuisEditeur(contourToJson(cd), m_pouceAff, b.data);
            if (!cd.contourName.isEmpty())
                b.name = cd.contourName;
        }
    } else {
        if (m_editor && m_rightStack && m_rightStack->currentIndex() == 1) {
            PocheData pd = m_editor->save();
            b.data = depuisEditeur(pocheToJson(pd), m_pouceAff, b.data);
        }
    }

    // Annotation du bloc (gardée dans ses données, quel que soit l'éditeur)
    if (m_editNote && b.type != BlockType::BlkForm && b.type != BlockType::Titre) {
        const QString n = m_editNote->text().trimmed();
        if (n.isEmpty()) b.data.remove("note"); else b.data["note"] = n;
    }

    // Mettre à jour le label (dimensions) — toujours, même si data inchangé
    if (m_currentIndex >= 0 && m_currentIndex < m_list->count()) {
        if (auto *item = m_list->item(m_currentIndex))
            item->setText(labelForBlock(m_blocks[m_currentIndex], m_currentIndex + 1));
    }

    // G-code régénéré seulement via saveFiles() (bouton Enr enc)
}

// ─────────────────────────────────────────────────────────────
//  loadEncFile
// ─────────────────────────────────────────────────────────────
void ProgrammePage::loadEncFile(const QString &filePath)
{
    CrashHandler::log(QString("loadEncFile: %1").arg(filePath));
    qDebug() << "[loadEncFile] path=" << filePath;
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qDebug() << "[loadEncFile] ERREUR ouverture fichier";
        newProgram(); return;
    }
    QByteArray raw = f.readAll(); f.close();
    m_currentPath = filePath;
    majTitre();
    EazyFileDialog::dossierProgramme() = QFileInfo(m_currentPath).absolutePath();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qDebug() << "[loadEncFile] ERREUR JSON:" << err.errorString();
        newProgram(); return;
    }

    QJsonObject root   = doc.object();
    QJsonArray  blocks = root.value("blocks").toArray();
    m_blocks.clear(); m_currentIndex=-1; m_nextId=1;
    m_selectionMode=false; m_selectedRows.clear();

    bool hasBlkForm = false;
    for (const QJsonValue &v : std::as_const(blocks)) {
        QJsonObject obj = v.toObject();
        BlockData b;
        b.id   = obj.value("id").toInt(m_nextId);
        b.name = obj.value("name").toString();
        b.data = obj.value("data").toObject();
        QString t = obj.value("type").toString();
        if      (t=="BlkForm")       { b.type=BlockType::BlkForm; hasBlkForm=true; }
        else if (t=="PocheRect")     b.type=BlockType::PocheRect;
        else if (t=="PocheCirc")     b.type=BlockType::PocheCirc;
        else if (t=="Poche")         b.type=BlockType::PocheRect;   // rétrocompat
        else if (t=="Percage")       b.type=BlockType::Percage;
        else if (t=="PercageDebourr")b.type=BlockType::PercageDebourr;
        else if (t=="Pointage")      b.type=BlockType::Pointage;
        else if (t=="Taraudage")     b.type=BlockType::Taraudage;
        else if (t=="Alesage")       b.type=BlockType::Alesage;
        else if (t=="Trou")          b.type=BlockType::Percage;     // rétrocompat
        else if (t=="Contour")       b.type=BlockType::Contour;
        else if (t=="PocheContour")  b.type=BlockType::PocheContour;
        else if (t=="FraisageTrou")  b.type=BlockType::FraisageTrou;
        else if (t=="FraisageFilet")    b.type=BlockType::FraisageFilet;
        else if (t=="FraisageFiletExt") b.type=BlockType::FraisageFiletExt;
        else if (t=="Surfacage")     b.type=BlockType::Surfacage;
        else if (t=="Rainure")       b.type=BlockType::Rainure;
        else if (t=="RainureCirc")   b.type=BlockType::RainureCirc;
        else if (t=="TenonRect")     b.type=BlockType::TenonRect;
        else if (t=="TenonCirc")     b.type=BlockType::TenonCirc;
        else if (t=="Usinage3D")     b.type=BlockType::Usinage3D;
        else if (t=="InsertNc")      b.type=BlockType::InsertNc;
        else if (t=="Titre")         b.type=BlockType::Titre;
        else                         { b.type=BlockType::BlkForm; hasBlkForm=true; }
        m_nextId = qMax(m_nextId, b.id+1);
        m_blocks.append(b);
    }

    if (!hasBlkForm) {
        BlockData blk; blk.id=m_nextId++; blk.type=BlockType::BlkForm; blk.name="BlkForm";
    blk.data = DefautsProgramme::blkForm();   // réglages par défaut (Configuration > Programmes)
        m_blocks.prepend(blk);
    }
    // Ancien bloc « Usinage 3D » à plusieurs opérations : un bloc par opération
    // (famille 3D : ébauche, finitions, contournage sont des blocs séparés)
    for (int i = 0; i < m_blocks.size(); ++i) {
        if (m_blocks[i].type != BlockType::Usinage3D || m_blocks[i].data.isEmpty()) continue;
        const QJsonArray ops = Usinage3DGenerator::operations(m_blocks[i].data);
        if (ops.isEmpty()) continue;
        QJsonObject communs = m_blocks[i].data;
        communs.remove(QStringLiteral("operations"));
        for (const char *k : {"modeUsin", "outilEb", "outilFin", "passeEb", "recouvrement", "surepLat", "surepFond",
                              "passeFin", "pasFin", "stratFin", "angleSep", "facesZone", "contoursZone", "zBas", "zBasModele",
                              "sEb", "modeSEb", "avanceEb", "modeAvanceEb", "avPlongeeEb", "modeAvPlongeeEb",
                              "sFin", "modeSFin", "avanceFin", "modeAvanceFin", "avPlongeeFin", "modeAvPlongeeFin"})
            communs.remove(QString::fromLatin1(k));
        for (int k = 0; k < ops.size(); ++k) {
            QJsonObject d = communs;
            d["operations"] = QJsonArray{ops[k]};
            if (k == 0) {
                m_blocks[i].data = d;
                m_blocks[i].name = Usinage3DGenerator::nomBloc(ops[k].toObject());
            } else {
                BlockData nb; nb.id = m_nextId++; nb.type = BlockType::Usinage3D;
                nb.name = Usinage3DGenerator::nomBloc(ops[k].toObject());
                nb.data = d;
                m_blocks.insert(i + k, nb);
            }
        }
        i += int(ops.size()) - 1;
    }

    refreshList();
    // Matière de la pièce du BLK FORM : pour les données de coupe (30/12/2026)
    DonneesCoupe::setMatierePieceCourante(QString());
    for (const BlockData &b : std::as_const(m_blocks))
        if (b.type == BlockType::BlkForm) { DonneesCoupe::setMatierePieceCourante(b.data["matierePiece"].toString()); break; }
    if (!m_blocks.isEmpty()) m_list->setCurrentRow(0);
    // ExecutionPage mise à jour seulement via bouton Enr enc.
    // La simulation, elle, reçoit le programme tout de suite.
    {
        // Si le .nc déjà généré est à jour (écrit après le .enc), la
        // simulation le prend tel quel : pas de recalcul à l'ouverture.
        const QFileInfo fe(m_currentPath);
        const QFileInfo fn(fe.absolutePath() + "/" + fe.completeBaseName() + ".nc");
        if (fn.exists() && fn.lastModified() >= fe.lastModified().addSecs(-2)) {
            const QVector<GCodeLine> lignes = NcFileParser::parse(fn.absoluteFilePath());
            if (!lignes.isEmpty()) {
                CrashHandler::log("loadEncFile: simulation depuis le .nc existant (pas de recalcul)");
                emit simGCodeReady(m_blocks, lignes, fe.fileName());
                setGcodeAJour(true);
                emit encOuvert(fn.absoluteFilePath(), true);
                return;
            }
        }
        // Pas de .nc à jour : rien n'est calculé à l'ouverture, le softkey
        // « Générer G-code » passe en orange.
        setGcodeAJour(false);
        emit encOuvert(fn.absoluteFilePath(), false);
    }
}

// ─────────────────────────────────────────────────────────────
//  saveEncFile
//  NE PAS appeler saveCurrentBlock() ici — évite la récursion

// ─────────────────────────────────────────────────────────────
//  saveFiles — sauvegarde .enc + .nc sur disque avec overlay
//  Appelé depuis MainWindow lors du changement de page
// ─────────────────────────────────────────────────────────────
void ProgrammePage::saveFiles()
{
    // Sérialiser le bloc actif si valide
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size())
        saveCurrentBlock();

    // Afficher l'overlay "Sauvegarde..."
    if (!m_saveOverlay) {
        m_saveOverlay = new QLabel(this);
        m_saveOverlay->setAlignment(Qt::AlignCenter);
        m_saveOverlay->setStyleSheet(
            "QLabel{"
            "  background:#ffffff;"
            "  color:#1a1a1a;"
            "  font-family:'IBM Plex Mono',monospace;"
            "  font-size:10pt; font-weight:700;"
            "  border:1px solid #3a8f34;"
            "  border-radius:6px;"
            "  padding:8px 20px;"
            "}");
        m_saveOverlay->setFixedSize(200, 44);
    }
    // Centrer dans la page
    m_saveOverlay->move((width()-200)/2, (height()-44)/2);
    m_saveOverlay->setText("  Sauvegarde...");
    m_saveOverlay->show();
    m_saveOverlay->raise();

    // Écriture disque — si pas de chemin, ouvre dialogue "Enregistrer sous"
    saveEncFile(m_currentPath);

    // Masquer après 1.2s
    QTimer::singleShot(1200, this, [this](){
        if (m_saveOverlay) m_saveOverlay->hide();
    });
}

// ─────────────────────────────────────────────────────────────
bool ProgrammePage::saveEncFile(const QString &filePath)
{
    // NE PAS appeler saveCurrentBlock() ici — évite la récursion via gCodeReady
    QString path = filePath.isEmpty() ? m_currentPath : filePath;
    if (path.isEmpty()) {
        path = EazyFileDialog::enregistrer(this, "Enregistrer le programme", QString(), ".enc", "OP1-FRAISAGE");
        if (path.isEmpty()) return false;
        if (!path.endsWith(".enc", Qt::CaseInsensitive)) path += ".enc";
    }

    QJsonArray arr;
    for (const BlockData &b : std::as_const(m_blocks)) {
        QJsonObject obj;
        obj["id"]   = b.id;
        obj["name"] = b.name;
        obj["data"] = b.data;
        switch (b.type) {
        case BlockType::BlkForm:        obj["type"]="BlkForm";       break;
        case BlockType::PocheRect:      obj["type"]="PocheRect";     break;
        case BlockType::PocheCirc:      obj["type"]="PocheCirc";     break;
        case BlockType::Poche:          obj["type"]="PocheRect";     break;
        case BlockType::Percage:        obj["type"]="Percage";       break;
        case BlockType::PercageDebourr: obj["type"]="PercageDebourr";break;
        case BlockType::Pointage:       obj["type"]="Pointage";      break;
        case BlockType::Taraudage:      obj["type"]="Taraudage";     break;
        case BlockType::Alesage:        obj["type"]="Alesage";       break;
        case BlockType::Trou:           obj["type"]="Percage";       break;
        case BlockType::Contour:        obj["type"]="Contour";       break;
        case BlockType::PocheContour:   obj["type"]="PocheContour";  break;
        case BlockType::FraisageTrou:   obj["type"]="FraisageTrou";  break;
        case BlockType::FraisageFilet:    obj["type"]="FraisageFilet";    break;
        case BlockType::FraisageFiletExt: obj["type"]="FraisageFiletExt"; break;
        case BlockType::Surfacage:      obj["type"]="Surfacage";     break;
        case BlockType::Rainure:        obj["type"]="Rainure";       break;
        case BlockType::RainureCirc:    obj["type"]="RainureCirc";   break;
        case BlockType::TenonRect:      obj["type"]="TenonRect";     break;
        case BlockType::TenonCirc:      obj["type"]="TenonCirc";     break;
        case BlockType::Usinage3D:      obj["type"]="Usinage3D";     break;
        case BlockType::InsertNc:       obj["type"]="InsertNc";      break;
        case BlockType::Titre:          obj["type"]="Titre";         break;
        }
        arr.append(obj);
    }
    QJsonObject root;
    root["version"] = 1;
    root["blocks"]  = arr;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    f.close();
    m_currentPath = path;
    majTitre();
    EazyFileDialog::dossierProgramme() = QFileInfo(m_currentPath).absolutePath();
    qDebug() << "[EazyNC] .enc écrit :" << path;

    // Le .enc seul : le G-code se génère avec le softkey « Générer G-code ».
    // Si rien n'a changé depuis la dernière génération, le .nc reste valable :
    // on le remet à la date du .enc pour qu'il soit repris à la prochaine ouverture.
    if (m_gcodeAJour) {
        const QString nc = QFileInfo(m_currentPath).absolutePath() + "/" + QFileInfo(m_currentPath).baseName() + ".nc";
        QFile fn(nc);
        if (fn.exists() && fn.open(QIODevice::ReadWrite)) {
            fn.setFileTime(QDateTime::currentDateTime().addSecs(1), QFileDevice::FileModificationTime);
            fn.close();
        }
    }

    // ── Overlay confirmation (pas pour l'enregistrement automatique) ──
    if (m_autoSaving) return true;
    if (!m_saveOverlay) {
        m_saveOverlay = new QLabel(this);
        m_saveOverlay->setAlignment(Qt::AlignCenter);
        m_saveOverlay->setStyleSheet(
            "QLabel{"
            "  background:#ffffff;"
            "  color:#1a1a1a;"
            "  font-family:'IBM Plex Mono',monospace;"
            "  font-size:10pt; font-weight:700;"
            "  border:2px solid #2a9a3a;"
            "  border-radius:6px;"
            "  padding:8px 20px;"
            "}");
    }
    const int nb = m_blocks.size();
    const QString msg = trf(QString::fromUtf8("  ✓  %1 enregistre  ·  %2 bloc%3"))
                            .arg(QFileInfo(m_currentPath).fileName())
                            .arg(nb).arg(nb > 1 ? QLatin1String("s") : QLatin1String(""));
    m_saveOverlay->setText(msg);
    m_saveOverlay->adjustSize();
    m_saveOverlay->setFixedHeight(44);
    m_saveOverlay->move((width() - m_saveOverlay->width()) / 2,
                        (height() - 44) / 2);
    m_saveOverlay->show();
    m_saveOverlay->raise();
    QTimer::singleShot(2000, this, [this](){
        if (m_saveOverlay) m_saveOverlay->hide();
    });

    return true;
}

// ─────────────────────────────────────────────────────────────
//  Générer G-code (softkey) : calcul dans un autre fil, fenêtre
//  « Calcul du G-code » animée, puis .nc + Exécution + Simulation.
// ─────────────────────────────────────────────────────────────
void ProgrammePage::afficherMessage(const QString &txt, int ms)
{
    if (!m_saveOverlay) {
        m_saveOverlay = new QLabel(this);
        m_saveOverlay->setAlignment(Qt::AlignCenter);
        m_saveOverlay->setStyleSheet(
            "QLabel{ background:#ffffff; color:#1a1a1a; font-family:'IBM Plex Mono',monospace;"
            " font-size:10pt; font-weight:700; border:2px solid #2a9a3a; border-radius:6px; padding:8px 20px; }");
    }
    m_saveOverlay->setText(txt);
    m_saveOverlay->adjustSize();
    m_saveOverlay->setFixedHeight(44);
    m_saveOverlay->move((width() - m_saveOverlay->width()) / 2, (height() - 44) / 2);
    m_saveOverlay->show();
    m_saveOverlay->raise();
    QTimer::singleShot(ms, this, [this](){ if (m_saveOverlay) m_saveOverlay->hide(); });
}

bool ProgrammePage::genererGCode()
{
    saveCurrentBlock();
    if (!saveEncFile(m_currentPath)) return false;          // demande un nom si nouveau programme

    {   // Usinage 3D : finition dans de la matière non ébauchée ?
        QStringList av;
        for (const BlockData &b : std::as_const(m_blocks)) {
            if (b.type != BlockType::Usinage3D) continue;
            const QJsonArray ops = b.data["operations"].toArray();
            for (int i = 0; i < ops.size(); ++i) {
                const QString a = ops[i].toObject()["avertissement"].toString();
                if (!a.isEmpty()) av << QString::fromUtf8("• %1 — opération %2 : %3").arg(b.name).arg(i + 1).arg(a);
            }
        }
        if (!av.isEmpty()) {
            QMessageBox mb(QMessageBox::Warning, QString::fromUtf8("Attention"),
                           QString::fromUtf8("Une finition descend dans de la matière non ébauchée :\n\n%1\n\nGénérer le G-code quand même ?")
                               .arg(av.join("\n")), QMessageBox::NoButton, this);
            QPushButton *oui = mb.addButton(QString::fromUtf8("Oui"), QMessageBox::YesRole);
            mb.addButton(QString::fromUtf8("Non"), QMessageBox::NoRole);
            mb.exec();
            if (mb.clickedButton() != oui) return false;
        }
    }

    QStringList noms;
    QVector<double> poids;                 // un bloc 3D pèse bien plus lourd qu'un cycle 2D
    for (const BlockData &b : std::as_const(m_blocks)) {
        noms << b.name;
        poids << (b.type == BlockType::Usinage3D ? 20.0 : b.type == BlockType::BlkForm ? 0.05 : 1.0);
    }
    const QVector<BlockData> blocs = m_blocks;
    const QString base = QFileInfo(m_currentPath).baseName();
    QVector<GCodeLine> lignes;

    Progression::raz();
    CalculDialog dlg(noms, poids, this);
    QThread *fil = QThread::create([&lignes, blocs, base]{ lignes = buildGCode(blocs, base); });
    connect(fil, &QThread::finished, &dlg, [&dlg]{ dlg.terminer(); });
    Progression::enCours = true;
    fil->start();
    dlg.exec();
    fil->wait();
    delete fil;
    Progression::enCours = false;

    if (Progression::annuler) {
        Progression::raz();
        afficherMessage(QString::fromUtf8("  Calcul du G-code annulé  "), 2000);
        return false;
    }
    Progression::raz();
    writeNcFile(lignes, m_currentPath);
    emit gCodeReady(m_blocks, lignes, QFileInfo(m_currentPath).fileName());
    setGcodeAJour(true);
    afficherMessage(QString::fromUtf8("  ✓  G-code généré  ·  %1 lignes  ").arg(lignes.size()), 2000);
    return true;
}

QByteArray ProgrammePage::signatureJusqua(int index) const
{
    QCryptographicHash h(QCryptographicHash::Md5);
    for (int i = 0; i <= index && i < m_blocks.size(); ++i) {
        h.addData(QByteArray::number(int(m_blocks[i].type)));
        h.addData(QJsonDocument(m_blocks[i].data).toJson(QJsonDocument::Compact));
    }
    return h.result();
}

void ProgrammePage::validerBloc3D()
{
    saveCurrentBlock();
    const int idx = m_currentIndex;
    if (idx < 0 || idx >= m_blocks.size() || m_blocks[idx].type != BlockType::Usinage3D) return;
    // Même calcul que « Générer G-code », arrêté à ce bloc : les blocs d'avant
    // donnent la matière restante, et la mémoire du calcul est la même
    const QVector<BlockData> blocs = m_blocks.mid(0, idx + 1);
    QStringList noms; QVector<double> poids;
    for (const BlockData &b : blocs) {
        noms << b.name;
        poids << (b.type == BlockType::Usinage3D ? 20.0 : b.type == BlockType::BlkForm ? 0.05 : 1.0);
    }
    const QString base = QFileInfo(m_currentPath).baseName();
    QVector<GCodeLine> lignes;
    Progression::raz();
    CalculDialog dlg(noms, poids, this);
    QThread *fil = QThread::create([&lignes, blocs, base]{ lignes = buildGCode(blocs, base); });
    connect(fil, &QThread::finished, &dlg, [&dlg]{ dlg.terminer(); });
    Progression::enCours = true;
    fil->start();
    dlg.exec();
    fil->wait();
    delete fil;
    Progression::enCours = false;
    if (Progression::annuler) {
        Progression::raz();
        afficherMessage(QString::fromUtf8("  Calcul annulé  "), 2000);
        return;
    }
    Progression::raz();
    const int id = m_blocks[idx].id;
    QVector<GCodeLine> duBloc;
    for (const GCodeLine &l : std::as_const(lignes)) if (l.blockId == id) duBloc << l;
    m_chemins[id] = duBloc;
    m_sigValide[id] = signatureJusqua(idx);
    if (m_u3d) m_u3d->afficherChemin(duBloc);
    refreshList();
    afficherMessage(QString::fromUtf8("  ✓  Chemin outil calculé  ·  %1 lignes  ").arg(duBloc.size()), 2000);
}

void ProgrammePage::setGcodeAJour(bool ok)
{
    if (m_gcodeAJour == ok) return;
    m_gcodeAJour = ok;
    emit gcodeAJourChanged(ok);
}

void ProgrammePage::marquerModifie()
{
    if (m_affichageBloc) return;          // remplissage de l'éditeur : pas une modification
    setGcodeAJour(false);
    // Enregistrement automatique du .enc (plus de bouton « Enreg. .enc ») :
    // 1,5 s après la dernière modification, sans fenêtre ni message.
    if (m_currentPath.isEmpty()) return;  // programme sans nom : il en recevra un à la génération
    if (!m_autoSave) {
        m_autoSave = new QTimer(this);
        m_autoSave->setSingleShot(true);
        m_autoSave->setInterval(1500);
        connect(m_autoSave, &QTimer::timeout, this, [this]{
            if (m_currentPath.isEmpty()) return;
            saveCurrentBlock();
            m_autoSaving = true;
            saveEncFile(m_currentPath);
            m_autoSaving = false;
            if (m_saveOverlay) m_saveOverlay->hide();
        });
    }
    m_autoSave->start();
}

// ─────────────────────────────────────────────────────────────
//  onBlockSelected
// ─────────────────────────────────────────────────────────────
void ProgrammePage::onBlockSelected(int index)
{
    saveCurrentBlock();  // sauvegarder le bloc courant avant de changer
    if (index < 0 || index >= m_blocks.size()) return;
    m_currentIndex = index;
    if (m_selectionMode) setSelRangeTo(index);   // la selection suit le curseur (clic ou fleches)
    showBlockInEditor(index);
    updateSelectionHighlight();
    // Le clic de la liste inverse ensuite l'etat de la ligne : on repasse apres lui
    if (m_selectionMode) QTimer::singleShot(0, this, [this]{ updateSelectionHighlight(); });
}

// ─────────────────────────────────────────────────────────────
//  showBlockInEditor
// ─────────────────────────────────────────────────────────────
void ProgrammePage::showBlockInEditor(int index)
{
    // En pouces : unités des étiquettes et des cases (mm -> in) une fois le bloc affiché
    struct AdapterUnites { ProgrammePage *p; ~AdapterUnites() {
        if (Unites::pouces()) QTimer::singleShot(0, p, [q = p]{ q->adapterUnites(); }); } } adapterApres{this};
    m_pouceAff = Unites::pouces();                 // unité dans laquelle l'éditeur affiche ce bloc

    m_affichageBloc = true;
    struct FinAffichage { bool &b; ~FinAffichage(){ b = false; } } finAff{m_affichageBloc};
    CrashHandler::log(QString("showBlockInEditor index=%1 type=%2")
                          .arg(index).arg((int)m_blocks.value(index).type));
    if (index < 0 || index >= m_blocks.size()) return;
    const BlockData &b = m_blocks[index];
    // softkeys du bas : on ne garde pas celles du bloc précédent
    if (m_editor) QTimer::singleShot(0, m_editor, [ed = m_editor]{ ed->actualiserSoftkeys(); });

    // Annotation : pour tous les blocs d'usinage
    if (m_ligneNote) {
        const bool note = b.type != BlockType::BlkForm && b.type != BlockType::Titre;
        m_ligneNote->setVisible(note);
        if (m_editNote) m_editNote->setText(note ? b.data["note"].toString() : QString());
    }
    // Colonne de droite : vue 3D pour les blocs 3D, aide pour tous les autres
    modeVue3D(b.type == BlockType::Usinage3D);
    // Par défaut : cacher le schéma 3D (réaffiché seulement pour BlkForm)
    if (m_brutPreview) m_brutPreview->setVisible(false);
    if (m_helpAnim)    { m_helpAnim->stop(); m_helpAnim->setVisible(false); }
    if (m_helpLabel)   m_helpLabel->setVisible(true);

    // Transmettre les valeurs héritées du BLK FORM à l\'UnitEditor
    // (pour que les badges G soient correctement colorés et que les
    //  champs affichent la valeur héritée quand le flag local=false)
    if (m_editor && m_blkForm) {
        // valeurs du BLK FORM (dans son unité affichée) -> unité de l'éditeur
        auto aff = [this](double v) { const double mmv = blkMm(v); return m_pouceAff ? mmv / Unites::MM_PAR_POUCE : mmv; };
        m_editor->setBlkFormHerited(
            m_blkForm->origineDefinie(),
            m_blkForm->origine(),
            aff(m_blkForm->zSautBride()),
            aff(m_blkForm->zLiaison()),
            aff(m_blkForm->zApproche()),
            aff(m_blkForm->avanceLiaison()));
        m_editor->setHeritedSautBrideInc(m_blkForm->zSautBrideInc());
        m_editor->setHeritedSautBrideMachine(m_blkForm->zSautBrideMachine());
    }

    if (b.type == BlockType::BlkForm) {
        CrashHandler::log("BlkForm: setCurrentIndex(0)...");
        m_rightStack->setCurrentIndex(0);
        CrashHandler::log("BlkForm: setCurrentIndex OK");
        {
            CrashHandler::log("BlkForm: setValues...");
            // Bloc neuf (données vides) : valeurs par défaut en mm, converties
            // comme les autres pour l'affichage en pouces
            QJsonObject src = b.data;
            const std::pair<const char*, double> defs[] = {
                {"xMinus", -5}, {"xPlus", 200}, {"yMinus", -5}, {"yPlus", 150},
                {"zMinus", -50}, {"zPlus", 0}, {"zSautBride", 50}, {"zLiaison", 5},
                {"zApproche", 2}, {"avanceLiaison", 0}, {"martyr", 0.3}};
            for (const auto &d : defs)
                if (!src.contains(d.first)) src.insert(d.first, d.second);
            // Martyr : ce qui manque vient de Configuration > Programmes
            {
                const QJsonObject dm = DefautsProgramme::martyr();
                for (auto it = dm.begin(); it != dm.end(); ++it)
                    if (it.key() != "martyrMode" && it.key() != "martyr" && !src.contains(it.key()))
                        src.insert(it.key(), it.value());
            }
            // Programme d'avant le 01/01/2027 : « Limiter les profondeurs » décoché
            // (c'est à l'utilisateur de le cocher s'il le veut)
            if (!src.contains("martyrMode")) src.insert("martyrMode", "programme");
            // Copie locale + signaux bloques : sinon le 1er setValue declenche
            // saveCurrentBlock qui ecrase Z approche / saut de bride / liaison
            // du fichier avec les valeurs encore affichees (programme precedent).
            m_pouceAffBlk = Unites::pouces();
            const QJsonObject bd = Unites::convertirBloc(src, true, m_pouceAffBlk);   // mm -> unité affichée
            const QSignalBlocker blkSignals(m_blkForm);
            Unites::preparerSpins(m_blkForm, m_pouceAffBlk);            // décimales avant les valeurs
            m_blkForm->setIncPlus(0, bd["xPlusInc"].toBool(false));
            m_blkForm->setIncPlus(1, bd["yPlusInc"].toBool(false));
            m_blkForm->setIncPlus(2, bd["zPlusInc"].toBool(false));
            m_blkForm->setZSautBrideInc(bd["zSautBrideInc"].toBool(false));
            m_blkForm->setZSautBrideMachine(bd["zSautBrideMachine"].toBool(false));
            m_blkForm->setValues(
                bd["xMinus"].toDouble(-5),  bd["xPlus"].toDouble(200),
                bd["yMinus"].toDouble(-5),  bd["yPlus"].toDouble(150),
                bd["zMinus"].toDouble(-50), bd["zPlus"].toDouble(0));
            // Paramètres généraux (avec valeurs par défaut si champ absent)
            m_blkForm->setParamsGlobaux(
                bd["origineDefinie"].toBool(false),
                bd["origine"].toInt(0),
                bd["zSautBride"].toDouble(50.0),
                bd["zLiaison"].toDouble(5.0),
                bd["zApproche"].toDouble(2.0),
                bd["avanceLiaison"].toDouble(0.0),
                bd["m25RetourOrigine"].toBool(true));
            m_blkForm->setMartyr(bd["martyr"].toDouble(0.3));
            m_blkForm->setMartyrMode(bd["martyrMode"].toString("programme"));
            m_blkForm->setMartyrVoir(bd["martyrVoir"].toBool(false));
            m_blkForm->setMartyrEp(bd["martyrEp"].toDouble(10.0));
            m_blkForm->setMartyrCourses(bd["martyrCourses"].toBool(false));
            m_blkForm->setMartyrPos(0, bd["martyrX"].toDouble(0));
            m_blkForm->setMartyrPos(1, bd["martyrY"].toDouble(0));
            m_blkForm->setMartyrPos(2, bd["martyrL"].toDouble(600));
            m_blkForm->setMartyrPos(3, bd["martyrW"].toDouble(-400));
            m_blkForm->setMatierePiece(bd["matierePiece"].toString());
            m_blkForm->setModele3D(bd["modele3d"].toObject());
            CrashHandler::log("BlkForm: setValues OK");
        }
        // Afficher le schéma 3D de la pièce dans la colonne aide
        if (m_brutPreview) {
            m_brutPreview->setDimensions(
                blkMm(m_blkForm->xMinus()), blkMm(m_blkForm->xPlus()),
                blkMm(m_blkForm->yMinus()), blkMm(m_blkForm->yPlus()),
                blkMm(m_blkForm->zMinus()), blkMm(m_blkForm->zPlus()));
            m_brutPreview->setVisible(true);
            if (m_helpLabel) m_helpLabel->setVisible(false);
        }
    } else if (b.type == BlockType::Titre) {
        m_rightStack->setCurrentIndex(4);
        m_editTitre->setText(b.data["titre"].toString(b.name == "Titre" ? QString() : b.name));
        QTimer::singleShot(0, m_editTitre, [e = m_editTitre]{ e->setFocus(); e->selectAll(); });
    } else if (b.type == BlockType::InsertNc) {
        m_rightStack->setCurrentIndex(3);
        m_insNc->charger(b.data);
    } else if (b.type == BlockType::Usinage3D) {
        m_rightStack->setCurrentIndex(2);
        {
            QJsonObject blk3d;                       // origine figée du BLK FORM
            for (const BlockData &bl : std::as_const(m_blocks))
                if (bl.type == BlockType::BlkForm && !bl.data.isEmpty()) { blk3d = bl.data["modele3d"].toObject(); break; }
            m_u3d->setModeleBlk(blk3d);
        }
        m_u3d->charger(b.data);
        m_u3d->majVueSansCouches();          // rien de calculé à l'ouverture (ça ramait)
        if (m_chemins.contains(b.id)) {      // chemin déjà calculé : affiché tout de suite
            if (m_sigValide.value(b.id) == signatureJusqua(index)) m_u3d->afficherChemin(m_chemins.value(b.id));
            else m_u3d->effacerChemin(QString::fromUtf8("<span style='color:#B06000;'>Ce bloc ou un bloc d'avant a changé : "
                                                        "« Valider » pour recalculer le chemin outil</span>"));
        }
        if (b.data.isEmpty() && m_currentIndex >= 0 && m_currentIndex < m_blocks.size())
            m_blocks[m_currentIndex].data = m_u3d->donnees();
    } else if (b.type == BlockType::Contour || b.type == BlockType::PocheContour) {
        CrashHandler::log("Contour: setCurrentIndex(1)...");
        m_rightStack->setCurrentIndex(1);
        CrashHandler::log("Contour: setCurrentIndex OK");
        CrashHandler::log("Contour: load ContourData...");
        ContourData d = b.data.isEmpty() ? ContourData{} : contourFromJson(b.data);
        d.typeCycle = (b.type == BlockType::PocheContour) ? 1 : 0;
        m_editor->load(pourEditeur(d));
        CrashHandler::log("Contour: load OK");
        // Peupler b.data si vide (nouveau bloc)
        if (b.data.isEmpty() && m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) {
            m_blocks[m_currentIndex].data = depuisEditeur(contourToJson(m_editor->saveContour()), m_pouceAff, m_blocks[m_currentIndex].data);
            if (m_currentIndex < m_list->count())
                if (auto *item = m_list->item(m_currentIndex))
                    item->setText(labelForBlock(m_blocks[m_currentIndex], m_currentIndex+1));
        }
    } else {
        CrashHandler::log(QString("Poche/Trou: setCurrentIndex(1) type=%1...").arg((int)b.type));
        m_rightStack->setCurrentIndex(1);
        CrashHandler::log("Poche/Trou: setCurrentIndex OK");
        // Types perçage → TrouData
        const bool isTrouType = (b.type==BlockType::Trou
                                 || b.type==BlockType::Percage
                                 || b.type==BlockType::PercageDebourr
                                 || b.type==BlockType::Pointage
                                 || b.type==BlockType::Taraudage
                                 || b.type==BlockType::Alesage);
        const bool isFraisageTrou = estFraisageTrou(b.type);
        if (isFraisageTrou) {
            FraisageTrouData ftd = b.data.isEmpty() ? FraisageTrouData{} : fraisageTrouFromJson(b.data);
            m_editor->setBlockMode(UnitEditor::FraisageTrou);
            m_editor->setFiletMode(estFraisageFilet(b.type) ? (b.type == BlockType::FraisageFiletExt ? 2 : 1) : 0);
            m_editor->loadFraisageTrou(pourEditeur(ftd));
        } else if (isTrouType) {
            CrashHandler::log("Percage/Trou: load...");
            TrouData d = b.data.isEmpty() ? TrouData{} : trouFromJson(b.data);
            // Forcer le cycle selon le type
            if (b.type==BlockType::PercageDebourr) d.cycle = 1;
            else if (b.type==BlockType::Taraudage)  d.cycle = 3;
            else if (b.type==BlockType::Alesage)    d.cycle = 4;
            else if (b.type==BlockType::Pointage)   d.cycle = 5;
            m_editor->setBlockMode(UnitEditor::Trou);
            m_editor->load(pourEditeur(d));
            CrashHandler::log("Percage: load OK");
        } else {
            // Types poche/fraisage → PocheData
            CrashHandler::log("Poche/fraisage: load...");
            PocheData d = b.data.isEmpty() ? PocheData{} : pocheFromJson(b.data);
            // Forcer isCirculaire selon le type
            if (b.type==BlockType::PocheCirc || b.type==BlockType::RainureCirc
                || b.type==BlockType::TenonCirc) d.isCirculaire = true;
            else if (b.type==BlockType::PocheRect || b.type==BlockType::Rainure
                     || b.type==BlockType::TenonRect) d.isCirculaire = false;
            // setBlockMode PocheRect ou PocheCirc : cache le radio, fixe la visibilité
            const UnitEditor::BlockMode bm =
                (b.type==BlockType::PocheCirc) ? UnitEditor::PocheCirc : UnitEditor::PocheRect;
            m_editor->setBlockMode(bm);
            m_editor->setSurfacageMode(b.type == BlockType::Surfacage);
            m_editor->setRainureMode(b.type == BlockType::Rainure);
            m_editor->setRainureCircMode(b.type == BlockType::RainureCirc);
            m_editor->setTenonMode(b.type == BlockType::TenonRect);
            if (b.type == BlockType::TenonRect && b.data.isEmpty()) {   // nouveau : valeurs de départ
                d.longueur = 40; d.largeur = 30; d.rayonAngle = 0; d.tenBrutL = 50; d.tenBrutW = 40;
                d.tenApprocheLat = 2.0; d.recouvrement = 70; d.positionPoche = 5; d.descenteMode = 4;
            }
            if (b.type == BlockType::RainureCirc && b.data.isEmpty()) { // nouveau : valeurs de départ
                d.longueur = 60; d.largeur = 10; d.posAngulaire = 0; d.rcOuverture = 90;
                d.rcIncrement = 0; d.rcNombre = 1; d.rcRef = 0; d.recouvrement = 70;
            }
            if (b.type == BlockType::Rainure && b.data.isEmpty()) {     // nouveau : valeurs de départ
                d.rainMode = 0; d.rainCoteOuvert = 1; d.rainRef = 3; d.rainApprocheLat = 2.0; d.recouvrement = 70;
            }
            if (b.type == BlockType::Surfacage && b.data.isEmpty()) {   // nouveau : valeurs de départ
                d.surfApprocheLat = 2.0; d.recouvrement = 70; d.surfStrategie = 0;
                // tout le dessus du brut du BLK FORM : position = coin X-/Y-
                for (const BlockData &bl : std::as_const(m_blocks))
                    if (bl.type == BlockType::BlkForm && !bl.data.isEmpty()) {
                        const QJsonObject &o = bl.data;
                        const double x0 = o["xMinus"].toDouble(), y0 = o["yMinus"].toDouble();
                        const double x1 = o["xPlusInc"].toBool() ? x0 + o["xPlus"].toDouble() : o["xPlus"].toDouble();
                        const double y1 = o["yPlusInc"].toBool() ? y0 + o["yPlus"].toDouble() : o["yPlus"].toDouble();
                        if (x1 > x0 && y1 > y0) {
                            d.longueur = x1 - x0; d.largeur = y1 - y0;
                            d.posX = x0; d.posY = y0; d.posZ = o["zPlus"].toDouble();
                        }
                        break;
                    }
            }
            m_editor->load(pourEditeur(d));
            CrashHandler::log("Poche: load OK");
        }
        // Toujours forcer une sauvegarde immédiate après load :
        // - peuple b.data si vide (nouveau bloc)
        // - garantit que le label affiche les dimensions correctes
        if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) {
            BlockData &bw = m_blocks[m_currentIndex];
            const bool isTrouType2 = (bw.type==BlockType::Trou
                                      || bw.type==BlockType::Percage
                                      || bw.type==BlockType::PercageDebourr
                                      || bw.type==BlockType::Pointage
                                      || bw.type==BlockType::Taraudage
                                      || bw.type==BlockType::Alesage);
            const bool isFraisageTrou2 = estFraisageTrou(bw.type);
            if (isFraisageTrou2)
                bw.data = depuisEditeur(fraisageTrouToJson(m_editor->saveFraisageTrou()), m_pouceAff, bw.data);
            else if (isTrouType2)
                bw.data = depuisEditeur(trouToJson(m_editor->saveTrou()), m_pouceAff, bw.data);
            else
                bw.data = depuisEditeur(pocheToJson(m_editor->save()), m_pouceAff, bw.data);
            if (m_currentIndex < m_list->count())
                if (auto *item = m_list->item(m_currentIndex))
                    item->setText(labelForBlock(bw, m_currentIndex + 1));
        }
    }
}

// ─────────────────────────────────────────────────────────────
//  emitGCodeReady
// ─────────────────────────────────────────────────────────────
void ProgrammePage::emitGCodeReady()
{
    const QString baseName = m_currentPath.isEmpty()
    ? "Programme"
    : QFileInfo(m_currentPath).baseName();

    QVector<GCodeLine> lines = buildGCode(m_blocks, baseName);

    const QString name = m_currentPath.isEmpty()
                             ? "Programme"
                             : QFileInfo(m_currentPath).fileName();
    emit gCodeReady(m_blocks, lines, name);
}

// ─────────────────────────────────────────────────────────────
//  Helpers liste
// ─────────────────────────────────────────────────────────────
QString ProgrammePage::labelForBlock(const BlockData &b, int pos) const
{
    // libellé dans la langue de l'utilisateur, cotes dans l'unité affichée (mm ou pouces)
    if (Unites::pouces()) {
        BlockData c = b;
        c.data = Unites::convertirBloc(b.data, true);
        return Unites::texte(trf(labelForBlockFr(c, pos)));
    }
    return trf(labelForBlockFr(b, pos));
}

// Ø de l'outil d'un bloc de perçage (le bloc n'a pas de diamètre à lui)
static double diamOutilBloc(const QJsonObject &o)
{
    double d = o["diametre"].toDouble();
    if (d > 0) return d;
    QString t = o["toolRef"].toString().trimmed();
    if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
    bool okT = false; const int ti = t.toInt(&okT);
    if (const ToolData *td = (okT && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr)
        return 2.0 * td->Routil;
    return 0.0;
}

QString ProgrammePage::labelForBlockFr(const BlockData &b, int pos) const
{
    // pos = numéro d'ordre dans la liste (1-based), toujours à jour
    const QString num = (pos >= 0) ? QString("[%1]").arg(pos) : QString("[?]");
    switch (b.type) {
    case BlockType::BlkForm: {
        if (!b.data.isEmpty()) {
            const QJsonObject &o = b.data;
            double sx = o["xPlus"].toDouble() - o["xMinus"].toDouble();
            double sy = o["yPlus"].toDouble() - o["yMinus"].toDouble();
            double sz = qAbs(o["zMinus"].toDouble());
            if (sx > 0 || sy > 0)
                return QString("%1  Matière  %2\u00d7%3  ep%4")
                    .arg(num,
                         QString::number(sx,'f',1),
                         QString::number(sy,'f',1),
                         QString::number(sz,'f',1));
        }
        return QString("%1  Matière").arg(num);
    }
    case BlockType::PocheRect:
    case BlockType::Poche: {
        QString dim;
        if (!b.data.isEmpty()) {
            const QJsonObject &o = b.data;
            dim = QString("  %1×%2  Z%3")
                      .arg(QString::number(o["longueur"].toDouble(),'f',1),
                           QString::number(o["largeur"].toDouble(),'f',1),
                           QString::number(-std::fabs(o["profondeur"].toDouble()),'f',1));
        }
        return QString("%1  Poche rect.%2").arg(num, dim);
    }
    case BlockType::PocheCirc: {
        QString dim;
        if (!b.data.isEmpty()) {
            const QJsonObject &o = b.data;
            dim = QString("  Ø%1  Z%2")
                      .arg(o["diametre"].toDouble(),0,'f',1)
                      .arg(-std::fabs(o["profondeur"].toDouble()),0,'f',1);
        }
        return QString("%1  Poche circ.%2").arg(num, dim);
    }
    case BlockType::FraisageTrou: {
        QString dim;
        if (!b.data.isEmpty())
            dim = QString("  Ø%1  Z%2")
                      .arg(b.data["diametreFini"].toDouble(),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        return QString("%1  Fraisage trou%2").arg(num, dim);
    }
    case BlockType::FraisageFilet:
    case BlockType::FraisageFiletExt: {
        QString dim;
        if (!b.data.isEmpty()) {
            const QString nom = b.data["filNom"].toString().trimmed();
            dim = "  " + (nom.isEmpty() ? QString::fromUtf8("Ø%1×%2").arg(b.data["diametreFini"].toDouble(),0,'f',1)
                                                                      .arg(b.data["filPas"].toDouble(1.5))
                                        : nom)
                + QString("  Z%1").arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        }
        return QString("%1  %2%3").arg(num, b.type == BlockType::FraisageFiletExt
                                             ? QString::fromUtf8("Filet ext.") : QString::fromUtf8("Filet int."), dim);
    }
    case BlockType::Percage:
    case BlockType::Trou: {
        QString dim;
        if (!b.data.isEmpty()) {
            const QJsonObject &o = b.data;
            // Ø du foret : celui de l'outil (le bloc n'a pas de diamètre à lui)
            double d = o["diametre"].toDouble();
            if (d <= 0) {
                QString t = o["toolRef"].toString().trimmed();
                if (t.startsWith('T', Qt::CaseInsensitive)) t = t.mid(1);
                bool okT = false; const int ti = t.toInt(&okT);
                if (const ToolData *td = (okT && ti > 0) ? ToolDatabase::instance().toolByT(ti) : nullptr)
                    d = 2.0 * td->Routil;
            }
            dim = QString("  Ø%1  Z%2")
                      .arg(QString::number(d,'f',1),
                           QString::number(-std::fabs(o["profondeur"].toDouble()),'f',1));
        }
        return QString("%1  Percage%2").arg(num, dim);
    }
    case BlockType::PercageDebourr: {
        QString dim;
        if (!b.data.isEmpty()) {
            const QJsonObject &o = b.data;
            dim = QString("  Ø%1  Z%2")
                      .arg(diamOutilBloc(o),0,'f',1)
                      .arg(-std::fabs(o["profondeur"].toDouble()),0,'f',1);
        }
        return QString("%1  Perc. debourr.%2").arg(num, dim);
    }
    case BlockType::Pointage: {
        QString dim;
        if (!b.data.isEmpty())
            dim = QString("  Ø%1  Z%2").arg(diamOutilBloc(b.data),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        return QString("%1  Pointage%2").arg(num, dim);
    }
    case BlockType::Taraudage: {
        QString dim;
        if (!b.data.isEmpty()) {
            // « M8×1.25 » (ou « pas 1.25 ») au lieu d'un Ø0.0 sans intérêt
            const QString nom = b.data["tarTaraud"].toString();
            const double pas  = b.data["tarPas"].toDouble();
            // métrique gros pas : « M8×1.25 » ; autres normes : la désignation seule (« 1/4-20 UNC »)
            static const QRegularExpression reMgros(R"(^M\d+(\.\d+)?$)");
            QString t = nom.isEmpty() ? QString("pas %1").arg(pas)
                      : reMgros.match(nom).hasMatch() ? QString::fromUtf8("%1×%2").arg(nom).arg(pas) : nom;
            if (b.data["tarGauche"].toBool()) t += QString::fromUtf8(" à gauche");
            dim = QString("  %1  Z%2").arg(t)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        }
        return QString("%1  Taraudage%2").arg(num, dim);
    }
    case BlockType::Alesage: {
        QString dim;
        if (!b.data.isEmpty())
            dim = QString("  Ø%1  Z%2")
                      .arg(diamOutilBloc(b.data),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        return QString("%1  Alesage%2").arg(num, dim);
    }
    case BlockType::Surfacage: {
        QString dim;
        if (!b.data.isEmpty()) {
            dim = QString("  %1×%2  Z%3")
                      .arg(b.data["longueur"].toDouble(),0,'f',1)
                      .arg(b.data["largeur"].toDouble(),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
            const int l = b.data["surfLimites"].toInt(0);
            QString lim;
            if (l & 1) lim += " X-"; if (l & 2) lim += " X+"; if (l & 4) lim += " Y-"; if (l & 8) lim += " Y+";
            if (!lim.isEmpty()) dim += QString::fromUtf8("  parois :") + lim;
        }
        return QString::fromUtf8("%1  Surfaçage%2").arg(num, dim);
    }
    case BlockType::Rainure: {
        QString dim;
        if (!b.data.isEmpty()) {
            dim = QString("  %1×%2  Z%3")
                      .arg(b.data["longueur"].toDouble(),0,'f',1)
                      .arg(b.data["largeur"].toDouble(),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
            const int mo = b.data["rainMode"].toInt(0);
            if (mo == 1) dim += QString::fromUtf8(b.data["rainCoteOuvert"].toInt(1) == 0 ? "  ouverte gauche" : "  ouverte droite");
            else if (mo == 2) dim += QString::fromUtf8("  ouverte 2 côtés");
            const double ang = b.data["posAngulaire"].toDouble();
            if (std::abs(ang) > 1e-6) dim += QString::fromUtf8("  %1°").arg(ang, 0, 'f', 1);
        }
        return QString("%1  Rainure%2").arg(num, dim);
    }
    case BlockType::RainureCirc: {
        QString dim;
        if (!b.data.isEmpty())
        {
            dim = QString::fromUtf8("  Ø%1  l.%2  %3°→%4°  Z%5")
                      .arg(b.data["longueur"].toDouble(),0,'f',1)
                      .arg(b.data["largeur"].toDouble(),0,'f',1)
                      .arg(b.data["posAngulaire"].toDouble(),0,'f',1)
                      .arg(b.data["posAngulaire"].toDouble() + b.data["rcOuverture"].toDouble(90.0),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
            const int n = b.data["rcNombre"].toInt(1);
            if (n > 1) dim += QString("  x%1").arg(n);
        }
        return QString("%1  Rainure circ.%2").arg(num, dim);
    }
    case BlockType::TenonRect: {
        QString dim;
        if (!b.data.isEmpty())
            dim = QString::fromUtf8("  %1×%2  brut %3×%4  Z%5")
                      .arg(b.data["longueur"].toDouble(),0,'f',1)
                      .arg(b.data["largeur"].toDouble(),0,'f',1)
                      .arg(b.data["tenBrutL"].toDouble(),0,'f',1)
                      .arg(b.data["tenBrutW"].toDouble(),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        return QString("%1  Tenon rect.%2").arg(num, dim);
    }
    case BlockType::TenonCirc: {
        QString dim;
        if (!b.data.isEmpty())
            dim = QString("  Ø%1  Z%2")
                      .arg(b.data["diametre"].toDouble(),0,'f',1)
                      .arg(-std::fabs(b.data["profondeur"].toDouble()),0,'f',1);
        return QString("%1  Tenon circ.%2").arg(num, dim);
    }
    case BlockType::Contour: {
        if (b.data.contains("step")) {                       // Contournage 3D
            const QJsonObject st = b.data["step"].toObject();
            const int n = st["pts"].toArray().size();
            QString info = n < 2 ? QString::fromUtf8(" — choisir le contour sur le STEP")
                                 : QString("  %1").arg(st["ferme"].toBool(true) ? QString::fromUtf8("fermé") : QString::fromUtf8("ouvert"));
            const double prof = b.data["profondeur"].toDouble();
            if (n >= 2 && prof > 0) info += QString("  Z%1mm").arg(QString::number(-prof, 'f', 1));
            return QString("%1  Contournage 3D%2").arg(num).arg(info);
        }
        QString info;
        if (!b.data.isEmpty()) {
            QString name = b.data["contourName"].toString();
            QString file = b.data["contourFile"].toString();
            double prof  = b.data["profondeur"].toDouble();
            // Afficher le nom du fichier .cnt en priorité, sinon le nom du contour
            if (!file.isEmpty())
                info = QString("  %1").arg(QFileInfo(file).baseName());
            else if (!name.isEmpty())
                info = QString("  %1").arg(name);
            if (prof > 0)
                info += QString("  Z%1mm").arg(QString::number(-prof,'f',1));
        }
        const QString nomB = b.data["traceSimple"].toBool(false) ? QString("Contour") : QString::fromUtf8("Détourage");
        return QString("%1  %2%3").arg(num, nomB).arg(info.isEmpty() ? QString::fromUtf8(" — définir contour") : info);
    }
    case BlockType::PocheContour: {
        QString info;
        if (!b.data.isEmpty()) {
            const QString file = b.data["contourFile"].toString();
            if (!file.isEmpty()) info = "  " + QFileInfo(file).baseName();
            int nIl = b.data["ilotFiles"].toArray().size();
            if (b.data.contains("pocList")) {
                nIl = 0;
                for (const auto &v : b.data["pocList"].toArray()) if (v.toObject()["ilot"].toBool()) ++nIl;
            }
            if (nIl > 0) info += QString("  +%1 îlot%2").arg(nIl).arg(nIl > 1 ? "s" : "");
            const double prof = b.data["profondeur"].toDouble();
            if (prof > 0) info += QString("  Z%1mm").arg(QString::number(-prof,'f',1));
        }
        return QString("%1  Poche contour%2").arg(num).arg(info.isEmpty() ? " — définir contour" : info);
    }
    }
    if (b.type == BlockType::Usinage3D) {
        // Un bloc = une opération : « Ébauche 3D  T1  passe 1  toute la pièce »
        const QJsonArray ops = Usinage3DGenerator::operations(b.data);
        if (ops.size() != 1) {
            const QString f = b.data["fichier"].toString();
            return QString("%1  Usinage 3D%2").arg(num)
                .arg(f.isEmpty() ? QString::fromUtf8(" — choisir le fichier 3D") : "  " + QFileInfo(f).baseName());
        }
        const QJsonObject op = ops[0].toObject();
        const bool fin = !Usinage3DGenerator::estEbauche(op) && !Usinage3DGenerator::estContour(op);
        QString info = QString("  T%1").arg(op["outil"].toString());
        if (fin) info += QString("  pas %1").arg(QString::number(op["pas"].toDouble(0.3)));
        else     info += QString("  passe %1").arg(QString::number(op["passe"].toDouble(2.0)));
        const bool zone = !op["facesZone"].toArray().isEmpty() || !op["contoursZone"].toArray().isEmpty();
        const QString za = op["zoneAuto"].toString(op["zoneRelief"].toBool(false) ? QStringLiteral("relief") : QString());
        info += za == "relief" ? QString::fromUtf8("  contour du relief")
              : za == "nonplanes" ? QString::fromUtf8("  parties non planes")
              : za == "planes" ? QString::fromUtf8("  parties planes")
              : zone ? QString::fromUtf8("  zone choisie") : QString::fromUtf8("  toute la pièce");
        if (fin && op["reprise"].toBool(false))
            info += QString::fromUtf8("  reprise > %1").arg(QString::number(op["seuilReprise"].toDouble(0.05)));
        // chemin outil : calculé et toujours bon / à recalculer
        if (m_chemins.contains(b.id)) {
            const bool ok = pos >= 1 && m_sigValide.value(b.id) == signatureJusqua(pos - 1);
            info += ok ? QString::fromUtf8("  ✔") : QString::fromUtf8("  ⟳ à recalculer");
        }
        return QString("%1  %2%3").arg(num).arg(Usinage3DGenerator::nomBloc(op), info);
    }
    if (b.type == BlockType::Titre) {
        QString t = b.data["titre"].toString().trimmed();
        if (t.isEmpty()) t = QString::fromUtf8("(titre à saisir)");
        return QString("%1 %2").arg(b.data["replie"].toBool(false) ? QString::fromUtf8("▶") : QString::fromUtf8("▼"), t.toUpper());
    }
    if (b.type == BlockType::InsertNc) {
        const QString f = QFileInfo(b.data["fichier"].toString()).fileName();
        return QString::fromUtf8("%1  Insertion .nc  %2%3").arg(num)
            .arg(f.isEmpty() ? QString::fromUtf8("— choisir le fichier") : f,
                 b.data["g1g0"].toBool(false) ? QString::fromUtf8("  G1→G0") : QString());
    }
    return QString("%1  ?").arg(num);
}

void ProgrammePage::refreshList()
{
    const int savedRow = m_list->currentRow();
    m_list->blockSignals(true); m_list->clear();
    bool chapitre = false, replie = false;          // titres de chapitre (articulations)
    for (int i = 0; i < m_blocks.size(); ++i) {
        QIcon ic = blockIcon(m_blocks[i].type);
        if (m_blocks[i].type == BlockType::Usinage3D) {          // icône du cycle 3D du bloc
            const QJsonArray ops = Usinage3DGenerator::operations(m_blocks[i].data);
            if (ops.size() == 1) {
                const QJsonObject op = ops[0].toObject();
                const QString t = op["type"].toString();
                const QString f = t == "ebauche" ? "ebauche" : t == "contour" ? "contour" : t == "zconst" ? "zconst"
                                : t == "balayage" ? (op["motifBal"].toInt(0) >= 1 ? "escargot" : "balayage") : "mixte";
                ic = QIcon(":/u3d/" + f + ".png");
            }
        }
        if (m_blocks[i].type == BlockType::Contour && m_blocks[i].data["traceSimple"].toBool(false))
            ic = QIcon(":/unit/trace de contour.png");
        if (m_blocks[i].type == BlockType::Contour && m_blocks[i].data.contains("step"))
            ic = QIcon(":/u3d/contour.png");
        const bool titre = m_blocks[i].type == BlockType::Titre;
        if (titre) { chapitre = true; replie = m_blocks[i].data["replie"].toBool(false); }
        else if (chapitre && m_blocks[i].type != BlockType::BlkForm) {
            // paragraphe du chapitre : icône décalée vers la droite
            const QSize is = m_list->iconSize();
            QPixmap px(is); px.fill(Qt::transparent);
            {
                QPainter p(&px);
                const int dec = 26;
                p.setPen(QPen(QColor("#3A8F34"), 3));
                p.drawLine(QPointF(8, 0), QPointF(8, is.height()));
                ic.paint(&p, QRect(dec, 4, is.width() - dec, is.height() - 8));
            }
            ic = QIcon(px);
        }
        auto *item = new QListWidgetItem(ic, labelForBlock(m_blocks[i], i + 1));
        item->setSizeHint(QSize(0, titre ? 56 : 72));
        if (titre) {
            QFont f = item->font(); f.setBold(true); f.setPointSizeF(12); item->setFont(f);
            item->setBackground(QColor("#E3EFDA"));
            item->setForeground(QColor("#1E3D1A"));
            item->setToolTip(QString::fromUtf8("Double-clic : replier / déplier le chapitre"));
        }
        m_list->addItem(item);
        m_list->setRowHidden(i, !titre && chapitre && replie && m_blocks[i].type != BlockType::BlkForm);
    }
    m_list->blockSignals(false);
    if (m_list->count()>0) m_list->setCurrentRow(qBound(0,savedRow,m_list->count()-1));
    updateSelectionHighlight();
}

void ProgrammePage::updateSelectionHighlight()
{
    // Pendant la selection : plusieurs lignes surlignees en orange (facon TNC)
    static const QString base =
        "QListWidget{background:#FFFFFF;border:none;outline:none;}"
        "QListWidget::item{"
        "  border-bottom:1px solid #D0D0D0;"
        "  border-left:3px solid transparent;"
        "  padding:10px 14px; color:#000000;"
        "  font-size:10pt;}"
        "QListWidget::item:hover{background:#EBEBEB;}";
    const QString sel = m_selectionMode
        ? "QListWidget::item:selected{background:#FFD080;border-left:3px solid #E07000;color:#000000;}"
        : "QListWidget::item:selected{background:#D6E8FF;border-left:3px solid #0000FF;color:#0000FF;}";
    m_list->setStyleSheet(base + sel);
    m_list->blockSignals(true);
    if (m_selectionMode) {
        m_list->setSelectionMode(QAbstractItemView::MultiSelection);
        for (int i=0; i<m_list->count(); ++i)
            if (QListWidgetItem *it = m_list->item(i)) it->setSelected(m_selectedRows.contains(i));
    } else {
        m_list->setSelectionMode(QAbstractItemView::SingleSelection);
        for (int i=0; i<m_list->count(); ++i)
            if (QListWidgetItem *it = m_list->item(i)) it->setSelected(i == m_currentIndex);
    }
    m_list->blockSignals(false);
}

void ProgrammePage::addBlock(BlockData b)
{
    marquerModifie();
    int pos = (m_currentIndex>=0) ? m_currentIndex+1 : m_blocks.size();
    pos = qMax(pos, 1);
    m_blocks.insert(pos, b); refreshList(); m_list->setCurrentRow(pos);
}

// ─── Insertions ──────────────────────────────────────────────
// Dossier où ranger les .cnt / .pnt : celui du programme, sinon le dossier
// des programmes CNC12 (jamais le dossier personnel de Windows).
QString ProgrammePage::dossierDuProgramme() const
{
    return m_currentPath.isEmpty() ? dossierProgrammesDefaut()
                                   : QFileInfo(m_currentPath).absolutePath();
}

// Nom d'un nouveau .cnt / .pnt demandé UNE fois, au début ; refuse un nom déjà pris.
QString ProgrammePage::demanderNouveauFichier(const QString &titre, const QString &prefixe, const QString &ext)
{
    const QString dir = dossierDuProgramme();
    int n = 1;
    while (QFileInfo::exists(QString("%1/%2_%3.%4").arg(dir, prefixe).arg(n).arg(ext))) ++n;
    QString nm = QString("%1_%2").arg(prefixe).arg(n);
    for (;;) {
        bool ok = false;
        nm = QInputDialog::getText(this, titre, QString::fromUtf8("Nom du fichier (.%1) :").arg(ext),
                                   QLineEdit::Normal, nm, &ok).trimmed();
        if (!ok || nm.isEmpty()) return QString();
        if (nm.endsWith("." + ext, Qt::CaseInsensitive)) nm.chop(ext.size() + 1);
        static const QRegularExpression interdit(R"([\\/:*?"<>|])");
        if (nm.contains(interdit)) {
            QMessageBox::warning(this, titre, QString::fromUtf8("Caractères interdits dans un nom de fichier : \\ / : * ? \" < > |"));
            continue;
        }
        const QString chemin = dir + "/" + nm + "." + ext;
        if (QFileInfo::exists(chemin)) {
            QMessageBox::warning(this, titre, QString::fromUtf8("« %1.%2 » existe déjà dans ce dossier.\nChoisissez un autre nom.").arg(nm, ext));
            continue;
        }
        return chemin;
    }
}

// Nouveau bloc de trous (pointage, perçage, taraudage, alésage) : il reprend
// les positions du dernier bloc de trous au-dessus (point, ligne, grille,
// cercle, tableau ou fichier de points), pour ne pas tout ressaisir.
void ProgrammePage::reprendrePositionsTrous(BlockData &b)
{
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) saveCurrentBlock();
    int i = (m_currentIndex >= 0) ? qMin(m_currentIndex, int(m_blocks.size()) - 1) : int(m_blocks.size()) - 1;
    for (; i >= 0; --i) {
        const BlockData &s = m_blocks[i];
        const bool trou = s.type == BlockType::Trou || s.type == BlockType::Percage
                       || s.type == BlockType::PercageDebourr || s.type == BlockType::Pointage
                       || s.type == BlockType::Taraudage || s.type == BlockType::Alesage;
        if (!trou || s.data.isEmpty()) continue;
        const TrouData src = trouFromJson(s.data);
        TrouData d;                                   // valeurs par défaut, positions reprises
        d.positionMode  = src.positionMode;   d.fichierPoints = src.fichierPoints;
        d.posX = src.posX; d.posY = src.posY; d.posZ = src.posZ;
        d.tableauPts    = src.tableauPts;
        d.ligneP1X = src.ligneP1X; d.ligneP1Y = src.ligneP1Y; d.ligneP2X = src.ligneP2X; d.ligneP2Y = src.ligneP2Y;
        d.ligneNbPts    = src.ligneNbPts;
        d.grilleOX = src.grilleOX; d.grilleOY = src.grilleOY; d.grilleOZ = src.grilleOZ;
        d.grillePasX = src.grillePasX; d.grillePasY = src.grillePasY;
        d.grilleNbX = src.grilleNbX; d.grilleNbY = src.grilleNbY;
        d.cercleCX = src.cercleCX; d.cercleCY = src.cercleCY; d.cercleZ = src.cercleZ;
        d.cercleRayon = src.cercleRayon; d.cercleNbPts = src.cercleNbPts;
        d.cercleAngDep = src.cercleAngDep; d.cercleAngFin = src.cercleAngFin;
        b.data = trouToJson(d);
        return;
    }
}

void ProgrammePage::insertBlkForm()
{
    marquerModifie();
    for (int i=0; i<m_blocks.size(); ++i)
        if (m_blocks[i].type==BlockType::BlkForm) { m_list->setCurrentRow(i); return; }
    BlockData b; b.id=m_nextId++; b.type=BlockType::BlkForm; b.name="BlkForm";
    b.data = DefautsProgramme::blkForm();     // réglages par défaut (Configuration > Programmes)
    m_blocks.prepend(b); refreshList(); m_list->setCurrentRow(0);
}
void ProgrammePage::insertPocheRect()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::PocheRect;      b.name="Poche rect.";    addBlock(b); }
void ProgrammePage::insertPocheCirc()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::PocheCirc;      b.name="Poche circ.";    addBlock(b); }
void ProgrammePage::insertFraisageTrou()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::FraisageTrou;   b.name="Fraisage trou";  addBlock(b); }
void ProgrammePage::insertFraisageFilet(bool exterieur)
{
    BlockData b; b.id=m_nextId++;
    b.type = exterieur ? BlockType::FraisageFiletExt : BlockType::FraisageFilet;
    b.name = exterieur ? QString::fromUtf8("Filet ext.") : QString::fromUtf8("Filet int.");
    // Valeurs de départ : M10, une hélice continue, en avalant
    FraisageTrouData d;
    d.diametreFini = 10.0; d.filNom = "M10"; d.filPas = 1.5; d.profondeur = 12.0;
    d.filMode = 1; d.filNbFilets = 1; d.modeFraisage = 0; d.modeFin = 0;
    d.avanceVal = 0.05; d.avanceMode = 2; d.descenteVal = 500; d.descenteMode = 0;
    b.data = fraisageTrouToJson(d);
    addBlock(b);
}
void ProgrammePage::insertPercage()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Percage;        b.name="Percage";         reprendrePositionsTrous(b); addBlock(b); }
void ProgrammePage::insertPercageDebourr()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::PercageDebourr; b.name="Perc. debourr."; reprendrePositionsTrous(b); addBlock(b); }
void ProgrammePage::insertPointage()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Pointage;       b.name="Pointage";        reprendrePositionsTrous(b); addBlock(b); }
void ProgrammePage::insertTaraudage()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Taraudage;      b.name="Taraudage";       reprendrePositionsTrous(b); addBlock(b); }
void ProgrammePage::insertAlesage()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Alesage;        b.name="Alesage";         reprendrePositionsTrous(b); addBlock(b); }
void ProgrammePage::insertContour()
{
    // Bloc CONTOUR : la fraise suit le trait (cycle 25 TNC)
    BlockData b; b.id = m_nextId++; b.type = BlockType::Contour; b.name = "Contour";
    ContourData cd; cd.traceSimple = true; cd.surepLat = 0.0; cd.modeUsin = 1;
    cd.descenteMode = 4; cd.plongeeRapide = true;   // prise de passe hors matière : F-rapide
    b.data = contourToJson(cd);
    addBlock(b);
}
void ProgrammePage::insertDetourage()
{
    BlockData b; b.id = m_nextId++; b.type = BlockType::Contour; b.name = QString::fromUtf8("Détourage");
    ContourData cd; cd.descenteMode = 4; cd.plongeeRapide = true;   // prise de passe hors brut : F-rapide
    b.data = contourToJson(cd);
    addBlock(b);
}

// Contournage 3D : bloc Contour dont le contour est pris sur le STEP du BLK FORM
void ProgrammePage::insertContour3D()
{
    BlockData b; b.id = m_nextId++; b.type = BlockType::Contour; b.name = QString::fromUtf8("Contournage 3D");
    ContourData cd;
    cd.step = QJsonObject{{"pts", QJsonArray()}, {"ferme", true}};
    cd.contourName = QString::fromUtf8("Contour 3D");
    b.data = contourToJson(cd);
    addBlock(b);
}
void ProgrammePage::insertUsinage3D(const QString &type, int motif)
{
    saveCurrentBlock();
    // Réglages communs (zone exclue, fonds...) et outil / vitesses repris du
    // dernier bloc 3D au-dessus, de la même famille (ébauche ou finition).
    const bool eb = (type == QLatin1String("ebauche") || type == QLatin1String("contour"));
    QJsonObject data, op;
    const int dep = (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) ? m_currentIndex : int(m_blocks.size()) - 1;
    bool communs = false, outilPris = false;
    for (int i = dep; i >= 0 && (!communs || !outilPris); --i) {
        const BlockData &bk = m_blocks[i];
        if (bk.type != BlockType::Usinage3D || bk.data.isEmpty()) continue;
        if (!communs) { data = bk.data; data.remove(QStringLiteral("operations")); communs = true; }
        const QJsonArray ops = Usinage3DGenerator::operations(bk.data);
        for (int k = ops.size() - 1; k >= 0 && !outilPris; --k) {
            const QJsonObject p = ops[k].toObject();
            const bool pEb = Usinage3DGenerator::estEbauche(p) || Usinage3DGenerator::estContour(p);
            if (pEb != eb) continue;
            for (const char *c : {"outil", "s", "modeS", "avance", "modeAvance", "avPlongee", "modeAvPlongee",
                                  "passe", "pas", "recouvrement", "surepLat", "surepFond", "sensEb", "sensBal", "departEsc"})
                if (p.contains(QString::fromLatin1(c))) op[QString::fromLatin1(c)] = p[QString::fromLatin1(c)];
            outilPris = true;
        }
    }
    // Z bas de l'usinage / découpe : ceux du dernier bloc 3D (toutes familles)
    for (int i = dep, ok = 0; i >= 0 && !ok; --i) {
        if (m_blocks[i].type != BlockType::Usinage3D) continue;
        const QJsonArray ops = Usinage3DGenerator::operations(m_blocks[i].data);
        if (ops.isEmpty()) continue;
        const QJsonObject p = ops.last().toObject();
        for (const char *c : {"zBas", "zBasModele", "decoupeSous"})
            if (p.contains(QString::fromLatin1(c))) op[QString::fromLatin1(c)] = p[QString::fromLatin1(c)];
        ok = 1;
    }
    op["type"] = type;
    if (motif >= 0) op["motifBal"] = motif;
    if (eb) {
        if (!op.contains("s")) { op["s"] = 8000; op["avance"] = 1200; op["avPlongee"] = 400; }
        if (!op.contains("passe")) op["passe"] = 2.0;
        if (type == QLatin1String("contour")) {
            op["surepLat"] = 0.2; op["finCt"] = true; op["sensCt"] = 0; op["rEntreeCt"] = 3.0; op["avanceFinCt"] = 0.0;
            op.remove("recouvrement"); op.remove("surepFond");
        } else {
            if (!op.contains("recouvrement")) op["recouvrement"] = 40;
            if (!op.contains("surepLat")) op["surepLat"] = 0.3;
            if (!op.contains("surepFond")) op["surepFond"] = 0.2;
        }
    } else {
        if (!op.contains("s")) { op["s"] = 10000; op["avance"] = 1500; op["avPlongee"] = 400; }
        if (!op.contains("passe")) op["passe"] = 0.5;
        if (!op.contains("pas")) op["pas"] = 0.3;
        op["angleSep"] = 35.0;
    }
    data["operations"] = QJsonArray{op};
    BlockData b; b.id = m_nextId++; b.type = BlockType::Usinage3D;
    b.name = Usinage3DGenerator::nomBloc(op);
    b.data = data;
    addBlock(b);
}

void ProgrammePage::insertPocheContour()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::PocheContour;   b.name="Poche contour";   addBlock(b); }
void ProgrammePage::insertSurfacage()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Surfacage;      b.name="Surfacage";       addBlock(b); }
void ProgrammePage::insertInsertNc()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::InsertNc;       b.name="Insertion .nc";   addBlock(b); }
void ProgrammePage::insertTitre()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Titre;          b.name="Titre";           addBlock(b); }

// Replier / déplier un chapitre : les blocs jusqu'au titre suivant sont cachés
void ProgrammePage::basculerChapitre(int index)
{
    if (index < 0 || index >= m_blocks.size() || m_blocks[index].type != BlockType::Titre) return;
    saveCurrentBlock();
    BlockData &t = m_blocks[index];
    t.data["replie"] = !t.data["replie"].toBool(false);
    marquerModifie();
    refreshList();
    m_list->setCurrentRow(index);
}
void ProgrammePage::insertRainure()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::Rainure;        b.name="Rainure";         addBlock(b); }
void ProgrammePage::insertRainureCirc()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::RainureCirc;    b.name="Rainure circ.";   addBlock(b); }
void ProgrammePage::insertTenonRect()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::TenonRect;      b.name="Tenon rect.";     addBlock(b); }
void ProgrammePage::insertTenonCirc()
{ BlockData b; b.id=m_nextId++; b.type=BlockType::TenonCirc;      b.name="Tenon circ.";     addBlock(b); }

// ─── Copier / Coller / Couper / Supprimer ────────────────────
//  Facon TNC : la selection peut couvrir plusieurs blocs (du bloc de
//  depart jusqu'au curseur). Le BLK FORM n'est jamais copie ni coupe.
QVector<int> ProgrammePage::selectedRowsSorted() const
{
    QVector<int> rows;
    if (m_selectionMode && !m_selectedRows.isEmpty()) {
        for (int r : m_selectedRows) rows << r;
    } else if (m_currentIndex >= 0) {
        rows << m_currentIndex;
    }
    std::sort(rows.begin(), rows.end());
    QVector<int> out;
    for (int r : rows)
        if (r >= 0 && r < m_blocks.size() && m_blocks[r].type != BlockType::BlkForm) out << r;
    return out;
}
void ProgrammePage::copyBlock()
{
    const QVector<int> rows = selectedRowsSorted();
    if (rows.isEmpty()) return;
    saveCurrentBlock();          // la dernière saisie du bloc affiché part aussi dans la copie
    m_clip.clear();
    for (int r : rows) m_clip << m_blocks[r];
    m_clipboard = m_clip.first(); m_clipValid = true;
    emit clipboardChanged(true);
}
void ProgrammePage::pasteBlock()
{
    marquerModifie();
    if (m_clip.isEmpty()) return;
    saveCurrentBlock();
    int pos = (m_currentIndex >= 0) ? m_currentIndex + 1 : m_blocks.size();
    pos = qBound(1, pos, int(m_blocks.size()));
    for (const BlockData &src : std::as_const(m_clip)) {
        BlockData b = src; b.id = m_nextId++;
        m_blocks.insert(pos++, b);
    }
    m_currentIndex = -1;     // déjà enregistré : l'éditeur ne doit plus rien écrire
    refreshList();
    m_list->setCurrentRow(pos - 1);
}
void ProgrammePage::cutBlock()
{
    marquerModifie();
    const QVector<int> rows = selectedRowsSorted();
    if (rows.isEmpty()) return;
    saveCurrentBlock();
    m_clip.clear();
    for (int r : rows) m_clip << m_blocks[r];
    m_clipboard = m_clip.first(); m_clipValid = true;
    for (int i = rows.size() - 1; i >= 0; --i) m_blocks.removeAt(rows[i]);
    m_selectedRows.clear();
    // Les blocs ont glissé : l'index courant désigne maintenant un AUTRE bloc.
    // Sans ça, refreshList resélectionne la ligne et enregistre le contenu de
    // l'éditeur (bloc coupé) dans le bloc qui a pris sa place -> bloc écrasé.
    m_currentIndex = -1;
    refreshList();
    if (m_list->count() > 0) m_list->setCurrentRow(qBound(0, rows.first() - 1, m_list->count() - 1));
    emit clipboardChanged(true);
}
void ProgrammePage::deleteBlock()
{
    marquerModifie();
    if(m_currentIndex<0||m_currentIndex>=m_blocks.size()) return;
    if(m_blocks[m_currentIndex].type==BlockType::BlkForm) return;
    const int ancien = m_currentIndex;
    m_blocks.removeAt(ancien);
    m_currentIndex = -1;     // l'éditeur montre le bloc supprimé : ne rien réécrire
    refreshList();
    if(m_list->count()>0) m_list->setCurrentRow(qBound(0,ancien-1,m_list->count()-1));
}
void ProgrammePage::insertBlock()
{
    marquerModifie();
    if(m_currentIndex<0) return;
    saveCurrentBlock();
    BlockData b; b.id=m_nextId++; b.type=BlockType::Poche; b.name="Poche";
    int pos=qMax(1,m_currentIndex);
    m_blocks.insert(pos,b);
    m_currentIndex = -1;     // le bloc courant a glissé d'une ligne
    refreshList(); m_list->setCurrentRow(pos);
}

// ─── Mode sélection ──────────────────────────────────────────
void ProgrammePage::setSelRangeTo(int row)
{
    m_selectedRows.clear();
    if (m_selAnchor < 0) m_selAnchor = row;
    const int a = qMin(m_selAnchor, row), b = qMax(m_selAnchor, row);
    for (int i = a; i <= b; ++i) m_selectedRows.insert(i);
}
void ProgrammePage::beginSelection()
{ m_selectionMode=true; m_selAnchor=m_currentIndex; m_selectedRows.clear(); if(m_currentIndex>=0) m_selectedRows.insert(m_currentIndex); updateSelectionHighlight(); }
void ProgrammePage::cancelSelection()
{ m_selectionMode=false; m_selAnchor=-1; m_selectedRows.clear(); updateSelectionHighlight(); }
// ─── Flèches (01/01/2027, Jb) ───────────────────────────────
// Haut / bas : champ précédent / suivant (main.cpp). Gauche / droite au bord
// d'un champ : onglet précédent / suivant ; au premier onglet, gauche sort du
// bloc (retour à la liste des blocs) ; dans la liste, droite entre dans le bloc.
bool BlkFormWidget::navGauche()
{
    if (!m_tabs) return false;
    for (int i = m_tabs->currentIndex() - 1; i >= 0; --i)
        if (m_tabs->isTabVisible(i) && m_tabs->isTabEnabled(i)) { m_tabs->setCurrentIndex(i); return true; }
    return false;
}
bool BlkFormWidget::navDroite()
{
    if (!m_tabs) return false;
    for (int i = m_tabs->currentIndex() + 1; i < m_tabs->count(); ++i)
        if (m_tabs->isTabVisible(i) && m_tabs->isTabEnabled(i)) { m_tabs->setCurrentIndex(i); return true; }
    return false;
}
// Titre de la liste : « PROGRAMME » + nom du programme ouvert (01/01/2027)
void ProgrammePage::majTitre()
{
    if (!m_lblTitre) return;
    const QString nom = m_currentPath.isEmpty() ? TRF("(nouveau programme)")
                                                : QFileInfo(m_currentPath).completeBaseName();
    m_lblTitre->setText(QString("<span style='font-size:6pt;font-weight:700;letter-spacing:3px;'>%1</span>"
                                "&nbsp;&nbsp;<span style='font-size:11pt;font-weight:700;color:#202020;'>%2</span>")
                            .arg(TRF("PROGRAMME"), nom.toHtmlEscaped()));
    m_lblTitre->setToolTip(m_currentPath);
}

bool ProgrammePage::navGauche()
{
    if (!m_list) return false;
    saveCurrentBlock();
    m_list->setFocus(Qt::OtherFocusReason);
    return true;
}
void ProgrammePage::entrerDansBloc()
{
    if (!m_rightStack) return;
    QWidget *cw = m_rightStack->currentWidget();
    if (!cw) return;
    for (QWidget *n = cw->nextInFocusChain(); n && n != cw; n = n->nextInFocusChain()) {
        if (!cw->isAncestorOf(n) || !n->isVisible() || !n->isEnabled()) continue;
        if (!(n->focusPolicy() & Qt::TabFocus)) continue;
        if (!qobject_cast<QAbstractSpinBox *>(n) && !qobject_cast<QLineEdit *>(n)
            && !qobject_cast<QComboBox *>(n)) continue;          // premier champ à saisir
        n->setFocus(Qt::TabFocusReason);
        return;
    }
}
bool ProgrammePage::eventFilter(QObject *o, QEvent *e)
{
    if (o == m_list && e->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(e);
        if (ke->key() == Qt::Key_Right && ke->modifiers() == Qt::NoModifier) { entrerDansBloc(); return true; }
    }
    return QWidget::eventFilter(o, e);
}

void ProgrammePage::selectNextBlock()
{ int n=m_currentIndex+1; if(n>=m_blocks.size()) return; m_list->setCurrentRow(n); }
void ProgrammePage::selectPrevBlock()
{ int p=m_currentIndex-1; if(p<0) return; m_list->setCurrentRow(p); }

// ─── Clavier ─────────────────────────────────────────────────
void ProgrammePage::keyPressEvent(QKeyEvent *event)
{
    switch(event->key()) {
    case Qt::Key_Up:     selectPrevBlock(); break;
    case Qt::Key_Down:   selectNextBlock(); break;
    case Qt::Key_Escape: if(m_selectionMode) cancelSelection(); break;
    default: QWidget::keyPressEvent(event);
    }
}

// ─────────────────────────────────────────────────────────────
//  Vue 3D intégrée : seulement pour les blocs 3D. Les autres blocs
//  gardent exactement l'écran d'avant (aide, largeurs 5/4 figées).
// ─────────────────────────────────────────────────────────────
void ProgrammePage::modeVue3D(bool on)
{
    if (!m_split3d || !m_col3) return;
    if (!on && m_plein3D) pleinEcran3D(false);
    m_en3D = on;
    m_col3->setCurrentIndex(on ? 1 : 0);
    if (QSplitterHandle *hd = m_split3d->handle(1)) { hd->setEnabled(on); hd->setVisible(on); }
    const int total = qMax(900, m_split3d->width());
    const QByteArray etat = QSettings("EazyNC", "EazyNC").value("vue3d/largeurs").toByteArray();
    if (on && !etat.isEmpty()) m_split3d->restoreState(etat);
    else m_split3d->setSizes({total * 5 / 9, total * 4 / 9});
}

void ProgrammePage::pleinEcran3D(bool on)
{
    m_plein3D = on && m_en3D;
    if (m_leftPanel)  m_leftPanel->setVisible(!m_plein3D);
    if (m_colEdit) m_colEdit->setVisible(!m_plein3D);
    if (m_btnPlein) {
        const QSignalBlocker sb(m_btnPlein);
        m_btnPlein->setChecked(m_plein3D);
        m_btnPlein->setText(m_plein3D ? QString::fromUtf8("⤡  Réduire") : QString::fromUtf8("⤢  Agrandir"));
    }
    if (m_vue3d) m_vue3d->setFocus();
}

// Valeur du BLK FORM affiché -> mm (selon l'unité dans laquelle il a été affiché)
double ProgrammePage::blkMm(double v) const { return m_pouceAffBlk ? v * Unites::MM_PAR_POUCE : v; }

// L'unité a changé dans la Configuration : on enregistre le bloc ouvert avec
// l'ancienne unité, puis on le réaffiche dans la nouvelle
void ProgrammePage::actualiserUnites()
{
    if (m_pouceAff == Unites::pouces() && m_pouceAffBlk == Unites::pouces()) return;
    saveCurrentBlock();
    if (m_currentIndex >= 0 && m_currentIndex < m_blocks.size()) showBlockInEditor(m_currentIndex);
    for (int i = 0; i < m_blocks.size() && i < m_list->count(); ++i)
        if (auto *item = m_list->item(i)) item->setText(labelForBlock(m_blocks[i], i + 1));
}

// Étiquettes et aides des cases de l'éditeur de blocs et du BLK FORM : mm -> in
void ProgrammePage::adapterUnites()
{
    Unites::adapterTextes(m_editor);
    Unites::adapterTextes(m_blkForm);
    Unites::adapterTextes(m_u3d);
}
