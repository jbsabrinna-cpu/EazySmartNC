#include "softkeyfleches.h"
#include <QApplication>
#include <QToolButton>
#include <QIconEngine>
#include <QPainter>
#include <QPointer>
#include <QPainterPath>

namespace {

// Dessin (pour « > ») : cadre de la barre, une page à bord gauche épais,
// une page simple, puis un triangle vers la droite. « < » = miroir.
class FlecheEngine : public QIconEngine
{
public:
    FlecheEngine(bool droite, QWidget *w) : m_droite(droite), m_w(w) {}
    QIconEngine *clone() const override { return new FlecheEngine(m_droite, m_w); }

    void paint(QPainter *p, const QRect &r, QIcon::Mode mode, QIcon::State) override
    {
        QColor c = m_w ? m_w->palette().color(QPalette::ButtonText) : QColor(40, 40, 40);
        if (mode == QIcon::Disabled) c.setAlpha(90);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        // zone utile 2:1 centrée
        double w = r.width(), h = r.height();
        if (w > 2.0 * h) w = 2.0 * h; else h = w / 2.0;
        const QRectF z(r.x() + (r.width() - w) / 2, r.y() + (r.height() - h) / 2, w, h);
        if (!m_droite) {                         // miroir horizontal
            p->translate(z.center().x(), 0); p->scale(-1, 1); p->translate(-z.center().x(), 0);
        }
        const double lw = qMax(1.0, h / 18.0);
        QPen pen(c, lw); pen.setJoinStyle(Qt::MiterJoin);
        p->setPen(pen); p->setBrush(Qt::NoBrush);
        p->drawRect(z.adjusted(lw/2, lw/2, -lw/2, -lw/2));          // la barre

        const double m  = h * 0.2;                                    // marge haut/bas
        const double bw = w * 0.24, gap = w * 0.06, x0 = z.x() + w * 0.08;
        const double y0 = z.y() + m, bh = h - 2 * m;
        // page 1 : bord gauche épais (page courante)
        p->drawRect(QRectF(x0, y0, bw, bh));
        p->fillRect(QRectF(x0, y0, bw * 0.18, bh), c);
        // page 2
        p->drawRect(QRectF(x0 + bw + gap, y0, bw, bh));
        // flèche
        const double xa = x0 + 2 * (bw + gap);
        QPainterPath tri;
        tri.moveTo(xa, y0); tri.lineTo(xa + bw * 0.85, y0 + bh / 2); tri.lineTo(xa, y0 + bh); tri.closeSubpath();
        p->fillPath(tri, c);
        p->restore();
    }

    QPixmap pixmap(const QSize &s, QIcon::Mode mode, QIcon::State st) override
    {
        QPixmap pm(s); pm.fill(Qt::transparent);
        QPainter p(&pm); paint(&p, QRect(QPoint(0, 0), s), mode, st);
        return pm;
    }

private:
    bool m_droite;
    QPointer<QWidget> m_w;
};

void appliquer(QToolButton *b)
{
    const QString t = b->text().trimmed();
    const bool g = (t == "<"), d = (t == ">");
    if (!g && !d) return;
    if (b->property("eazyFleche").toBool()) return;
    b->setProperty("eazyFleche", true);
    b->setToolTip(d ? QString::fromUtf8("Barre de softkeys suivante")
                    : QString::fromUtf8("Barre de softkeys précédente / retour"));
    b->setText(QString());
    b->setIcon(QIcon(new FlecheEngine(d, b)));
    b->setToolButtonStyle(Qt::ToolButtonIconOnly);
    b->setStyleSheet(
        "QToolButton{border:none;border-radius:0px;background:transparent;}"
        "QToolButton:hover{background:rgba(166,206,57,0.22);border-radius:4px;}"
        "QToolButton:pressed{background:rgba(166,206,57,0.45);border-radius:4px;}");
    const int h = qMax(18, int((b->height() > 30 ? b->height() : 60) * 0.42));
    b->setIconSize(QSize(2 * h, h));
}

class Filtre : public QObject
{
protected:
    bool eventFilter(QObject *o, QEvent *e) override
    {
        if (e->type() == QEvent::Show || e->type() == QEvent::Resize)
            if (auto *b = qobject_cast<QToolButton *>(o)) {
                if (b->property("eazyFleche").toBool()) {
                    if (e->type() == QEvent::Resize) {
                        const int h = qMax(18, int(b->height() * 0.42));
                        b->setIconSize(QSize(2 * h, h));
                    }
                } else appliquer(b);
            }
        return false;
    }
};

} // namespace

void installerIconesFleches(QApplication &app)
{
    app.installEventFilter(new Filtre);
}
