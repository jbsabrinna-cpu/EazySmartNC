#pragma once
#pragma execution_character_set("utf-8")
// ═══════════════════════════════════════════════════════════════
//  insertnceditor.h — bloc « Insertion .nc »
//
//  Insère tel quel un programme .nc venu d'ailleurs (Fusion, autre FAO,
//  programme fait main) à sa place dans la gamme. Les blocs placés après
//  en tiennent compte (matière restante, reprise, poches).
//  Option : convertir les « faux rapides » G1 de Fusion perso en G0.
// ═══════════════════════════════════════════════════════════════
#include <QWidget>
#include <QJsonObject>
#include <QStringList>

class QLineEdit;
class QCheckBox;
class QDoubleSpinBox;
class QLabel;

class InsertNcEditor : public QWidget
{
    Q_OBJECT
public:
    explicit InsertNcEditor(QWidget *parent = nullptr);
    void        charger(const QJsonObject &d);
    QJsonObject donnees() const;
    // lignes à insérer (fichier lu, converti si demandé, sans % / O / M30)
    static QStringList lignes(const QJsonObject &d, QString *resume = nullptr, QString *erreur = nullptr);
signals:
    void dataChanged();
private:
    void choisir();
    void majInfo();
    QLineEdit      *m_fichier = nullptr;
    QCheckBox      *m_g1g0 = nullptr;
    QDoubleSpinBox *m_zAir = nullptr;
    QLabel         *m_info = nullptr;
    bool            m_chargement = false;
};
