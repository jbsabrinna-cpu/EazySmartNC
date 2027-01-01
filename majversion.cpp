#include "majversion.h"
#include "translator.h"
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>
#include <QMessageBox>
#include <QPushButton>
#include <QCheckBox>
#include <QDesktopServices>
#include <QUrl>
#include <QTimer>
#include <QPointer>
#include <QWidget>

namespace {
const char *kApi   = "https://api.github.com/repos/jbsabrinna-cpu/EazySmartNC/releases?per_page=5";
const char *kPage  = "https://github.com/jbsabrinna-cpu/EazySmartNC/releases";
QString dateDuTag(const QString &tag)
{
    const auto m = QRegularExpression("(\\d{4}-\\d{2}-\\d{2})").match(tag);
    return m.hasMatch() ? m.captured(1) : QString();
}
}

bool MajVersion::actif()
{
    return QSettings("EazyNC", "EazyNC").value("maj/prevenir", true).toBool();
}

void MajVersion::setActif(bool on)
{
    QSettings("EazyNC", "EazyNC").setValue("maj/prevenir", on);
}

void MajVersion::verifier(QWidget *parent)
{
    if (!actif()) return;
    auto *nam = new QNetworkAccessManager(parent);
    QNetworkRequest req{QUrl(QString::fromLatin1(kApi))};
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setRawHeader("User-Agent", "EazySmartNC");
    req.setTransferTimeout(8000);          // pas d'Internet : abandon discret
    QNetworkReply *rep = nam->get(req);
    QPointer<QWidget> fen(parent);
    QObject::connect(rep, &QNetworkReply::finished, nam, [rep, nam, fen] {
        rep->deleteLater();
        nam->deleteLater();
        if (rep->error() != QNetworkReply::NoError || !fen) return;
        const QJsonArray arr = QJsonDocument::fromJson(rep->readAll()).array();
        QString tag, nom, date;
        for (const QJsonValue &v : arr) {              // la plus récente d'abord
            const QJsonObject o = v.toObject();
            if (o.value("draft").toBool()) continue;
            const QString d = dateDuTag(o.value("tag_name").toString());
            if (d.isEmpty()) continue;
            if (d > date) { date = d; tag = o.value("tag_name").toString(); nom = o.value("name").toString(); }
        }
        if (date.isEmpty() || date <= QString::fromLatin1(kDateVersion)) return;
        QSettings s("EazyNC", "EazyNC");
        if (s.value("maj/ignoree").toString() == tag) return;   // « ne plus me le dire » pour celle-là

        auto *mb = new QMessageBox(fen);
        mb->setAttribute(Qt::WA_DeleteOnClose);
        mb->setIcon(QMessageBox::Information);
        mb->setWindowTitle("EazySmartNC");
        mb->setText(TRF("Une nouvelle version d'EazySmartNC est disponible."));
        mb->setInformativeText(TRF("Version : %1\nVotre version : %2\n\nLes nouveautés et le téléchargement sont sur la page GitHub.")
                                   .arg(nom.isEmpty() ? tag : nom, QString::fromLatin1(kDateVersion)));
        QPushButton *voir = mb->addButton(TRF("Voir les nouveautés"), QMessageBox::AcceptRole);
        mb->addButton(TRF("Plus tard"), QMessageBox::RejectRole);
        auto *cb = new QCheckBox(TRF("Ne plus me prévenir pour cette version"));
        mb->setCheckBox(cb);
        QObject::connect(mb, &QMessageBox::finished, mb, [mb, voir, cb, tag](int) {
            if (cb->isChecked()) QSettings("EazyNC", "EazyNC").setValue("maj/ignoree", tag);
            if (mb->clickedButton() == voir) QDesktopServices::openUrl(QUrl(QString::fromLatin1(kPage)));
        });
        mb->setModal(false);
        mb->show();
    });
}
