#pragma once
// ── Nouvelle version (01/01/2027) ─────────────────────────────────────────
// Au démarrage, si le PC a Internet, demande à GitHub la dernière version
// publiée d'EazySmartNC. Si elle est plus récente que celle-ci, un message
// propose de voir les nouveautés. Sans Internet : rien, aucun message.
// Réglage : Configuration → Affichage → « Prévenir des nouvelles versions ».
#include <QString>
class QWidget;

namespace MajVersion {
// Date de CETTE version (doit correspondre à la date du tag GitHub
// « v…-AAAA-MM-JJ »). À changer à chaque nouvelle version.
inline constexpr const char *kDateVersion = "2027-01-01";

bool actif();                 // réglage « prévenir » (oui par défaut)
void setActif(bool on);
void verifier(QWidget *parent);   // lance la demande (asynchrone)
}
