#pragma once
// ═══════════════════════════════════════════════════════════════
//  spinsigne.h — champ de cote qui affiche toujours son signe
//  (+500,00 / -200,00) : positions depuis l'origine machine (martyr).
//  On tape « - » ou « + » devant la valeur, comme sur la commande.
// ═══════════════════════════════════════════════════════════════
#include <QDoubleSpinBox>
#include <QLocale>

class SpinSigne : public QDoubleSpinBox
{
public:
    explicit SpinSigne(QWidget *p = nullptr) : QDoubleSpinBox(p) {}
protected:
    QString textFromValue(double v) const override
    {
        const QString t = QDoubleSpinBox::textFromValue(v);
        return (v > 0.0 && !t.startsWith('+')) ? "+" + t : t;
    }
    double valueFromText(const QString &text) const override
    {
        QString t = text;
        t.remove(prefix()); t.remove(suffix());
        t = t.trimmed();
        if (t.startsWith('+')) t.remove(0, 1);
        return QDoubleSpinBox::valueFromText(t);
    }
    QValidator::State validate(QString &text, int &pos) const override
    {
        QString t = text;
        t.remove(suffix());
        t = t.trimmed();
        if (t.isEmpty() || t == "+" || t == "-") return QValidator::Intermediate;
        if (t.startsWith('+')) { t.remove(0, 1); }
        QString s = t + suffix();
        int p = pos;
        return QDoubleSpinBox::validate(s, p);
    }
};
