// ─────────────────────────────────────────────────────────────
//  HelpAnimWidget — dessins d'aide animés (voir helpanimwidget.h)
//  Repère virtuel 400 x 280, mis à l'échelle dans le cadre AIDE.
// ─────────────────────────────────────────────────────────────
#include "helpanimwidget.h"
#include "translator.h"

#include <QPainter>
#include <QPainterPath>
#include <QTransform>
#include <QFontMetricsF>
#include <QSet>
#include <QFile>
#include <QMovie>
#include <QtMath>
#include <QVector>
#include <algorithm>
#include <cmath>

namespace {
const QColor kFond   (0xEB, 0xEB, 0xEB);
const QColor kMat    (0xA9, 0xAF, 0xB6);
const QColor kHach   (0x8E, 0x94, 0x9C);
const QColor kBord   (0x5E, 0x64, 0x6B);
const QColor kOutil  (0xE3, 0xB5, 0x05);
const QColor kOutilB (0x7A, 0x62, 0x00);
const QColor kQueue  (0x9C, 0x9C, 0x9C);
const QColor kAvance (0x00, 0x9A, 0x00);
const QColor kRapide (0xD0, 0x28, 0x28);
const QColor kCote   (0x50, 0x50, 0x50);
const QColor kActif  (0x00, 0x58, 0xC8);
const QColor kSurep  (0xF0, 0x8A, 0x24);
const QColor kBride  (0x4A, 0x4F, 0x55);

constexpr double W = 400.0, H = 280.0;

double seg(double t, double a, double b)
{
    if (t <= a) return 0.0;
    if (t >= b) return 1.0;
    return (t - a) / (b - a);
}

void setPx(QPainter &p, int px, bool bold = false)
{
    QFont f = p.font();
    f.setPixelSize(px);
    f.setBold(bold);
    p.setFont(f);
}

void texteFond(QPainter &p, const QPointF &pos, const QString &txt0,
               const QColor &c, bool bold, Qt::Alignment al = Qt::AlignLeft)
{
    if (txt0.isEmpty()) return;
    const QString txt = trf(txt0);
    setPx(p, 12, bold);
    const QFontMetricsF fm(p.font());
    const double w = fm.horizontalAdvance(txt), h = fm.height();
    double x = pos.x();
    if (al & Qt::AlignRight)   x -= w;
    if (al & Qt::AlignHCenter) x -= w / 2;
    const QRectF r(x - 2, pos.y() - h / 2 - 1, w + 4, h + 2);
    p.setPen(Qt::NoPen);
    QColor bg = kFond; bg.setAlpha(215);
    p.setBrush(bg);
    p.drawRoundedRect(r, 2, 2);
    p.setPen(c);
    p.drawText(r, Qt::AlignCenter, txt);
}

// Trajet partiel le long d'un chemin (0..u), échantillonné
QPainterPath cheminPartiel(const QPainterPath &path, double u, int n = 160)
{
    QPainterPath out;
    if (u <= 0.0) return out;
    out.moveTo(path.pointAtPercent(0.0));
    const int steps = std::max(2, int(n * u));
    for (int i = 1; i <= steps; ++i)
        out.lineTo(path.pointAtPercent(std::min(1.0, u * i / steps)));
    return out;
}
} // namespace

// ─────────────────────────────────────────────────────────────
HelpAnimWidget::HelpAnimWidget(QWidget *parent) : QWidget(parent)
{
    setMinimumSize(160, 112);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_timer.setInterval(33);
    connect(&m_timer, &QTimer::timeout, this, QOverload<>::of(&QWidget::update));
}

QString HelpAnimWidget::cheminGif(const QString &key)
{
    return QStringLiteral(":/help_anim/help_anim/%1.gif").arg(key);
}

bool HelpAnimWidget::hasScene(const QString &key)
{
    if (!key.isEmpty() && QFile::exists(cheminGif(key))) return true;
    return sceneDessinee(key);
}

// Scène dessinée par le programme (QPainter), indépendante des GIF
bool HelpAnimWidget::sceneDessinee(const QString &key)
{
    if (key.startsWith("posref_") || key.startsWith("posang_")) return true;
    static const QSet<QString> keys = {
        "mode_plongee", "plongee_0", "plongee_1", "plongee_2",
        "prof_passe", "profondeur", "approche", "recouvrement",
        "surep_lat", "surep_fond", "fraisage_0", "fraisage_1",
        "rayon_angle", "longueur_largeur", "diametre", "surep_lat_circ",
        "surf_cotes", "surf_profondeur", "surf_passe", "surf_surep_fond", "surf_surep_lat",
        "surf_rayon", "surf_recouvrement", "surf_app_lat", "surf_limites",
        "surf_strat_0", "surf_strat_1", "surf_strat_2", "surf_strat_3", "surf_strat_4",
        "rain_cotes", "rain_mode_0", "rain_mode_1", "rain_mode_2", "rain_ref", "rain_angle",
        "rc_cotes", "rc_ref", "rc_angles", "rc_repet", "rc_usinage",
        "h_approche", "h_saut_abs", "h_saut_inc", "h_saut_max", "h_liaison", "liaison_entre",
        "h_retour", "h_repos"
    };
    if (key.startsWith("fil_") || key.startsWith("ten_")) return true;
    return keys.contains(key);
}

bool HelpAnimWidget::setScene(const QString &key)
{
    if (!hasScene(key)) { stop(); return false; }
    if (key != m_key) {
        stop();
        m_key = key;
        m_clock.restart();
        // Animation 3D pré-calculée (GIF) prioritaire sur le dessin.
        // Hors français : GIF de la langue (help_anim/<langue>/) s'il existe,
        // sinon le dessin (ses textes sont traduits) quand il y en a un.
        QString gif = cheminGif(key);
        if (!Translator::instance().estFrancais()) {
            const QString gifLangue = QStringLiteral(":/help_anim/help_anim/%1/%2.gif")
                                          .arg(Translator::instance().language(), key);
            if (QFile::exists(gifLangue)) gif = gifLangue;
            else if (sceneDessinee(key)) gif.clear();
        }
        if (!gif.isEmpty() && QFile::exists(gif)) {
            m_movie = new QMovie(gif, QByteArray(), this);
            m_movie->setCacheMode(QMovie::CacheAll);
            connect(m_movie, &QMovie::frameChanged, this, QOverload<>::of(&QWidget::update));
            m_movie->start();
        }
    }
    if (m_movie) { update(); return true; }
    if (!m_clock.isValid()) m_clock.start();
    if (!m_timer.isActive()) m_timer.start();
    update();
    return true;
}

void HelpAnimWidget::stop()
{
    m_timer.stop();
    if (m_movie) {
        m_movie->stop();
        m_movie->deleteLater();
        m_movie = nullptr;
    }
    m_key.clear();
}

void HelpAnimWidget::hideEvent(QHideEvent *)
{
    m_timer.stop();
    if (m_movie) m_movie->setPaused(true);
}

void HelpAnimWidget::showEvent(QShowEvent *)
{
    if (m_movie) { m_movie->setPaused(false); return; }
    if (!m_key.isEmpty()) m_timer.start();
}

double HelpAnimWidget::phase() const
{
    if (!m_clock.isValid()) return 0.0;
    const double s = m_clock.elapsed() / 1000.0;
    return std::fmod(s, m_period) / m_period;
}

void HelpAnimWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), kFond);
    if (m_key.isEmpty()) return;

    // Animation 3D : image courante mise à l'échelle du cadre
    if (m_movie) {
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        const QPixmap px = m_movie->currentPixmap();
        if (!px.isNull()) {
            const QSize sz = px.size().scaled(size(), Qt::KeepAspectRatio);
            const QRect r(QPoint((width() - sz.width()) / 2, (height() - sz.height()) / 2), sz);
            p.drawPixmap(r, px);
        }
        return;
    }

    const double s = std::min(width() / W, height() / H);
    p.translate((width() - W * s) / 2.0, (height() - H * s) / 2.0);
    p.scale(s, s);

    const double t = phase();
    if (m_key == "plongee_0" || m_key == "mode_plongee") scenePlongee(p, t, 0);
    else if (m_key == "plongee_1")        scenePlongee(p, t, 1);
    else if (m_key == "plongee_2")        scenePlongee(p, t, 2);
    else if (m_key == "prof_passe")       scenePasses(p, t, true);
    else if (m_key == "profondeur")       scenePasses(p, t, false);
    else if (m_key == "approche")         sceneApproche(p, t);
    else if (m_key == "recouvrement")     sceneRecouvrement(p, t);
    else if (m_key == "surep_lat")        sceneSurepLat(p, t);
    else if (m_key == "surep_fond")       sceneSurepFond(p, t);
    else if (m_key == "fraisage_0")       sceneFraisage(p, t, true);
    else if (m_key == "fraisage_1")       sceneFraisage(p, t, false);
    else if (m_key == "rayon_angle")      sceneRayon(p, t);
    else if (m_key == "longueur_largeur") sceneLongueur(p, t);
    else if (m_key == "diametre")         sceneDiametre(p, t);
    else if (m_key == "surep_lat_circ")   sceneSurepLatCirc(p, t);
    else if (m_key.startsWith("rain_"))    sceneRainure(p, t, m_key);
    else if (m_key.startsWith("rc_"))      sceneRainureCirc(p, t, m_key);
    else if (m_key.startsWith("fil_"))     sceneFiletage(p, t, m_key);
    else if (m_key.startsWith("ten_"))     sceneTenon(p, t, m_key);
    else if (m_key.startsWith("h_") || m_key == "liaison_entre") sceneHauteurs(p, t, m_key);
    else if (m_key == "surf_cotes")        sceneSurfCotes(p, t);
    else if (m_key == "surf_profondeur")   sceneSurfPasses(p, t, false);
    else if (m_key == "surf_passe")        sceneSurfPasses(p, t, true);
    else if (m_key == "surf_surep_fond")   sceneSurfSurepFond(p, t);
    else if (m_key == "surf_surep_lat")    sceneSurfSurepLat(p, t);
    else if (m_key == "surf_rayon")        sceneSurfRayon(p, t);
    else if (m_key == "surf_recouvrement") sceneSurfRecouvrement(p, t);
    else if (m_key == "surf_app_lat")      sceneSurfApproche(p, t);
    else if (m_key == "surf_limites")
        sceneSurfVueDessus(p, t, 0, 2 | 8, QString::fromUtf8("Parois (limites)"),
                           QString::fromUtf8("Contre une paroi l'outil s'arrête, il sort par les côtés libres"));
    else if (m_key.startsWith("surf_strat_")) {
        static const char *titres[5] = {
            "Aller-retour, changement de ligne dehors", "Aller-retour, changement de ligne en bord",
            "Un sens, retour dehors en rapide", "Un sens, fin de ligne au bord", "Escargot (de l'extérieur vers le centre)" };
        static const char *leg[5] = {
            "Le décalage entre lignes se fait hors de la pièce",
            "Le décalage se fait centre outil sur le bord de la pièce",
            "Toutes les lignes dans le même sens, retour dégagé",
            "Fin au bord, remontée, redescente hors matière",
            "Boucles fermées qui se resserrent, finit au centre" };
        const int s = qBound(0, m_key.mid(11).toInt(), 4);
        sceneSurfVueDessus(p, t, s, 0, QString::fromUtf8(titres[s]), QString::fromUtf8(leg[s]));
    }
    else if (m_key.startsWith("posref_") || m_key.startsWith("posang_"))
        scenePosition(p, t, m_key.mid(7).toInt(), m_key.startsWith("posang_"));
}

// ═════════════════════════════════════════════════════════════
//  Outils de dessin
// ═════════════════════════════════════════════════════════════
void HelpAnimWidget::drawMatiere(QPainter &p, const QRectF &r)
{
    QPainterPath path; path.addRect(r);
    drawMatierePath(p, path);
}

void HelpAnimWidget::drawMatierePath(QPainter &p, const QPainterPath &path)
{
    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(kMat);
    p.drawPath(path);
    p.setClipPath(path, Qt::IntersectClip);
    p.setPen(QPen(kHach, 1.0));
    const QRectF b = path.boundingRect();
    for (double x = b.left() - b.height(); x < b.right(); x += 8.0)
        p.drawLine(QPointF(x, b.bottom()), QPointF(x + b.height(), b.top()));
    p.restore();
    p.save();
    p.setPen(QPen(kBord, 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
    p.restore();
}

void HelpAnimWidget::drawOutilProfil(QPainter &p, double x, double yBas, double d)
{
    const double h = 40.0;
    const QRectF coupe(x - d / 2, yBas - h, d, h);
    const QRectF queue(x - d * 0.38, yBas - h - 80.0, d * 0.76, 80.0);
    p.save();
    p.setPen(QPen(QColor(0x60, 0x60, 0x60), 1.0));
    p.setBrush(kQueue);
    p.drawRect(queue);
    p.setPen(QPen(kOutilB, 1.2));
    p.setBrush(kOutil);
    p.drawRect(coupe);
    // goujures
    p.setClipRect(coupe);
    p.setPen(QPen(kOutilB, 1.0));
    for (double k = -h; k < d + h; k += 12.0)
        p.drawLine(QPointF(coupe.left() + k, coupe.bottom()),
                   QPointF(coupe.left() + k + h * 0.6, coupe.top()));
    p.restore();
    // axe
    p.save();
    QPen ax(QColor(0x30, 0x30, 0x30), 0.8, Qt::DashDotLine);
    p.setPen(ax);
    p.drawLine(QPointF(x, yBas - h - 86), QPointF(x, yBas + 6));
    p.restore();
}

void HelpAnimWidget::drawOutilDessus(QPainter &p, const QPointF &c, double r, double angleDeg)
{
    p.save();
    QColor f = kOutil; f.setAlpha(230);
    p.setPen(QPen(kOutilB, 1.2));
    p.setBrush(f);
    p.drawEllipse(c, r, r);
    p.translate(c);
    p.rotate(angleDeg);              // positif = sens horaire à l'écran
    p.setPen(QPen(kOutilB, 1.6));
    for (int k = 0; k < 4; ++k) {
        p.drawLine(QPointF(0, 0), QPointF(r * 0.92, 0));
        // petite dent
        QPolygonF dent;
        dent << QPointF(r * 0.92, 0) << QPointF(r * 0.70, r * 0.16) << QPointF(r * 0.70, 0);
        p.setBrush(kOutilB);
        p.drawPolygon(dent);
        p.rotate(90);
    }
    p.setBrush(kOutilB);
    p.drawEllipse(QPointF(0, 0), 2.2, 2.2);
    p.restore();
}

void HelpAnimWidget::drawFleche(QPainter &p, const QPointF &a, const QPointF &b, const QColor &c)
{
    p.save();
    p.setPen(QPen(c, 1.6));
    p.drawLine(a, b);
    const QPointF d = b - a;
    const double L = std::hypot(d.x(), d.y());
    if (L > 0.1) {
        const QPointF u = d / L, n(-u.y(), u.x());
        QPolygonF tri;
        tri << b << b - u * 8 + n * 3.5 << b - u * 8 - n * 3.5;
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPolygon(tri);
    }
    p.restore();
}

void HelpAnimWidget::drawCote(QPainter &p, const QPointF &a, const QPointF &b,
                              const QString &txt, bool actif, bool texteADroite)
{
    const QColor c = actif ? kActif : kCote;
    p.save();
    p.setPen(QPen(c, actif ? 1.5 : 1.0));
    p.drawLine(a, b);
    const QPointF d = b - a;
    const double L = std::hypot(d.x(), d.y());
    if (L > 0.1) {
        const QPointF u = d / L, n(-u.y(), u.x());
        const double s = std::min(7.0, L / 2.5);
        QPolygonF t1, t2;
        t1 << a << a + u * s + n * 3 << a + u * s - n * 3;
        t2 << b << b - u * s + n * 3 << b - u * s - n * 3;
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawPolygon(t1);
        p.drawPolygon(t2);
    }
    const QPointF m = (a + b) / 2.0;
    const bool vertical = std::abs(d.x()) < std::abs(d.y());
    if (vertical)
        texteFond(p, m + QPointF(texteADroite ? 6 : -6, 0), txt, c, actif,
                  texteADroite ? Qt::AlignLeft : Qt::AlignRight);
    else
        texteFond(p, m + QPointF(0, texteADroite ? 11 : -11), txt, c, actif, Qt::AlignHCenter);
    p.restore();
}

void HelpAnimWidget::drawNiveau(QPainter &p, double y, double x0, double x1,
                                const QString &txt, const QColor &c)
{
    p.save();
    p.setPen(QPen(c, 1.0, Qt::DashLine));
    p.drawLine(QPointF(x0, y), QPointF(x1, y));
    p.restore();
    texteFond(p, QPointF(x1 + 4, y), txt, c, false);
}

void HelpAnimWidget::drawTitre(QPainter &p, const QString &txt)
{
    p.save();
    setPx(p, 14, true);
    p.setPen(QColor(0x30, 0x30, 0x30));
    p.drawText(QPointF(10, 20), trf(txt));
    p.restore();
}

// ═════════════════════════════════════════════════════════════
//  Scènes
// ═════════════════════════════════════════════════════════════

// ── Plongée : hélice / rampe / directe (vue de profil) ────────
void HelpAnimWidget::scenePlongee(QPainter &p, double t, int mode)
{
    static const char *titres[3] = { "Plongée hélicoïdale", "Plongée en rampe", "Plongée directe" };
    static const char *legendes[3] = {
        "L'outil descend en tournant sur un cercle",
        "L'outil descend en aller-retour sur une ligne",
        "L'outil descend tout droit : avance réduite" };
    drawTitre(p, QString::fromUtf8(titres[mode]));

    const double yTop = 120, yBot = 255, x0 = 30, x1 = 330;
    const double d = 26, yA = 104, yF = 212;
    drawMatiere(p, QRectF(x0, yTop, x1 - x0, yBot - yTop));

    const double u = seg(t, 0.08, 0.86);

    auto pos = [&](double v, double &x, double &yb, double &pz) {
        yb = yA + (yF - yA) * v;
        pz = 0;
        if (mode == 0) {
            const double th = 2 * M_PI * 4.0 * v;
            x = 180 + 34 * std::cos(th);
            pz = -9 * std::sin(th);
        } else if (mode == 1) {
            const double L = 110, s = v * 4.0;
            int k = std::min(3, int(s));
            double f = s - k;
            x = (k % 2 == 0) ? 125 + L * f : 235 - L * f;
        } else {
            x = 180;
        }
    };

    // Matière enlevée : fond le plus bas atteint sous l'outil
    const int N = 240;
    QVector<double> fondX;
    QVector<double> fond;
    for (double x = x0; x <= x1; x += 2) { fondX << x; fond << yTop; }
    QVector<QPointF> trace;
    QVector<bool> arriere;
    for (int i = 0; i <= N; ++i) {
        const double v = u * i / N;
        double x, yb, pz; pos(v, x, yb, pz);
        trace << QPointF(x, yb + pz);
        arriere << (pz < 0);
        for (int j = 0; j < fondX.size(); ++j)
            if (std::abs(fondX[j] - x) <= d / 2 && yb > fond[j]) fond[j] = yb;
    }
    QPainterPath vide;
    bool open = false;
    for (int j = 0; j < fondX.size(); ++j) {
        if (fond[j] > yTop + 0.1) {
            if (!open) { vide.moveTo(fondX[j], yTop - 1); open = true; }
            vide.lineTo(fondX[j], fond[j]);
        } else if (open) {
            vide.lineTo(fondX[j - 1], yTop - 1); vide.closeSubpath(); open = false;
        }
    }
    if (open) { vide.lineTo(fondX.last(), yTop - 1); vide.closeSubpath(); }
    p.setPen(Qt::NoPen);
    p.setBrush(kFond);
    p.drawPath(vide);
    p.setPen(QPen(kBord, 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawPath(vide);

    drawNiveau(p, yTop, x0, x1, "Z0", kCote);

    // Approche en rapide
    double xs, ybs, pzs; pos(0, xs, ybs, pzs);
    p.setPen(QPen(kRapide, 1.4, Qt::DashLine));
    p.drawLine(QPointF(xs, 46), QPointF(xs, yA));

    // Trajectoire en avance
    for (int i = 1; i < trace.size(); ++i) {
        QColor c = kAvance;
        if (arriere[i]) c.setAlpha(90);
        p.setPen(QPen(c, 1.8));
        p.drawLine(trace[i - 1], trace[i]);
    }

    double x, yb, pz; pos(u, x, yb, pz);
    drawOutilProfil(p, x, yb, d);

    texteFond(p, QPointF(200, 270), QString::fromUtf8(legendes[mode]), kCote, false, Qt::AlignHCenter);
}

// ── Profondeur de passe / profondeur totale (vue de profil) ───
void HelpAnimWidget::scenePasses(QPainter &p, double t, bool highlightPasse)
{
    drawTitre(p, highlightPasse ? QString::fromUtf8("Profondeur de passe")
                                : QString::fromUtf8("Profondeur totale"));
    const double yTop = 92, yBot = 262, x0 = 30, x1 = 330;
    const double pl = 110, pr = 270, d = 30, passe = 40;
    const int n = 3;
    drawMatiere(p, QRectF(x0, yTop, x1 - x0, yBot - yTop));

    const double u = seg(t, 0.05, 0.88);
    const double s = u * n;
    const int k = std::min(n - 1, int(s));
    const double f = (u >= 1.0) ? 1.0 : s - k;
    const double xl = pl + d / 2, xr = pr - d / 2;
    const double yPrev = yTop + passe * k, yk = yTop + passe * (k + 1);
    const bool gauche = (k % 2 == 0);
    const double xDep = gauche ? xl : xr;

    double x, yb;
    QRectF enCours;
    if (f < 0.2) {
        const double g = f / 0.2;
        x = xDep; yb = yPrev + (yk - yPrev) * g;
        enCours = QRectF(x - d / 2, yTop - 1, d, yb - yTop + 1);
    } else {
        const double g = (f - 0.2) / 0.8;
        x = gauche ? xl + (xr - xl) * g : xr - (xr - xl) * g;
        yb = yk;
        const double a = std::min(xDep, x) - d / 2, b = std::max(xDep, x) + d / 2;
        enCours = QRectF(a, yTop - 1, b - a, yk - yTop + 1);
    }
    p.setPen(Qt::NoPen);
    p.setBrush(kFond);
    if (k > 0) p.drawRect(QRectF(pl, yTop - 1, pr - pl, passe * k + 1));
    p.drawRect(enCours);

    // fonds de passe en pointillés
    p.setPen(QPen(kCote, 0.8, Qt::DotLine));
    for (int i = 1; i <= n; ++i)
        p.drawLine(QPointF(pl, yTop + passe * i), QPointF(pr, yTop + passe * i));

    drawNiveau(p, yTop, x0, x1, "Z0", kCote);
    drawOutilProfil(p, x, yb, d);

    drawCote(p, QPointF(300, yTop), QPointF(300, yTop + passe),
             "Passe", highlightPasse, true);
    drawCote(p, QPointF(80, yTop), QPointF(80, yTop + passe * n),
             "Profondeur", !highlightPasse, false);
}

// ── Z approche / saut de bride (vue de profil) ────────────────
void HelpAnimWidget::sceneApproche(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Z approche et saut de bride"));
    const double yTop = 172, yBot = 262, x0 = 40, x1 = 298;
    const double ySB = 52, yAp = 150, yFin = 236, xo = 220, d = 26;

    drawMatiere(p, QRectF(x0, yTop, x1 - x0, yBot - yTop));
    // bride
    p.setPen(QPen(QColor(0x20, 0x20, 0x20), 1.0));
    p.setBrush(kBride);
    p.drawRect(QRectF(52, yTop - 20, 70, 20));
    p.drawRect(QRectF(82, yTop - 52, 10, 32));
    p.drawRect(QRectF(74, yTop - 58, 26, 7));

    double yb;
    if (t < 0.08)       yb = ySB;
    else if (t < 0.30)  yb = ySB + (yAp - ySB) * seg(t, 0.08, 0.30);
    else if (t < 0.68)  yb = yAp + (yFin - yAp) * seg(t, 0.30, 0.68);
    else if (t < 0.76)  yb = yFin;
    else if (t < 0.92)  yb = yFin + (ySB - yFin) * seg(t, 0.76, 0.92);
    else                yb = ySB;

    const double prof = (t < 0.30) ? yTop : (t < 0.68 ? std::max(yTop, yb) : yFin);
    if (prof > yTop) {
        p.setPen(Qt::NoPen);
        p.setBrush(kFond);
        p.drawRect(QRectF(xo - d / 2, yTop - 1, d, prof - yTop + 1));
    }

    drawNiveau(p, ySB, x0, x1, "Saut de bride", kRapide);
    drawNiveau(p, yAp, x0, x1, "Z approche", kActif);
    drawNiveau(p, yTop, x0, x1, "Z0", kCote);

    // traces : rapide en rouge pointillé, avance en vert
    const double xt = xo + d / 2 + 12;
    p.setPen(QPen(kRapide, 1.6, Qt::DashLine));
    if (t >= 0.08) p.drawLine(QPointF(xt, ySB), QPointF(xt, std::min(yb, yAp)));
    if (t >= 0.30) {
        p.setPen(QPen(kAvance, 2.0));
        p.drawLine(QPointF(xt, yAp), QPointF(xt, (t < 0.68) ? yb : yFin));
    }
    if (t >= 0.76) {
        p.setPen(QPen(kRapide, 1.6, Qt::DashLine));
        p.drawLine(QPointF(xt + 10, yFin), QPointF(xt + 10, yb));
    }

    drawOutilProfil(p, xo, yb, d);
    drawCote(p, QPointF(150, yAp), QPointF(150, yTop), "approche", true, false);

    const QString leg = (t < 0.30) ? QString::fromUtf8("Rapide jusqu'au Z approche")
                      : (t < 0.76) ? QString::fromUtf8("Avance travail sous le Z approche")
                                   : QString::fromUtf8("Retour en rapide au saut de bride");
    texteFond(p, QPointF(200, 272), leg, kCote, false, Qt::AlignHCenter);
}

// ── Recouvrement (vue de dessus) ──────────────────────────────
void HelpAnimWidget::sceneRecouvrement(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Recouvrement entre passes"));
    const double x0 = 20, x1 = 276, y0 = 34, y1 = 256;
    drawMatiere(p, QRectF(x0, y0, x1 - x0, y1 - y0));

    const double r = 22, pas = 0.6 * 2 * r;        // 40 % de recouvrement
    const double xa = 62, xb = 232;
    const int n = 6;
    const double u = seg(t, 0.03, 0.90);
    const double s = u * n;
    const int k = std::min(n - 1, int(s));
    const double f = (u >= 1.0) ? 1.0 : s - k;
    auto yc = [&](int i) { return 64 + i * pas; };

    auto bande = [&](int i, double xd, double xf) {
        const double a = std::min(xd, xf) - r, b = std::max(xd, xf) + r;
        return QRectF(a, yc(i) - r, b - a, 2 * r);
    };

    p.setPen(Qt::NoPen);
    p.setBrush(kFond);
    QVector<QRectF> faites;
    for (int i = 0; i < k; ++i) faites << bande(i, xa, xb);
    const double xCur = (k % 2 == 0) ? xa + (xb - xa) * f : xb - (xb - xa) * f;
    faites << bande(k, (k % 2 == 0) ? xa : xb, xCur);
    for (const QRectF &b : faites) p.drawRoundedRect(b, r, r);

    // zones de recouvrement
    QColor rc = kActif; rc.setAlpha(70);
    p.setBrush(rc);
    for (int i = 1; i < faites.size(); ++i) {
        const QRectF &b = faites[i];
        const double top = yc(i) - r, bot = yc(i - 1) + r;
        p.drawRect(QRectF(b.left() + r, top, std::max(0.0, b.width() - 2 * r), bot - top));
    }

    // trajectoire
    p.setPen(QPen(kAvance, 1.2, Qt::DashLine));
    for (int i = 0; i < k; ++i) p.drawLine(QPointF(xa, yc(i)), QPointF(xb, yc(i)));
    p.drawLine(QPointF((k % 2 == 0) ? xa : xb, yc(k)), QPointF(xCur, yc(k)));

    drawOutilDessus(p, QPointF(xCur, yc(k)), r, t * 360 * 10);

    drawCote(p, QPointF(288, yc(0) - r), QPointF(288, yc(0) + r), QString::fromUtf8("Ø outil"), false, true);
    if (k >= 1)
        drawCote(p, QPointF(302, yc(1) - r), QPointF(302, yc(0) + r), "recouvrement", true, true);
}

// ── Surépaisseur latérale (vue de dessus) ─────────────────────
void HelpAnimWidget::sceneSurepLat(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Surépaisseur latérale"));
    const QRectF matiere(20, 34, 360, 222);
    const QRectF paroi(96, 66, 220, 156);
    const double se = 14, r = 18;
    drawMatiere(p, matiere);

    // surépaisseur laissée par l'ébauche
    p.setPen(Qt::NoPen);
    p.setBrush(kSurep);
    p.drawRect(paroi);
    p.setBrush(kFond);
    p.drawRect(paroi.adjusted(se, se, -se, -se));

    // finition : l'outil suit la paroi et enlève la surépaisseur
    const QRectF centre = paroi.adjusted(r, r, -r, -r);
    QPainterPath trajet;
    trajet.moveTo(centre.topLeft());
    trajet.lineTo(centre.topRight());
    trajet.lineTo(centre.bottomRight());
    trajet.lineTo(centre.bottomLeft());
    trajet.lineTo(centre.topLeft());
    const double u = seg(t, 0.20, 0.90);
    const QPainterPath fait = cheminPartiel(trajet, u);
    if (u > 0) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kFond, 2 * r, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(fait);
        p.setPen(QPen(kAvance, 1.4));
        p.drawPath(fait);
    }
    p.setPen(QPen(kBord, 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawRect(paroi);

    const QPointF c = (u > 0) ? trajet.pointAtPercent(u) : centre.topLeft();
    drawOutilDessus(p, c, r, t * 360 * 10);

    drawCote(p, QPointF(paroi.left(), 150), QPointF(paroi.left() + se, 150), "", true, true);
    texteFond(p, QPointF(paroi.left() - 6, 150), QString::fromUtf8("surép."), kActif, true, Qt::AlignRight);

    texteFond(p, QPointF(200, 270),
              u <= 0 ? QString::fromUtf8("Après ébauche : matière laissée sur la paroi")
                     : QString::fromUtf8("Finition : l'outil enlève la surépaisseur"),
              kCote, false, Qt::AlignHCenter);
}

// ── Surépaisseur de fond (vue de profil) ──────────────────────
void HelpAnimWidget::sceneSurepFond(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Surépaisseur de fond"));
    const double yTop = 92, yBot = 258, x0 = 30, x1 = 330;
    const double pl = 100, pr = 260, yR = 188, yF = 212, d = 36;
    drawMatiere(p, QRectF(x0, yTop, x1 - x0, yBot - yTop));
    p.setPen(Qt::NoPen);
    p.setBrush(kFond);
    p.drawRect(QRectF(pl, yTop - 1, pr - pl, yR - yTop + 1));
    p.setBrush(kSurep);
    p.drawRect(QRectF(pl, yR, pr - pl, yF - yR));

    const double xl = pl + d / 2, xr = pr - d / 2;
    double x = xl, yb = yTop - 14;
    if (t >= 0.15 && t < 0.30) yb = (yTop - 14) + (yF - yTop + 14) * seg(t, 0.15, 0.30);
    else if (t >= 0.30) { yb = yF; x = xl + (xr - xl) * seg(t, 0.30, 0.90); }

    if (yb > yR) {
        p.setBrush(kFond);
        p.drawRect(QRectF(pl, yR - 1, (x + d / 2) - pl, std::min(yb, yF) - yR + 1));
    }
    drawNiveau(p, yTop, x0, x1, "Z0", kCote);
    drawOutilProfil(p, x, yb, d);
    drawCote(p, QPointF(300, yR), QPointF(300, yF), QString::fromUtf8("surép. fond"), true, true);
    texteFond(p, QPointF(200, 272),
              t < 0.30 ? QString::fromUtf8("Après ébauche : matière laissée au fond")
                       : QString::fromUtf8("Finition du fond à la cote"),
              kCote, false, Qt::AlignHCenter);
}

// ── Avalant / opposition (vue de dessus, broche M3) ───────────
void HelpAnimWidget::sceneFraisage(QPainter &p, double t, bool avalant)
{
    drawTitre(p, avalant ? QString::fromUtf8("Fraisage en avalant (M3)")
                         : QString::fromUtf8("Fraisage en opposition (M3)"));
    const double r = 34, yc = 146, engage = 22;
    const double u = seg(t, 0.04, 0.92);
    const double x = 70 + 260 * u;

    // Avalant : matière à droite du sens d'avance (dessous à l'écran)
    QRectF mat, enleve;
    if (avalant) {
        const double yMat = yc + r - engage;
        mat    = QRectF(20, yMat, 360, 256 - yMat);
        enleve = QRectF(20, yMat - 1, x - 20, engage + 1);
    } else {
        const double yMat = yc - r + engage;
        mat    = QRectF(20, 36, 360, yMat - 36);
        enleve = QRectF(20, yc - r, x - 20, engage + 1);
    }
    drawMatiere(p, mat);
    p.setPen(Qt::NoPen);
    p.setBrush(kFond);
    p.drawRect(enleve);
    p.drawEllipse(QPointF(x, yc), r, r);

    drawOutilDessus(p, QPointF(x, yc), r, t * 360 * 8);

    // flèche de rotation (sens horaire vu de dessus)
    {
        const double rr = r + 9;
        QPainterPath arc;
        const QRectF br(x - rr, yc - rr, 2 * rr, 2 * rr);
        const double a0 = avalant ? 150 : 330, sweep = -80;
        arc.arcMoveTo(br, a0);
        arc.arcTo(br, a0, sweep);
        p.setPen(QPen(kCote, 1.4));
        p.setBrush(Qt::NoBrush);
        p.drawPath(arc);
        const double phi = qDegreesToRadians(a0 + sweep);
        const QPointF end(x + rr * std::cos(phi), yc - rr * std::sin(phi));
        const QPointF tan(std::sin(phi), std::cos(phi));      // sens horaire
        drawFleche(p, end - tan * 9, end, kCote);
        texteFond(p, QPointF(avalant ? x - rr - 4 : x + rr + 4,
                             avalant ? yc - rr + 4 : yc + rr - 4),
                  "M3", kCote, true, avalant ? Qt::AlignRight : Qt::AlignLeft);
    }

    // sens d'avance
    const double yf = avalant ? yc - r - 26 : yc + r + 26;
    drawFleche(p, QPointF(x - 28, yf), QPointF(x + 28, yf), kAvance);
    texteFond(p, QPointF(x, yf + (avalant ? -12 : 12)), "avance", kAvance, false, Qt::AlignHCenter);

    texteFond(p, QPointF(200, 270),
              avalant ? QString::fromUtf8("Matière à droite du sens d'avance : copeau épais vers mince")
                      : QString::fromUtf8("Matière à gauche du sens d'avance : copeau mince vers épais"),
              kActif, false, Qt::AlignHCenter);
}

// ── Rayon d'angle (vue de dessus) ─────────────────────────────
void HelpAnimWidget::sceneRayon(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Rayon d'angle de la poche"));
    const QRectF matiere(20, 34, 360, 222);
    const double rc = 52, ro = 15;
    const QRectF poche(-80, 70, 360, 300);       // seul le coin haut-droit est visible

    QPainterPath m; m.addRect(matiere);
    QPainterPath pc; pc.addRoundedRect(poche, rc, rc);
    drawMatierePath(p, m.subtracted(pc));

    // trajectoire du centre outil
    const QPointF ca(poche.right() - rc, poche.top() + rc);   // centre de l'arc
    QPainterPath traj;
    traj.moveTo(40, poche.top() + ro);
    traj.lineTo(ca.x(), poche.top() + ro);
    const double ri = rc - ro;
    traj.arcTo(QRectF(ca.x() - ri, ca.y() - ri, 2 * ri, 2 * ri), 90, -90);
    traj.lineTo(ca.x() + ri, 250);

    const double u = seg(t, 0.05, 0.90);
    p.setPen(QPen(kAvance, 1.6));
    p.setBrush(Qt::NoBrush);
    p.drawPath(cheminPartiel(traj, u));

    // arc de paroi en couleur
    QPainterPath arcP;
    const QRectF br(ca.x() - rc, ca.y() - rc, 2 * rc, 2 * rc);
    arcP.arcMoveTo(br, 90);
    arcP.arcTo(br, 90, -90);
    p.setPen(QPen(kActif, 2.6));
    p.drawPath(arcP);

    // centre + cote R
    p.setPen(QPen(kActif, 1.0));
    p.drawLine(ca + QPointF(-5, 0), ca + QPointF(5, 0));
    p.drawLine(ca + QPointF(0, -5), ca + QPointF(0, 5));
    const double a = qDegreesToRadians(45.0);
    const QPointF pa(ca.x() + rc * std::cos(a), ca.y() - rc * std::sin(a));
    drawFleche(p, ca, pa, kActif);
    texteFond(p, ca + QPointF(-8, 16), "R", kActif, true, Qt::AlignRight);

    drawOutilDessus(p, traj.pointAtPercent(u), ro, t * 360 * 10);
    texteFond(p, QPointF(200, 270), QString::fromUtf8("0 = angle vif (le rayon de l'outil reste)"),
              kCote, false, Qt::AlignHCenter);
}

// ── Longueur x largeur (vue de dessus) ────────────────────────
void HelpAnimWidget::sceneLongueur(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Longueur x largeur"));
    const QRectF matiere(20, 34, 300, 196);
    const QRectF poche(60, 62, 210, 136);
    const double ro = 14;

    QPainterPath m; m.addRect(matiere);
    QPainterPath pc; pc.addRoundedRect(poche, ro, ro);
    drawMatierePath(p, m.subtracted(pc));

    QPainterPath traj;
    const QRectF c = poche.adjusted(ro, ro, -ro, -ro);
    traj.moveTo(c.topLeft());
    traj.lineTo(c.topRight());
    traj.lineTo(c.bottomRight());
    traj.lineTo(c.bottomLeft());
    traj.lineTo(c.topLeft());
    const double u = seg(t, 0.05, 0.90);
    p.setPen(QPen(kAvance, 1.4));
    p.setBrush(Qt::NoBrush);
    p.drawPath(cheminPartiel(traj, u));
    drawOutilDessus(p, traj.pointAtPercent(u), ro, t * 360 * 10);

    // lignes d'attache + cotes
    p.setPen(QPen(kCote, 0.8));
    p.drawLine(QPointF(poche.left(), poche.bottom() + 4), QPointF(poche.left(), 252));
    p.drawLine(QPointF(poche.right(), poche.bottom() + 4), QPointF(poche.right(), 252));
    p.drawLine(QPointF(poche.right() + 4, poche.top()), QPointF(346, poche.top()));
    p.drawLine(QPointF(poche.right() + 4, poche.bottom()), QPointF(346, poche.bottom()));
    drawCote(p, QPointF(poche.left(), 246), QPointF(poche.right(), 246), "Longueur", true, false);
    drawCote(p, QPointF(340, poche.top()), QPointF(340, poche.bottom()), "Largeur", true, true);
}

// ── Diamètre de poche circulaire (vue de dessus) ──────────────
void HelpAnimWidget::sceneDiametre(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Diamètre de la poche"));
    const QRectF matiere(20, 34, 330, 222);
    const QPointF c(185, 145);
    const double rp = 92, ro = 14, rc = rp - ro;
    drawMatiere(p, matiere);

    // trajet : spirale du centre vers la paroi, puis un tour complet
    QPainterPath traj;
    traj.moveTo(c);
    const int N = 240;
    const double tours = 3.0;
    for (int i = 1; i <= N; ++i) {
        const double a = double(i) / N, th = 2 * M_PI * tours * a, r = rc * a;
        traj.lineTo(c.x() + r * std::cos(th), c.y() - r * std::sin(th));
    }
    for (int i = 1; i <= 90; ++i) {
        const double th = 2 * M_PI * tours + 2 * M_PI * i / 90.0;
        traj.lineTo(c.x() + rc * std::cos(th), c.y() - rc * std::sin(th));
    }

    const double u = seg(t, 0.05, 0.88);
    const QPainterPath fait = cheminPartiel(traj, u, 400);
    if (u > 0) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kFond, 2 * ro, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(fait);
        p.setPen(QPen(kAvance, 1.2));
        p.drawPath(fait);
    }
    // contour final en trait fin
    p.setPen(QPen(kBord, 1.0, Qt::DashLine));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, rp, rp);

    drawOutilDessus(p, u > 0 ? traj.pointAtPercent(u) : c, ro, t * 360 * 10);

    const double a = qDegreesToRadians(35.0);
    const QPointF d(rp * std::cos(a), -rp * std::sin(a));
    drawCote(p, c - d, c + d, QString::fromUtf8("Diamètre"), true, true);
}

// ── Surépaisseur latérale, poche circulaire (vue de dessus) ───
void HelpAnimWidget::sceneSurepLatCirc(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Surépaisseur latérale"));
    const QRectF matiere(20, 34, 330, 222);
    const QPointF c(185, 145);
    const double rp = 92, se = 14, ro = 16, rc = rp - ro;
    drawMatiere(p, matiere);

    // surépaisseur laissée par l'ébauche
    p.setPen(Qt::NoPen);
    p.setBrush(kSurep);
    p.drawEllipse(c, rp, rp);
    p.setBrush(kFond);
    p.drawEllipse(c, rp - se, rp - se);

    // finition : un tour à la cote
    QPainterPath traj;
    traj.moveTo(c.x() - rc, c.y());
    for (int i = 1; i <= 120; ++i) {
        const double th = M_PI - 2 * M_PI * i / 120.0;
        traj.lineTo(c.x() + rc * std::cos(th), c.y() - rc * std::sin(th));
    }
    const double u = seg(t, 0.20, 0.90);
    const QPainterPath fait = cheminPartiel(traj, u, 240);
    if (u > 0) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kFond, 2 * ro, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(fait);
        p.setPen(QPen(kAvance, 1.4));
        p.drawPath(fait);
    }
    p.setPen(QPen(kBord, 1.2));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(c, rp, rp);

    drawOutilDessus(p, u > 0 ? traj.pointAtPercent(u) : traj.pointAtPercent(0), ro, t * 360 * 10);

    drawCote(p, QPointF(c.x() + rp - se, c.y()), QPointF(c.x() + rp, c.y()), "", true, true);
    texteFond(p, QPointF(c.x() + rp + 6, c.y()), QString::fromUtf8("surép."), kActif, true, Qt::AlignLeft);

    texteFond(p, QPointF(200, 270),
              u <= 0 ? QString::fromUtf8("Après ébauche : matière laissée sur la paroi")
                     : QString::fromUtf8("Finition : l'outil enlève la surépaisseur"),
              kCote, false, Qt::AlignHCenter);
}

// ── Position de la poche (4 coins + centre) et position angulaire ──
//  Points proposés : 7 9 (coins haut), 5 (centre), 1 3 (coins bas).
//  Les coins d'une poche à rayons sont les coins FICTIFS, à
//  l'intersection des côtés prolongés (fuyantes en pointillé).
//  L'angle tourne la poche autour du point choisi (pivot du cycle).
void HelpAnimWidget::scenePosition(QPainter &p, double t, int point, bool angle)
{
    if (point != 1 && point != 3 && point != 7 && point != 9) point = 5;
    drawTitre(p, angle ? QString::fromUtf8("Position angulaire")
                       : QString::fromUtf8("Position de la poche"));
    const double L = 170, H = 100, R = 22;
    const double cx = 200, cy = 150;
    auto coin = [&](int k) {
        const int c = (k - 1) % 3, l = (k - 1) / 3;            // l = 0 en bas
        return QPointF(cx - L / 2 + c * L / 2, cy + H / 2 - l * H / 2);
    };
    const QPointF pivot = coin(point);

    drawMatiere(p, QRectF(20, 34, 360, 222));

    const double aMax = 20.0;
    const double a = angle ? aMax * (0.5 - 0.5 * std::cos(M_PI * seg(t, 0.1, 0.7))) : 0.0;
    QTransform tr;
    tr.translate(pivot.x(), pivot.y()); tr.rotate(-a); tr.translate(-pivot.x(), -pivot.y());

    QPainterPath pp; pp.addRoundedRect(QRectF(cx - L / 2, cy - H / 2, L, H), R, R);

    if (angle) {                                              // position d'origine
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kCote, 1.0, Qt::DashLine));
        p.drawPath(pp);
    }
    p.setPen(QPen(kBord, 1.4));
    p.setBrush(kFond);
    p.drawPath(tr.map(pp));

    // fuyantes : côtés prolongés jusqu'aux coins fictifs
    p.setPen(QPen(kActif, 1.0, Qt::DashLine));
    p.setBrush(Qt::NoBrush);
    for (int k : {1, 3, 7, 9}) {
        const QPointF c = coin(k);
        const double sx = (k == 1 || k == 7) ? 1 : -1;        // vers l'intérieur en X
        const double sy = (k == 1 || k == 3) ? -1 : 1;        // vers l'intérieur en Y (écran)
        p.drawLine(tr.map(c), tr.map(c + QPointF(sx * (R + 6), 0)));
        p.drawLine(tr.map(c), tr.map(c + QPointF(0, sy * (R + 6))));
    }

    if (angle) {                                              // arc d'angle au pivot
        p.setPen(QPen(kActif, 1.6));
        const double Ra = 58;
        QPainterPath arc;
        const QRectF br(pivot.x() - Ra, pivot.y() - Ra, 2 * Ra, 2 * Ra);
        arc.arcMoveTo(br, 0);
        arc.arcTo(br, 0, a);
        p.drawPath(arc);
        p.drawLine(pivot, pivot + QPointF(Ra + 12, 0));
        const double ra = qDegreesToRadians(a);
        p.drawLine(pivot, pivot + QPointF((Ra + 12) * std::cos(ra), -(Ra + 12) * std::sin(ra)));
        texteFond(p, pivot + QPointF((Ra + 20) * std::cos(ra / 2), -(Ra + 20) * std::sin(ra / 2)),
                  QString::number(qRound(a)) + QString::fromUtf8("°"), kActif, true);
    }

    // les 5 points proposés
    for (int k : {1, 3, 5, 7, 9}) {
        const QPointF q = tr.map(coin(k));
        const bool sel = (k == point);
        p.setPen(Qt::NoPen);
        p.setBrush(sel ? kRapide : QColor(0x70, 0x70, 0x70));
        p.drawEllipse(q, sel ? 6.0 : 4.0, sel ? 6.0 : 4.0);
        setPx(p, 12, sel);
        p.setPen(sel ? kRapide : kCote);
        p.drawText(q + QPointF(7, -7), QString::number(k));
    }

    // point choisi = position X / Y programmée
    const double puls = 0.5 + 0.5 * std::sin(t * 2 * M_PI * 2);
    QColor halo = kRapide; halo.setAlpha(int(60 + 80 * puls));
    p.setPen(QPen(halo, 3));
    p.setBrush(Qt::NoBrush);
    p.drawEllipse(pivot, 12 + 4 * puls, 12 + 4 * puls);
    p.setPen(QPen(kRapide, 1.6));
    p.drawLine(pivot + QPointF(-20, 0), pivot + QPointF(20, 0));
    p.drawLine(pivot + QPointF(0, -20), pivot + QPointF(0, 20));
    texteFond(p, pivot + QPointF(24, 16), "X / Y", kRapide, true);

    const QString nom = point == 5 ? QString::fromUtf8("le centre")
                                   : QString::fromUtf8("le coin %1").arg(point);
    texteFond(p, QPointF(200, 270),
              angle ? (point == 5 ? QString::fromUtf8("La poche tourne autour du centre, placé sur le X / Y")
                                  : QString::fromUtf8("La poche tourne autour du coin %1, placé sur le X / Y").arg(point))
                    : QString::fromUtf8("%1 de la poche se place sur le X / Y").arg(
                          nom.left(1).toUpper() + nom.mid(1)),
              kCote, false, Qt::AlignHCenter);
}

// ═════════════════════════════════════════════════════════════
//  SURFAÇAGE (cycle type TNC 233)
// ═════════════════════════════════════════════════════════════
namespace {
const QColor kFace(0xD9, 0xE3, 0xEC);       // surface déjà surfacée (vue de dessus)

struct SegS { QPointF a, b; bool rapide; };

// Parcours de surfaçage vue de dessus (lignes selon X, Y écran vers le haut)
QVector<SegS> parcoursSurf(const QRectF &b, double r, double app, int strat, int lim)
{
    QVector<SegS> v;
    auto F = [&](QPointF a, QPointF c) { if (a != c) v.append({a, c, false}); };
    auto R = [&](QPointF a, QPointF c) { if (a != c) v.append({a, c, true}); };
    const bool wXm = lim & 1, wXp = lim & 2, wYm = lim & 4, wYp = lim & 8;
    // centre outil : contre paroi = bord ∓ R ; libre = un peu dans la matière
    const double yBas  = wYm ? b.bottom() - r : b.bottom() - r * 0.45;
    const double yHaut = wYp ? b.top() + r    : b.top() + r * 0.45;
    const double xOutG = wXm ? b.left() + r  : b.left() - r - app;
    const double xOutD = wXp ? b.right() - r : b.right() + r + app;
    const double xBordG = wXm ? b.left() + r  : b.left();
    const double xBordD = wXp ? b.right() - r : b.right();

    if (strat == 4) {                                   // escargot
        const double pas = r * 1.4;
        QRectF c(QPointF(b.left() + r * 0.45, b.top() + r * 0.45),
                 QPointF(b.right() - r * 0.45, b.bottom() - r * 0.45));
        QPointF cur(xOutG, c.bottom());
        F(cur, c.bottomLeft()); cur = c.bottomLeft();
        while (c.width() > 1 && c.height() > 1) {
            F(cur, c.topLeft());    F(c.topLeft(), c.topRight());
            F(c.topRight(), c.bottomRight());
            const QRectF n = c.adjusted(pas, pas, -pas, -pas);
            if (n.width() <= 1 || n.height() <= 1) {
                // ligne centrale finale
                const double yc = c.center().y();
                F(c.bottomRight(), QPointF(c.left() + pas * 0.5, c.bottom()));
                F(QPointF(c.left() + pas * 0.5, c.bottom()), QPointF(c.left() + pas * 0.5, yc));
                F(QPointF(c.left() + pas * 0.5, yc), QPointF(c.right() - pas * 0.5, yc));
                break;
            }
            F(c.bottomRight(), QPointF(n.left(), c.bottom()));
            F(QPointF(n.left(), c.bottom()), n.bottomLeft());
            cur = n.bottomLeft();
            c = n;
        }
        return v;
    }

    const int nl = std::max(2, int(std::ceil((yBas - yHaut) / (r * 1.4))) + 1);
    const double pas = (yBas - yHaut) / (nl - 1);
    const bool dehors = (strat == 0 || strat == 2);
    const bool unSens = (strat == 2 || strat == 3);
    // on entre toujours par un côté libre (gauche si X− libre)
    const bool entreeG = !wXm || wXp;
    for (int i = 0; i < nl; ++i) {
        const double y = yBas - pas * i;
        const bool versD = unSens ? entreeG : ((i % 2 == 0) == entreeG);
        const double xOutDep = versD ? xOutG : xOutD, xOutFin = versD ? xOutD : xOutG;
        const double xBdDep  = versD ? xBordG : xBordD, xBdFin = versD ? xBordD : xBordG;
        // un sens : la descente se fait toujours hors matière (jamais en plongée au bord)
        const double x0 = (i == 0 || dehors || unSens) ? xOutDep : xBdDep;
        const double x1 = (i == nl - 1 || dehors) ? xOutFin : xBdFin;
        F(QPointF(x0, y), QPointF(x1, y));
        if (i == nl - 1) break;
        const double yN = y - pas;
        if (unSens) {
            const double xs = entreeG ? xOutG : xOutD;
            R(QPointF(x1, y), QPointF(xs, yN));
        } else {
            F(QPointF(x1, y), QPointF(x1, yN));
        }
    }
    // passe de finition le long des parois
    if (lim) {
        QPointF last = v.isEmpty() ? QPointF() : v.last().b;
        if (wYp && wXp) {
            const QPointF a(xOutG, b.top() + r), c(b.right() - r, b.top() + r), d(b.right() - r, b.bottom() + r + app);
            R(last, a); F(a, c); F(c, d);
        } else if (wYp) {
            const QPointF a(xOutG, b.top() + r), c(xOutD, b.top() + r);
            R(last, a); F(a, c);
        } else if (wXp) {
            const QPointF a(b.right() - r, b.top() - r - app), c(b.right() - r, b.bottom() + r + app);
            R(last, a); F(a, c);
        }
    }
    return v;
}

// Dessine le parcours jusqu'à la fraction u (en longueur). Renvoie la position outil.
QPointF dessinerParcoursSurf(QPainter &p, const QVector<SegS> &v, double u, double r,
                             const QRectF &clip, bool trace, bool bord = true, bool face = true)
{
    double tot = 0;
    for (const auto &s : v) tot += QLineF(s.a, s.b).length();
    double reste = tot * u;
    QPointF pos = v.isEmpty() ? QPointF() : v.first().a;
    QPainterPath trajFace;
    struct Morceau { QPointF a, b; bool rapide; };
    QVector<Morceau> faits;
    for (const auto &s : v) {
        const double L = QLineF(s.a, s.b).length();
        if (reste <= 0) break;
        const double f = std::min(1.0, reste / std::max(1e-6, L));
        const QPointF e = s.a + (s.b - s.a) * f;
        faits.append({s.a, e, s.rapide});
        if (!s.rapide) { trajFace.moveTo(s.a); trajFace.lineTo(e); }
        pos = e;
        reste -= L;
    }
    // surface surfacée (largeur = Ø outil), limitée au brut
    if (face) {
        p.save();
        p.setClipRect(clip, Qt::IntersectClip);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kFace, 2 * r, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPath(trajFace);
        p.restore();
    }
    if (bord && face) { p.setPen(QPen(kBord, 1.2)); p.setBrush(Qt::NoBrush); p.drawRect(clip); }
    if (trace) {
        for (const auto &m : faits) {
            p.setPen(m.rapide ? QPen(kRapide, 1.2, Qt::DashLine) : QPen(kAvance, 1.5));
            p.drawLine(m.a, m.b);
        }
    }
    return pos;
}

void dessinerParoi(QPainter &p, const QRectF &b, int cote, double ep)
{
    QRectF z;
    switch (cote) {
    case 0: z = QRectF(b.left() - ep, b.top() - ep, ep, b.height() + 2 * ep); break;
    case 1: z = QRectF(b.right(), b.top() - ep, ep, b.height() + 2 * ep); break;
    case 2: z = QRectF(b.left() - ep, b.bottom(), b.width() + 2 * ep, ep); break;
    default: z = QRectF(b.left() - ep, b.top() - ep, b.width() + 2 * ep, ep); break;
    }
    p.save();
    p.setPen(QPen(QColor(0x30, 0x30, 0x30), 1.0));
    p.setBrush(kBride);
    p.drawRect(z);
    p.restore();
}
} // namespace

// ── Vue de dessus générique : stratégies / limites ────────────
void HelpAnimWidget::sceneSurfVueDessus(QPainter &p, double t, int strat, int lim,
                                        const QString &titre, const QString &legende)
{
    drawTitre(p, titre);
    const QRectF b(86, 62, 228, 158);
    const double r = 18, app = 10;
    drawMatiere(p, b);
    for (int i = 0; i < 4; ++i) if (lim & (1 << i)) dessinerParoi(p, b, i, 16);

    const QVector<SegS> v = parcoursSurf(b, r, app, strat, lim);
    const double u = seg(t, 0.04, 0.90);
    const QPointF pos = dessinerParcoursSurf(p, v, u, r, b, true);
    drawOutilDessus(p, pos, r, t * 360 * 10);

    if (lim) {
        if (lim & 2) texteFond(p, QPointF(b.right() + 20, b.center().y()), "Paroi X+", kRapide, true, Qt::AlignLeft);
        if (lim & 8) texteFond(p, QPointF(b.center().x(), b.top() - 26), "Paroi Y+", kRapide, true, Qt::AlignHCenter);
        if (!(lim & 1)) texteFond(p, QPointF(b.left() - 34, b.center().y()), QString::fromUtf8("libre"), kAvance, false, Qt::AlignRight);
        if (!(lim & 4)) texteFond(p, QPointF(b.left() + 50, b.bottom() + 30), QString::fromUtf8("libre"), kAvance, false, Qt::AlignHCenter);
    }
    texteFond(p, QPointF(200, 268), legende, kCote, false, Qt::AlignHCenter);
}

// ── 1er / 2e côté signés depuis le point de départ ────────────
void HelpAnimWidget::sceneSurfCotes(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("1er côté (± X) et 2e côté (± Y)"));
    const bool neg = t >= 0.5;                       // 2e moitié : 1er côté négatif
    const double tt = neg ? (t - 0.5) * 2 : t * 2;
    const QPointF c0(200, 214);                      // point de départ (X / Y)
    const double L = 150, Wd = 124, r = 16;
    const QRectF b = neg ? QRectF(c0.x() - L, c0.y() - Wd, L, Wd) : QRectF(c0.x(), c0.y() - Wd, L, Wd);
    drawMatiere(p, b);
    const QVector<SegS> v = parcoursSurf(b, r, 8, 0, 0);
    const QPointF pos = dessinerParcoursSurf(p, v, seg(tt, 0.30, 0.95), r, b, false);
    p.setPen(QPen(kBord, 1.2)); p.setBrush(Qt::NoBrush); p.drawRect(b);
    if (tt > 0.30) drawOutilDessus(p, pos, r, t * 360 * 10);

    // point de départ
    p.setPen(QPen(kRapide, 2));
    p.drawLine(c0 + QPointF(-7, -7), c0 + QPointF(7, 7));
    p.drawLine(c0 + QPointF(-7, 7), c0 + QPointF(7, -7));
    texteFond(p, c0 + QPointF(neg ? 12 : -12, 14), QString::fromUtf8("point de départ X / Y"), kRapide, true,
              neg ? Qt::AlignLeft : Qt::AlignRight);

    // cotes signées
    const double sx = neg ? -1 : 1;
    const double yC = b.bottom() + 42;
    drawFleche(p, QPointF(c0.x(), yC), QPointF(c0.x() + sx * L, yC), kActif);
    texteFond(p, QPointF(c0.x() + sx * L / 2, yC - 11), neg ? QString::fromUtf8("1er côté −") : "1er côté +",
              kActif, true, Qt::AlignHCenter);
    const double xC = neg ? c0.x() + 22 : c0.x() - 22;
    drawFleche(p, QPointF(xC, c0.y()), QPointF(xC, c0.y() - Wd), kActif);
    texteFond(p, QPointF(neg ? xC + 6 : xC - 6, c0.y() - Wd / 2), QString::fromUtf8("2e côté +"), kActif, true,
              neg ? Qt::AlignLeft : Qt::AlignRight);
    texteFond(p, QPointF(200, 40 + 4), neg ? QString::fromUtf8("Signe − : la surface part vers X−")
                                          : QString::fromUtf8("Signe + : la surface part vers X+"),
              kCote, false, Qt::AlignHCenter);
}

// ── Profondeur / passe : l'outil traverse toute la pièce ──────
void HelpAnimWidget::sceneSurfPasses(QPainter &p, double t, bool highlightPasse)
{
    drawTitre(p, highlightPasse ? QString::fromUtf8("Profondeur de passe")
                                : QString::fromUtf8("Profondeur à surfacer"));
    const double yTop = 116, yBot = 250, bl = 96, br = 300, d = 36, passe = 22;
    const int n = 3;
    const double u = seg(t, 0.05, 0.90);
    const double s = u * n;
    const int k = std::min(n - 1, int(s));
    const double f = (u >= 1.0) ? 1.0 : s - k;
    const double xg = bl - d / 2 - 10, xd = br + d / 2 + 10;
    const bool versD = (k % 2 == 0);
    const double x = versD ? xg + (xd - xg) * f : xd - (xd - xg) * f;
    const double yk = yTop + passe * (k + 1);

    // matière restante : en-dessous du niveau atteint
    QPainterPath m;
    m.addRect(QRectF(bl, yTop + passe * k, br - bl, yBot - yTop - passe * k));
    // partie de la passe en cours déjà enlevée
    const double a = versD ? bl - 1 : std::max(bl, x - d / 2);
    const double c = versD ? std::min(br, x + d / 2) : br + 1;
    if (c > a) { QPainterPath e; e.addRect(QRectF(a, yTop + passe * k - 1, c - a, passe + 1)); m = m.subtracted(e); }
    drawMatierePath(p, m);
    // brut d'origine en pointillés
    p.setPen(QPen(kCote, 0.8, Qt::DotLine)); p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(bl, yTop, br - bl, yBot - yTop));
    for (int i = 1; i <= n; ++i)
        p.drawLine(QPointF(bl, yTop + passe * i), QPointF(br, yTop + passe * i));

    drawOutilProfil(p, x, yk, d);
    drawNiveau(p, yTop, 40, 330, "Z surface", kCote);

    drawCote(p, QPointF(28, yTop), QPointF(28, yTop + passe * n), "", !highlightPasse);
    texteFond(p, QPointF(12, yTop + passe * n + 14), "Profondeur", !highlightPasse ? kActif : kCote,
              !highlightPasse, Qt::AlignLeft);
    drawCote(p, QPointF(372, yTop), QPointF(372, yTop + passe), "", highlightPasse);
    texteFond(p, QPointF(390, yTop + passe + 14), "Passe", highlightPasse ? kActif : kCote,
              highlightPasse, Qt::AlignRight);
    texteFond(p, QPointF(200, 268), QString::fromUtf8("L'outil sort complètement de la pièce à chaque passe"),
              kCote, false, Qt::AlignHCenter);
}

// ── Surépaisseur de fond ──────────────────────────────────────
void HelpAnimWidget::sceneSurfSurepFond(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Surépaisseur de fond"));
    const double yF = 150, se = 14, yBot = 250, bl = 96, br = 300, d = 36;
    const double u = seg(t, 0.25, 0.90);
    const double xg = bl - d / 2 - 10, xd = br + d / 2 + 10;
    const double x = xg + (xd - xg) * u;

    drawMatiere(p, QRectF(bl, yF, br - bl, yBot - yF));
    // couche laissée par l'ébauche
    const double a = (u > 0) ? std::min(br, std::max(bl, x + d / 2)) : bl;
    p.setPen(QPen(kBord, 1.0)); p.setBrush(kSurep);
    if (br > a) p.drawRect(QRectF(a, yF - se, br - a, se));
    p.setPen(QPen(kCote, 0.8, Qt::DotLine)); p.setBrush(Qt::NoBrush);
    p.drawRect(QRectF(bl, 96, br - bl, yF - se - 96));

    drawOutilProfil(p, u > 0 ? x : xg, yF, d);
    drawNiveau(p, yF, 40, 330, "Z fond", kCote);
    drawCote(p, QPointF(372, yF - se), QPointF(372, yF), "", true);
    texteFond(p, QPointF(390, yF + 16), QString::fromUtf8("surép."), kActif, true, Qt::AlignRight);
    texteFond(p, QPointF(200, 268),
              u <= 0 ? QString::fromUtf8("Après ébauche : matière laissée au fond")
                     : QString::fromUtf8("Finition : une passe au Z final"),
              kCote, false, Qt::AlignHCenter);
}

// ── Surépaisseur latérale (contre une paroi / épaulement) ─────
void HelpAnimWidget::sceneSurfSurepLat(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Surépaisseur latérale (paroi)"));
    const double yTop = 96, yF = 176, yBot = 250, bl = 40, xw = 262, br = 340, se = 14, d = 36;
    // pièce : fond surfacé + épaulement à droite
    QPainterPath m;
    m.addRect(QRectF(bl, yF, br - bl, yBot - yF));
    m.addRect(QRectF(xw, yTop, br - xw, yF - yTop + 1));
    drawMatierePath(p, m.simplified());
    // surépaisseur sur la paroi, enlevée de haut en bas
    const double u = seg(t, 0.25, 0.90);
    const double yEnl = yTop + (yF - yTop) * u;
    p.setPen(QPen(kBord, 1.0)); p.setBrush(kSurep);
    if (yF > yEnl) p.drawRect(QRectF(xw - se, yEnl, se, yF - yEnl));
    const double x = xw - d / 2;
    drawOutilProfil(p, u > 0 ? x : x - se, u > 0 ? std::max(yTop + 20, yEnl) : yTop + 20, d);
    drawNiveau(p, yF, 20, 240, "", kCote);
    drawCote(p, QPointF(xw - se, yF + 34), QPointF(xw, yF + 34), "", true);
    texteFond(p, QPointF(xw - se - 6, yF + 34), QString::fromUtf8("surép."), kActif, true, Qt::AlignRight);
    texteFond(p, QPointF(xw + 38, yTop - 10), "paroi", kRapide, true, Qt::AlignHCenter);
    texteFond(p, QPointF(200, 268),
              u <= 0 ? QString::fromUtf8("Après ébauche : matière laissée contre la paroi")
                     : QString::fromUtf8("Finition : l'outil longe la paroi"),
              kCote, false, Qt::AlignHCenter);
}

// ── Rayon d'angle entre deux parois ───────────────────────────
void HelpAnimWidget::sceneSurfRayon(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Rayon d'angle entre parois"));
    const double xw = 300, yw = 74, Ra = 40, r = 18;
    // parois X+ et Y+ (épaulements), côtés gauche et bas libres
    QPainterPath plancher;
    plancher.moveTo(10, 270); plancher.lineTo(10, yw); plancher.lineTo(xw - Ra, yw);
    plancher.arcTo(QRectF(xw - 2 * Ra, yw, 2 * Ra, 2 * Ra), 90, -90);
    plancher.lineTo(xw, 270); plancher.closeSubpath();
    QPainterPath tout; tout.addRect(QRectF(10, 34, 380, 236));
    p.fillPath(plancher, kFace);
    drawMatierePath(p, tout.subtracted(plancher));

    const QPointF C(xw - Ra, yw + Ra);
    const double rho = Ra - r;
    QPainterPath traj;
    traj.moveTo(30, yw + r);
    traj.lineTo(C.x(), yw + r);
    traj.arcTo(QRectF(C.x() - rho, C.y() - rho, 2 * rho, 2 * rho), 90, -90);
    traj.lineTo(xw - r, 255);
    const double u = seg(t, 0.05, 0.90);
    p.setPen(QPen(kAvance, 1.5)); p.setBrush(Qt::NoBrush);
    p.drawPath(cheminPartiel(traj, u));
    drawOutilDessus(p, traj.pointAtPercent(u), r, t * 360 * 10);

    const QPointF bordArc = C + QPointF(Ra * std::cos(M_PI / 4), -Ra * std::sin(M_PI / 4));
    drawCote(p, C, bordArc, "", true);
    texteFond(p, C + QPointF(-6, 10), "R", kActif, true, Qt::AlignRight);
    texteFond(p, QPointF(345, 160), "Paroi X+", kRapide, true, Qt::AlignHCenter);
    texteFond(p, QPointF(150, 52), "Paroi Y+", kRapide, true, Qt::AlignHCenter);
    texteFond(p, QPointF(160, 262), QString::fromUtf8("Rayon ≥ rayon outil, sinon angle vif (R outil)"),
              kCote, false, Qt::AlignHCenter);
}

// ── Recouvrement (pas latéral) ────────────────────────────────
void HelpAnimWidget::sceneSurfRecouvrement(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Recouvrement entre passes"));
    const QRectF b(70, 70, 260, 170);
    const double r = 30, pas = 2 * r * 0.70;
    const double y1 = b.bottom() - r * 0.45, y2 = y1 - pas;
    drawMatiere(p, b);
    QVector<SegS> v;
    v.append({QPointF(b.left() - r - 8, y1), QPointF(b.right() + r + 8, y1), false});
    v.append({QPointF(b.right() + r + 8, y1), QPointF(b.right() + r + 8, y2), false});
    v.append({QPointF(b.right() + r + 8, y2), QPointF(b.left() - r - 8, y2), false});
    const double u = seg(t, 0.05, 0.85);
    const QPointF pos = dessinerParcoursSurf(p, v, u, r, b, true);
    // bande reprise par la 2e passe
    if (u > 0.6) {
        QColor c = kActif; c.setAlpha(50);
        p.fillRect(QRectF(b.left(), y2 + r - (2 * r - pas), b.width(), 2 * r - pas), c);
    }
    drawOutilDessus(p, pos, r, t * 360 * 10);
    // cotes : Ø et pas
    const double xc = b.left() + 30;
    drawCote(p, QPointF(xc, y1 - r), QPointF(xc, y1 + r), "", false);
    texteFond(p, QPointF(xc - 6, y1 + r - 6), QString::fromUtf8("Ø"), kCote, false, Qt::AlignRight);
    drawCote(p, QPointF(b.right() - 30, y2), QPointF(b.right() - 30, y1), "pas", true, false);
    texteFond(p, QPointF(200, 268), QString::fromUtf8("pas = recouvrement % × Ø outil"),
              kCote, false, Qt::AlignHCenter);
}

// ── Approche latérale : l'outil descend hors de la pièce ──────
void HelpAnimWidget::sceneSurfApproche(QPainter &p, double t)
{
    drawTitre(p, QString::fromUtf8("Approche latérale (côté libre)"));
    const QRectF b(170, 60, 210, 190);
    const double r = 34, app = 34;
    const double xDep = b.left() - r - app, y = 160;
    drawMatiere(p, b);
    const double u = seg(t, 0.35, 0.95);
    const double x = xDep + (b.right() + 40 - xDep) * u;
    if (u > 0) {
        p.save(); p.setClipRect(b);
        p.setPen(QPen(kFace, 2 * r, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(xDep, y), QPointF(x, y));
        p.restore();
        p.setPen(QPen(kAvance, 1.5));
        p.drawLine(QPointF(xDep, y), QPointF(x, y));
    }
    p.setPen(QPen(kBord, 1.2)); p.setBrush(Qt::NoBrush); p.drawRect(b);
    drawOutilDessus(p, QPointF(x, y), r, t * 360 * 10);
    // cote de l'approche (bord pièce ↔ outil au départ)
    p.setPen(QPen(kCote, 0.6, Qt::DashLine));
    p.drawEllipse(QPointF(xDep, y), r, r);
    drawCote(p, QPointF(xDep + r, y + r + 22), QPointF(b.left(), y + r + 22), "", true);
    p.setPen(QPen(kCote, 0.8));
    p.drawLine(QPointF(b.left(), b.bottom() - 4), QPointF(b.left(), y + r + 30));
    p.drawLine(QPointF(xDep + r, y + 4), QPointF(xDep + r, y + r + 30));
    texteFond(p, QPointF(xDep + r + app / 2, y + r + 40), "approche", kActif, true, Qt::AlignHCenter);
    texteFond(p, QPointF(xDep, y - r - 14), t < 0.35 ? QString::fromUtf8("descente en Z ici") : QString(),
              kRapide, true, Qt::AlignHCenter);
    texteFond(p, QPointF(200, 268), QString::fromUtf8("L'outil descend hors matière puis attaque par le côté"),
              kCote, false, Qt::AlignHCenter);
}


// ═════════════════════════════════════════════════════════════
//  TENON RECTANGULAIRE (vue de dessus) — 24/12/2026
//  ten_cotes : tenon fini + brut ; ten_brut : cotes du brut ;
//  ten_app_lat : descente hors du brut ; ten_usinage : tours de
//  l'extérieur vers le tenon.
// ═════════════════════════════════════════════════════════════
void HelpAnimWidget::sceneTenon(QPainter &p, double t, const QString &key)
{
    const bool brutK = key == "ten_brut", appK = key == "ten_app_lat", usiK = key == "ten_usinage";
    drawTitre(p, brutK ? QString::fromUtf8("Cotes du brut")
               : appK  ? QString::fromUtf8("Approche latérale (hors du brut)")
               : usiK  ? QString::fromUtf8("Usinage du tenon")
                       : QString::fromUtf8("Tenon : longueur, largeur, rayon"));
    const QRectF brut(96, 66, 220, 160);
    const QRectF ten(146, 106, 120, 80);
    const double rc = 12, R = 16, app = 18;
    const double pas = 22;
    const int n = 3;                                            // tours
    auto boucle = [&](double e) {                               // centre outil à e du tenon
        QPainterPath b;
        const double o = R + e;
        b.addRoundedRect(ten.adjusted(-o, -o, o, o), rc + o, rc + o);
        return b;
    };
    // avancement : n tours, du plus loin au plus près
    const double u = (brutK || appK) ? 0.0 : seg(t, 0.12, 0.92);
    const double s = u * n;
    const int k = std::min(n - 1, int(s));
    const double fr = (u >= 1.0) ? 1.0 : s - k;
    // matière restante : brut ∩ (tenon agrandi jusqu'au bord intérieur du dernier tour fini)
    QPainterPath brutP; brutP.addRect(brut);
    QPainterPath rest = brutP;
    if (u > 0) {
        const int fini = (u >= 1.0) ? n : k;                    // tours terminés
        if (fini > 0) {
            const double e = (n - fini) * pas;                  // tour le plus proche terminé
            QPainterPath garde; garde.addRoundedRect(ten.adjusted(-e, -e, e, e), rc + e, rc + e);
            rest = brutP.intersected(garde);
        }
    }
    drawMatierePath(p, rest);
    p.setPen(QPen(kCote, 0.9, Qt::DashLine)); p.setBrush(Qt::NoBrush);
    p.drawRect(brut);                                           // brut d'origine
    p.setPen(QPen(kBord, 1.4)); p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(ten, rc, rc);                             // tenon fini

    QPointF outil(ten.center().x(), brut.bottom() + R + app);   // départ hors du brut
    if (u > 0) {
        const double e = (n - 1 - k) * pas;
        const QPainterPath b = boucle(e);
        p.setPen(QPen(kAvance, 1.2, Qt::DashLine)); p.drawPath(b);
        outil = b.pointAtPercent(std::fmod(0.75 + fr, 1.0));
    }
    drawOutilDessus(p, outil, R, t * 360 * 10);

    const QColor brun(0xA0, 0x60, 0x20);
    if (brutK || (!appK && !usiK)) {
        drawFleche(p, QPointF(brut.left(), brut.top() - 12), QPointF(brut.right(), brut.top() - 12), brutK ? kActif : brun);
        texteFond(p, QPointF(brut.center().x(), brut.top() - 24), QString::fromUtf8("longueur du brut"), brutK ? kActif : brun, true, Qt::AlignHCenter);
        drawFleche(p, QPointF(brut.right() + 14, brut.bottom()), QPointF(brut.right() + 14, brut.top()), brutK ? kActif : brun);
        texteFond(p, QPointF(brut.right() + 20, brut.center().y()), QString::fromUtf8("larg. brut"), brutK ? kActif : brun, true, Qt::AlignLeft);
    }
    if (!brutK && !appK && !usiK) {
        drawFleche(p, QPointF(ten.left(), ten.center().y()), QPointF(ten.right(), ten.center().y()), kActif);
        texteFond(p, QPointF(ten.center().x(), ten.center().y() - 12), QString::fromUtf8("longueur"), kActif, true, Qt::AlignHCenter);
        drawFleche(p, QPointF(ten.left() + 22, ten.bottom()), QPointF(ten.left() + 22, ten.top()), kActif);
        texteFond(p, QPointF(ten.left() + 28, ten.top() + 22), QString::fromUtf8("largeur"), kActif, true, Qt::AlignLeft);
        texteFond(p, QPointF(ten.right() - 4, ten.top() - 8), QString::fromUtf8("R"), kActif, true, Qt::AlignHCenter);
    }
    if (appK) {
        p.setPen(QPen(kCote, 0.8));
        drawCote(p, QPointF(outil.x() + R + 30, brut.bottom()), QPointF(outil.x() + R + 30, outil.y() - R), "", true);
        p.drawLine(QPointF(brut.right() - 20, brut.bottom()), QPointF(outil.x() + R + 36, brut.bottom()));
        p.drawLine(QPointF(outil.x(), outil.y() - R), QPointF(outil.x() + R + 36, outil.y() - R));
        texteFond(p, QPointF(outil.x() + R + 38, (brut.bottom() + outil.y() - R) / 2), "approche", kActif, true, Qt::AlignLeft);
        texteFond(p, QPointF(outil.x() - R - 6, outil.y()), QString::fromUtf8("descente en Z ici"), kRapide, true, Qt::AlignRight);
    }
    const QString leg = brutK ? QString::fromUtf8("Brut centré sur le tenon : la matière hachurée est enlevée")
                      : appK  ? QString::fromUtf8("L'outil descend hors du brut, puis tourne autour du tenon")
                      : usiK  ? QString::fromUtf8("Tours de l'extérieur vers le tenon, puis finition du flanc")
                              : QString::fromUtf8("Cotes du tenon fini, point de référence et angle comme la poche");
    texteFond(p, QPointF(200, 272), leg, kCote, false, Qt::AlignHCenter);
}

// ═════════════════════════════════════════════════════════════
//  RAINURE
// ═════════════════════════════════════════════════════════════
namespace {
// Contour d'une rainure (vue de dessus) : centre o, demi-longueur a, demi-largeur b,
// arrondis à gauche / à droite, angle (rad, sens trigo vu de dessus)
QPainterPath contourRainure(QPointF o, double a, double b, bool arrG, bool arrD, double ang = 0)
{
    QPainterPath s;
    const double xa = -a, xb = a;
    s.moveTo(arrG ? xa + b : xa, -b);
    s.lineTo(arrD ? xb - b : xb, -b);
    if (arrD) s.arcTo(QRectF(xb - 2 * b, -b, 2 * b, 2 * b), 90, -180); else s.lineTo(xb, b);
    s.lineTo(arrG ? xa + b : xa, b);
    if (arrG) s.arcTo(QRectF(xa, -b, 2 * b, 2 * b), 270, -180); else s.lineTo(xa, -b);
    s.closeSubpath();
    QTransform tr; tr.translate(o.x(), o.y()); tr.rotateRadians(-ang);
    return tr.map(s);
}
// arc approché en segments (repère écran), de l'angle a0 à a1 (rad, trigo vu de dessus)
void arcSeg(QVector<SegS> &v, QPointF c, double r, double a0, double a1)
{
    const int n = 10;
    QPointF prev(c.x() + r * std::cos(a0), c.y() - r * std::sin(a0));
    for (int i = 1; i <= n; ++i) {
        const double aa = a0 + (a1 - a0) * i / n;
        const QPointF q(c.x() + r * std::cos(aa), c.y() - r * std::sin(aa));
        v.append({prev, q, false}); prev = q;
    }
}
} // namespace

void HelpAnimWidget::sceneRainure(QPainter &p, double t, const QString &k)
{
    const QPointF o(200, 150);
    const double a = 120, b = 30;

    // ── Cotes ──
    if (k == "rain_cotes") {
        drawTitre(p, QString::fromUtf8("Longueur et largeur de rainure"));
        drawMatiere(p, QRectF(40, 80, 320, 140));
        p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
        p.drawPath(contourRainure(o, a, b, true, true));
        p.setPen(QPen(kCote, 0.8, Qt::DashDotLine));
        p.drawLine(QPointF(o.x() - a - 10, o.y()), QPointF(o.x() + a + 10, o.y()));
        const bool lActif = std::fmod(t, 1.0) < 0.5;
        drawCote(p, QPointF(o.x() - a, 62), QPointF(o.x() + a, 62), "Longueur (bout à bout)", lActif);
        p.setPen(QPen(kCote, 0.6));
        p.drawLine(QPointF(o.x() - a, 66), QPointF(o.x() - a, o.y()));
        p.drawLine(QPointF(o.x() + a, 66), QPointF(o.x() + a, o.y()));
        drawCote(p, QPointF(o.x() + a + 24, o.y() - b), QPointF(o.x() + a + 24, o.y() + b), "", !lActif);
        texteFond(p, QPointF(o.x() + a + 30, o.y() + b + 14), "Largeur", !lActif ? kActif : kCote, !lActif, Qt::AlignRight);
        texteFond(p, QPointF(200, 254), QString::fromUtf8("Bouts arrondis : rayon = largeur / 2"), kCote, false, Qt::AlignHCenter);
        return;
    }

    // ── Points de référence ──
    if (k == "rain_ref") {
        drawTitre(p, QString::fromUtf8("Point de référence (sur l'axe)"));
        drawMatiere(p, QRectF(40, 90, 320, 120));
        p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
        p.drawPath(contourRainure(o, a, b, true, true));
        p.setPen(QPen(kCote, 0.8, Qt::DashDotLine));
        p.drawLine(QPointF(o.x() - a - 10, o.y()), QPointF(o.x() + a + 10, o.y()));
        const double xs[5] = {o.x() - a, o.x() - a + b, o.x(), o.x() + a - b, o.x() + a};
        static const char *noms[5] = {"1  extrémité gauche", "2  centre arrondi gauche", "3  centre",
                                      "4  centre arrondi droit", "5  extrémité droite"};
        const int act = qBound(0, int(std::fmod(t, 1.0) * 5), 4);
        for (int i = 0; i < 5; ++i) {
            const bool on = (i == act);
            p.setPen(QPen(on ? kRapide : kActif, 1.5));
            p.setBrush(on ? kRapide : QColor(Qt::white));
            p.drawEllipse(QPointF(xs[i], o.y()), on ? 6 : 4.5, on ? 6 : 4.5);
            texteFond(p, QPointF(xs[i], o.y() + (i % 2 ? 22 : -22)), QString::number(i + 1), on ? kRapide : kActif, on, Qt::AlignHCenter);
        }
        texteFond(p, QPointF(200, 240), QString::fromUtf8(noms[act]), kRapide, true, Qt::AlignHCenter);
        return;
    }

    // ── Angle ──
    if (k == "rain_angle") {
        drawTitre(p, QString::fromUtf8("Position angulaire"));
        drawMatiere(p, QRectF(30, 40, 340, 210));
        const QPointF ref(120, 190);
        const double ang = qDegreesToRadians(30.0) * qBound(0.0, seg(t, 0.15, 0.75), 1.0);
        const double a2 = 100, b2 = 22;
        // rainure au repos (pointillés) et tournée autour du point 1
        p.setPen(QPen(kCote, 0.8, Qt::DashLine)); p.setBrush(Qt::NoBrush);
        p.drawPath(contourRainure(ref + QPointF(a2, 0), a2, b2, true, true));
        const QPointF oc(ref.x() + a2 * std::cos(ang), ref.y() - a2 * std::sin(ang));
        p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
        p.drawPath(contourRainure(oc, a2, b2, true, true, ang));
        p.setPen(QPen(kCote, 0.8, Qt::DashDotLine));
        p.drawLine(ref, QPointF(ref.x() + 2 * a2 + 20, ref.y()));
        p.drawLine(ref, QPointF(ref.x() + (2 * a2 + 20) * std::cos(ang), ref.y() - (2 * a2 + 20) * std::sin(ang)));
        if (ang > 0.01) {
            p.setPen(QPen(kActif, 1.5)); p.setBrush(Qt::NoBrush);
            p.drawArc(QRectF(ref.x() - 150, ref.y() - 150, 300, 300), 0, int(qRadiansToDegrees(ang) * 16));
            texteFond(p, QPointF(ref.x() + 160, ref.y() - 40), QString::fromUtf8("angle +"), kActif, true, Qt::AlignLeft);
        }
        p.setPen(QPen(kRapide, 1.5)); p.setBrush(kRapide);
        p.drawEllipse(ref, 5, 5);
        texteFond(p, QPointF(ref.x(), ref.y() + 20), QString::fromUtf8("point de référence"), kRapide, true, Qt::AlignHCenter);
        texteFond(p, QPointF(200, 266), QString::fromUtf8("La rainure tourne autour du point de référence"), kCote, false, Qt::AlignHCenter);
        return;
    }

    // ── Modes d'usinage (vue de dessus, outil animé) ──
    const int mode = k.endsWith('1') ? 1 : k.endsWith('2') ? 2 : 0;
    const double r = 14, e = b - r, c = a - b;
    auto P = [&](double u, double v) { return QPointF(o.x() + u, o.y() - v); };
    QRectF piece(40, 90, 320, 120);
    if (mode == 1) piece = QRectF(40, 90, o.x() + a - 40, 120);
    if (mode == 2) piece = QRectF(o.x() - a, 90, 2 * a, 120);
    const bool arrG = mode != 2, arrD = mode == 0;
    QVector<SegS> v;
    QString titre, leg1, leg2;
    double uBascule = 0.5;
    if (mode == 0) {
        titre = QString::fromUtf8("Rainure fermée (prisonnière)");
        leg1 = QString::fromUtf8("Descente en rampe le long de l'axe");
        leg2 = QString::fromUtf8("Puis tours le long des flancs");
        v.append({P(-c, 0), P(c, 0), false});
        v.append({P(c, 0), P(-c, 0), false});
        v.append({P(-c, 0), P(c, 0), false});
        v.append({P(c, 0), P(c, e), false});
        v.append({P(c, e), P(-c, e), false});
        arcSeg(v, P(-c, 0), e, M_PI / 2, 3 * M_PI / 2);
        v.append({P(-c, -e), P(c, -e), false});
        arcSeg(v, P(c, 0), e, -M_PI / 2, M_PI / 2);
        uBascule = 0.45;
    } else if (mode == 1) {
        titre = QString::fromUtf8("Rainure ouverte d'un côté");
        leg1 = QString::fromUtf8("Descente hors matière, entrée par le bout ouvert");
        leg2 = QString::fromUtf8("Passe en U le long des flancs et du fond");
        const double uo = a + r + 10;
        v.append({P(uo, 0), P(-c - e, 0), false});
        v.append({P(-c - e, 0), P(uo, 0), false});
        v.append({P(uo, 0), P(uo, e), false});
        v.append({P(uo, e), P(-c, e), false});
        arcSeg(v, P(-c, 0), e, M_PI / 2, 3 * M_PI / 2);
        v.append({P(-c, -e), P(uo, -e), false});
        uBascule = 0.40;
    } else {
        titre = QString::fromUtf8("Rainure ouverte des deux côtés");
        leg1 = QString::fromUtf8("Descente hors matière, lignes traversantes");
        leg2 = QString::fromUtf8("Changement de ligne hors de la pièce");
        const double uo = a + r + 10;
        const int n = 3;
        for (int i = 0; i <= n; ++i) {
            const double vv = -e + 2 * e * i / n;
            const double u0 = (i % 2 == 0) ? -uo : uo;
            if (i > 0) v.append({v.last().b, P(u0, vv), false});
            v.append({P(u0, vv), P(-u0, vv), false});
        }
    }
    drawTitre(p, titre);
    drawMatiere(p, piece);
    const QPainterPath fente = contourRainure(o, a + (mode == 2 ? 40 : 0) + (mode == 1 ? 20 : 0),
                                               b, arrG, arrD);
    const QPainterPath fenteDecal = (mode == 1) ? QTransform::fromTranslate(20, 0).map(fente) : fente;
    // rainure à usiner (contour pointillé)
    p.save(); p.setClipRect(piece);
    p.setPen(QPen(kCote, 0.9, Qt::DashLine)); p.setBrush(Qt::NoBrush); p.drawPath(fenteDecal);
    p.restore();
    const double u = seg(t, 0.05, 0.90);
    p.save(); p.setClipRect(piece);
    dessinerParcoursSurf(p, v, u, r, piece.adjusted(-200, -200, 200, 200), false, false, true);
    p.restore();
    const QPointF pos = dessinerParcoursSurf(p, v, u, r, piece, true, false, false);
    drawOutilDessus(p, pos, r, t * 360 * 10);
    if (mode != 0) {
        p.setPen(QPen(kAvance, 1)); p.setBrush(Qt::NoBrush);
        p.drawEllipse(v.first().a, 3, 3);
    }
    texteFond(p, QPointF(200, 236), u < uBascule ? leg1 : leg2, kCote, false, Qt::AlignHCenter);
    texteFond(p, QPointF(200, 258), QString::fromUtf8("Flancs en avalant (sens trigo vu de dessus)"), kCote, false, Qt::AlignHCenter);
}


// ═════════════════════════════════════════════════════════════
//  RAINURE CIRCULAIRE (cycle 254)
// ═════════════════════════════════════════════════════════════
namespace {
// point à l'angle a (degrés, sens trigo vu de dessus) sur le cercle (c, r), repère écran
QPointF ptPol(QPointF c, double r, double aDeg)
{
    const double a = qDegreesToRadians(aDeg);
    return QPointF(c.x() + r * std::cos(a), c.y() - r * std::sin(a));
}
// contour de la rainure : arc de a0 à a1 (a0 < a1), rayon primitif rp, demi-largeur b
QPainterPath contourRainureCirc(QPointF c, double rp, double b, double a0, double a1)
{
    QPainterPath s;
    const double ro = rp + b, ri = rp - b;
    s.moveTo(ptPol(c, ro, a0));
    s.arcTo(QRectF(c.x() - ro, c.y() - ro, 2 * ro, 2 * ro), a0, a1 - a0);
    const QPointF e1 = ptPol(c, rp, a1);
    s.arcTo(QRectF(e1.x() - b, e1.y() - b, 2 * b, 2 * b), a1, 180);
    s.arcTo(QRectF(c.x() - ri, c.y() - ri, 2 * ri, 2 * ri), a1, -(a1 - a0));
    const QPointF e0 = ptPol(c, rp, a0);
    s.arcTo(QRectF(e0.x() - b, e0.y() - b, 2 * b, 2 * b), a0 + 180, 180);
    s.closeSubpath();
    return s;
}
} // namespace

void HelpAnimWidget::sceneRainureCirc(QPainter &p, double t, const QString &k)
{
    const QPointF c(170, 175);
    const double rp = 100, b = 22;
    const double a0 = 20, a1 = 130;
    auto fond = [&](double d0, double d1) {
        drawMatiere(p, QRectF(30, 40, 340, 225));
        p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
        p.drawPath(contourRainureCirc(c, rp, b, d0, d1));
        p.setPen(QPen(kCote, 0.8, Qt::DashDotLine)); p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(c.x() - rp, c.y() - rp, 2 * rp, 2 * rp), int((d0 - 15) * 16), int((d1 - d0 + 30) * 16));
        p.setPen(QPen(kCote, 1)); p.drawLine(c + QPointF(-6, 0), c + QPointF(6, 0)); p.drawLine(c + QPointF(0, -6), c + QPointF(0, 6));
    };

    if (k == "rc_cotes") {
        drawTitre(p, QString::fromUtf8("Ø cercle primitif et largeur"));
        fond(a0, a1);
        const bool dActif = std::fmod(t, 1.0) < 0.5;
        const QPointF m = ptPol(c, rp, 75);
        drawCote(p, c, m, "", dActif);
        texteFond(p, (c + m) / 2 + QPointF(10, 6), QString::fromUtf8("Ø/2"), dActif ? kActif : kCote, dActif);
        const QPointF i1 = ptPol(c, rp - b, 105), o1 = ptPol(c, rp + b, 105);
        drawCote(p, i1, o1, "", !dActif);
        texteFond(p, o1 + QPointF(-6, -10), "Largeur", !dActif ? kActif : kCote, !dActif, Qt::AlignRight);
        texteFond(p, QPointF(200, 266), QString::fromUtf8("Le cercle primitif passe au milieu de la rainure"), kCote, false, Qt::AlignHCenter);
        return;
    }
    if (k == "rc_ref") {
        drawTitre(p, QString::fromUtf8("Point de référence"));
        fond(a0, a1);
        const QPointF pts[4] = {c, ptPol(c, rp, a0), ptPol(c, rp, (a0 + a1) / 2), ptPol(c, rp, a1)};
        static const char *noms[4] = {"0  centre du cercle", "1  centre de l'arrondi de départ",
                                      "2  milieu de la rainure", "3  centre de l'arrondi de fin"};
        const int act = qBound(0, int(std::fmod(t, 1.0) * 4), 3);
        for (int i = 0; i < 4; ++i) {
            const bool on = (i == act);
            p.setPen(QPen(on ? kRapide : kActif, 1.5)); p.setBrush(on ? kRapide : QColor(Qt::white));
            p.drawEllipse(pts[i], on ? 6 : 4.5, on ? 6 : 4.5);
            texteFond(p, pts[i] + QPointF(10, i == 0 ? 14 : -12), QString::number(i), on ? kRapide : kActif, on);
        }
        texteFond(p, QPointF(200, 266), QString::fromUtf8(noms[act]), kRapide, true, Qt::AlignHCenter);
        return;
    }
    if (k == "rc_angles") {
        drawTitre(p, QString::fromUtf8("Angle de départ et angle d'ouverture"));
        const double u = qBound(0.0, seg(t, 0.1, 0.7), 1.0);
        fond(a0, a0 + (a1 - a0) * qMax(0.02, u));
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(c, c + QPointF(rp + 60, 0));
        p.drawLine(c, ptPol(c, rp + 40, a0));
        p.drawLine(c, ptPol(c, rp + 40, a0 + (a1 - a0) * u));
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(kRapide, 1.5));
        p.drawArc(QRectF(c.x() - 45, c.y() - 45, 90, 90), 0, int(a0 * 16));
        texteFond(p, ptPol(c, 58, a0 / 2), QString::fromUtf8("départ"), kRapide, true);
        p.setPen(QPen(kActif, 1.5));
        p.drawArc(QRectF(c.x() - 70, c.y() - 70, 140, 140), int(a0 * 16), int((a1 - a0) * u * 16));
        texteFond(p, ptPol(c, 80, a0 + (a1 - a0) * u / 2) + QPointF(-30, 0), QString::fromUtf8("ouverture"), kActif, true, Qt::AlignRight);
        texteFond(p, QPointF(200, 266), QString::fromUtf8("Angles mesurés aux centres des arrondis, depuis +X"), kCote, false, Qt::AlignHCenter);
        return;
    }
    if (k == "rc_repet") {
        drawTitre(p, QString::fromUtf8("Incrément angulaire et nombre d'usinages"));
        drawMatiere(p, QRectF(30, 40, 340, 225));
        const QPointF c2(200, 160);
        const double r2 = 80, b2 = 16, ouv = 50, inc = 90;
        const int n = qBound(1, 1 + int(std::fmod(t, 1.0) * 4), 4);
        for (int i = 0; i < 4; ++i) {
            const double d0 = 10 + i * inc;
            if (i < n) { p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace); }
            else       { p.setPen(QPen(kCote, 0.8, Qt::DashLine)); p.setBrush(Qt::NoBrush); }
            p.drawPath(contourRainureCirc(c2, r2, b2, d0, d0 + ouv));
        }
        p.setPen(QPen(kActif, 1.5)); p.setBrush(Qt::NoBrush);
        p.drawArc(QRectF(c2.x() - 40, c2.y() - 40, 80, 80), 10 * 16, int(inc * 16));
        texteFond(p, ptPol(c2, 50, 55), QString::fromUtf8("incrément"), kActif, true);
        texteFond(p, c2 + QPointF(0, 8), QString("%1").arg(n), kRapide, true, Qt::AlignHCenter);
        texteFond(p, QPointF(200, 266), QString::fromUtf8("Rainures tournées autour du centre du cercle"), kCote, false, Qt::AlignHCenter);
        return;
    }
    // rc_usinage : rampe sur l'arc puis tours
    drawTitre(p, QString::fromUtf8("Rainure circulaire : rampe puis tours"));
    drawMatiere(p, QRectF(30, 40, 340, 225));
    p.setPen(QPen(kCote, 0.9, Qt::DashLine)); p.setBrush(Qt::NoBrush);
    p.drawPath(contourRainureCirc(c, rp, b, a0, a1));
    const double r = 9, e = b - r;
    QPainterPath traj;
    traj.moveTo(ptPol(c, rp, a0));
    traj.arcTo(QRectF(c.x() - rp, c.y() - rp, 2 * rp, 2 * rp), a0, a1 - a0);
    traj.arcTo(QRectF(c.x() - rp, c.y() - rp, 2 * rp, 2 * rp), a1, -(a1 - a0));
    traj.lineTo(ptPol(c, rp + e, a0));
    QPainterPath boucle = contourRainureCirc(c, rp, e, a0, a1);
    traj.addPath(boucle);
    const double u = seg(t, 0.05, 0.9);
    p.save(); p.setClipPath(contourRainureCirc(c, rp, b, a0, a1));
    p.setPen(QPen(kFace, 2 * r, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.drawPath(cheminPartiel(traj, u));
    p.restore();
    p.setPen(QPen(kAvance, 1.5)); p.setBrush(Qt::NoBrush);
    p.drawPath(cheminPartiel(traj, u));
    drawOutilDessus(p, traj.pointAtPercent(qBound(0.0, u, 1.0)), r, t * 3600);
    texteFond(p, QPointF(200, 266), QString::fromUtf8("Descente en rampe le long de l'arc, puis tours le long des flancs"), kCote, false, Qt::AlignHCenter);
}


// ═════════════════════════════════════════════════════════════
//  HAUTEURS : approche, saut de bride, liaison, retour, repos
//  (vue de face : pièce, brides, poches, trajet de l'outil)
// ═════════════════════════════════════════════════════════════
void HelpAnimWidget::sceneHauteurs(QPainter &p, double t, const QString &k)
{
    const double yTable = 250, yTop = 175, xP0 = 40, xP1 = 330;
    const double yApp = 165, yLiai = 150, ySaut = 82, yMax = 34;
    const double xA = 120, xB = 250;            // centres des deux poches
    const double yFondA = 212, yFondB = 212;
    const bool inc = (k == "h_saut_inc");
    const double yTopB = inc ? 200 : yTop;      // 2e poche plus basse (marche) en incrémental

    auto bride = [&](double x0, double x1) {
        p.save();
        p.setPen(QPen(kBride.darker(130), 1.0)); p.setBrush(kBride);
        p.drawRect(QRectF(x0, yTop - 22, x1 - x0, 22));
        p.drawRect(QRectF((x0 + x1) / 2 - 3, yTop - 34, 6, 12));
        p.restore();
    };
    // pièce (avec marche à droite en incrémental) et poches
    p.save(); p.setPen(Qt::NoPen); p.setBrush(QColor(0x80, 0x84, 0x8A));
    p.drawRect(QRectF(10, yTable, 380, 10)); p.restore();
    QPainterPath piece;
    piece.moveTo(xP0, yTable); piece.lineTo(xP0, yTop);
    if (inc) { piece.lineTo(190, yTop); piece.lineTo(190, yTopB); piece.lineTo(xP1, yTopB); }
    else piece.lineTo(xP1, yTop);
    piece.lineTo(xP1, yTable); piece.closeSubpath();
    QPainterPath poches;
    poches.addRect(QRectF(xA - 22, yTop - 1, 44, yFondA - yTop + 1));
    poches.addRect(QRectF(xB - 22, yTopB - 1, 44, yFondB - yTopB + 1));
    drawMatierePath(p, piece.subtracted(poches));
    bride(xP0 - 25, xP0 + 18);
    bride(xP1 - 18, xP1 + 25);
    const bool brideMilieu = (k == "liaison_entre");
    if (brideMilieu) bride(170, 200);

    // Trajet : liste de points + rapide ou avance
    struct Pt { QPointF p; bool rapide; };
    QVector<Pt> tr;
    QString titre, legende;
    const double u = std::fmod(t, 1.0);
    auto niveau = [&](double y, const QString &txt, const QColor &c) { drawNiveau(p, y, 20, 330, txt, c); };

    if (k == "h_approche") {
        titre = "Z approche";
        legende = "Rapide jusqu'au Z approche, puis descente en avance";
        niveau(yApp, "approche", kActif);
        tr = {{{xA, ySaut}, true}, {{xA, yApp}, true}, {{xA, yFondA - 6}, false}};
        drawCote(p, QPointF(xA + 34, yApp), QPointF(xA + 34, yTop), "", true);
    } else if (k == "h_saut_abs") {
        titre = "Saut de bride : absolu";
        legende = "Cote Z depuis l'origine pièce (Z0), au-dessus des brides";
        niveau(ySaut, "saut de bride", kActif);
        niveau(yTop, "Z0 pièce", kCote);
        drawCote(p, QPointF(355, yTop), QPointF(355, ySaut), "", true);
        tr = {{{xA, yFondA - 6}, false}, {{xA, ySaut}, true}, {{xB, ySaut}, true}, {{xB, yApp}, true}};
    } else if (k == "h_saut_inc") {
        titre = "Saut de bride : incrémental";
        legende = "Au-dessus du Z départ de chaque bloc : la même hauteur au-dessus de chaque surface";
        const double h = yTop - ySaut;
        niveau(ySaut, "bloc 1", kActif);
        niveau(yTopB - h, "bloc 2", kActif);
        drawCote(p, QPointF(xA + 34, yTop), QPointF(xA + 34, ySaut), "", true);
        drawCote(p, QPointF(xB + 34, yTopB), QPointF(xB + 34, yTopB - h), "", true);
        tr = {{{xA, yFondA - 6}, false}, {{xA, ySaut}, true}, {{xB, ySaut}, true}, {{xB, yTopB - h}, true}, {{xB, yTopB - 10}, true}};
    } else if (k == "h_saut_max" || k == "h_retour") {
        titre = k == "h_retour" ? "Retour Z en fin de programme" : "Saut de bride : Z max machine";
        legende = k == "h_retour" ? "M25 : l'outil remonte à l'origine machine (tout en haut)"
                                  : "G53 Z0 : en haut de la course, quelle que soit l'origine pièce";
        niveau(yMax, "Z max machine", kActif);
        tr = {{{xA, yFondA - 6}, false}, {{xA, yMax + 4}, true}};
        if (k == "h_saut_max") tr << Pt{{xB, yMax + 4}, true} << Pt{{xB, yApp}, true};
    } else if (k == "h_liaison") {
        titre = "Z liaison";
        legende = "Entre deux positions du même bloc : on reste bas, juste au-dessus de la pièce";
        niveau(yLiai, "liaison", kActif);
        niveau(ySaut, "saut de bride", kCote);
        tr = {{{xA, yFondA - 6}, false}, {{xA, yLiai}, true}, {{xB, yLiai}, true}, {{xB, yApp}, true}, {{xB, yFondB - 6}, false}};
    } else if (k == "liaison_entre") {
        const bool coche = u >= 0.5;
        titre = coche ? "Coché : remonte au saut de bride" : "Décoché : reste au Z liaison";
        legende = coche ? "Une bride entre deux positions : l'outil passe au-dessus"
                        : "Rien entre les positions : plus rapide";
        niveau(yLiai, "liaison", coche ? kCote : kActif);
        niveau(ySaut, "saut de bride", coche ? kActif : kCote);
        if (coche) tr = {{{xA, yFondA - 6}, false}, {{xA, ySaut}, true}, {{xB, ySaut}, true}, {{xB, yApp}, true}};
        else       tr = {{{xA, yFondA - 6}, false}, {{xA, yLiai}, true}, {{xB, yLiai}, true}, {{xB, yApp}, true}};
        if (!coche) texteFond(p, QPointF(185, yLiai - 26), QString::fromUtf8("⚠ bride !"), kRapide, true, Qt::AlignHCenter);
    } else if (k == "h_repos") {
        titre = "Position repos";
        legende = "1) Z remonte tout en haut  2) puis X et Y ensemble";
        niveau(yMax, "Z max machine", kActif);
        tr = {{{xA, yApp}, true}, {{xA, yMax + 4}, true}, {{360, yMax + 4}, true}};
        texteFond(p, QPointF(xA + 8, (yApp + yMax) / 2), "1", kActif, true);
        texteFond(p, QPointF(240, yMax - 10), "2  X Y", kActif, true, Qt::AlignHCenter);
    }
    drawTitre(p, titre);

    // trajet parcouru jusqu'à u (le cas « brides » repart à chaque demi-cycle)
    double uu = (k == "liaison_entre") ? std::fmod(u * 2.0, 1.0) : u;
    uu = qBound(0.0, uu / 0.85, 1.0);
    double total = 0; QVector<double> L;
    for (int i = 1; i < tr.size(); ++i) { L << QLineF(tr[i - 1].p, tr[i].p).length(); total += L.last(); }
    double reste = uu * total;
    QPointF bout = tr.isEmpty() ? QPointF(xA, ySaut) : tr[0].p;
    for (int i = 1; i < tr.size() && reste > 0; ++i) {
        const double f = qMin(1.0, reste / qMax(1e-6, L[i - 1]));
        const QPointF b = tr[i - 1].p + (tr[i].p - tr[i - 1].p) * f;
        p.save();
        p.setPen(QPen(tr[i].rapide ? kRapide : kAvance, 1.8, tr[i].rapide ? Qt::DashLine : Qt::SolidLine));
        p.drawLine(tr[i - 1].p, b);
        p.restore();
        bout = b; reste -= L[i - 1];
    }
    // outil (profil simple)
    p.save();
    p.setPen(QPen(kOutilB, 1.2)); p.setBrush(kOutil);
    p.drawRect(QRectF(bout.x() - 7, bout.y() - 30, 14, 30));
    p.setBrush(kQueue); p.setPen(QPen(QColor(0x60, 0x60, 0x60), 1.0));
    p.drawRect(QRectF(bout.x() - 5, bout.y() - 52, 10, 22));
    p.restore();
    texteFond(p, QPointF(200, 272), legende, kCote, false, Qt::AlignHCenter);
}

// ═════════════════════════════════════════════════════════════
//  FRAISAGE DE FILET (cycles 262 / 267) — 24/12/2026
//  Clés : fil_cotes, fil_mode_0/1/2, fil_sens_0/1, fil_entree,
//  fil_gauche, fil_chanfrein ; suffixe « _ext » = filetage extérieur
// ═════════════════════════════════════════════════════════════
void HelpAnimWidget::sceneFiletage(QPainter &p, double t, const QString &key)
{
    const bool ext = key.endsWith("_ext");
    const QString k = ext ? key.left(key.size() - 4) : key;
    const double cx = 200, yTop = 95, yBas = 215, yPied = 250;   // yBas = fond du filet
    const double rN = 52, hf = 7, pas = 15;                     // rayon nominal, hauteur de filet, pas (px)

    // Profil en dents de scie d'un flanc : x(y) entre rN-hf et rN
    auto flanc = [&](double y) {
        const double u = std::fmod(y - yTop + 1000 * pas, pas) / pas;   // 0..1
        return rN - hf * (u < 0.5 ? u * 2 : (1 - u) * 2);
    };
    // Coupe : pièce avec trou taraudé (intérieur) ou tenon fileté (extérieur)
    auto coupe = [&]() {
        QPainterPath m;
        if (!ext) {
            m.addRect(QRectF(40, yTop, 320, yPied - yTop));
            QPainterPath trou;
            trou.moveTo(cx - rN, yTop - 1);
            for (double y = yTop; y <= yBas; y += 1) trou.lineTo(cx - flanc(y), y);
            trou.lineTo(cx - rN + hf, yBas + 14);
            trou.lineTo(cx + rN - hf, yBas + 14);
            for (double y = yBas; y >= yTop; y -= 1) trou.lineTo(cx + flanc(y), y);
            trou.lineTo(cx + rN, yTop - 1);
            trou.closeSubpath();
            m = m.subtracted(trou);
        } else {
            m.addRect(QRectF(40, yBas, 320, yPied - yBas));
            QPainterPath t2;
            t2.moveTo(cx - rN, yTop);
            t2.lineTo(cx + rN, yTop);
            for (double y = yTop; y <= yBas; y += 1) t2.lineTo(cx + flanc(y), y);
            for (double y = yBas; y >= yTop; y -= 1) t2.lineTo(cx - flanc(y), y);
            t2.closeSubpath();
            m = m.united(t2);
        }
        drawMatierePath(p, m);
    };
    // Fraise à fileter vue de côté : col + n dents, pointe (filet du bas) à y
    auto fraise = [&](double x, double y, int n, double rT) {
        p.save();
        p.setPen(QPen(QColor(0x60, 0x60, 0x60), 1.0)); p.setBrush(kQueue);
        p.drawRect(QRectF(x - rT * 0.45, y - n * pas - 90, rT * 0.9, 90));
        QPainterPath d;
        const double y0 = y - n * pas;
        d.moveTo(x - rT * 0.55, y0);
        d.lineTo(x + rT * 0.55, y0);
        for (int i = 0; i < n; ++i) { d.lineTo(x + rT, y0 + pas * (i + 0.5)); d.lineTo(x + rT * 0.55, y0 + pas * (i + 1)); }
        d.lineTo(x - rT * 0.55, y);
        for (int i = n - 1; i >= 0; --i) { d.lineTo(x - rT, y0 + pas * (i + 0.5)); d.lineTo(x - rT * 0.55, y0 + pas * i); }
        d.closeSubpath();
        p.setPen(QPen(kOutilB, 1.2)); p.setBrush(kOutil);
        p.drawPath(d);
        p.restore();
    };
    auto legende = [&](const QString &txt) { texteFond(p, QPointF(200, 268), txt, kCote, false, Qt::AlignHCenter); };

    if (k == "fil_cotes") {
        drawTitre(p, ext ? QString::fromUtf8("Filet extérieur : Ø, profondeur, pas")
                         : QString::fromUtf8("Filet intérieur : Ø, profondeur, pas"));
        coupe();
        const int act = qBound(0, int(std::fmod(t, 1.0) * 3), 2);
        const double yD = yTop - 18;
        drawCote(p, QPointF(cx - rN, yD), QPointF(cx + rN, yD), QString::fromUtf8("Ø nominal"), act == 0, false);
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(QPointF(cx - rN, yD + 4), QPointF(cx - rN, yTop)); p.drawLine(QPointF(cx + rN, yD + 4), QPointF(cx + rN, yTop));
        drawCote(p, QPointF(cx + rN + 70, yTop), QPointF(cx + rN + 70, yBas), QString::fromUtf8("profondeur"), act == 1);
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(QPointF(cx + rN, yBas), QPointF(cx + rN + 76, yBas));
        const double yp = yTop + pas * 3.5;
        const double xp = ext ? cx - rN - 22 : cx - rN - 22;
        drawCote(p, QPointF(xp, yp), QPointF(xp, yp + pas), QString::fromUtf8("pas"), act == 2, false);
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(QPointF(xp, yp), QPointF(cx - rN, yp)); p.drawLine(QPointF(xp, yp + pas), QPointF(cx - rN, yp + pas));
        legende(ext ? QString::fromUtf8("Ø nominal = Ø extérieur de la vis (M10 → 10)")
                    : QString::fromUtf8("Ø nominal = Ø de la vis (M10 → 10), pas le Ø de perçage"));
        return;
    }
    if (k == "fil_nb") {
        // Nombre de filets de la fraise : on compte les dents sur sa hauteur
        static const int valeurs[3] = {1, 3, 8};
        const int iv = qBound(0, int(std::fmod(t, 1.0) * 3), 2);
        const int n = valeurs[iv];
        drawTitre(p, QString::fromUtf8("Filets de la fraise"));
        coupe();
        const double rT = 22;
        const double xT = ext ? cx + rN + rT - hf : cx;
        fraise(xT, yBas, n, rT);
        // numéros des filets
        for (int i = 0; i < n; ++i) {
            const double y = yBas - pas * (i + 0.5);
            texteFond(p, QPointF(xT + rT + (ext ? 8 : 70), y), QString::number(i + 1), kActif, true);
        }
        texteFond(p, QPointF(ext ? 60 : 330, yTop - 30), QString::fromUtf8("= %1").arg(n), kRapide, true, Qt::AlignHCenter);
        legende(n == 1 ? QString::fromUtf8("1 : la fraise fait l'hélice sur toute la profondeur")
              : n == 8 ? QString::fromUtf8("Fraise aussi longue que le filetage : un seul tour")
                       : QString::fromUtf8("Un tour, la fraise remonte de (filets × pas), un tour…"));
        return;
    }
    if (k.startsWith("fil_mode_")) {
        const int m = qBound(0, k.mid(9, 1).toInt(), 2);
        drawTitre(p, m == 0 ? QString::fromUtf8("Fraise multi-filets longue : un seul tour")
                   : m == 1 ? QString::fromUtf8("Fraise à 1 filet : hélice sur toute la profondeur")
                            : QString::fromUtf8("Fraise multi-filets courte : tours décalés"));
        coupe();
        const int nDents = m == 1 ? 1 : m == 0 ? 8 : 3;
        const double rT = 22;
        const double prof = yBas - yTop;                         // 8 pas
        // trajectoire vue de côté : sinus (projection du tour) qui monte
        const double rTraj = ext ? rN + rT - hf : rN - rT + hf * 0.2;
        int nT; QVector<double> debuts;                          // y pointe au début de chaque tour
        if (m == 1) { nT = int(prof / pas); debuts << yBas; }
        else if (m == 0) { nT = 1; debuts << yBas; }
        else { nT = 1; for (double y = yBas; y > yTop - 1; y -= nDents * pas) debuts << y; }
        const double u = std::fmod(t, 1.0);
        const int nb = debuts.size();
        const int iT = qBound(0, int(u * nb), nb - 1);
        const double v = u * nb - iT;                            // avance dans ce tour
        const double ang = v * nT * 2 * M_PI;
        const double x = cx + rTraj * std::cos(ang);
        const double y = debuts[iT] - v * nT * pas;
        // traces
        p.save(); p.setPen(QPen(kAvance, 1.3));
        for (int i = 0; i <= iT; ++i) {
            QPainterPath tr;
            const double vv = (i < iT) ? 1.0 : v;
            const int N = std::max(2, int(60 * nT * vv));
            for (int s = 0; s <= N; ++s) {
                const double w = vv * s / N;
                const QPointF q(cx + rTraj * std::cos(w * nT * 2 * M_PI), debuts[i] - w * nT * pas);
                if (s == 0) tr.moveTo(q); else tr.lineTo(q);
            }
            p.drawPath(tr);
        }
        p.restore();
        if (ext && std::sin(ang) > 0) {                          // fraise derrière le tenon : le tenon la cache
            fraise(x, y, nDents, rT);
            coupe();
        } else fraise(x, y, nDents, rT);
        legende(m == 1 ? QString::fromUtf8("La fraise monte d'un pas à chaque tour, sans s'arrêter")
              : m == 0 ? QString::fromUtf8("Toutes les dents coupent ensemble : un tour suffit")
                       : QString::fromUtf8("Un tour, on monte du nombre de filets de la fraise, un tour…"));
        return;
    }
    if (k.startsWith("fil_sens_") || k == "fil_entree") {
        // Vue de dessus
        const QPointF c(140, 150);
        const double R = ext ? 70 : 80, rT = ext ? 16 : 18;
        if (!ext) {
            drawMatiere(p, QRectF(30, 40, 230, 220));
            p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
            p.drawEllipse(c, R, R);
        } else {
            p.save(); p.setPen(QPen(kBord, 1.2)); p.setBrush(kFace);
            p.drawRect(QRectF(30, 40, 240, 220)); p.restore();
            QPainterPath tn; tn.addEllipse(c, R, R);
            drawMatierePath(p, tn);
        }
        const double rTraj = ext ? R + rT : R - rT;
        const bool avalant = k == "fil_entree" || k.endsWith("_0");
        const bool g3 = ext ? !avalant : avalant;                 // G3 = sens trigo (anti-horaire)
        const double sg = g3 ? 1.0 : -1.0;                        // + = anti-horaire à l'écran
        // chemin : entrée en demi-cercle, un tour, sortie
        QPainterPath ch;
        const QPointF P(c.x() + rTraj, c.y());
        if (!ext) {
            ch.moveTo(c);
            const QRectF ra(c.x(), c.y() - rTraj / 2, rTraj, rTraj);
            ch.arcTo(ra, 180, sg * 180);
        } else {
            const double ra = 22;
            ch.moveTo(QPointF(P.x() + 2 * ra, c.y()));
            ch.arcTo(QRectF(P.x(), c.y() - ra, 2 * ra, 2 * ra), 0, -sg * 180);
        }
        ch.arcTo(QRectF(c.x() - rTraj, c.y() - rTraj, 2 * rTraj, 2 * rTraj), 0, sg * 360);
        if (!ext) ch.arcTo(QRectF(c.x(), c.y() - rTraj / 2, rTraj, rTraj), 0, sg * 180);
        else      { const double ra = 22; ch.arcTo(QRectF(P.x(), c.y() - ra, 2 * ra, 2 * ra), 180, -sg * 180); }
        const double u = seg(t, 0.03, 0.95);
        p.setPen(QPen(kAvance, 1.6)); p.setBrush(Qt::NoBrush);
        p.drawPath(cheminPartiel(ch, u, 240));
        drawOutilDessus(p, ch.pointAtPercent(qBound(0.0, u, 1.0)), rT, t * 3600);
        p.setPen(QPen(kCote, 1)); p.drawLine(c + QPointF(-6, 0), c + QPointF(6, 0)); p.drawLine(c + QPointF(0, -6), c + QPointF(0, 6));
        // texte à droite
        const bool monte = g3;                                    // pas à droite
        if (k == "fil_entree") {
            drawTitre(p, QString::fromUtf8("Entrée et sortie en demi-cercle"));
            texteFond(p, QPointF(285, 110), ext ? QString::fromUtf8("Départ dehors,") : QString::fromUtf8("Départ au centre,"), kCote, false);
            texteFond(p, QPointF(285, 128), QString::fromUtf8("arrivée en douceur"), kCote, false);
            texteFond(p, QPointF(285, 146), QString::fromUtf8("sur le filet"), kCote, false);
            texteFond(p, QPointF(285, 176), QString::fromUtf8("Avance d'entrée :"), kActif, true);
            texteFond(p, QPointF(285, 194), QString::fromUtf8("vide = avance"), kActif, false);
            texteFond(p, QPointF(285, 210), QString::fromUtf8("de fraisage"), kActif, false);
            legende(QString::fromUtf8("La sortie refait un demi-cercle avant de remonter"));
        } else {
            drawTitre(p, avalant ? QString::fromUtf8("En avalant") : QString::fromUtf8("En opposition"));
            texteFond(p, QPointF(290, 110), g3 ? "G3" : "G2", kActif, true);
            texteFond(p, QPointF(290, 130), g3 ? QString::fromUtf8("sens trigo") : QString::fromUtf8("sens horaire"), kCote, false);
            const QPointF a(330, monte ? 200 : 160), b(330, monte ? 160 : 200);
            drawFleche(p, a, b, kRapide);
            texteFond(p, QPointF(345, 180), monte ? QString::fromUtf8("monte") : QString::fromUtf8("descend"), kRapide, true);
            legende(monte ? QString::fromUtf8("Pas à droite : la fraise part du fond et remonte")
                          : QString::fromUtf8("Pas à droite : la fraise part du haut et descend au fond"));
        }
        return;
    }
    if (k == "fil_gauche") {
        drawTitre(p, QString::fromUtf8("Pas à droite / pas à gauche"));
        auto vis = [&](double x, bool gauche, bool actif) {
            p.save();
            p.setPen(QPen(actif ? kActif : kBord, actif ? 2 : 1.2)); p.setBrush(kFace);
            p.drawRect(QRectF(x - 30, 70, 60, 150));
            p.setClipRect(QRectF(x - 30, 70, 60, 150));
            p.setPen(QPen(kBord, 1.4));
            for (double y = 60; y < 240; y += 14)
                p.drawLine(QPointF(x - 30, gauche ? y : y + 8), QPointF(x + 30, gauche ? y + 8 : y));   // à droite : « / »
            p.restore();
            texteFond(p, QPointF(x, 236), gauche ? QString::fromUtf8("à gauche") : QString::fromUtf8("à droite"),
                      actif ? kActif : kCote, actif, Qt::AlignHCenter);
        };
        const bool g = std::fmod(t, 1.0) >= 0.5;
        vis(130, false, !g);
        vis(270, true, g);
        legende(QString::fromUtf8("À gauche : la fraise monte au lieu de descendre"));
        return;
    }
    if (k == "fil_chanfrein") {
        drawTitre(p, QString::fromUtf8("Chanfrein en tête (filet extérieur)"));
        // tenon avec chanfrein en haut
        QPainterPath tn;
        const double ch = 22;
        tn.moveTo(cx - rN + ch, yTop); tn.lineTo(cx + rN - ch, yTop); tn.lineTo(cx + rN, yTop + ch);
        tn.lineTo(cx + rN, yBas); tn.lineTo(360, yBas); tn.lineTo(360, yPied); tn.lineTo(40, yPied); tn.lineTo(40, yBas);
        tn.lineTo(cx - rN, yBas); tn.lineTo(cx - rN, yTop + ch); tn.closeSubpath();
        drawMatierePath(p, tn);
        // fraise avec arête de chanfrein, pointe à yTop + ch
        // fraise : arête à 45° posée sur le chanfrein du tenon, arrive de la droite
        const double dx = 30 - 30 * seg(std::fmod(t, 1.0), 0.05, 0.35);
        const double xa = cx + rN - ch + dx;                       // haut de l'arête
        p.save(); p.setPen(QPen(QColor(0x60, 0x60, 0x60), 1.0)); p.setBrush(kQueue);
        p.drawRect(QRectF(xa + ch, yTop - 90, 34, 70)); p.restore();
        p.save(); p.setPen(QPen(kOutilB, 1.2)); p.setBrush(kOutil);
        QPolygonF f; f << QPointF(xa, yTop) << QPointF(xa + ch, yTop + ch) << QPointF(xa + ch + 44, yTop + ch)
                       << QPointF(xa + ch + 44, yTop - 20) << QPointF(xa, yTop - 20);
        p.drawPolygon(f); p.restore();
        const bool a1 = std::fmod(t, 1.0) < 0.6;
        drawCote(p, QPointF(cx + rN + 110, yTop), QPointF(cx + rN + 110, yTop + ch), QString::fromUtf8("profondeur"), a1);
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(QPointF(cx + rN - 4, yTop), QPointF(cx + rN + 116, yTop));
        drawCote(p, QPointF(cx + rN, yTop - 40), QPointF(cx + rN - ch, yTop - 40), QString::fromUtf8("décalage"), !a1, false);
        p.setPen(QPen(kCote, 0.8, Qt::DashLine));
        p.drawLine(QPointF(cx + rN, yTop - 44), QPointF(cx + rN, yBas)); p.drawLine(QPointF(cx + rN - ch, yTop - 44), QPointF(cx + rN - ch, yTop));
        legende(QString::fromUtf8("Un tour à cette profondeur, la fraise rentrée du décalage vers la pièce"));
        return;
    }
}
