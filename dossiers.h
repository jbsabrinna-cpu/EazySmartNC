#pragma once
#pragma execution_character_set("utf-8")
// Dossier des programmes proposé par défaut : C:\cncm\ncfiles quand CNC12
// est installé, sinon Documents\EazyNC (PC sans CNC12 : programmation au
// bureau, essais). Créé au besoin.
#include "cnc12dossier.h"
#include <QString>
#include <QDir>
#include <QStandardPaths>

inline QString dossierProgrammesDefaut()
{
    static const QString d = []{
        const QString cnc = Cnc12::chemin(QStringLiteral("ncfiles"));
        if (QDir(cnc).exists()) return cnc;
        QString doc = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (doc.isEmpty()) doc = QDir::homePath();
        const QString r = QDir(doc).filePath(QStringLiteral("EazyNC"));
        QDir().mkpath(r);
        return r;
    }();
    return d;
}
