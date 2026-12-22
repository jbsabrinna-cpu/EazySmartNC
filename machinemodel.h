#pragma once
// ═════════════════════════════════════════════════════════════
//  Modèle 3D de la machine (vues 3D Manuel / Exécution / Simulation)
//
//  Plusieurs machines, une par dossier :
//      machines/<nom>/machine.json   (+ *.ezm si modèle importé)
//  La machine active est gardée dans les réglages (« machine/active »).
//  Le dossier « machines » est cherché à côté de l'exe puis dans les
//  dossiers parents (ancien emplacement « machine/ » encore lu).
//
//  machine.json :
//    nom, source ("simple" = machine dessinée en blocs par EazyNC,
//    "importee" = pièces .ezm tirées d'un assemblage CAO), type
//    ("portique" | "table" | "col"), table { L, W, ep, matiere, trouD,
//    pas, depart }, nezHautTable, brocheD, tablePalpeurStep [x, y]
//    (palpeur d'outil par rapport au centre du dessus de table),
//    centreTableMachine [x, y], nez [x, y, z] (modèle importé).
//
//  Repère des maillages : mm, origine = centre du DESSUS de la table.
//  Pièces : bâti (fixe), portique (Y), chariot (X + Y), Z (X + Y + Z),
//  table, taraudages / rainures, chanfreins.
//  Format .ezm : "EZM1" (x y z nx ny nz) ou "EZM2" (+ r g b), nbSommets,
//  nbIndices, sommets float32, indices uint32.
// ═════════════════════════════════════════════════════════════
#include <QVector>
#include <QVector3D>
#include <QVector2D>
#include <utility>
#include <QString>
#include <QStringList>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <cmath>

// ── Réglages d'une machine (machine.json) ─────────────────────
struct MachineConfig
{
    QString nom;
    QString source = "simple";        // "simple" ou "importee"
    QString type   = "portique";      // "portique", "table", "col"
    double tableL = 1000, tableW = 1200, tableEp = 20;
    QString matiere = "acier";        // "acier", "rainures", "martyr", "alu"
    double trouD = 12, pas = 100, depart = 50;   // taraudages / rainures
    // 22/12/2026 : table de fraiseuse. 0 = toute la table.
    //  rainuresL : longueur rainurée, centrée (Bridgeport : 860 sur 1060)
    //  utileW    : largeur utile, centrée ; de chaque côté, une goulotte
    //              d'arrosage plus basse avec son rebord (Bridgeport : 315 sur 410)
    double rainuresL = 0, utileW = 0;
    double nezHaut = 130;             // nez de broche au-dessus de la table, Z machine 0
    double brocheD = 80;
    double palpD = 30, palpH = 50;    // palpeur d'outil
    bool   palpConnu = false;  double palpX = 0, palpY = 0;     // palpeur / centre table
    bool   centreConnu = false; double centreX = 0, centreY = 0; // centre table en coordonnées machine
    // Courses propres à la machine (machine.json, clé « courses ») : servent tant
    // que CNC12 n'a pas donné les siennes (machine d'exemple, CNC12 non connecté)
    bool   coursesConnues = false; double coursesX = 0, coursesY = 0, coursesZ = 0;
    QJsonObject brut;                 // tout le fichier (garde les clés inconnues)

    static QString nomsMatiere(const QString &m)
    {
        if (m == "rainures") return QString::fromUtf8("Rainures en T");
        if (m == "martyr")   return QString::fromUtf8("Martyr bois");
        if (m == "alu")      return QString::fromUtf8("Aluminium lisse");
        return QString::fromUtf8("Acier taraudé");
    }

    bool lire(const QString &dossier)
    {
        QFile f(dossier + "/machine.json");
        if (!f.open(QIODevice::ReadOnly)) return false;
        brut = QJsonDocument::fromJson(f.readAll()).object();
        const QJsonObject &o = brut;
        nom = o.value("nom").toString(QFileInfo(dossier).fileName());
        const bool aEzm = QFileInfo::exists(dossier + "/bati.ezm");
        source = o.value("source").toString(aEzm ? "importee" : "simple");
        type = o.value("type").toString("portique");
        const QJsonObject t = o.value("table").toObject();
        tableL = t.value("L").toDouble(1000); tableW = t.value("W").toDouble(1200);
        tableEp = t.value("ep").toDouble(20);
        matiere = t.value("matiere").toString("acier");
        trouD = t.value("trouD").toDouble(12); pas = t.value("pas").toDouble(100);
        depart = t.value("depart").toDouble(50);
        rainuresL = t.value("rainuresL").toDouble(0); utileW = t.value("utileW").toDouble(0);
        nezHaut = o.value("nezHautTable").toDouble(130);
        brocheD = o.value("brocheD").toDouble(80);
        const QJsonObject p = o.value("palpeur").toObject();
        palpD = p.value("D").toDouble(30); palpH = p.value("H").toDouble(50);
        const QJsonArray ps = o.value("tablePalpeurStep").toArray();
        palpConnu = ps.size() >= 2;
        if (palpConnu) { palpX = ps[0].toDouble(); palpY = ps[1].toDouble(); }
        const QJsonArray c = o.value("centreTableMachine").toArray();
        centreConnu = c.size() >= 2;
        if (centreConnu) { centreX = c[0].toDouble(); centreY = c[1].toDouble(); }
        const QJsonObject co = o.value("courses").toObject();
        coursesX = co.value("X").toDouble(0); coursesY = co.value("Y").toDouble(0); coursesZ = co.value("Z").toDouble(0);
        coursesConnues = coursesX > 0 && coursesY > 0 && coursesZ > 0;
        return true;
    }

    bool ecrire(const QString &dossier)
    {
        QJsonObject o = brut;
        o["nom"] = nom; o["source"] = source; o["type"] = type;
        QJsonObject t;
        t["L"] = tableL; t["W"] = tableW; t["ep"] = tableEp; t["matiere"] = matiere;
        t["trouD"] = trouD; t["pas"] = pas; t["depart"] = depart;
        if (rainuresL > 0) t["rainuresL"] = rainuresL; else t.remove("rainuresL");
        if (utileW > 0)    t["utileW"] = utileW;       else t.remove("utileW");
        o["table"] = t;
        o["nezHautTable"] = nezHaut; o["brocheD"] = brocheD;
        QJsonObject p; p["D"] = palpD; p["H"] = palpH; o["palpeur"] = p;
        if (palpConnu) o["tablePalpeurStep"] = QJsonArray{palpX, palpY}; else o.remove("tablePalpeurStep");
        if (centreConnu) o["centreTableMachine"] = QJsonArray{centreX, centreY}; else o.remove("centreTableMachine");
        if (!o.contains("unite")) o["unite"] = "mm";
        QDir().mkpath(dossier);
        QFile f(dossier + "/machine.json");
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
        f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
        brut = o;
        return true;
    }
};

struct MachineModel
{
    enum Piece { Bati = 0, Portique, Chariot, AxeZ, Table, Trous, Chanfreins, NbPieces };
    struct Maillage { QVector<float> v; QVector<quint32> i; int pas = 6; };   // pas 9 : + couleur r g b

    Maillage pieces[NbPieces];
    QVector3D nez;                         // nez de broche (repère table, état du modèle)
    float nezHaut = 130.f;                 // nez de broche au-dessus de la table, Z machine = 0
    float ecrouH = 24.f;                   // écrou de pince : du nez au bas du corps de broche
    QVector3D palpeurStep{-494.f, 279.f, 45.f};   // palpeur d'outil / centre du dessus de table
    bool palpeurConnu = false;
    bool centreConnu = false; QVector2D centreMachine;
    bool modeleOk = false;                 // pièces de la machine chargées
    bool tableOk = false;                  // table + trous chargés
    QString dossierActif;
    int version = 0;

    static MachineModel &i() { static MachineModel m; static bool fait = false; if (!fait) { fait = true; m.charger(); } return m; }
    bool pret() const { return modeleOk; }
    bool colonne = false;                  // fraiseuse à console : la pièce « Portique » (selle) bouge en X
    bool coursesCfgOk = false;             // courses de machine.json (machine d'exemple, sans CNC12)
    QVector3D coursesCfg;

    // ── Dossiers ──────────────────────────────────────────────
    // Dossier « machines » : à côté de l'exe ou dans un dossier parent
    static QString racine()
    {
        QDir d(QCoreApplication::applicationDirPath());
        for (int k = 0; k < 6; ++k) {
            if (QFileInfo(d.filePath("machines")).isDir()) return d.filePath("machines");
            if (!d.cdUp()) break;
        }
        // Ancien emplacement « machine/ » : on crée « machines » à côté
        const QString ancien = ancienDossier();
        if (!ancien.isEmpty()) return QFileInfo(ancien).absolutePath() + "/machines";
        return QCoreApplication::applicationDirPath() + "/machines";
    }
    static QString ancienDossier()
    {
        QDir d(QCoreApplication::applicationDirPath());
        for (int k = 0; k < 6; ++k) {
            if (QFileInfo::exists(d.filePath("machine/machine.json"))) return d.filePath("machine");
            if (!d.cdUp()) break;
        }
        return QString();
    }
    static QStringList liste()
    {
        QStringList l;
        const QDir r(racine());
        for (const QString &n : r.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase))
            if (QFileInfo::exists(r.filePath(n + "/machine.json"))) l << n;
        return l;
    }
    static QString nomActif()
    {
        QSettings s("EazyNC", "EazyNC");
        const QString n = s.value("machine/active").toString();
        const QStringList l = liste();
        if (!n.isEmpty() && l.contains(n)) return n;
        return l.isEmpty() ? QString() : l.first();
    }
    static void setNomActif(const QString &n) { QSettings s("EazyNC", "EazyNC"); s.setValue("machine/active", n); }
    static QString dossier()
    {
        const QString n = nomActif();
        if (!n.isEmpty()) return racine() + "/" + n;
        return ancienDossier();
    }

    // ── Lecture des maillages ─────────────────────────────────
    static bool lireEzm(const QString &f, Maillage &m)
    {
        QFile fi(f);
        if (!fi.open(QIODevice::ReadOnly)) return false;
        const QByteArray tete = fi.read(12);
        if (tete.size() < 12 || !(tete.startsWith("EZM1") || tete.startsWith("EZM2"))) return false;
        m.pas = tete.startsWith("EZM2") ? 9 : 6;                     // EZM2 : couleur par sommet
        quint32 nv = 0, ni = 0;
        memcpy(&nv, tete.constData() + 4, 4); memcpy(&ni, tete.constData() + 8, 4);
        m.v.resize(int(nv) * m.pas); m.i.resize(int(ni));
        const qint64 oct = qint64(nv) * m.pas * 4;
        if (fi.read(reinterpret_cast<char*>(m.v.data()), oct) != oct) return false;
        if (fi.read(reinterpret_cast<char*>(m.i.data()), qint64(ni) * 4) != qint64(ni) * 4) return false;
        return true;
    }

    void recharger() { for (Maillage &m : pieces) m = Maillage(); modeleOk = tableOk = false; charger(); }
    // Aperçu d'une machine simple pas encore enregistrée (page Configuration)
    void apercuSimple(const MachineConfig &c)
    {
        for (Maillage &m : pieces) m = Maillage();
        modeleOk = tableOk = false;
        nezHaut = float(c.nezHaut);
        dessinerSimple(c);
        ++version;
    }

    void charger()
    {
        const QString d = dossier();
        dossierActif = d;
        // Première fois : la machine choisie devient la machine active enregistrée
        // (sinon une machine ajoutée plus tard, plus haut dans l'ordre, prendrait sa place)
        if (QSettings("EazyNC", "EazyNC").value("machine/active").toString().isEmpty() && !nomActif().isEmpty())
            setNomActif(nomActif());
        MachineConfig c;
        if (d.isEmpty() || !c.lire(d)) { qDebug() << "[MACHINE3D] aucune machine configurée"; ++version; return; }
        nezHaut = float(c.nezHaut);
        ecrouH = float(c.brut.value("ecrouH").toDouble(24.0));
        palpeurConnu = c.palpConnu;
        palpeurStep = QVector3D(float(c.palpX), float(c.palpY), 45.f);
        centreConnu = c.centreConnu;
        centreMachine = QVector2D(float(c.centreX), float(c.centreY));
        colonne = false;
        coursesCfgOk = c.coursesConnues;
        coursesCfg = QVector3D(float(c.coursesX), float(c.coursesY), float(c.coursesZ));
        if (c.source == "importee") {
            const QJsonArray n = c.brut.value("nez").toArray();
            if (n.size() == 3) nez = QVector3D(float(n[0].toDouble()), float(n[1].toDouble()), float(n[2].toDouble()));
            const char *noms[4] = {"bati", "portique", "chariot", "z"};
            bool ok = true;
            for (int k = 0; k < 4; ++k) ok = lireEzm(QString("%1/%2.ezm").arg(d, noms[k]), pieces[k]) && ok;
            modeleOk = ok;
            tableOk = lireEzm(d + "/table.ezm", pieces[Table]) && lireEzm(d + "/trous.ezm", pieces[Trous]);
            lireEzm(d + "/chanfreins.ezm", pieces[Chanfreins]);
        } else {
            dessinerSimple(c);
        }
        qDebug() << "[MACHINE3D]" << c.nom << c.source << (modeleOk ? "prête" : "incomplète") << "depuis" << d;
        ++version;
    }

    // ── Machine simple dessinée en blocs ──────────────────────
    struct Pinceau {
        Maillage &m; float r = 0.5f, g = 0.5f, b = 0.5f;
        void sommet(const QVector3D &p, const QVector3D &n) { m.v << p.x() << p.y() << p.z() << n.x() << n.y() << n.z() << r << g << b; }
        void quad(const QVector3D &a, const QVector3D &bb, const QVector3D &c, const QVector3D &d, const QVector3D &n)
        {
            const quint32 o = quint32(m.v.size() / 9);
            sommet(a, n); sommet(bb, n); sommet(c, n); sommet(d, n);
            m.i << o << o + 1 << o + 2 << o << o + 2 << o + 3;
        }
        void boite(float x0, float y0, float z0, float x1, float y1, float z1)
        {
            if (x0 > x1) std::swap(x0, x1);
            if (y0 > y1) std::swap(y0, y1);
            if (z0 > z1) std::swap(z0, z1);
            quad({x0,y0,z1},{x1,y0,z1},{x1,y1,z1},{x0,y1,z1},{0,0,1});
            quad({x0,y0,z0},{x0,y1,z0},{x1,y1,z0},{x1,y0,z0},{0,0,-1});
            quad({x1,y0,z0},{x1,y1,z0},{x1,y1,z1},{x1,y0,z1},{1,0,0});
            quad({x0,y0,z0},{x0,y0,z1},{x0,y1,z1},{x0,y1,z0},{-1,0,0});
            quad({x0,y1,z0},{x0,y1,z1},{x1,y1,z1},{x1,y1,z0},{0,1,0});
            quad({x0,y0,z0},{x1,y0,z0},{x1,y0,z1},{x0,y0,z1},{0,-1,0});
        }
        void cylindre(float cx, float cy, float z0, float z1, float rr, int n = 36)
        {
            for (int k = 0; k < n; ++k) {
                const float a0 = 2.f * 3.14159265f * k / n, a1 = 2.f * 3.14159265f * (k + 1) / n;
                const QVector3D n0(cosf(a0), sinf(a0), 0), n1(cosf(a1), sinf(a1), 0);
                const QVector3D nm = (n0 + n1).normalized();
                quad({cx + rr*n0.x(), cy + rr*n0.y(), z0}, {cx + rr*n1.x(), cy + rr*n1.y(), z0},
                     {cx + rr*n1.x(), cy + rr*n1.y(), z1}, {cx + rr*n0.x(), cy + rr*n0.y(), z1}, nm);
            }
            disque(cx, cy, z1, rr, n);
            disque(cx, cy, z0, rr, n, true);
        }
        void disque(float cx, float cy, float z, float rr, int n = 24, bool dessous = false)
        {
            const quint32 o = quint32(m.v.size() / 9);
            const QVector3D nz(0, 0, dessous ? -1.f : 1.f);
            sommet({cx, cy, z}, nz);
            for (int k = 0; k <= n; ++k) {
                const float a = 2.f * 3.14159265f * k / n;
                sommet({cx + rr * cosf(a), cy + rr * sinf(a), z}, nz);
            }
            for (int k = 0; k < n; ++k) {
                if (dessous) m.i << o << o + 2 + k << o + 1 + k;
                else         m.i << o << o + 1 + k << o + 2 + k;
            }
        }
    };

    void dessinerSimple(const MachineConfig &c)
    {
        colonne = (c.type == "col");
        coursesCfgOk = c.coursesConnues;
        coursesCfg = QVector3D(float(c.coursesX), float(c.coursesY), float(c.coursesZ));
        for (Maillage &mm : pieces) { mm = Maillage(); mm.pas = 9; }
        const float L = float(c.tableL), W = float(c.tableW), E = float(c.tableEp);
        const float H = float(c.nezHaut), rb = float(qMax(20.0, c.brocheD * 0.5));
        nez = QVector3D(0, 0, H);
        auto pin = [this](Piece p, float r, float g, float b) { Pinceau q{pieces[p]}; q.r = r; q.g = g; q.b = b; return q; };

        // Table et sa matière
        {
            float r = 0.62f, g = 0.64f, b = 0.68f;
            if (c.matiere == "martyr") { r = 0.80f; g = 0.66f; b = 0.45f; }
            if (c.matiere == "alu" || c.matiere == "rainures") { r = 0.72f; g = 0.74f; b = 0.77f; }
            Pinceau t = pin(Table, r, g, b);
            const float Wu = (c.utileW > 0 && c.utileW < W) ? float(c.utileW) : W;   // largeur utile
            t.boite(-L/2, -Wu/2, -E, L/2, Wu/2, 0);
            if (Wu < W) {
                // Goulottes d'arrosage de chaque côté : fond plus bas, rebord extérieur
                const float fond = -qMin(25.f, E * 0.5f), reb = qMin(12.f, (W - Wu) * 0.25f);
                t.boite(-L/2, -W/2, -E, L/2, -Wu/2, fond);
                t.boite(-L/2, Wu/2, -E, L/2, W/2, fond);
                t.boite(-L/2, -W/2, fond, L/2, -W/2 + reb, -4.f);
                t.boite(-L/2, W/2 - reb, fond, L/2, W/2, -4.f);
            }
            Pinceau tr = pin(Trous, 0.10f, 0.10f, 0.11f);
            Pinceau ch = pin(Chanfreins, 0.80f, 0.82f, 0.85f);
            const float p = float(qMax(5.0, c.pas)), d0 = float(qMax(0.0, c.depart)), rt = float(qMax(1.0, c.trouD)) * 0.5f;
            if (c.matiere == "acier") {
                for (float x = -L/2 + d0; x <= L/2 - rt; x += p)
                    for (float y = -W/2 + d0; y <= W/2 - rt; y += p) {
                        ch.disque(x, y, 0.05f, rt * 1.25f, 20);
                        tr.disque(x, y, 0.08f, rt, 20);
                    }
            } else if (c.matiere == "rainures") {
                const float Lr = (c.rainuresL > 0 && c.rainuresL < L) ? float(c.rainuresL) : L;
                for (float y = -W/2 + d0; y <= W/2 - rt; y += p)
                    if (qAbs(y) + rt <= Wu / 2 + 0.01f)               // seulement dans la largeur utile
                        tr.boite(-Lr/2, y - rt, 0.02f, Lr/2, y + rt, 0.06f);
            }
        }
        const float gris[3] = {0.40f, 0.43f, 0.47f}, clair[3] = {0.70f, 0.74f, 0.79f};
        const float zb = H + 170.f;                  // dessous de la poutre
        const float yp = rb + 45.f;                  // face avant de la poutre
        if (c.type == "col") {
            // Fraiseuse à console type Bridgeport (22/12/2026), d'après les plans
            // JET / Bridgeport : socle, colonne, console (genou) avec son vérin,
            // selle, table longue ; en haut la tourelle, le coulisseau (ram) et la
            // tête (carter de poulies, moteur), la broche sort du fourreau.
            // Dans la vue la pièce (table) reste fixe : la colonne, la console et
            // la tête bougent en X / Y (pièces Chariot), le fourreau en Z (AxeZ).
            // La selle bouge en X sous la table et suit la table en Y : pièce
            // « Portique », qui ne bouge qu'en X pour une fraiseuse (colonne = true).
            const float peinture[3] = {0.47f, 0.52f, 0.57f};    // gris bleuté Bridgeport
            const float fonte[3]    = {0.38f, 0.42f, 0.47f};
            const float acier[3]    = {0.72f, 0.75f, 0.79f};
            const float noir[3]     = {0.16f, 0.17f, 0.19f};
            auto p3 = [&](Piece pc, const float *k) { return pin(pc, k[0], k[1], k[2]); };
            const float rq = qMax(45.f, rb);                 // fourreau
            const float zSel  = -E - 110.f;                  // dessous de la selle
            const float zCon  = zSel - 360.f;                // dessous de la console
            const float zSol  = zCon - 470.f;                // dessus du socle
            // Face avant de la colonne : la table (demi-largeur) plus la demi-course Y
            // et un jeu, pour qu'elle ne rentre jamais dans la colonne en bout de course
            const float demiY = 0.5f * float(c.coursesConnues ? c.coursesY : 305.0);
            const float yCol  = W / 2 + demiY + 60.f;
            const float yDos  = yCol + 560.f;                // dos de la colonne
            const float zTete = H + 260.f;                   // bas du carter de tête
            const float zRam  = H + 620.f;                   // dessous du coulisseau
            // Selle (sous la table, glissières en Y)
            {
                Pinceau sel = p3(Portique, peinture);
                sel.boite(-260, -W / 2 - 60, zSel, 260, W / 2 + 90, -E - 18);
                Pinceau gl = p3(Portique, acier);
                gl.boite(-230, -W / 2 - 40, -E - 18, -170, W / 2 + 70, -E);
                gl.boite(170, -W / 2 - 40, -E - 18, 230, W / 2 + 70, -E);
                Pinceau vol = p3(Bati, noir);                     // volant X au bout de la table
                vol.cylindre(-L / 2 - 40, 0, -E - 70, -E - 50, 55);
                vol.cylindre(L / 2 + 40, 0, -E - 70, -E - 50, 55);
            }
            // Console (genou) : glisse sur la colonne, vérin dessous
            {
                Pinceau con = p3(Chariot, peinture);
                con.boite(-240, -W / 2 - 40, zCon, 240, yCol, zSel);
                con.boite(-170, -W / 2 - 160, zSel - 150, 170, -W / 2 - 40, zSel);   // nez de la console (manivelle Y)
                Pinceau vol = p3(Chariot, noir);
                vol.cylindre(0, -W / 2 - 200, zSel - 120, zSel - 90, 60);
                Pinceau verin = p3(Chariot, acier);
                verin.cylindre(0, 0, zSol, zCon, 55);
                Pinceau pied = p3(Chariot, fonte);
                pied.cylindre(0, 0, zSol, zSol + 120, 110);
            }
            // Socle et colonne
            {
                Pinceau soc = p3(Chariot, fonte);
                soc.boite(-330, -W / 2 - 260, zSol - 120, 330, yDos + 60, zSol);
                Pinceau col = p3(Chariot, peinture);
                col.boite(-260, yCol, zSol, 260, yDos, zRam - 70);
                Pinceau gl = p3(Chariot, acier);                      // glissières de la console
                gl.boite(-200, yCol - 12, zCon - 40, -140, yCol, zRam - 260);
                gl.boite(140, yCol - 12, zCon - 40, 200, yCol, zRam - 260);
                Pinceau arm = p3(Chariot, fonte);                     // armoire / porte latérale
                arm.boite(260, yCol + 120, zSol + 600, 285, yCol + 420, zSol + 1000);
            }
            // Tourelle, coulisseau (ram), tête
            {
                Pinceau tour = p3(Chariot, fonte);
                tour.cylindre(0, yCol + 280, zRam - 70, zRam, 250);
                Pinceau ram = p3(Chariot, peinture);
                ram.boite(-150, -120, zRam, 150, yDos + 120, zRam + 200);
                ram.boite(-120, -170, zTete + 160, 120, -40, zRam + 60);      // adaptateur avant du ram
                Pinceau tete = p3(Chariot, peinture);
                tete.boite(-140, -150, zTete, 140, 150, zTete + 330);        // corps de tête (fourreau)
                tete.boite(-190, -230, zTete + 330, 190, 210, zTete + 460);  // carter de poulies
                Pinceau mot = p3(Chariot, fonte);
                mot.cylindre(0, 70, zTete + 460, zTete + 760, 125);          // moteur
                mot.cylindre(0, 70, zTete + 760, zTete + 790, 95);
                Pinceau lev = p3(Chariot, noir);                              // levier de fourreau
                lev.boite(140, -20, zTete + 120, 330, 20, zTete + 150);
            }
        } else {
            // Portique : bâti fixe (portique mobile en Y) ou portique fixe (table mobile)
            const bool tableMobile = (c.type == "table");
            Pinceau bati = pin(tableMobile ? Portique : Bati, 0.33f, 0.35f, 0.38f);
            const float yb0 = tableMobile ? -W : -W/2 - 60, yb1 = tableMobile ? W : W/2 + 60;
            bati.boite(-L/2 - 80, yb0, -E - 160, L/2 + 80, yb1, -E - 40);
            Pinceau rail = pin(tableMobile ? Portique : Bati, gris[0], gris[1], gris[2]);
            for (int s : {-1, 1}) {
                rail.boite(s * (L/2 + 20), yb0, -E - 40, s * (L/2 + 75), yb1, 20);
                Pinceau tige = pin(tableMobile ? Portique : Bati, 0.85f, 0.86f, 0.88f);
                tige.boite(s * (L/2 + 35), yb0, 20, s * (L/2 + 60), yb1, 32);
            }
            if (tableMobile) {
                Pinceau sel = pin(Bati, clair[0], clair[1], clair[2]);
                sel.boite(-L/2 * 0.8f, -W/2 * 0.9f, -E - 40, L/2 * 0.8f, W/2 * 0.9f, -E);
            }
            Pinceau por = pin(Portique, clair[0], clair[1], clair[2]);
            for (int s : {-1, 1})
                por.boite(s * (L/2 + 20), yp - 30, 32, s * (L/2 + 75), yp + 130, zb + 150);
            por.boite(-L/2 - 75, yp, zb, L/2 + 75, yp + 100, zb + 150);
            Pinceau rp = pin(Portique, 0.85f, 0.86f, 0.88f);
            rp.boite(-L/2 - 20, yp - 8, zb + 20, L/2 + 20, yp, zb + 40);
            rp.boite(-L/2 - 20, yp - 8, zb + 110, L/2 + 20, yp, zb + 130);
            Pinceau cha = pin(Chariot, 0.30f, 0.45f, 0.72f);
            cha.boite(-95, rb + 15, zb - 30, 95, yp - 8, zb + 180);
        }
        // Ensemble broche (Z) : plaque, broche, moteur ; l'écrou de pince est dessiné avec l'outil
        if (c.type == "col") {
            // Fourreau chromé qui sort de la tête, nez de broche
            Pinceau fo = pin(AxeZ, 0.80f, 0.82f, 0.85f);
            fo.cylindre(0, 0, H + 70, H + 380, qMax(45.f, rb));
            Pinceau nz = pin(AxeZ, 0.13f, 0.13f, 0.14f);
            nz.cylindre(0, 0, H + 24, H + 70, qMax(45.f, rb) * 0.7f);
        } else {
        Pinceau pl = pin(AxeZ, 0.40f, 0.65f, 0.30f);
        pl.boite(-70, rb, H + 24, 70, rb + 15, H + 340);
        Pinceau br = pin(AxeZ, 0.13f, 0.13f, 0.14f);
        br.cylindre(0, 0, H + 24, H + 250, rb);
        Pinceau mo = pin(AxeZ, 0.22f, 0.23f, 0.25f);
        mo.cylindre(0, 0, H + 250, H + 310, rb * 0.75f);
        }
        modeleOk = true;
        tableOk = true;
    }
};
