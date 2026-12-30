#pragma execution_character_set("utf-8")
#include "dossiers.h"
#include "tooltabledialog.h"
#include "translator.h"
#include "unites.h"

#include <utility>
#include <QTableView>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QComboBox>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QCheckBox>
#include "donneescoupe.h"
#include <QSplitter>
#include <QFrame>
#include <QScrollArea>
#include <QItemSelectionModel>
#include <QMessageBox>
#include <QFileDialog>
#include <QStyledItemDelegate>
#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPainter>
#include <QPainterPath>
#include <QEvent>
#include <QtMath>
#include <QSettings>
#include <QToolButton>
#include <QButtonGroup>
#include <QRadioButton>
#include "taraudsnormes.h"

// ─────────────────────────────────────────────────────────────
// ─────────────────────────────────────────────────────────────
//  Icône dessinée de chaque type d'outil (vue de profil, queue en haut)
// ─────────────────────────────────────────────────────────────
QPixmap iconeTypeOutil(int type, int h)
{
    const qreal dpr = 2.0;
    QPixmap pm(QSize(h, h) * dpr); pm.setDevicePixelRatio(dpr); pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    const qreal w = h * 0.34, cx = h / 2.0, top = h * 0.06, bas = h * 0.94, mil = h * 0.42;
    const QColor queue(0x9A, 0xA3, 0xAD), corps(0x4A, 0x7F, 0xC1), trait(0x23, 0x3A, 0x5A), helice(0xDC, 0xE8, 0xF6);
    // queue
    p.setPen(QPen(trait, 1)); p.setBrush(queue);
    p.drawRect(QRectF(cx - w / 2, top, w, mil - top));
    // partie coupante
    QPainterPath c;
    const qreal l = cx - w / 2, r = cx + w / 2;
    switch (type) {
    case ToolData::Boule:
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(r, bas - w / 2);
        c.arcTo(QRectF(l, bas - w, w, w), 0, -180); c.closeSubpath(); break;
    case ToolData::Torique: {
        const qreal rb = w * 0.28;
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(r, bas - rb);
        c.quadTo(r, bas, r - rb, bas); c.lineTo(l + rb, bas); c.quadTo(l, bas, l, bas - rb); c.closeSubpath(); break; }
    case ToolData::Conique:
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(cx + w * 0.12, bas); c.lineTo(cx - w * 0.12, bas); c.closeSubpath(); break;
    case ToolData::Foret:
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(r, bas - w * 0.32); c.lineTo(cx, bas); c.lineTo(l, bas - w * 0.32); c.closeSubpath(); break;
    case ToolData::Alesoir:
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(r, bas - w * 0.18); c.lineTo(r - w * 0.18, bas);
        c.lineTo(l + w * 0.18, bas); c.lineTo(l, bas - w * 0.18); c.closeSubpath(); break;
    case ToolData::Taraud:
        c.moveTo(l, mil); c.lineTo(r, mil); c.lineTo(r, bas - w * 0.3); c.lineTo(r - w * 0.22, bas);
        c.lineTo(l + w * 0.22, bas); c.lineTo(l, bas - w * 0.3); c.closeSubpath(); break;
    case ToolData::FraiseFileter: {                  // col fin + tête à filets en dents de scie
        const qreal neck = w * 0.22, root = w * 0.3, y0 = mil + (bas - mil) * 0.32;
        const int n = 4; const qreal pz = (bas - y0) / n;
        c.moveTo(cx - neck, mil); c.lineTo(cx + neck, mil); c.lineTo(cx + neck, y0); c.lineTo(cx + root, y0);
        for (int k = 0; k < n; ++k) { c.lineTo(r, y0 + pz * (k + 0.5)); c.lineTo(cx + root, y0 + pz * (k + 1)); }
        c.lineTo(cx - root, bas);
        for (int k = n - 1; k >= 0; --k) { c.lineTo(l, y0 + pz * (k + 0.5)); c.lineTo(cx - root, y0 + pz * k); }
        c.lineTo(cx - neck, y0);
        c.closeSubpath(); break; }
    case ToolData::Autre:
        c.addRect(QRectF(l, mil, w, bas - mil)); break;
    default:                                         // fraises 2 et 4 tailles : bout plat
        c.addRect(QRectF(l, mil, w, bas - mil)); break;
    }
    p.setBrush(corps); p.drawPath(c);
    // hélices / filets / goujures
    p.save(); p.setClipPath(c);
    if (type == ToolData::Taraud) {
        p.setPen(QPen(helice, h * 0.035));
        for (qreal y = mil + h * 0.05; y < bas; y += h * 0.075) p.drawLine(QPointF(l, y + h * 0.03), QPointF(r, y - h * 0.03));
    } else if (type == ToolData::Alesoir) {
        p.setPen(QPen(helice, h * 0.03));
        for (int k = 1; k <= 3; ++k) { const qreal x = l + w * k / 4.0; p.drawLine(QPointF(x, mil), QPointF(x, bas)); }
    } else if (type != ToolData::Autre && type != ToolData::FraiseFileter) {
        const int n = (type == ToolData::Fraise2T || type == ToolData::Foret) ? 2 : 4;
        p.setPen(QPen(helice, h * (n == 2 ? 0.045 : 0.03)));
        const qreal pas = (bas - mil) / (n == 2 ? 2.2 : 3.2);
        for (qreal y = mil - pas; y < bas + pas; y += pas) p.drawLine(QPointF(l, y + pas * 0.55), QPointF(r, y));
    }
    p.restore();
    if (type == ToolData::Autre) {
        p.setPen(QPen(Qt::white)); QFont f = p.font(); f.setBold(true); f.setPixelSize(int(h * 0.22)); p.setFont(f);
        p.drawText(QRectF(l, mil, w, bas - mil), Qt::AlignCenter, "?");
    }
    return pm;
}

// Logo « tous les outils » : une fraise, un foret, une fraise boule
QPixmap iconeTousOutils(int h)
{
    QPixmap pm(QSize(h, h) * 2); pm.setDevicePixelRatio(2); pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    const int t = qRound(h * 36.0 / 44.0);
    const qreal k = h / 44.0;
    p.drawPixmap(QPointF(-6 * k, 4 * k), iconeTypeOutil(ToolData::Fraise4T, t));
    p.drawPixmap(QPointF(7 * k, 4 * k),  iconeTypeOutil(ToolData::Foret, t));
    p.drawPixmap(QPointF(20 * k, 4 * k), iconeTypeOutil(ToolData::Boule, t));
    return pm;
}

// Logo au-dessus du texte « Tableau outil » (softkeys et boutons)
void poserLogoTableauOutil(QToolButton *b)
{
    if (!b) return;
    b->setIcon(QIcon(iconeTousOutils(64)));
    b->setIconSize(QSize(38, 38));
    b->setText(QString::fromUtf8("Tableau outil"));
    b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
}
void poserLogoTableauOutil(QAbstractButton *b)
{
    if (auto *tb = qobject_cast<QToolButton *>(b)) { poserLogoTableauOutil(tb); return; }
    if (!b) return;
    b->setIcon(QIcon(iconeTousOutils(64)));
    b->setIconSize(QSize(26, 26));
}

// ─────────────────────────────────────────────────────────────
//  Filtre par type d'outil (boutons à icône au-dessus du tableau).
//  Un type choisi : seulement ces outils, du plus petit au plus grand Ø.
//  « Tous » : tous les outils par numéro. Le filtre se fait dans le
//  proxy : la sélection passe toujours par mapToSource.
// ─────────────────────────────────────────────────────────────
namespace {
class ToolSortProxy : public QSortFilterProxyModel
{
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    int typeFiltre = -1;                  // -1 = tous
    void appliquer(int t) { typeFiltre = t; invalidate(); sort(0, Qt::AscendingOrder); }
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override
    {
        if (typeFiltre >= 0) {
            auto *m = static_cast<ToolTableModel *>(sourceModel());
            if (row < 0 || row >= m->rowCount()) return false;
            if (int(m->toolAt(row).toolType) != typeFiltre) return false;
        }
        return QSortFilterProxyModel::filterAcceptsRow(row, parent);
    }
    bool lessThan(const QModelIndex &a, const QModelIndex &b) const override
    {
        auto *m = static_cast<ToolTableModel *>(sourceModel());
        const ToolData &x = m->toolAt(a.row()), &y = m->toolAt(b.row());
        if (typeFiltre >= 0) {            // outils sans diamètre à la fin
            const double rx = x.Routil > 1e-9 ? x.Routil : 1e12, ry = y.Routil > 1e-9 ? y.Routil : 1e12;
            if (std::fabs(rx - ry) > 1e-9) return rx < ry;
        }
        return x.T < y.T;
    }
};
} // namespace

static const QString DIALOG_STYLE = R"(
QDialog { background: #d8dadd; }
QLabel#dlgTitle {
    font-family: 'IBM Plex Mono', monospace;
    font-size: 16px; font-weight: 700;
    color: #1a3a6a; letter-spacing: 3px;
}
QLabel#panelTitle {
    font-family: 'IBM Plex Mono', monospace;
    font-size: 12px; font-weight: 700;
    color: #1a3a6a; letter-spacing: 2px;
    padding: 6px 4px; border-bottom: 2px solid #2b6cd4;
    background: transparent;
}
QSplitter#toolSplitter::handle { background: #c2c6cc; }
QSplitter#toolSplitter::handle:hover { background: #2b6cd4; }
QLabel { color: #1c2024; font-size: 13px; background: transparent; }
QLineEdit#search {
    background: #ffffff; border: 1px solid #9aa0a8;
    border-radius: 5px; color: #102a55;
    font-family: 'IBM Plex Mono', monospace; font-size: 14px;
    padding: 8px 12px; min-height: 36px; min-width: 320px;
}
QLineEdit#search:focus { border: 2px solid #2b6cd4; }
QTableView {
    background: #f4f5f6; alternate-background-color: #e9ebee;
    color: #1c2024; border: 1px solid #a8acb2;
    font-family: 'IBM Plex Mono', monospace; font-size: 14px;
    gridline-color: #c2c6cc;
    selection-background-color: #bcd4f5;
    selection-color: #0a2a5a; outline: none;
}
QTableView::item { padding: 6px 10px; }
QHeaderView::section {
    background: #c4c8ce; color: #2a2e34;
    border: none;
    border-right: 1px solid #aab0b8;
    border-bottom: 1px solid #9aa0a8;
    font-family: 'IBM Plex Mono', monospace;
    font-size: 11px; font-weight: 700;
    letter-spacing: 1px; padding: 8px 10px;
}
QPushButton {
    background: #e4e6e9; border: 1px solid #9aa0a8;
    border-radius: 5px; color: #1c2024;
    font-family: 'IBM Plex Mono', monospace;
    font-size: 13px; font-weight: 700;
    padding: 8px 20px; min-height: 38px;
}
QPushButton:hover { background: #d2d6db; }
QPushButton:pressed { background: #c0c4ca; }
QPushButton#btnSelect {
    background: #d6ecd2; border: 1px solid #3a8f34;
    color: #246c1f; font-size: 14px;
    min-width: 160px; min-height: 44px;
}
QPushButton#btnSelect:hover { background: #c2e2bc; }
QPushButton#btnEdit {
    background: #f4f5f6; border: 1px solid #c89a30;
    color: #9a6b10; font-size: 13px;
    min-width: 120px; min-height: 38px;
}
QPushButton#btnEdit:hover   { background: #f3ecd8; border-color: #c89a30; color: #7a5510; }
QPushButton#btnEdit:checked { background: #f0e2b8; border-color: #c89a30; color: #7a5510; }
QLabel#lblInfo {
    font-size: 12px; color: #5a6068;
    font-family: 'IBM Plex Mono', monospace;
    padding: 4px 0px;
}
)";

// ═══════════════════════════════════════════════════════════════
//  Delegate : QComboBox pour la colonne Type
// ═══════════════════════════════════════════════════════════════
class TypeDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &,
                          const QModelIndex &) const override {
        auto *cb = new QComboBox(parent);
        cb->addItems(ToolData::toolTypeNames());
        cb->setStyleSheet("background:#ffffff;color:#102a55;font-size:14px;padding:4px;");
        return cb;
    }
    void setEditorData(QWidget *editor, const QModelIndex &idx) const override {
        if (auto *cb = qobject_cast<QComboBox*>(editor))
            cb->setCurrentIndex(idx.data(Qt::EditRole).toInt());
    }
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &idx) const override {
        if (auto *cb = qobject_cast<QComboBox*>(editor))
            model->setData(idx, cb->currentIndex(), Qt::EditRole);
    }
};

// ═══════════════════════════════════════════════════════════════
//  ToolTableModel
// ═══════════════════════════════════════════════════════════════
ToolTableModel::ToolTableModel(QObject *parent)
    : QAbstractTableModel(parent)
{ reload(); }

void ToolTableModel::reload()
{
    beginResetModel();
    m_tools.clear();
    // Ne garder que les outils non vides
    for (const ToolData &d : ToolDatabase::instance().tools())
        if (!d.isEmpty()) m_tools << d;
    sortByT();
    endResetModel();
}

void ToolTableModel::sortByT()
{
    std::sort(m_tools.begin(), m_tools.end(),
              [](const ToolData &a, const ToolData &b){ return a.T < b.T; });
}

int ToolTableModel::rowCount(const QModelIndex &) const    { return m_tools.size(); }
int ToolTableModel::columnCount(const QModelIndex &) const { return ColCount; }

QVariant ToolTableModel::headerData(int section, Qt::Orientation ori, int role) const
{
    if (role != Qt::DisplayRole) return {};
    // En-tête vertical : numérotation continue 1,2,3… (sans le saut des T machine)
    if (ori == Qt::Vertical)
        return section + 1;
    if (ori != Qt::Horizontal) return {};
    static const QStringList hdrs = {
        "T", "Nom outil", "Type",
        "Ø mm", "R mm", "H CNC12", "Lu mm",
        "R bec mm", "R ép. mm", "Angle °", "R pointe mm",
        "Dents", "DL mm", "DR mm", "Matière"
    };
    return (section < hdrs.size()) ? QVariant(Unites::texte(trf(hdrs[section]))) : QVariant{};
}

QVariant ToolTableModel::data(const QModelIndex &idx, int role) const
{
    if (!idx.isValid() || idx.row() >= m_tools.size()) return {};
    const ToolData &d = m_tools[idx.row()];
    const int col = idx.column();

    // Colonnes lecture seule = grisées
    if (role == Qt::ForegroundRole) {
        if (col == ColT)        return QColor(0xc0, 0x70, 0x00); // orange foncé
        if (col == ColDiametre) return QColor(0x44, 0x66, 0x99); // gris-bleu (lecture seule)
        if (col == ColLong)     return QColor(0x44, 0x66, 0x99); // gris-bleu (Centroid)
        if (col == ColRoutil)   return QColor(0x1e, 0x7a, 0x18); // vert foncé
        if (col == ColDL || col == ColDR) return QColor(0x6a, 0x44, 0xb0); // violet foncé
    }

    if (role == Qt::BackgroundRole) {
        if (col == ColDiametre || col == ColLong)
            return QColor(0xe0, 0xe2, 0xe6); // fond légèrement gris = lecture seule
    }

    if (role == Qt::TextAlignmentRole) {
        if (col == ColDescription || col == ColType)
            return QVariant(int(Qt::AlignLeft | Qt::AlignVCenter));
        return QVariant(int(Qt::AlignHCenter | Qt::AlignVCenter));
    }

    // Icône du type d'outil, affichée dans la colonne Type.
    // Le PNG est résolu via ToolData::toolTypeIcon (préfixe :/tools/).
    if (role == Qt::DecorationRole && col == ColType) {
        QPixmap px(ToolData::toolTypeIcon(d.toolType));
        if (!px.isNull())
            return px.scaled(20, 20, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return iconeTypeOutil(int(d.toolType), 26);      // pas de PNG : icône dessinée
    }

    if (role != Qt::DisplayRole && role != Qt::EditRole) return {};

    // cotes en mm ou en pouces (Configuration → Unités)
    auto fmt = [](double v, int dec = 3) -> QString {
        return v > 1e-9 ? Unites::nb(v, dec) : QString("—");
    };

    switch (col) {
    case ColT:           return d.T;
    case ColDescription: return d.description;
    case ColType:
        return (role == Qt::EditRole)
                   ? QVariant(ToolData::toolTypeToIndex(d.toolType))
                   : QVariant(trf(ToolData::toolTypeName(d.toolType)));
    case ColDiametre:    return fmt(d.Routil * 2.0); // lecture seule
    case ColRoutil:      return fmt(d.Routil);
    case ColLong:        return fmt(d.Long, 2);      // lecture seule — valeur H Centroid
    case ColLu:          return fmt(d.Lu, 2);
    case ColRoutil2:     return fmt(d.Routil2);
    case ColREpaulement: return fmt(d.REpaulement);
    case ColAnglePointe: return d.AnglePointe > 1e-9
                   ? QString::number(d.AnglePointe,'f',1)+"°"
                   : QString("—");
    case ColRayonPointe: return d.rayonPointe > 1e-9
                   ? Unites::nb(d.rayonPointe)
                   : QString("—");
    case ColNbDents:     return d.nbDents > 0 ? QVariant(d.nbDents) : QVariant("—");
    case ColDL:          return d.DL != 0.0 ? Unites::nb(d.DL) : QString("");
    case ColDR:          return d.DR != 0.0 ? Unites::nb(d.DR) : QString("");
    case ColMatiere: {
        QString m = DonneesCoupe::nomMatiereOutil(d.matiere);
        if (d.plaquettes) m += (m.isEmpty() ? QString() : QString(", ")) + trf("plaquettes");
        return m.isEmpty() ? QString::fromUtf8("—") : m;
    }
    }
    return {};
}

Qt::ItemFlags ToolTableModel::flags(const QModelIndex &idx) const
{
    if (!idx.isValid()) return Qt::NoItemFlags;
    // T, Ø, Long = lecture seule
    if (idx.column() == ColT ||
        idx.column() == ColDiametre ||
        idx.column() == ColLong ||
        idx.column() == ColMatiere)   // matière : dans la fiche de l'outil
        return Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    return Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsEditable;
}

bool ToolTableModel::setData(const QModelIndex &idx, const QVariant &value, int role)
{
    if (!idx.isValid() || role != Qt::EditRole) return false;
    if (idx.row() >= m_tools.size()) return false;
    ToolData &d = m_tools[idx.row()];

    switch (idx.column()) {
    case ColDescription: d.description  = value.toString();  break;
    case ColType:        d.toolType     = ToolData::toolTypeFromIndex(value.toInt()); break;
    case ColRoutil: {
        d.Routil = Unites::lireMm(value.toDouble(), d.Routil);
        // Ø se met à jour
        emit dataChanged(index(idx.row(),ColDiametre), index(idx.row(),ColDiametre), {Qt::DisplayRole});
        break;
    }
    case ColLu:          d.Lu          = Unites::lireMm(value.toDouble(), d.Lu); break;
    case ColRoutil2:     d.Routil2     = Unites::lireMm(value.toDouble(), d.Routil2); break;
    case ColREpaulement: d.REpaulement = Unites::lireMm(value.toDouble(), d.REpaulement); break;
    case ColAnglePointe: d.AnglePointe = value.toDouble(); break;
    case ColRayonPointe: d.rayonPointe = Unites::lireMm(value.toDouble(), d.rayonPointe); break;
    case ColNbDents:     d.nbDents     = value.toInt();    break;
    case ColDL:          d.DL          = Unites::lireMm(value.toDouble(), d.DL); break;
    case ColDR:          d.DR          = Unites::lireMm(value.toDouble(), d.DR); break;
    default: return false;
    }

    emit dataChanged(idx, idx, {role});
    emit toolModified(d);
    return true;
}

void ToolTableModel::addTool()
{
    int newT = 1;
    for (; newT <= ToolDatabase::MAX_TOOLS; ++newT) {
        bool taken = false;
        for (const ToolData &d : std::as_const(m_tools))
            if (d.T == newT) { taken = true; break; }
        if (!taken) break;
    }
    if (newT > ToolDatabase::MAX_TOOLS) return;          // T1…T200 tous pris (limite CNC12)
    beginInsertRows({}, m_tools.size(), m_tools.size());
    ToolData d;
    d.T           = newT;
    d.description = QString("T%1").arg(newT);
    d.toolType    = ToolData::Fraise4T;
    d.nbDents     = 4;
    m_tools << d;
    endInsertRows();
}

void ToolTableModel::removeTool(int row)
{
    if (row < 0 || row >= m_tools.size()) return;
    beginRemoveRows({}, row, row);
    m_tools.removeAt(row);
    endRemoveRows();
}

// ═══════════════════════════════════════════════════════════════
//  ToolTableDialog
// ═══════════════════════════════════════════════════════════════
ToolTableDialog::ToolTableDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Tableau des outils — EazyNC");
    // Force le dialog à se comporter comme une vraie fenêtre indépendante,
    // avec une taille minimale large et un état maximisé. Cela évite que la
    // fenêtre ne s'ouvre petite selon l'environnement Qt (certains styles
    // ignorent showMaximized() sur un dialog modal classique).
    setWindowFlag(Qt::Window);
    setMinimumSize(1200, 700);
    QScreen *scr = QGuiApplication::primaryScreen();
    if (scr) resize(scr->availableGeometry().size());
    setupUi();
    applyStyle();

    // Empêche la touche Entrée de "valider" automatiquement le premier
    // bouton du dialog : sinon, taper Entrée dans un champ déclenche le
    // bouton par défaut (Annuler ou Valider) et la saisie est perdue.
    // On retire cette propriété pour TOUS les QPushButton du dialog.
    for (QPushButton *b : findChildren<QPushButton*>()) {
        b->setAutoDefault(false);
        b->setDefault(false);
    }

    QTimer::singleShot(0, this, [this]{
        setWindowState(windowState() | Qt::WindowMaximized);
        showMaximized();
    });
}

void ToolTableDialog::setByName(bool byName)
{
    m_byName = byName;
    m_search->setPlaceholderText(byName
                                     ? "Rechercher par description..."
                                     : "Rechercher par numéro T ou description...");
}

void ToolTableDialog::setLectureSeule(bool ro)
{
    m_lectureSeule = ro;
    if (ro && m_btnEdit && m_btnEdit->isChecked()) m_btnEdit->setChecked(false);
    // Tout ce qui modifie la table disparaît : on ne garde que le choix
    for (QPushButton *b : { m_btnReload, m_btnEnvoyer, m_btnEdit, m_btnAdd,
                            m_btnRemove, m_btnSave, m_fAnnuler, m_fValider })
        if (b) b->setVisible(!ro);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    if (m_formPanel) {
        for (QLineEdit *le : m_formPanel->findChildren<QLineEdit*>())
            le->setReadOnly(ro || le == m_fT);
        for (QComboBox *cb : m_formPanel->findChildren<QComboBox*>()) cb->setEnabled(!ro);
        for (QAbstractButton *ab : m_formPanel->findChildren<QAbstractButton*>())
            if (ab != m_fAnnuler && ab != m_fValider) ab->setEnabled(!ro);
        majJauge();
    }
    if (ro && m_lblInfo)
        m_lblInfo->setText(QString::fromUtf8("Choisissez l'outil (double-clic ou « Utiliser cet outil »)  ·  "
                                             "pour modifier la table : softkey « Tableau Outil »"));
}

void ToolTableDialog::setModeChoix(bool choix)
{
    m_modeChoix = choix;
    // Choix depuis un bloc (24/12/2026) : seulement la liste. Un clic
    // désigne l'outil ; « Sélectionner » ou un double-clic l'envoie dans le bloc.
    if (m_btnSelect) {
        m_btnSelect->setVisible(choix);
        m_btnSelect->setText(QString::fromUtf8("✓  Sélectionner"));
    }
    if (m_formPanel) m_formPanel->setVisible(!choix);
    if (choix && m_lblInfo)
        m_lblInfo->setText(QString::fromUtf8("Cliquez sur l'outil puis « Sélectionner », ou double-cliquez dessus"));
    if (!choix && m_lblInfo)
        m_lblInfo->setText(QString::fromUtf8("Sélectionnez un outil  ·  modifiez-le à droite puis « Valider »  ·  "
                                             "« Éditer » pour ajouter ou supprimer"));
}

void ToolTableDialog::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(16, 16, 16, 12);
    root->setSpacing(12);

    // ── Titre + recherche ─────────────────────────────────────
    auto *topRow = new QHBoxLayout;
    auto *title = new QLabel("TABLEAU DES OUTILS");
    title->setObjectName("dlgTitle");
    topRow->addWidget(title);
    topRow->addStretch();
    m_search = new QLineEdit;
    m_search->setObjectName("search");
    m_search->setPlaceholderText("Rechercher...");
    m_search->setClearButtonEnabled(true);
    connect(m_search, &QLineEdit::textChanged, this, &ToolTableDialog::onSearch);
    topRow->addWidget(m_search);
    root->addLayout(topRow);

    // ── Modèle + proxy ────────────────────────────────────────
    m_model = new ToolTableModel(this);
    auto *proxyTri = new ToolSortProxy(this);
    m_proxy = proxyTri;
    m_proxy->setSourceModel(m_model);
    m_proxy->setDynamicSortFilter(true);
    m_proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_proxy->setFilterKeyColumn(-1);
    proxyTri->appliquer(-1);

    // ── Boutons par type : un clic = ces outils, rangés par Ø ──
    {
        auto *rangee = new QHBoxLayout;
        rangee->setSpacing(6);
        auto *groupe = new QButtonGroup(this);
        groupe->setExclusive(true);
        const QString style =
            "QToolButton{background:#f4f5f7;border:1px solid #b9bec6;border-radius:6px;"
            "padding:4px 6px;font-size:11px;color:#1e2a3a;}"
            "QToolButton:hover{border-color:#2b6cd4;}"
            "QToolButton:checked{background:#dceaff;border:2px solid #2b6cd4;font-weight:bold;}";
        struct Def { int type; const char *nom; };
        const Def defs[] = {
            {-1, "Tous"}, {ToolData::Fraise2T, "Fraise 2T"}, {ToolData::Fraise4T, "Fraise 4T"},
            {ToolData::Torique, "Torique"}, {ToolData::Boule, "Boule"}, {ToolData::Conique, "Conique"},
            {ToolData::Foret, "Foret"}, {ToolData::Alesoir, "Alésoir"}, {ToolData::Taraud, "Taraud"},
            {ToolData::FraiseFileter, "À fileter"}, {ToolData::Autre, "Autre"}};
        for (const Def &df : defs) {
            auto *b = new QToolButton;
            b->setCheckable(true);
            b->setText(trf(QString::fromUtf8(df.nom)));
            b->setToolButtonStyle(Qt::ToolButtonTextUnderIcon);
            b->setMinimumSize(78, 74);
            b->setStyleSheet(style);
            if (df.type < 0) {                         // « Tous » : petite rangée d'outils
                b->setIcon(QIcon(iconeTousOutils(44)));
                b->setToolTip(trf(QString::fromUtf8("Tous les outils, par numéro")));
            } else {
                b->setIcon(QIcon(iconeTypeOutil(df.type, 44)));
                b->setToolTip(trf(QString::fromUtf8("Seulement ce type d'outil, du plus petit au plus grand Ø")));
            }
            b->setIconSize(QSize(44, 44));
            groupe->addButton(b, df.type < 0 ? 1000 : df.type);
            rangee->addWidget(b);
            if (df.type < 0) b->setChecked(true);
        }
        rangee->addStretch();
        connect(groupe, &QButtonGroup::idClicked, this, [proxyTri](int id) {
            proxyTri->appliquer(id == 1000 ? -1 : id);
        });
        root->addLayout(rangee);
    }

    // ── Tableau ───────────────────────────────────────────────
    m_table = new QTableView;
    m_table->setModel(m_proxy);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setSortingEnabled(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->horizontalHeader()->setStretchLastSection(false);
    m_table->horizontalHeader()->setSectionResizeMode(
        ToolTableModel::ColDescription, QHeaderView::Stretch);
    m_table->horizontalHeader()->setMinimumSectionSize(55);
    m_table->verticalHeader()->setVisible(false);  // juste T, pas de N° continu
    m_table->verticalHeader()->setDefaultSectionSize(45); // lignes 45px
    m_table->setShowGrid(true);

    // Delegate Type
    m_table->setItemDelegateForColumn(
        ToolTableModel::ColType, new TypeDelegate(m_table));

    // Largeurs colonnes
    m_table->setColumnWidth(ToolTableModel::ColT,           55);
    m_table->setColumnWidth(ToolTableModel::ColType,       110);
    m_table->setColumnWidth(ToolTableModel::ColDiametre,    90);
    m_table->setColumnWidth(ToolTableModel::ColRoutil,      90);
    m_table->setColumnWidth(ToolTableModel::ColLong,        90);
    m_table->setColumnWidth(ToolTableModel::ColLu,          80);
    m_table->setColumnWidth(ToolTableModel::ColRoutil2,     90);
    m_table->setColumnWidth(ToolTableModel::ColREpaulement, 80);
    m_table->setColumnWidth(ToolTableModel::ColAnglePointe, 75);
    m_table->setColumnWidth(ToolTableModel::ColRayonPointe, 110);
    m_table->setColumnWidth(ToolTableModel::ColNbDents,     65);
    m_table->setColumnWidth(ToolTableModel::ColDL,          80);
    m_table->setColumnWidth(ToolTableModel::ColDR,          80);

    // ── Liste minimale ──────────────────────────────────────────────
    //  Colonnes visibles : T, Type (+icône), Nom, Longueur, Rayon.
    //  Tout le reste reste dans ToolData et s'édite dans le formulaire.
    m_table->setColumnWidth(ToolTableModel::ColDescription, 260);
    m_table->setColumnWidth(ToolTableModel::ColType,        140);
    m_table->setColumnWidth(ToolTableModel::ColLong,        110);
    m_table->setColumnWidth(ToolTableModel::ColRoutil,      110);
    m_table->setColumnWidth(ToolTableModel::ColMatiere,     170);   // 30/12/2026
    for (int c : { ToolTableModel::ColDiametre,
                   ToolTableModel::ColLu,
                   ToolTableModel::ColRoutil2,
                   ToolTableModel::ColREpaulement,
                   ToolTableModel::ColAnglePointe,
                   ToolTableModel::ColRayonPointe,
                   ToolTableModel::ColNbDents,
                   ToolTableModel::ColDL,
                   ToolTableModel::ColDR })
        m_table->hideColumn(c);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &ToolTableDialog::onSelectionChanged);
    connect(m_table, &QTableView::doubleClicked,
            this, &ToolTableDialog::onDoubleClick);
    connect(m_model, &ToolTableModel::toolModified,
            this, [](const ToolData &tool) {
                ToolDatabase::instance().writeToolToCentroid(tool);
            });

    // ── Splitter horizontal : tableau à gauche, formulaire à droite ──
    //  Layout façon TNC 620/640 : on choisit l'outil dans la liste de
    //  gauche, et ses données s'affichent/éditent dans le formulaire
    //  de droite (qui contient aussi une zone dessin avec aide visuelle).
    auto *splitter = new QSplitter(Qt::Horizontal);
    splitter->setObjectName("toolSplitter");
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(6);

    // Panneau gauche : entoure le tableau d'un titre (rappel maquette)
    auto *leftPanel = new QWidget;
    auto *leftLay = new QVBoxLayout(leftPanel);
    leftLay->setContentsMargins(0, 0, 0, 0);
    leftLay->setSpacing(6);
    auto *leftTitle = new QLabel("MAGASIN OUTILS");
    leftTitle->setObjectName("panelTitle");
    leftLay->addWidget(leftTitle);
    leftLay->addWidget(m_table, 1);
    splitter->addWidget(leftPanel);

    // Panneau droit : formulaire complet
    buildFormPanel();
    splitter->addWidget(m_formPanel);

    // Proportions initiales : 55% liste / 45% formulaire
    splitter->setStretchFactor(0, 55);
    splitter->setStretchFactor(1, 45);

    root->addWidget(splitter, 1);

    // ── Info ──────────────────────────────────────────────────
    m_lblInfo = new QLabel("Sélectionnez un outil");
    m_lblInfo->setObjectName("lblInfo");
    root->addWidget(m_lblInfo);

    // ── Boutons ───────────────────────────────────────────────
    auto *btnRow = new QHBoxLayout;
    btnRow->setSpacing(10);

    m_btnReload = new QPushButton("↺  Synchroniser CNC12");
    m_btnReload->setToolTip(QString::fromUtf8("Relit la table d'outils de CNC12 (hauteurs H mesurées, numéros H / D)"));
    connect(m_btnReload, &QPushButton::clicked, this, &ToolTableDialog::onReload);
    btnRow->addWidget(m_btnReload);

    // EazyNC dirige : noms et diamètres de toute la table envoyés à CNC12
    auto *btnEnvoyer = new QPushButton(QString::fromUtf8("⇪  Envoyer tout à CNC12"));
    m_btnEnvoyer = btnEnvoyer;
    btnEnvoyer->setToolTip(QString::fromUtf8("Recopie le nom et le diamètre de chaque outil d'EazyNC dans CNC12 "
                                             "(les hauteurs H mesurées par CNC12 ne sont pas touchées)"));
    connect(btnEnvoyer, &QPushButton::clicked, this, [this] {
        auto &db = ToolDatabase::instance();
        if (!db.cnc12Connecte()) { m_lblInfo->setText(QString::fromUtf8("⚠  CNC12 n'est pas connecté")); return; }
        if (QMessageBox::question(this, QString::fromUtf8("Envoyer à CNC12"),
                QString::fromUtf8("Recopier le nom et le diamètre des %1 outils d'EazyNC dans la table de CNC12 ?\n\n"
                                  "Les hauteurs H mesurées par CNC12 ne sont pas modifiées.").arg(db.tools().size()))
            != QMessageBox::Yes) return;
        const int ok = db.envoyerToutACnc12();
        db.load();                                    // relecture pour vérifier
        m_model->reload();
        m_lblInfo->setText(QString::fromUtf8("✓  %1 / %2 outils envoyés à CNC12").arg(ok).arg(db.tools().size()));
    });
    btnRow->addWidget(btnEnvoyer);

    m_btnEdit = new QPushButton("🔒  Éditer");
    m_btnEdit->setObjectName("btnEdit");
    m_btnEdit->setCheckable(true);
    connect(m_btnEdit, &QPushButton::toggled, this, [this](bool editing) {
        if (editing) {
            m_btnEdit->setText("🔓  Verrouiller");
            m_table->setEditTriggers(
                QAbstractItemView::DoubleClicked |
                QAbstractItemView::EditKeyPressed |
                QAbstractItemView::AnyKeyPressed);
            m_btnAdd->setEnabled(true);
            m_btnRemove->setEnabled(currentSourceRow() >= 0);
            m_btnSave->setEnabled(true);
            m_lblInfo->setText("Mode édition — double-cliquez pour modifier  ·  Ø calculé depuis R automatiquement  ·  Long. = valeur Centroid (lecture seule)");
        } else {
            m_btnEdit->setText("🔒  Éditer");
            m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            m_btnAdd->setEnabled(false);
            m_btnRemove->setEnabled(false);
            onSave();
        }
    });
    btnRow->addWidget(m_btnEdit);

    m_btnAdd = new QPushButton("+  Nouveau");
    m_btnAdd->setEnabled(false);
    connect(m_btnAdd, &QPushButton::clicked, this, &ToolTableDialog::onAddTool);
    btnRow->addWidget(m_btnAdd);

    m_btnRemove = new QPushButton("−  Supprimer");
    m_btnRemove->setEnabled(false);
    connect(m_btnRemove, &QPushButton::clicked, this, &ToolTableDialog::onRemoveTool);
    btnRow->addWidget(m_btnRemove);

    m_btnSave = new QPushButton("💾  Sauvegarder");
    m_btnSave->setEnabled(false);
    connect(m_btnSave, &QPushButton::clicked, this, &ToolTableDialog::onSave);
    btnRow->addWidget(m_btnSave);

    btnRow->addStretch();

    m_btnSelect = new QPushButton("✓  Utiliser cet outil");
    m_btnSelect->setObjectName("btnSelect");
    m_btnSelect->setEnabled(false);
    connect(m_btnSelect, &QPushButton::clicked, this, [this]() {
        int row = currentSourceRow();
        if (row < 0) return;
        m_selectedTool = m_model->toolAt(row);
        m_hasSelection = true;
        emit toolSelected(m_selectedTool);
        accept();
    });
    btnRow->addWidget(m_btnSelect);

    auto *btnClose = new QPushButton("Fermer");
    connect(btnClose, &QPushButton::clicked, this, &QDialog::reject);
    btnRow->addWidget(btnClose);

    root->addLayout(btnRow);
}

void ToolTableDialog::applyStyle() { setStyleSheet(DIALOG_STYLE); }

int ToolTableDialog::currentSourceRow() const
{
    const auto sel = m_table->selectionModel()->selectedRows();
    if (sel.isEmpty()) return -1;
    return m_proxy->mapToSource(sel.first()).row();
}

// Met la ligne de l'outil T en sélection, au milieu de la liste (sans le choisir)
void ToolTableDialog::allerAOutil(int T)
{
    if (T <= 0) return;
    for (int r = 0; r < m_model->rowCount(); ++r)
        if (m_model->toolAt(r).T == T) {
            const QModelIndex pi = m_proxy->mapFromSource(m_model->index(r, 0));
            if (!pi.isValid()) return;
            m_table->selectRow(pi.row());
            m_table->scrollTo(pi, QAbstractItemView::PositionAtCenter);
            return;
        }
}

void ToolTableDialog::onSearch(const QString &text)
{ m_proxy->setFilterFixedString(text); }

void ToolTableDialog::onSelectionChanged()
{
    int row = currentSourceRow();
    bool has = (row >= 0);
    m_btnRemove->setEnabled(has && m_btnEdit->isChecked());
    m_btnSelect->setEnabled(has);

    if (!has) { m_lblInfo->setText("Sélectionnez un outil"); return; }

    const ToolData &d = m_model->toolAt(row);
    const QString u = Unites::lg();
    QString info = QString("T%1  ·  %2  ·  %3  ·  Ø=%4 %6  ·  R=%5 %6")
                       .arg(d.T)
                       .arg(d.description.isEmpty() ? "—" : d.description)
                       .arg(trf(ToolData::toolTypeName(d.toolType)))
                       .arg(Unites::nb(d.Routil*2.0, 2))
                       .arg(Unites::nb(d.Routil), u);
    if (d.Long > 0)    info += QString("  ·  H CNC12=%1 %2").arg(Unites::nb(d.Long, 2), u);
    if (d.nbDents > 0) info += trf(QString::fromUtf8("  ·  %1 dents")).arg(d.nbDents);
    if (d.DL != 0.0)   info += QString("  ·  DL=%1").arg(Unites::nb(d.DL));
    if (d.DR != 0.0)   info += QString("  ·  DR=%1").arg(Unites::nb(d.DR));
    m_lblInfo->setText(info);

    // Charge l'outil sélectionné dans le formulaire de droite.
    loadToolToForm(d);
}

void ToolTableDialog::onDoubleClick(const QModelIndex &idx)
{
    if (m_btnEdit->isChecked()) return;
    if (!m_modeChoix) {
        // Gestion de la table : le double-clic ne ferme plus la fenêtre,
        // il ouvre l'outil dans le formulaire pour le modifier.
        if (m_fNom && !m_fNom->isReadOnly()) { m_fNom->setFocus(); m_fNom->selectAll(); }
        return;
    }
    int row = m_proxy->mapToSource(idx).row();
    if (row < 0) return;
    m_selectedTool = m_model->toolAt(row);
    m_hasSelection = true;
    emit toolSelected(m_selectedTool);
    accept();
}

void ToolTableDialog::onAddTool()
{
    const int avant = m_model->rowCount();
    m_model->addTool();
    if (m_model->rowCount() <= avant) return;
    const QModelIndex pi = m_proxy->mapFromSource(m_model->index(m_model->rowCount() - 1, 0));
    if (pi.isValid()) { m_table->selectRow(pi.row()); m_table->scrollTo(pi); }
}

void ToolTableDialog::onRemoveTool()
{
    int row = currentSourceRow();
    if (row < 0) return;
    const ToolData &d = m_model->toolAt(row);
    if (QMessageBox::question(this, "Supprimer",
                              QString("Supprimer T%1 — %2 ?").arg(d.T).arg(d.description),
                              QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes) return;
    m_model->removeTool(row);
}

void ToolTableDialog::onSave()
{
    ToolDatabase &db = ToolDatabase::instance();
    for (int i = 0; i < m_model->rowCount(); ++i) {
        const ToolData &d = m_model->toolAt(i);
        ToolData *td = db.ensureTool(d.T);   // nouveaux outils inclus
        if (td) *td = d;
    }
    db.save();
    m_lblInfo->setText("✓  Sauvegardé dans tools.json");
}

void ToolTableDialog::onReload()
{
    ToolDatabase::instance().load();
    m_model->reload();
    m_lblInfo->setText("✓  Rechargé");
}

// ═══════════════════════════════════════════════════════════════
//  ToolPreviewWidget — dessin dynamique de l'outil (silhouette 2D)
//
//  Équivalent du BrutPreviewWidget de la BLK FORM, mais pour les
//  outils. Dessine une vue de profil de l'outil selon ses cotes,
//  et se redessine immédiatement à chaque modification de champ.
//  Les cotes principales sont annotées dans le dessin.
// ═══════════════════════════════════════════════════════════════
ToolPreviewWidget::ToolPreviewWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(220);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setStyleSheet("background:#f8f9fa;border:2px solid #2b6cd4;border-radius:4px;");
}

void ToolPreviewWidget::setTool(ToolData::ToolType type,
                                double R, double R2,
                                double Lu, double Lcoupe,
                                double anglePointe, double rayonPointe,
                                int    nbDents)
{
    m_type        = type;
    m_R           = qMax(R, 0.1);
    m_R2          = qMax(R2, 0.0);
    m_Lu          = qMax(Lu, 0.1);
    m_Lcoupe      = qMax(Lcoupe, 0.0);
    m_anglePointe = anglePointe;
    m_rayonPointe = rayonPointe;
    m_nbDents     = nbDents;
    update();
}

void ToolPreviewWidget::setProfil(double L, double rQueue, double rEpaulement, double Lpince)
{
    m_L      = qMax(L, 0.0);
    m_rQueue = qMax(rQueue, 0.0);
    m_rEpaul = qMax(rEpaulement, 0.0);
    m_Lpince = qMax(Lpince, 0.0);
    update();
}

// Profil de l'outil vu de côté, pointe en bas, à l'échelle :
//   coupe (0 → LCUTS, rayon R, sombre) · col (LCUTS → Lu, rayon
//   d'épaulement) · queue (Lu → L, rayon de queue) · bout selon le type
//   (cône du foret, boule, ou congé R2 pour toute fraise qui en a un).
void ToolPreviewWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    if (m_forme.size() >= 2) { dessinerForme(p); return; }

    const int W = width();
    const int H = height();
    const int margin = 30;
    const int cx = W / 2;

    const double R   = m_R;
    const double Lu  = m_Lu;
    const double Lc  = (m_Lcoupe > 0 && m_Lcoupe < Lu) ? m_Lcoupe : Lu;
    const double Rn  = m_rEpaul > 0 ? m_rEpaul : R;          // col
    const double Rq  = m_rQueue > 0 ? m_rQueue : R;          // queue
    const double Htot = (m_L > Lu) ? m_L : Lu + qMax(Lu * 0.3, 10.0);
    const double Rmax = qMax(R, qMax(Rn, Rq));

    double sx = (W - 2.0 * margin - 120) / (2.0 * Rmax);      // place pour les textes
    double sy = (H - 2.0 * margin) / Htot;
    double s  = qMin(sx, sy);
    if (s <= 0) s = 1.0;

    auto px = [s](double v) { return v * s; };
    const double yTip = margin + px(Htot);                      // pointe
    auto yAt = [&](double h) { return yTip - px(h); };          // h mm depuis la pointe

    const QPen trait(QColor(0x2a, 0x2e, 0x34), 1.5);
    p.setPen(trait);

    // ── Queue ──
    p.setBrush(QColor(0xc8, 0xcc, 0xd2));
    p.drawRect(QRectF(cx - px(Rq), yAt(Htot), 2 * px(Rq), px(Htot - Lu)));
    // ── Col (entre la coupe et Lu) ──
    if (Lc < Lu) {
        p.setBrush(QColor(0x8a, 0x90, 0x98));
        p.drawRect(QRectF(cx - px(Rn), yAt(Lu), 2 * px(Rn), px(Lu - Lc)));
    }

    // ── Partie coupante ──
    p.setBrush(QColor(0x2a, 0x2e, 0x34));
    const double rp = px(R);
    const double yCut = yAt(Lc);
    if (m_type == ToolData::Foret || m_type == ToolData::Conique) {
        // foret (118° par défaut) ou fraise conique / en V (90° par défaut)
        const double ang = (m_anglePointe > 1.0 && m_anglePointe < 179.0) ? m_anglePointe
                         : (m_type == ToolData::Conique ? 90.0 : 118.0);
        double a = qDegreesToRadians(ang / 2.0);
        const double rPt = qBound(0.0, m_rayonPointe, R);
        double Lp = qBound(0.0, (R - rPt) / qTan(a), Lc);
        double yCol = yAt(Lp);
        p.drawRect(QRectF(cx - rp, yCut, 2 * rp, yCol - yCut));
        double rpp = px(rPt);
        QPolygonF cone;
        cone << QPointF(cx - rp, yCol) << QPointF(cx + rp, yCol)
             << QPointF(cx + rpp, yTip) << QPointF(cx - rpp, yTip);
        p.drawPolygon(cone);
    } else if (m_type == ToolData::Boule) {
        double rb = qMin(R, Lc);
        double yB = yAt(rb);
        p.drawRect(QRectF(cx - rp, yCut, 2 * rp, yB - yCut));
        p.drawChord(QRectF(cx - rp, yB - px(rb), 2 * rp, 2 * px(rb)), 180 * 16, 180 * 16);
    } else if (m_type == ToolData::FraiseFileter) {
        // Fraise à fileter : col, puis N dents en V (angle de la dent, pas à l'échelle)
        const int n = qMax(1, m_filets);
        const double ang = (m_anglePointe > 10 && m_anglePointe < 170) ? m_anglePointe : 60.0;
        double pasPx = m_pitch > 0 ? px(m_pitch) : 0;
        const double hDent = rp * 0.45;                              // hauteur de la dent (radiale)
        const double largDent = 2.0 * hDent * qTan(qDegreesToRadians(ang / 2.0));
        if (pasPx < largDent) pasPx = largDent;                      // dents jointives au minimum
        const double hTete = n * pasPx;
        const double rCol = rp - hDent;
        const double yHaut = qMax(yCut, yTip - hTete);
        // col (du haut de la coupe aux dents)
        if (yHaut > yCut) p.drawRect(QRectF(cx - rCol * 0.8, yCut, 2 * rCol * 0.8, yHaut - yCut));
        QPolygonF pg;
        pg << QPointF(cx - rCol, yHaut) << QPointF(cx + rCol, yHaut);
        for (int k = 0; k < n; ++k) {
            const double yc = yHaut + (k + 0.5) * pasPx;
            pg << QPointF(cx + rCol, yc - largDent / 2) << QPointF(cx + rp, yc) << QPointF(cx + rCol, yc + largDent / 2);
        }
        pg << QPointF(cx + rCol, yHaut + n * pasPx) << QPointF(cx - rCol, yHaut + n * pasPx);
        for (int k = n - 1; k >= 0; --k) {
            const double yc = yHaut + (k + 0.5) * pasPx;
            pg << QPointF(cx - rCol, yc + largDent / 2) << QPointF(cx - rp, yc) << QPointF(cx - rCol, yc - largDent / 2);
        }
        p.drawPolygon(pg);
        // angle de la dent
        p.setPen(QColor(0x1a, 0x3a, 0x6a));                          // à gauche : la droite porte Lu / Lc
        QString t = QString::fromUtf8("%1°").arg(ang, 0, 'f', 0);
        if (n > 1 && m_pitch > 0) t += QString::fromUtf8("  pas %1").arg(m_pitch);
        p.drawText(QRectF(0, yTip + 4, cx - rp + 40, 16), Qt::AlignRight | Qt::AlignVCenter, t);
        p.setPen(trait);
    } else {
        // Fraise : cylindre, avec congé R2 en bout s'il est renseigné
        const double r2 = px(qBound(0.0, m_R2, qMin(R, Lc)));
        QPainterPath pth;
        pth.moveTo(cx - rp, yCut);
        pth.lineTo(cx - rp, yTip - r2);
        if (r2 > 0.5) pth.arcTo(QRectF(cx - rp, yTip - 2 * r2, 2 * r2, 2 * r2), 180, 90);
        pth.lineTo(cx + rp - r2, yTip);
        if (r2 > 0.5) pth.arcTo(QRectF(cx + rp - 2 * r2, yTip - 2 * r2, 2 * r2, 2 * r2), 270, 90);
        pth.lineTo(cx + rp, yCut);
        pth.closeSubpath();
        p.drawPath(pth);
        if (m_type == ToolData::Taraud) {
            p.setPen(QPen(QColor(0xa0, 0xa6, 0xb0), 1));
            for (double y = yCut + 4; y < yTip - 2; y += 5)
                p.drawLine(QPointF(cx - rp + 2, y), QPointF(cx + rp - 2, y));
            p.setPen(trait);
        }
    }

    // ── Sortie sous pince (pointillé) ──
    if (m_Lpince > 0 && m_Lpince <= Htot) {
        p.setPen(QPen(QColor(0xc0, 0x70, 0x00), 1, Qt::DashLine));
        double y = yAt(m_Lpince);
        p.drawLine(QPointF(cx - px(Rmax) - 10, y), QPointF(cx + px(Rmax) + 10, y));
    }

    // ── Axe ──
    p.setPen(QPen(QColor(0x70, 0x76, 0x80), 1, Qt::DashDotLine));
    p.drawLine(QPointF(cx, yAt(Htot) - 10), QPointF(cx, yTip + 10));

    // ── Textes ──
    p.setPen(QColor(0x1a, 0x3a, 0x6a));
    QFont f = p.font();
    f.setFamily("IBM Plex Mono");
    f.setPointSize(9);
    f.setBold(true);
    p.setFont(f);
    const double xd = cx + px(Rmax) + 8;                       // colonne de droite
    const double xg = cx - px(Rmax) - 8;                       // colonne de gauche (alignée à droite)
    auto gauche = [&](double y, const QString &t) {
        p.drawText(QRectF(0, y - 8, xg, 16), Qt::AlignRight | Qt::AlignVCenter, t);
    };
    auto droite = [&](double y, const QString &t) { p.drawText(QPointF(xd, y + 4), t); };
    if (m_L > Lu)   droite(yAt(Htot) + 8, QString("L = %1").arg(Unites::nb(m_L, 1)));
    if (m_rQueue > 0) gauche(yAt((Htot + Lu) / 2), QString("Rq = %1").arg(Unites::nb(m_rQueue, 2)));
    droite((yAt(Lu) + yTip) / 2, QString("Lu = %1").arg(Unites::nb(Lu, 1)));
    if (Lc < Lu) {
        droite(yCut + 4, QString("Lc = %1").arg(Unites::nb(Lc, 1)));
        if (m_rEpaul > 0) gauche((yAt(Lu) + yCut) / 2, QString("Rep = %1").arg(Unites::nb(m_rEpaul, 2)));
    }
    if (m_Lpince > 0) droite(yAt(m_Lpince) - 4, QString("Lsp = %1").arg(Unites::nb(m_Lpince, 1)));
    gauche((yCut + yTip) / 2, QString("R = %1").arg(Unites::nb(R, 2)));
    if (m_R2 > 0 && m_type != ToolData::Boule && m_type != ToolData::Foret)
        gauche(yTip - 4, QString("R2 = %1").arg(Unites::nb(m_R2, 2)));
    if (m_nbDents > 0) p.drawText(QPointF(margin, margin - 8), QString("Z = %1").arg(m_nbDents));
    if (m_type == ToolData::Conique || m_type == ToolData::Foret)
        gauche(yTip - 4, QString::fromUtf8("%1°").arg(m_anglePointe > 1.0 ? m_anglePointe : (m_type == ToolData::Conique ? 90.0 : 118.0), 0, 'f', 0));
}

// ═══════════════════════════════════════════════════════════════
//  buildFormPanel — panneau formulaire complet (façon TNC 620/640)
//
//  Layout horizontal : champs à gauche / dessin + aide à droite.
//  Sections : Identification, Cotes maîtresses (L,R), Cotes dérivées
//  (Lsp, Lu, Lcoupe, Rqueue, R2, Répaul), Géométrie spécifique
//  (angle pointe, rayon pointe, angle rampe, pitch, dents), Usure.
//
//  À droite : ToolPreviewWidget (dessin dynamique) + cadre d'aide
//  (image PNG qui change selon le champ qui a le focus).
// ═══════════════════════════════════════════════════════════════
void ToolTableDialog::buildFormPanel()
{
    m_formPanel = new QWidget;
    auto *root  = new QVBoxLayout(m_formPanel);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    auto *title = new QLabel("DONNÉES TECHNOLOGIQUES");
    title->setObjectName("panelTitle");
    root->addWidget(title);

    // ── Splitter horizontal : params à gauche / visuel à droite ──
    auto *split = new QSplitter(Qt::Horizontal);
    split->setChildrenCollapsible(false);
    split->setHandleWidth(6);

    // ╔═══════════════════════════════════════════════════════╗
    // ║  COLONNE GAUCHE : tous les champs                      ║
    // ╚═══════════════════════════════════════════════════════╝
    auto *scrollL = new QScrollArea;
    scrollL->setWidgetResizable(true);
    scrollL->setFrameShape(QFrame::NoFrame);
    auto *contentL = new QWidget;
    auto *cl = new QVBoxLayout(contentL);
    cl->setContentsMargins(10, 10, 10, 10);
    cl->setSpacing(10);

    auto secLabel = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#1a3a6a;font-size:11px;font-weight:700;"
                         "letter-spacing:2px;padding-top:6px;"
                         "border-bottom:1px solid #c2c6cc;");
        return l;
    };
    auto fieldLabel = [](const QString &t) {
        auto *l = new QLabel(t);
        l->setStyleSheet("color:#5a6068;font-size:11px;font-weight:600;");
        return l;
    };

    // ── Identification (T / Nom / Type) ─────────────────────────
    cl->addWidget(secLabel("IDENTIFICATION"));
    {
        auto *gI = new QGridLayout;
        gI->setHorizontalSpacing(10);
        gI->setVerticalSpacing(4);
        gI->addWidget(fieldLabel("N° (T)"),         0, 0);
        gI->addWidget(fieldLabel("Nom de l'outil"), 0, 1);
        gI->addWidget(fieldLabel("Type"),           0, 2);
        m_fT = new QLineEdit;  m_fT->setReadOnly(true); m_fT->setMaximumWidth(80);
        m_fNom = new QLineEdit;
        m_fType = new QComboBox;
        for (const QString &n : ToolData::toolTypeNames())
            m_fType->addItem(n);
        gI->addWidget(m_fT,    1, 0);
        gI->addWidget(m_fNom,  1, 1);
        gI->addWidget(m_fType, 1, 2);
        gI->setColumnStretch(1, 2);
        gI->setColumnStretch(2, 2);
        cl->addLayout(gI);
    }

    // ── Helper : ajoute une ligne "label + champ" et installe le
    //  filtre pour mettre à jour l'icône d'aide à droite quand le
    //  champ reçoit le focus.
    auto addLine = [this, fieldLabel](QVBoxLayout *target,
                                       const QString &label,
                                       QLineEdit *&edit,
                                       const QString &helpKey)
    {
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        auto *lbl = fieldLabel(label);
        lbl->setMinimumWidth(170);
        edit = new QLineEdit;
        edit->setProperty("libelle", QVariant::fromValue<QObject*>(lbl));
        edit->setProperty("helpKey", helpKey);
        edit->installEventFilter(this);
        row->addWidget(lbl);
        row->addWidget(edit, 1);
        target->addLayout(row);
    };

    // ── Cotes maîtresses ────────────────────────────────────────
    cl->addWidget(secLabel("COTES MAÎTRESSES"));
    addLine(cl, "Longueur totale (L)",  m_fLong, "L");
    addLine(cl, "Rayon (R)",            m_fR,    "R");

    // ── Cotes dérivées ──────────────────────────────────────────
    cl->addWidget(secLabel("COTES DÉRIVÉES"));
    addLine(cl, "Longueur sous pince",  m_fLsousPince,  "Lsp");
    addLine(cl, "Longueur utile (Lu)",  m_fLu,          "Lu");
    addLine(cl, "Longueur coupe LCUTS", m_fLcoupe,      "Lcoupe");
    addLine(cl, "Rayon de queue",       m_fRayonQueue,  "Rqueue");
    addLine(cl, "Rayon de bec (R2)",    m_fR2,          "R2");
    addLine(cl, "Rayon épaulement",     m_fREpaulement, "Repaul");

    // ── Géométrie spécifique ────────────────────────────────────
    cl->addWidget(secLabel("GÉOMÉTRIE SPÉCIFIQUE"));
    addLine(cl, "Angle de pointe (°)",  m_fAnglePointe, "anglePointe");
    addLine(cl, "Rayon de pointe (mm)", m_fRayonPointe, "rayonPointe");
    addLine(cl, "Angle de rampe (°)",   m_fAngleRampe,  "angleRampe");
    // Fraise à fileter : un filet ou plusieurs filets (24/12/2026)
    {
        m_fFilTypeRow = new QWidget;
        auto *row = new QHBoxLayout(m_fFilTypeRow);
        row->setContentsMargins(0, 0, 0, 0); row->setSpacing(8);
        auto *lbl = fieldLabel(QString::fromUtf8("Fraise à fileter"));
        lbl->setMinimumWidth(170);
        row->addWidget(lbl);
        const QString st = "QRadioButton{background:#eef0f4;border:1px solid #b8bcc6;border-radius:4px;"
                           "padding:6px 16px;font-weight:600;}"
                           "QRadioButton::indicator{width:0;height:0;}"
                           "QRadioButton:checked{background:#dbe7fb;border:2px solid #3b7ddd;color:#0a2a5a;}";
        m_fFilUn = new QRadioButton(QString::fromUtf8("Un filet"));
        m_fFilPlus = new QRadioButton(QString::fromUtf8("Plusieurs filets"));
        for (QRadioButton *rb : {m_fFilUn, m_fFilPlus}) { rb->setStyleSheet(st); row->addWidget(rb); }
        row->addStretch();
        auto *grp = new QButtonGroup(m_fFilTypeRow);
        grp->addButton(m_fFilUn, 0); grp->addButton(m_fFilPlus, 1);
        m_fFilUn->setChecked(true);
        cl->addWidget(m_fFilTypeRow);
        connect(grp, &QButtonGroup::idToggled, this, [this](int, bool on) { if (on) majLigneFiletage(); });
    }
    addLine(cl, QString::fromUtf8("Nombre de filets"), m_fNbFilets, "nbFilets");
    m_fNbFilets->setPlaceholderText(QString::fromUtf8("filets sur la hauteur de la fraise"));
    // Taraud / fraise à fileter : choisir le filetage remplit le pas
    //  (et le Ø pour un taraud) — 24/12/2026
    {
        m_fFilRow = new QWidget;
        auto *row = new QHBoxLayout(m_fFilRow);
        row->setContentsMargins(0, 0, 0, 0); row->setSpacing(8);
        auto *lbl = fieldLabel(QString::fromUtf8("Filetage normalisé"));
        lbl->setMinimumWidth(170);
        m_fFilNorme = new QComboBox;
        for (const auto &n : Tarauds::normes()) m_fFilNorme->addItem(trf(n.titre), n.code);
        m_fFilChoix = new QComboBox;
        m_fFilChoix->setMaxVisibleItems(20);
        Tarauds::remplirCombo(m_fFilChoix, 0);
        m_fFilChoix->setCurrentIndex(-1);
        m_fFilChoix->setPlaceholderText(QString::fromUtf8("choisir…"));
        m_fFilChoix->setToolTip(QString::fromUtf8(
            "Taraud : remplit le pas, le rayon (Ø nominal / 2) et le nom.\n"
            "Fraise à fileter : remplit le pas et le nom (le Ø de la fraise est à saisir)."));
        row->addWidget(lbl);
        row->addWidget(m_fFilNorme, 1);
        row->addWidget(m_fFilChoix, 1);
        cl->addWidget(m_fFilRow);
        connect(m_fFilNorme, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int i) {
            Tarauds::remplirCombo(m_fFilChoix, i);
            m_fFilChoix->setCurrentIndex(-1);
        });
        connect(m_fFilChoix, qOverload<int>(&QComboBox::activated), this, [this](int i) {
            const double pas = m_fFilChoix->itemData(i).toDouble();
            const QString nom = m_fFilChoix->itemData(i, Qt::UserRole + 1).toString();
            const double dMm = m_fFilChoix->itemData(i, Qt::UserRole + 2).toDouble();
            if (pas <= 0 || nom.isEmpty()) return;                 // « pas libre »
            m_fPitch->setText(QString::number(pas, 'g', 10));
            const auto type = ToolData::toolTypeFromIndex(m_fType->currentIndex());
            if (type == ToolData::Taraud) {
                if (dMm > 0) m_fR->setText(Unites::nb(dMm / 2.0));
                m_fNom->setText(QString::fromUtf8("Taraud %1").arg(nom));
            } else {
                m_fNom->setText(QString::fromUtf8("Fraise à fileter pas %1").arg(QString::number(pas, 'g', 10)));
            }
        });
    }
    addLine(cl, "Pas filetage (Pitch)", m_fPitch,       "pitch");
    addLine(cl, "Nombre de dents (Z)",  m_fNbDents,     "dents");

    // ── Coupe : matière de l'outil, plaquettes, catalogue (30/12/2026) ──
    cl->addWidget(secLabel(QString::fromUtf8("COUPE")));
    {
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        auto *lbl = fieldLabel(QString::fromUtf8("Matière de l'outil"));
        lbl->setMinimumWidth(170);
        m_fMatiere = new QComboBox;
        m_fMatiere->addItem(QString::fromUtf8("— non renseignée —"), QString());
        for (const auto &m : DonneesCoupe::matieresOutil()) m_fMatiere->addItem(trf(m.nom), m.code);
        row->addWidget(lbl);
        row->addWidget(m_fMatiere, 1);
        cl->addLayout(row);
        m_fPlaquettes = new QCheckBox(QString::fromUtf8("Fraise à plaquettes (Z = nombre de plaquettes)"));
        cl->addWidget(m_fPlaquettes);
    }
    m_fPlaqBox = new QWidget;
    {
        auto *pl = new QVBoxLayout(m_fPlaqBox);
        pl->setContentsMargins(0, 0, 0, 0);
        pl->setSpacing(4);
        addLine(pl, QString::fromUtf8("Désignation plaquette"), m_fPlaqDesig, "plaqDesig");
        m_fPlaqDesig->setPlaceholderText(QString::fromUtf8("ex. APKT 1604 PDER"));
        addLine(pl, QString::fromUtf8("Nuance (fabricant)"), m_fPlaqNuance, "plaqNuance");
        m_fPlaqNuance->setPlaceholderText(QString::fromUtf8("ex. GC1130"));
        addLine(pl, QString::fromUtf8("Angle d'attaque κr (°)"), m_fAngleAttaque, "angleAttaque");
        m_fAngleAttaque->setPlaceholderText(QString::fromUtf8("90 épaulement, 45 surfaceuse, 0 = rondes"));
    }
    cl->addWidget(m_fPlaqBox);
    addLine(cl, QString::fromUtf8("Vc catalogue (m/min)"), m_fVcCat, "vcCat");
    m_fVcCat->setPlaceholderText(QString::fromUtf8("vide = tableau de départ"));
    addLine(cl, QString::fromUtf8("fz catalogue (mm/dent)"), m_fFzCat, "fzCat");
    m_fFzCat->setPlaceholderText(QString::fromUtf8("vide = tableau de départ"));
    m_fPlaqBox->setVisible(false);
    connect(m_fPlaquettes, &QCheckBox::toggled, m_fPlaqBox, &QWidget::setVisible);

    // ── Usure ───────────────────────────────────────────────────
    cl->addWidget(secLabel("USURE"));
    addLine(cl, "DL (delta longueur)",  m_fDL,          "DL");
    addLine(cl, "DR (delta rayon)",     m_fDR,          "DR");

    // ── Palpage de la longueur ──────────────────────────────────
    //  Fraise sans coupe au centre : la macro M6 décale l'outil en X+
    //  au-dessus du palpeur pour toucher sur une dent, pas au centre.
    cl->addWidget(secLabel("PALPAGE LONGUEUR (JAUGE)"));
    {
        auto *row = new QHBoxLayout;
        row->setSpacing(8);
        auto *lbl = fieldLabel(QString::fromUtf8("Point de jauge"));
        lbl->setMinimumWidth(170);
        m_fJauge = new QComboBox;
        m_fJauge->addItem(QString::fromUtf8("Centre (coupe au centre)"));
        m_fJauge->addItem(QString::fromUtf8("Bord : décalé du rayon R"));
        m_fJauge->addItem(QString::fromUtf8("Grande avance : décalé de R − R2"));
        m_fJauge->addItem(QString::fromUtf8("Valeur libre"));
        m_fJauge->setToolTip(QString::fromUtf8(
            "Où le palpeur d'outil touche la fraise pendant le M6.\n"
            "Fraise sans coupe au centre (plaquettes, grande avance) :\n"
            "la macro décale l'outil en X+ de cette valeur avant de palper."));
        row->addWidget(lbl);
        row->addWidget(m_fJauge, 1);
        cl->addLayout(row);
    }
    addLine(cl, QString::fromUtf8("Décalage X+ palpage (mm)"), m_fJaugeVal, "jauge");
    connect(m_fJauge, qOverload<int>(&QComboBox::currentIndexChanged), this, [this](int){ majJauge(); });
    for (QLineEdit *le : { m_fR, m_fR2 })
        connect(le, &QLineEdit::textChanged, this, [this](const QString&){ majJauge(); });

    cl->addStretch(1);
    scrollL->setWidget(contentL);
    split->addWidget(scrollL);

    // ╔═══════════════════════════════════════════════════════╗
    // ║  COLONNE DROITE : dessin dynamique + cadre d'aide      ║
    // ╚═══════════════════════════════════════════════════════╝
    auto *right = new QWidget;
    auto *rl = new QVBoxLayout(right);
    rl->setContentsMargins(0, 10, 10, 0);
    rl->setSpacing(10);

    // Dessin dynamique de l'outil (en haut)
    m_fPreview = new ToolPreviewWidget;
    rl->addWidget(m_fPreview, 1);

    // Cadre d'aide visuelle (image PNG qui change selon le champ)
    auto *helpFrame = new QLabel;
    helpFrame->setObjectName("helpFrame");
    helpFrame->setAlignment(Qt::AlignCenter);
    helpFrame->setMinimumHeight(240);
    helpFrame->setStyleSheet(
        "QLabel#helpFrame{border:2px dashed #c2c6cc;background:#ffffff;"
        "color:#9aa0a8;font-style:italic;border-radius:4px;}");
    helpFrame->setText("(Aide visuelle\nselon le champ sélectionné)");
    helpFrame->setProperty("isHelpFrame", true);  // marqueur pour eventFilter
    rl->addWidget(helpFrame, 1);

    split->addWidget(right);
    split->setStretchFactor(0, 60);
    split->setStretchFactor(1, 40);

    root->addWidget(split, 1);

    // ── Boutons Annuler / Valider ───────────────────────────────
    auto *btnRow = new QHBoxLayout;
    btnRow->setContentsMargins(10, 0, 10, 8);
    btnRow->setSpacing(10);
    m_fAnnuler = new QPushButton("Annuler");
    m_fValider = new QPushButton("Valider");
    m_fValider->setObjectName("btnSelect");
    // Empêche la touche Entrée de déclencher automatiquement un bouton
    //   du dialog (sinon Entrée dans un champ "valide" et écrase la saisie).
    m_fAnnuler->setAutoDefault(false);
    m_fAnnuler->setDefault(false);
    m_fValider->setAutoDefault(false);
    m_fValider->setDefault(false);
    m_fFormeStl = new QPushButton(QString::fromUtf8("Forme depuis STL…"));
    m_fFormeStl->setToolTip(QString::fromUtf8("Lire la forme réelle de l'outil dans un STL (dessiné dans Fusion :\n"
                                              "clic droit sur le corps > Enregistrer en tant que maillage > STL).\n"
                                              "L'usinage 3D tient alors compte du vrai cou, du cône et de l'épaulement."));
    m_fFormeEff = new QPushButton(QString::fromUtf8("Effacer forme"));
    m_lblForme = new QLabel;
    m_lblForme->setStyleSheet("color:#2a7;font-size:10pt;");
    for (QPushButton *b : {m_fFormeStl, m_fFormeEff}) { b->setAutoDefault(false); b->setDefault(false); }
    btnRow->addWidget(m_fFormeStl);
    btnRow->addWidget(m_fFormeEff);
    btnRow->addWidget(m_lblForme, 1);
    btnRow->addWidget(m_fAnnuler);
    btnRow->addWidget(m_fValider);
    root->addLayout(btnRow);
    connect(m_fFormeStl, &QPushButton::clicked, this, [this]{
        if (m_lectureSeule) {
            QMessageBox::information(this, QString::fromUtf8("Forme depuis STL"), QString::fromUtf8("Passe d'abord en mode Éditer."));
            return;
        }
        const QString fic = QFileDialog::getOpenFileName(this, QString::fromUtf8("Forme de l'outil (STL)"),
                                                         dossierProgrammesDefaut(), "STL (*.stl *.STL)");
        if (fic.isEmpty()) return;
        QString err;
        const QVector<QPointF> p = profilOutilDepuisStl(fic, &err);
        if (p.size() < 2) { QMessageBox::warning(this, QString::fromUtf8("Forme depuis STL"), err); return; }
        m_profilForm = p;
        // Champs remplis depuis la forme (modifiables avant Valider)
        const double rPointe = p.first().y(), rMax = p.last().y();
        double lc = 0;                                       // fin de la partie au rayon de la pointe
        for (const QPointF &q : p) { if (q.y() <= rPointe + 1e-3) lc = q.x(); else break; }
        double lu = p.last().x();                            // où le corps atteint la queue
        for (const QPointF &q : p) if (q.y() >= rMax - 1e-3) { lu = q.x(); break; }
        m_fR->setText(Unites::nb(rPointe));
        m_fLcoupe->setText(Unites::nb(lc, 2));
        m_fLu->setText(Unites::nb(lu, 2));
        m_fRayonQueue->setText(Unites::nb(rMax));
        if (m_fLong->text().toDouble() <= 0) m_fLong->setText(Unites::nb(p.last().x(), 2));
        majLblForme();
        if (m_fPreview) m_fPreview->setForme(m_profilForm);
        QString detail;
        for (const QPointF &q : p) detail += QString("  h %1  Ø %2\n").arg(Unites::nb(q.x(), 2), Unites::nb(2 * q.y()));
        QMessageBox::information(this, QString::fromUtf8("Forme depuis STL"),
            QString::fromUtf8("Forme lue (%1 points), de la pointe vers la queue :\n\n%2\nVérifie les champs puis Valider.")
                .arg(p.size()).arg(detail));
    });
    connect(m_fFormeEff, &QPushButton::clicked, this, [this]{
        if (m_lectureSeule) return;
        m_profilForm.clear();
        majLblForme();
        if (m_fPreview) m_fPreview->setForme(m_profilForm);
    });

    // Annuler : recharger les données de l'outil sélectionné
    connect(m_fAnnuler, &QPushButton::clicked, this, [this]{
        int r = currentSourceRow();
        if (r >= 0) loadToolToForm(m_model->toolAt(r));
    });

    // Valider : écrire les valeurs du formulaire dans ToolData + save
    connect(m_fValider, &QPushButton::clicked, this, [this]{
        // On retrouve l'outil par son NUMÉRO T (stable), pas par l'index
        // de ligne : le tri (sortByT) peut avoir réordonné m_tools, donc
        // l'index n'est pas fiable, alors que le T l'est toujours.
        if (m_currentT < 1) return;
        // ensureTool : un outil créé par « Nouveau » n'existe encore que
        // dans le tableau affiché, pas dans la base -> avant, Valider ne
        // faisait rien et l'outil n'était jamais enregistré.
        ToolData *pd = ToolDatabase::instance().ensureTool(m_currentT);
        if (!pd) return;
        ToolData &d = *pd;
        d.description   = m_fNom->text();
        d.toolType      = ToolData::toolTypeFromIndex(m_fType->currentIndex());
        // Longueur physique de l'outil : propre à EazyNC, jamais envoyée
        // à CNC12 (la hauteur H reste celle mesurée par CNC12).
        // cotes affichées (mm ou pouces) -> mm ; une valeur inchangée garde sa valeur exacte
        auto lg = [](QLineEdit *f, double ancien) { return Unites::lireMm(f->text().replace(',', '.').toDouble(), ancien); };
        d.Ltotale       = lg(m_fLong, d.Ltotale);
        d.Routil        = lg(m_fR, d.Routil);
        d.LsousPince    = lg(m_fLsousPince, d.LsousPince);
        d.Lu            = lg(m_fLu, d.Lu);
        d.Lcoupe        = lg(m_fLcoupe, d.Lcoupe);
        d.rayonQueue    = lg(m_fRayonQueue, d.rayonQueue);
        d.profil        = m_profilForm;
        d.Routil2       = lg(m_fR2, d.Routil2);
        d.REpaulement   = lg(m_fREpaulement, d.REpaulement);
        d.AnglePointe   = m_fAnglePointe->text().toDouble();
        d.rayonPointe   = lg(m_fRayonPointe, d.rayonPointe);
        d.angleRampe    = m_fAngleRampe->text().toDouble();
        d.pitch         = lg(m_fPitch, d.pitch);
        d.nbDents       = m_fNbDents->text().toInt();
        d.nbFilets      = (m_fFilPlus && m_fFilPlus->isChecked()) ? qMax(2, m_fNbFilets->text().toInt()) : 1;
        d.DL            = lg(m_fDL, d.DL);
        d.DR            = lg(m_fDR, d.DR);
        d.jaugeMode     = qBound(0, m_fJauge->currentIndex(), 3);
        d.jaugeValeur   = d.jaugeMode == 3 ? qMax(0.0, lg(m_fJaugeVal, d.jaugeValeur)) : 0.0;
        d.matiere       = m_fMatiere->currentData().toString();
        d.plaquettes    = m_fPlaquettes->isChecked();
        d.plaqDesignation = m_fPlaqDesig->text().trimmed();
        d.plaqNuance    = m_fPlaqNuance->text().trimmed();
        d.angleAttaque  = m_fAngleAttaque->text().trimmed().isEmpty() ? 90.0 : qBound(0.0, m_fAngleAttaque->text().toDouble(), 90.0);
        d.vcCatalogue   = qMax(0.0, m_fVcCat->text().toDouble());
        d.fzCatalogue   = qMax(0.0, m_fFzCat->text().toDouble());
        // Longueur : CNC12 en est maître (macro M6) -> on garde sa valeur
        ToolDatabase::instance().save();
        bool versCnc = false;
        if (ToolDatabase::instance().cnc12Connecte())
            versCnc = ToolDatabase::instance().writeToolToCentroid(d);
        // Repaint de toute la table (l'outil peut avoir changé de place
        // après un tri interne au save).
        m_model->reload();
        if (m_lblInfo) m_lblInfo->setText("✓  Outil T" + QString::number(m_currentT) + " enregistré"
            + (ToolDatabase::instance().cnc12Connecte()
                   ? (versCnc ? QString::fromUtf8(" · nom et Ø envoyés à CNC12") : QString::fromUtf8(" · ⚠ envoi CNC12 échoué"))
                   : QString()));
    });

    // ── Câblage temps réel : à chaque modif de champ, on rafraîchit
    //  le dessin dynamique de l'outil (façon BrutPreviewWidget).
    auto refreshPreview = [this]{
        if (!m_fPreview) return;
        m_fPreview->setProfil(Unites::mm(m_fLong->text().toDouble()), Unites::mm(m_fRayonQueue->text().toDouble()),
                              Unites::mm(m_fREpaulement->text().toDouble()), Unites::mm(m_fLsousPince->text().toDouble()));
        m_fPreview->setTool(
            ToolData::toolTypeFromIndex(m_fType->currentIndex()),
            Unites::mm(m_fR->text().toDouble()),
            Unites::mm(m_fR2->text().toDouble()),
            Unites::mm(m_fLu->text().toDouble()),
            Unites::mm(m_fLcoupe->text().toDouble()),
            m_fAnglePointe->text().toDouble(),
            Unites::mm(m_fRayonPointe->text().toDouble()),
            m_fNbDents->text().toInt());
    };
    for (QLineEdit *le : { m_fR, m_fR2, m_fLu, m_fLcoupe,
                           m_fAnglePointe, m_fRayonPointe, m_fNbDents,
                           m_fLong, m_fRayonQueue, m_fREpaulement, m_fLsousPince })
        connect(le, &QLineEdit::textChanged, this, [refreshPreview](const QString&){
            refreshPreview();
        });
    connect(m_fType, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this, refreshPreview](int){ refreshPreview(); majLigneFiletage(); });
    connect(m_fPitch, &QLineEdit::textChanged, this, [this](const QString &t){
        if (m_fPreview) m_fPreview->setPitch(QString(t).replace(',', '.').toDouble());
    });
    connect(m_fNbFilets, &QLineEdit::textChanged, this, [this](const QString &){ majLigneFiletage(); });
    majLigneFiletage();
}

// Ligne « Filetage normalisé » : seulement pour un taraud ou une fraise à fileter
void ToolTableDialog::majLigneFiletage()
{
    if (!m_fFilRow || !m_fType) return;
    const auto t = ToolData::toolTypeFromIndex(m_fType->currentIndex());
    const bool fil = (t == ToolData::FraiseFileter);
    const bool plus = fil && m_fFilPlus && m_fFilPlus->isChecked();
    auto ligne = [](QLineEdit *le, bool vis) {
        if (!le) return;
        le->setVisible(vis);
        if (auto *l = qobject_cast<QWidget*>(le->property("libelle").value<QObject*>())) l->setVisible(vis);
    };
    if (m_fFilTypeRow) m_fFilTypeRow->setVisible(fil);
    ligne(m_fNbFilets, plus);
    // Seulement les champs utiles pour chaque type d'outil (24/12/2026)
    using TD = ToolData;
    const bool autre = (t == TD::Autre);
    auto parmi = [t](std::initializer_list<TD::ToolType> l) { for (auto x : l) if (x == t) return true; return false; };
    ligne(m_fAnglePointe, autre || parmi({TD::Foret, TD::Conique, TD::FraiseFileter}));
    ligne(m_fR2,          autre || parmi({TD::Fraise2T, TD::Fraise4T, TD::Torique}));
    ligne(m_fRayonPointe, autre || parmi({TD::Foret, TD::Conique}));
    ligne(m_fAngleRampe,  autre || parmi({TD::Fraise2T, TD::Fraise4T, TD::Torique, TD::Boule, TD::Conique}));
    ligne(m_fNbDents,     t != TD::Taraud);
    // pas : taraud, fraise à plusieurs filets (une fraise à un filet fait tous les pas)
    ligne(m_fPitch, autre || t == TD::Taraud || plus);
    m_fFilRow->setVisible(t == ToolData::Taraud || plus);
    // angle de la dent pour la fraise à fileter (60 métrique, 55 Whitworth…)
    if (auto *l = qobject_cast<QLabel*>(m_fAnglePointe->property("libelle").value<QObject*>()))
        l->setText(fil ? QString::fromUtf8("Angle de la dent (°)") : QString::fromUtf8("Angle de pointe (°)"));
    m_fAnglePointe->setPlaceholderText(fil ? QString::fromUtf8("60 métrique, 55 Whitworth…") : QString());
    if (m_fPreview) m_fPreview->setFilets(plus ? qMax(2, m_fNbFilets->text().toInt()) : 1);
}

// ═══════════════════════════════════════════════════════════════
//  majJauge — le décalage se calcule depuis R / R2, sauf en valeur libre
// ═══════════════════════════════════════════════════════════════
void ToolTableDialog::majJauge()
{
    if (!m_fJauge || !m_fJaugeVal) return;
    const int mode = m_fJauge->currentIndex();
    const double R = m_fR->text().toDouble(), R2 = m_fR2->text().toDouble();
    const bool libre = (mode == 3);
    m_fJaugeVal->setReadOnly(!libre || m_lectureSeule);
    m_fJaugeVal->setEnabled(mode != 0);
    if (!libre) {
        const double v = mode == 1 ? R : mode == 2 ? qMax(0.0, R - R2) : 0.0;
        m_fJaugeVal->setText(mode == 0 ? QString() : QString::number(v, 'f', Unites::pouces() ? 4 : 3));   // R, R2 déjà affichés
    }
    if (mode == 2 && R2 <= 1e-9)
        m_fJaugeVal->setToolTip(QString::fromUtf8("R2 vide : renseigner le rayon de bec (R2) de la grande avance"));
    else
        m_fJaugeVal->setToolTip(QString::fromUtf8("Décalage en X+ au-dessus du palpeur d'outil avant de palper la longueur"));
}

// ═══════════════════════════════════════════════════════════════
//  loadToolToForm — remplit le formulaire de droite avec les
//  données de l'outil sélectionné dans la liste, et rafraîchit
//  le dessin dynamique.
// ═══════════════════════════════════════════════════════════════
void ToolTableDialog::loadToolToForm(const ToolData &t)
{
    if (!m_formPanel) return;
    m_currentT = t.T;   // mémorise l'outil chargé (par son T, stable au tri)
    auto numOrEmpty = [](double v, int dec = 3) -> QString {
        return v > 1e-9 ? Unites::nb(v, dec) : QString();              // mm ou pouces
    };
    m_fT->setText(QString::number(t.T));
    m_fNom->setText(t.description);
    m_fType->setCurrentIndex(ToolData::toolTypeToIndex(t.toolType));

    m_fLong->setText(numOrEmpty(t.Ltotale));
    m_fLong->setReadOnly(m_lectureSeule);
    m_fLong->setToolTip(QString::fromUtf8("Longueur physique de l'outil (n'est pas envoyée à CNC12 : "
                                          "la hauteur H reste celle mesurée par CNC12)"));
    m_fR->setText(Unites::nb(t.Routil));

    m_fLsousPince->setText(numOrEmpty(t.LsousPince));
    m_fLu->setText(numOrEmpty(t.Lu));
    m_fLcoupe->setText(numOrEmpty(t.Lcoupe));
    m_fRayonQueue->setText(numOrEmpty(t.rayonQueue));
    m_profilForm = t.profil;
    majLblForme();
    if (m_fPreview) m_fPreview->setForme(m_profilForm);
    m_fR2->setText(numOrEmpty(t.Routil2));
    m_fREpaulement->setText(numOrEmpty(t.REpaulement));

    m_fAnglePointe->setText(t.AnglePointe > 1e-9
                            ? QString::number(t.AnglePointe, 'f', 1) : QString());
    m_fRayonPointe->setText(numOrEmpty(t.rayonPointe));
    m_fAngleRampe->setText(QString::number(t.angleRampe, 'f', 1));
    m_fPitch->setText(numOrEmpty(t.pitch));
    if (m_fPreview) m_fPreview->setPitch(t.pitch);
    m_fNbDents->setText(t.nbDents > 0 ? QString::number(t.nbDents) : QString());
    if (m_fFilUn) {
        (t.nbFilets > 1 ? m_fFilPlus : m_fFilUn)->setChecked(true);
        m_fNbFilets->setText(t.nbFilets > 1 ? QString::number(t.nbFilets) : QString());
        if (m_fPreview) m_fPreview->setFilets(t.nbFilets);
    }
    majLigneFiletage();

    m_fDL->setText(t.DL != 0.0 ? Unites::nb(t.DL) : QString());
    m_fDR->setText(t.DR != 0.0 ? Unites::nb(t.DR) : QString());
    m_fJaugeVal->setText(t.jaugeMode == 3 ? Unites::nb(t.jaugeValeur) : QString());
    m_fJauge->setCurrentIndex(qBound(0, t.jaugeMode, 3));
    majJauge();
    {
        const int im = m_fMatiere->findData(t.matiere);
        m_fMatiere->setCurrentIndex(im >= 0 ? im : 0);
        m_fPlaquettes->setChecked(t.plaquettes);
        m_fPlaqBox->setVisible(t.plaquettes);
        m_fPlaqDesig->setText(t.plaqDesignation);
        m_fPlaqNuance->setText(t.plaqNuance);
        m_fAngleAttaque->setText(t.plaquettes ? QString::number(t.angleAttaque, 'g', 4) : QString());
        m_fVcCat->setText(t.vcCatalogue > 0 ? QString::number(t.vcCatalogue, 'g', 6) : QString());
        m_fFzCat->setText(t.fzCatalogue > 0 ? QString::number(t.fzCatalogue, 'g', 6) : QString());
    }

    if (m_fPreview)
        m_fPreview->setProfil(t.Ltotale, t.rayonQueue, t.REpaulement, t.LsousPince);
        m_fPreview->setTool(t.toolType, t.Routil, t.Routil2,
                            t.Lu, t.Lcoupe,
                            t.AnglePointe, t.rayonPointe, t.nbDents);
    Unites::adapterTextes(m_formPanel);                // pouces : « mm » -> « in »
}

// ═══════════════════════════════════════════════════════════════
//  eventFilter — quand un champ du formulaire reçoit le focus,
//  on met à jour l'icône d'aide à droite (cadre helpFrame).
//  Chaque QLineEdit porte une propriété "helpKey" qui donne le
//  nom du PNG à charger (ex. helpKey="L" -> :/help/help_L.png).
// ═══════════════════════════════════════════════════════════════
// Nom de sous-dossier d'icônes d'aide selon le type d'outil.
//   Les icônes spécifiques au type vivent dans :/help/{dossier}/help_X.png
//   et une version générique de secours dans :/help/help_X.png
static QString helpTypeDir(ToolData::ToolType t)
{
    switch (t) {
    case ToolData::Fraise2T: return "fraise2t";
    case ToolData::Fraise4T: return "fraise4t";
    case ToolData::Foret:    return "foret";
    case ToolData::Torique:  return "torique";
    case ToolData::Boule:    return "boule";
    case ToolData::Conique:  return "conique";
    case ToolData::Taraud:   return "taraud";
    case ToolData::Alesoir:  return "alesoir";
    case ToolData::FraiseFileter: return "fraise_fileter";
    default:                 return "autre";
    }
}

bool ToolTableDialog::eventFilter(QObject *obj, QEvent *e)
{
    // On observe seulement le focus, on ne consomme aucun event :
    //   return false (et NON QDialog::eventFilter) pour que tous les
    //   events (clavier, souris) continuent leur route vers le QLineEdit.
    if (e->type() == QEvent::FocusIn) {
        QVariant v = obj->property("helpKey");
        if (v.isValid()) {
            QLabel *help = m_formPanel
                ? m_formPanel->findChild<QLabel*>("helpFrame")
                : nullptr;
            if (help) {
                QString key = v.toString();
                // 1. on tente l'icône spécifique au type d'outil courant
                ToolData::ToolType type =
                    ToolData::toolTypeFromIndex(m_fType->currentIndex());
                QString dir  = helpTypeDir(type);
                QPixmap px(QString(":/help/%1/help_%2.png").arg(dir, key));
                // 2. fallback : icône générique commune
                if (px.isNull())
                    px.load(QString(":/help/help_%1.png").arg(key));

                if (!px.isNull()) {
                    help->setPixmap(px.scaled(help->size() - QSize(20,20),
                                              Qt::KeepAspectRatio,
                                              Qt::SmoothTransformation));
                } else {
                    help->setPixmap(QPixmap());  // efface l'ancienne image
                    help->setText(QString("(Aide : help_%1.png\n"
                                          " à créer)").arg(key));
                }
            }
        }
    }
    return false;  // ne JAMAIS consommer — laisser passer au QLineEdit
}


void ToolTableDialog::majLblForme()
{
    if (!m_lblForme) return;
    if (m_profilForm.size() < 2) { m_lblForme->setText(QString()); return; }
    m_lblForme->setText(QString::fromUtf8("Forme STL : pointe Ø%1, queue Ø%2, %3 points")
                            .arg(2 * m_profilForm.first().y(), 0, 'f', 3)
                            .arg(2 * m_profilForm.last().y(), 0, 'f', 2)
                            .arg(m_profilForm.size()));
}


// Dessin de la forme réelle (STL) : silhouette de révolution, partie
// coupante en foncé. La queue longue est raccourcie (coupure) pour que la
// pointe reste lisible.
void ToolPreviewWidget::dessinerForme(QPainter &p)
{
    const int W = width(), H = height();
    const int margin = 30;
    const double cx = W / 2.0;
    const double hFin = m_forme.last().x();
    double rMax = 0; for (const QPointF &q : m_forme) rMax = qMax(rMax, q.y());
    // hauteur où le corps atteint la queue
    double hQueue = hFin;
    for (const QPointF &q : m_forme) if (q.y() >= rMax - 1e-3) { hQueue = q.x(); break; }
    const double hVue = qMin(hFin, qMax(hQueue * 1.8, hQueue + 2.0));   // on montre la pointe + un peu de queue
    const bool coupe = hVue < hFin - 1e-6;
    double sx = (W - 2.0 * margin - 120) / (2.0 * rMax);
    double sy = (H - 2.0 * margin - (coupe ? 16 : 0)) / hVue;
    double s = qMin(sx, sy); if (s <= 0) s = 1.0;
    const double yTip = margin + (coupe ? 16 : 0) + hVue * s;
    auto yAt = [&](double h) { return yTip - qMin(h, hVue) * s; };
    QPolygonF pol;
    for (const QPointF &q : m_forme) { if (q.x() > hVue) break; pol << QPointF(cx + q.y() * s, yAt(q.x())); }
    if (m_forme.last().x() > hVue) pol << QPointF(cx + rMax * s, yAt(hVue));
    for (int i = pol.size() - 1; i >= 0; --i) pol << QPointF(2 * cx - pol[i].x(), pol[i].y());
    p.setPen(QPen(QColor(0x2a, 0x2e, 0x34), 1.5));
    p.setBrush(QColor(0xc8, 0xcc, 0xd2));
    p.drawPolygon(pol);
    // partie coupante (jusqu'à Lc) en foncé
    const double lc = (m_Lcoupe > 0) ? qMin(m_Lcoupe, hVue) : 0.0;
    if (lc > 0) {
        p.save();
        p.setClipRect(QRectF(0, yAt(lc), W, yTip - yAt(lc) + 2));
        p.setBrush(QColor(0x2a, 0x2e, 0x34));
        p.drawPolygon(pol);
        p.restore();
    }
    if (coupe) {    // queue coupée
        p.setPen(QPen(QColor(0x2a, 0x2e, 0x34), 1.0, Qt::DashLine));
        p.drawLine(QPointF(cx - rMax * s - 6, yAt(hVue) - 4), QPointF(cx + rMax * s + 6, yAt(hVue) - 4));
    }
    // cotes
    p.setPen(QColor(0x30, 0x30, 0x30));
    QFont f = p.font(); f.setPointSizeF(9); p.setFont(f);
    const double xT = cx + rMax * s + 8;
    double yTexte = 1e9;                       // les textes ne se chevauchent pas
    for (const QPointF &q : m_forme) {
        if (q.x() > hVue + 1e-6) break;
        const double y = yAt(q.x());
        const double yt = qMin(y + 4, yTexte - 12);
        yTexte = yt;
        p.drawLine(QPointF(cx + q.y() * s, y), QPointF(xT - 2, yt - 4));
        p.drawText(QPointF(xT, yt), QString::fromUtf8("h%1 Ø%2").arg(q.x(), 0, 'f', 2).arg(2 * q.y(), 0, 'f', 2));
    }
    p.drawText(QPointF(margin / 2.0, margin - 6), QString::fromUtf8("Forme STL — L %1").arg(hFin, 0, 'f', 1));
}
