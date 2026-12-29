#pragma execution_character_set("utf-8")
#include "elementspage.h"
#include <QPainter>
#include <QPainterPath>
#include <QFontMetricsF>
#include <QResizeEvent>
#include <QStringList>

QHash<QString, QString> lireOptions(const QString &s)
{
    QHash<QString, QString> o;
    for (const QString &p : s.split(';', Qt::SkipEmptyParts)) {
        const int i = p.indexOf('=');
        if (i > 0) o.insert(p.left(i).trimmed(), p.mid(i + 1));
    }
    return o;
}

QString ecrireOptions(const QHash<QString, QString> &o)
{
    QStringList l;
    for (auto it = o.begin(); it != o.end(); ++it)
        if (!it.value().isEmpty()) l << it.key() + "=" + QString(it.value()).remove(';');
    l.sort();
    return l.join(';');
}

// Plus grande police (pixels) qui fait tenir le texte dans la largeur, plafonnée par la hauteur
static int policeAuto(const QFont &base, const QString &t, double largeur, double hauteur, double rapportH)
{
    QFont f = base;
    int px = qMax(8, int(hauteur * rapportH));
    f.setPixelSize(px);
    while (px > 8 && QFontMetricsF(f).horizontalAdvance(t) > largeur) { px -= 1; f.setPixelSize(px); }
    return px;
}

static void dessinerFond(QPainter &p, const QRectF &r, const QString &fond, const QString &cadre, double rayon = 6)
{
    if (fond.isEmpty() && cadre.isEmpty()) return;
    p.setBrush(fond.isEmpty() ? QBrush(Qt::NoBrush) : QBrush(QColor(fond)));
    p.setPen(cadre.isEmpty() ? QPen(Qt::NoPen) : QPen(QColor(cadre), 1.2));
    p.drawRoundedRect(r.adjusted(0.6, 0.6, -0.6, -0.6), rayon, rayon);
}

// ═══════════════════════════════════════════════════════════════
TexteElt::TexteElt(Genre g, QWidget *parent) : QWidget(parent), m_genre(g)
{
    m_gras = (g != Valeur);
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
    setStyleSheet("background:transparent;");
}

void TexteElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    m_cadre = cadre; m_fond = fond; m_texte = texte;
    update();
}

void TexteElt::setOptionsElt(const QHash<QString, QString> &o)
{
    m_police = o.value("police").toInt();
    const QString a = o.value("align");
    m_align = a == "c" ? Qt::AlignHCenter : a == "d" ? Qt::AlignRight : Qt::AlignLeft;
    if (o.contains("gras")) m_gras = o.value("gras") == "1";
    if (o.contains("texte")) m_g = trf(o.value("texte"));   // étiquettes : OUTIL, PROGRAMME, SOMMAIRE…
    update();
}

void TexteElt::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    dessinerFond(p, rect(), m_fondF.isEmpty() ? m_fond : m_fondF, m_fondF.isEmpty() ? m_cadre : m_fondF, 4);
    const QString defaut = m_genre == Titre ? "#6B746B" : m_genre == Message ? "#B07000" : "#1E241E";
    p.setPen(QColor(!m_texteF.isEmpty() ? m_texteF : m_texte.isEmpty() ? defaut : m_texte));
    QFont f = font();
    f.setBold(m_gras || m_genre != Valeur);
    if (m_genre == Titre) f.setLetterSpacing(QFont::AbsoluteSpacing, 1.5);
    QRectF r = QRectF(rect()).adjusted(4, 0, -4, 0);
    if (!m_icone.isNull()) {
        const double s = qMin(r.height() * 0.9, 34.0);
        p.setRenderHint(QPainter::SmoothPixmapTransform);
        p.drawPixmap(QRectF(r.left(), r.center().y() - s / 2, s, s), m_icone, QRectF(m_icone.rect()));
        r.adjust(s + 8, 0, 0, 0);
    }
    const QString tout = m_d.isEmpty() ? m_g : m_g + "    " + m_d;
    const int px = m_police > 0 ? m_police : policeAuto(f, tout, r.width(), r.height(), m_genre == Titre ? 0.62 : 0.68);
    f.setPixelSize(px);
    p.setFont(f);
    const QFontMetricsF fm(f);
    if (m_d.isEmpty()) {
        p.drawText(r, m_align | Qt::AlignVCenter, fm.elidedText(m_g, Qt::ElideRight, r.width()));
    } else {
        p.drawText(r, Qt::AlignRight | Qt::AlignVCenter, m_d);
        const double ld = fm.horizontalAdvance(m_d) + 8;
        p.drawText(r.adjusted(0, 0, -ld, 0), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(m_g, Qt::ElideRight, r.width() - ld));
    }
}

// ═══════════════════════════════════════════════════════════════
DroAxeElt::DroAxeElt(int axe, QWidget *parent) : QWidget(parent), m_axe(axe)
{
    setAutoFillBackground(false);
    setStyleSheet("background:transparent;");
}

void DroAxeElt::setValeurs(const double v[3][3], int modeBascule)
{
    const int m = m_mode == "machine" ? 0 : m_mode == "piece" ? 1 : m_mode == "reste" ? 2 : modeBascule;
    const double val = v[qBound(0, m, 2)][m_axe];
    if (val != m_val) { m_val = val; update(); }
}

void DroAxeElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    m_cadre = cadre; m_fond = fond; m_texte = texte;
    update();
}

void DroAxeElt::setOptionsElt(const QHash<QString, QString> &o)
{
    m_mode = o.value("mode", "bascule");
    m_manuel = o.value("style") == "manuel";
    m_police = o.value("police").toInt();
    update();
}

void DroAxeElt::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::TextAntialiasing);
    static const char *noms[3] = {"X", "Y", "Z"};
    static const char *coul[3] = {"#C82020", "#1D8A2A", "#2050C8"};
    const QString val = QString::asprintf("%+.3f", m_val);
    QFont f("Consolas"); f.setStyleHint(QFont::Monospace); f.setBold(true);
    QRectF r = QRectF(rect()).adjusted(1, 1, -1, -1);
    if (m_manuel) {
        // comme les gros DRO du Mode manuel : cadre bleu ciel, bloc d'axe bleu
        p.setPen(QPen(QColor(m_cadre.isEmpty() ? "#3E6E9E" : m_cadre), 2));
        p.setBrush(QColor(m_fond.isEmpty() ? "#E3EEFA" : m_fond));
        p.drawRoundedRect(r, 7, 7);
        const double lb = qMin(92.0, r.width() * 0.22);
        QPainterPath bloc; bloc.addRoundedRect(QRectF(r.left(), r.top(), lb + 7, r.height()), 7, 7);
        QPainterPath coupe; coupe.addRect(QRectF(r.left() + lb, r.top(), 7, r.height()));
        p.setPen(Qt::NoPen); p.setBrush(QColor("#2F5C8A"));
        p.drawPath(bloc.subtracted(coupe));
        f.setPixelSize(int(qMax(10.0, qMin(r.height() * 0.55, lb * 0.6))));
        p.setFont(f); p.setPen(Qt::white);
        p.drawText(QRectF(r.left(), r.top(), lb, r.height()), Qt::AlignCenter, noms[m_axe]);
        const QRectF rv(r.left() + lb + 6, r.top(), r.width() - lb - 16, r.height());
        f.setPixelSize(m_police > 0 ? m_police : policeAuto(f, val, rv.width(), rv.height(), 0.62));
        p.setFont(f); p.setPen(QColor(m_texte.isEmpty() ? "#13263A" : m_texte));
        p.drawText(rv, Qt::AlignRight | Qt::AlignVCenter, val);
        return;
    }
    // style de la page Exécution : lettre de couleur, chiffres noirs
    dessinerFond(p, r, m_fond, m_cadre, 4);
    r.adjust(4, 0, -4, 0);
    const int px = m_police > 0 ? m_police : policeAuto(f, QString(noms[m_axe]) + " " + val, r.width(), r.height(), 0.8);
    f.setPixelSize(px);
    p.setFont(f);
    p.setPen(QColor(coul[m_axe]));
    p.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, noms[m_axe]);
    p.setPen(QColor(m_texte.isEmpty() ? "#1E241E" : m_texte));
    p.drawText(r, Qt::AlignRight | Qt::AlignVCenter, val);
}

// ═══════════════════════════════════════════════════════════════
BoutonPupitreElt::BoutonPupitreElt(const QString &icone, const QString &texte, const QString &couleur, const QString &bord, QWidget *parent)
    : QPushButton(icone.isEmpty() ? texte : icone + "\n" + texte, parent), m_couleur(couleur), m_bord(bord)
{
    setFocusPolicy(Qt::NoFocus);
    majStyle();
}

void BoutonPupitreElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    m_cadre = cadre; m_fond = fond; m_texte = texte;
    majStyle();
}

void BoutonPupitreElt::setOptionsElt(const QHash<QString, QString> &o)
{
    m_police = o.value("police").toInt();
    majStyle();
}

void BoutonPupitreElt::resizeEvent(QResizeEvent *e)
{
    QPushButton::resizeEvent(e);
    if (m_police <= 0) majStyle();
}

void BoutonPupitreElt::majStyle()
{
    const int lignes = text().count('\n') + 1;
    const int px = m_police > 0 ? m_police : qBound(9, int(qMin(height() / (lignes * 1.9), width() / 7.0)), 40);
    setStyleSheet(QString(
        "QPushButton{background:%1;border:2px solid %2;border-radius:6px;color:%3;font-weight:bold;font-size:%4px;}"
        "QPushButton:pressed{background:#EEF6DC;}")
        .arg(m_fond.isEmpty() ? "#FFFFFF" : m_fond, m_cadre.isEmpty() ? m_bord : m_cadre,
             m_texte.isEmpty() ? m_couleur : m_texte).arg(px));
}

// ═══════════════════════════════════════════════════════════════
void CadreElt::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    dessinerFond(p, rect(), m_fond.isEmpty() ? "#F7F8F7" : m_fond, m_cadre.isEmpty() ? "#A6CE39" : m_cadre, 6);
}

// ═══════════════════════════════════════════════════════════════
BarreElt::BarreElt(QWidget *parent) : QProgressBar(parent)
{
    setTextVisible(false);
    majStyle();
}

void BarreElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    Q_UNUSED(cadre);
    m_fond = fond; m_texte = texte;
    majStyle();
}

void BarreElt::majStyle()
{
    setStyleSheet(QString("QProgressBar{background:%1;border:none;border-radius:3px;}"
                          "QProgressBar::chunk{background:%2;border-radius:3px;}")
                  .arg(m_fond.isEmpty() ? "#DDE1DD" : m_fond, m_texte.isEmpty() ? "#A6CE39" : m_texte));
}

// ═══════════════════════════════════════════════════════════════
#include <QSvgRenderer>
#include <QPixmap>
#include <QTimer>
#include <QPointer>
#include "disposition.h"

ImageElt::ImageElt(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAutoFillBackground(false);
    setStyleSheet("background:transparent;");
}

void ImageElt::setCouleursElt(const QString &cadre, const QString &fond, const QString &texte)
{
    Q_UNUSED(texte);
    m_cadre = cadre; m_fond = fond;
    update();
}

void ImageElt::setOptionsElt(const QHash<QString, QString> &o)
{
    m_chemin = o.value("chemin");
    update();
}

void ImageElt::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!m_fond.isEmpty() || !m_cadre.isEmpty()) dessinerFond(p, rect(), m_fond, m_cadre, 4);
    const QRectF zone = QRectF(rect()).adjusted(2, 2, -2, -2);
    if (m_chemin.endsWith(".svg", Qt::CaseInsensitive)) {
        QSvgRenderer r(m_chemin);
        if (r.isValid()) {
            QSizeF s = r.defaultSize();
            if (s.isEmpty()) s = zone.size();
            s.scale(zone.size(), Qt::KeepAspectRatio);
            r.render(&p, QRectF(zone.center() - QPointF(s.width() / 2, s.height() / 2), s));
            return;
        }
    } else if (!m_chemin.isEmpty()) {
        const QPixmap px(m_chemin);
        if (!px.isNull()) {
            const QPixmap e = px.scaled(zone.size().toSize(), Qt::KeepAspectRatio, Qt::SmoothTransformation);
            p.drawPixmap(QPointF(zone.center().x() - e.width() / 2.0, zone.center().y() - e.height() / 2.0), e);
            return;
        }
    }
    p.setPen(QColor("#8C9AA7"));
    p.drawText(rect(), Qt::AlignCenter, QString::fromUtf8("image"));
}

std::function<int(int)> MotPlcElt::lecteur;

namespace {
// un seul minuteur pour tous les mots PLC affichés (3 fois par seconde)
QList<QPointer<QWidget>> &motsPlc()
{
    static QList<QPointer<QWidget>> l;
    return l;
}
void lancerMinuteurMots()
{
    static QTimer *t = nullptr;
    if (t) return;
    t = new QTimer;
    QObject::connect(t, &QTimer::timeout, [] {
        for (const QPointer<QWidget> &w : std::as_const(motsPlc()))
            if (w && w->isVisible()) static_cast<MotPlcElt *>(w.data())->maj();
    });
    t->start(300);
}
}

MotPlcElt::MotPlcElt(QWidget *parent) : TexteElt(TexteElt::Valeur, parent)
{
    motsPlc() << this;
    lancerMinuteurMots();
}

MotPlcElt::~MotPlcElt()
{
    motsPlc().removeAll(QPointer<QWidget>(this));
}

void MotPlcElt::setOptionsElt(const QHash<QString, QString> &o)
{
    m_mot = o.value("mot", "-1").toInt();
    m_pct = o.value("pct") == "1";
    QHash<QString, QString> o2 = o;
    if (!o2.contains("align")) o2.insert("align", "c");
    if (!o2.contains("gras")) o2.insert("gras", "1");
    o2.remove("texte");
    TexteElt::setOptionsElt(o2);
    maj();
}

void MotPlcElt::maj()
{
    const int v = (lecteur && m_mot >= 0) ? lecteur(m_mot) : -1;
    if (v < 0) { setText(m_pct ? "---%" : "---"); return; }
    setText(m_pct ? QString("%1%").arg(v) : QString::number(v));
}

QWidget *creerElementCommun(const QString &id)
{
    const QString b = Disposition::base(id);
    if (b == "etiquette") return new TexteElt(TexteElt::Titre);
    if (b == "cadre") return new CadreElt;
    if (b == "image") return new ImageElt;
    if (b == "mot") return new MotPlcElt;
    return nullptr;
}
