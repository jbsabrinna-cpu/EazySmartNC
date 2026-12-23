// ═══════════════════════════════════════════════════════════════
//  contoureditor.cpp — Éditeur de contour EazyNC
// ═══════════════════════════════════════════════════════════════
#include "contoureditor.h"
#include "unites.h"
#include "translator.h"
#include <QWheelEvent>
#include <QMouseEvent>
#include <QScrollBar>
#include <QPainter>
#include <QGraphicsPathItem>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsRectItem>
#include <QFont>
#include <QInputDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QApplication>
#include <QPalette>
#include <QTimer>
#include <QSignalBlocker>
#include <QStringList>
#include <QtMath>
#include <cmath>
#include "eazyfiledialog.h"

// ═══════════════════════════════════════════════════════════════
//  ContourEditorView
// ═══════════════════════════════════════════════════════════════
ContourEditorView::ContourEditorView(QWidget *parent)
    : QGraphicsView(parent), m_panning(false), m_panMoved(false),
      m_panButton(Qt::MiddleButton)
{
    setCursor(Qt::CrossCursor);
    setRenderHint(QPainter::Antialiasing);
    setDragMode(NoDrag);
    setTransformationAnchor(AnchorUnderMouse);
    setResizeAnchor(AnchorUnderMouse);
    setBackgroundBrush(QColor(10,12,18));
    setFrameShape(QFrame::NoFrame);
    setMouseTracking(true);
}

void ContourEditorView::fitAll()
{
    if(!scene()) return;
    QRectF r = scene()->itemsBoundingRect();
    if(r.isEmpty()) return;
    r.adjust(-r.width()*0.1,-r.height()*0.1,
             r.width()*0.1, r.height()*0.1);
    fitInView(r, Qt::KeepAspectRatio);
}

void ContourEditorView::wheelEvent(QWheelEvent *e)
{
    // Zoom centré sur la position du curseur
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    double f = e->angleDelta().y() > 0 ? 1.15 : 1.0/1.15;
    scale(f, f);
    setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    e->accept();
}

// Distance d'un clic à un élément dessiné (tracé réel, pas son rectangle)
static double distanceItem(QGraphicsItem *it, const QPointF &sp)
{
    if (auto *pi = qgraphicsitem_cast<QGraphicsPathItem*>(it)) {
        const QPainterPath &pa = pi->path();
        double best = 1e30;
        for (int i = 1; i < pa.elementCount(); ++i) {
            QPointF a = pa.elementAt(i-1), b = pa.elementAt(i);
            double dx=b.x()-a.x(), dy=b.y()-a.y(), L2=dx*dx+dy*dy;
            double t = L2 > 1e-12 ? ((sp.x()-a.x())*dx+(sp.y()-a.y())*dy)/L2 : 0.0;
            t = qBound(0.0, t, 1.0);
            best = qMin(best, std::hypot(sp.x()-a.x()-t*dx, sp.y()-a.y()-t*dy));
        }
        return best;
    }
    QRectF br = it->sceneBoundingRect();
    return std::hypot(sp.x()-br.center().x(), sp.y()-br.center().y());
}

void ContourEditorView::mousePressEvent(QMouseEvent *e)
{
    // Pan : bouton milieu OU clic droit
    if(e->button()==Qt::MiddleButton || e->button()==Qt::RightButton){
        m_panning   = true;
        m_panStart  = e->pos();
        m_panButton = e->button();
        setCursor(Qt::ClosedHandCursor);
        e->accept(); return;
    }
    // Clic gauche : recherche élément le plus proche pour sélection
    if(e->button()==Qt::LeftButton && scene()){
        QPointF sp = mapToScene(e->pos());
        const double tolPx = 8.0;
        // Convertir 8px en unités scène (transform peut varier selon zoom)
        QPointF dxScene = mapToScene(QPoint(int(tolPx),0)) - mapToScene(QPoint(0,0));
        double tolScene = std::max(std::abs(dxScene.x()), std::abs(dxScene.y()));
        if (tolScene < 0.001) tolScene = 0.5;

        int bestIdx = -1; double bestDist = tolScene*1.5;
        const auto items = scene()->items(QRectF(sp.x()-tolScene, sp.y()-tolScene,
                                                  tolScene*2, tolScene*2));
        for(QGraphicsItem *it : items){
            QVariant v = it->data(0);
            if(!v.isValid()) continue;
            int idx = v.toInt();
            double d = distanceItem(it, sp);
            if(d < bestDist){ bestDist = d; bestIdx = idx; }
        }
        if(bestIdx >= 0){
            emit elementClicked(bestIdx);
            e->accept(); return;
        }
    }
    QGraphicsView::mousePressEvent(e);
}

void ContourEditorView::mouseDoubleClickEvent(QMouseEvent *e)
{
    if(e->button()==Qt::LeftButton && scene()){
        QPointF sp = mapToScene(e->pos());
        const double tolPx = 8.0;
        QPointF dxScene = mapToScene(QPoint(int(tolPx),0)) - mapToScene(QPoint(0,0));
        double tolScene = std::max(std::abs(dxScene.x()), std::abs(dxScene.y()));
        if (tolScene < 0.001) tolScene = 0.5;

        int bestIdx = -1; double bestDist = tolScene*1.5;
        const auto items = scene()->items(QRectF(sp.x()-tolScene, sp.y()-tolScene,
                                                  tolScene*2, tolScene*2));
        for(QGraphicsItem *it : items){
            QVariant v = it->data(0);
            if(!v.isValid()) continue;
            int idx = v.toInt();
            double d = distanceItem(it, sp);
            if(d < bestDist){ bestDist = d; bestIdx = idx; }
        }
        if(bestIdx >= 0){
            emit elementDoubleClicked(bestIdx);
            e->accept(); return;
        }
    }
    QGraphicsView::mouseDoubleClickEvent(e);
}

void ContourEditorView::mouseMoveEvent(QMouseEvent *e)
{
    if(m_panning){
        QPoint d = e->pos() - m_panStart;
        m_panStart = e->pos();
        horizontalScrollBar()->setValue(horizontalScrollBar()->value() - d.x());
        verticalScrollBar()->setValue  (verticalScrollBar()->value()   - d.y());
        m_panMoved = true;
        e->accept(); return;
    }
    emit cursorMoved(mapToScene(e->pos()));
    QGraphicsView::mouseMoveEvent(e);
}

void ContourEditorView::mouseReleaseEvent(QMouseEvent *e)
{
    if(m_panning && e->button()==m_panButton){
        m_panning = false;
        setCursor(Qt::CrossCursor);
        // Clic droit sans mouvement → émettre signal pour snap X/Y
        if(e->button()==Qt::RightButton && !m_panMoved)
            emit rightClicked(mapToScene(e->pos()));
        m_panMoved = false;
        e->accept(); return;
    }
    QGraphicsView::mouseReleaseEvent(e);
}

// ═══════════════════════════════════════════════════════════════
//  ContourEditor — construction
// ═══════════════════════════════════════════════════════════════
ContourEditor::ContourEditor(QWidget *parent)
    : QWidget(parent)
{
    buildUi();
    applyStyle();
    rebuildScene();
}

void ContourEditor::buildUi()
{
    auto *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(0,0,0,0);
    mainLay->setSpacing(0);

    // ── Toolbar ──────────────────────────────────────────────
    buildToolbar();
    mainLay->addWidget(m_toolbar);

    // ── Splitter horizontal : dialogue gauche / vue droite ───
    auto *hSplit = new QSplitter(Qt::Horizontal);

    // ── Panneau dialogue gauche — formulaire tout-en-un ─────────
    m_dlgPanel = new QWidget;
    m_dlgPanel->setFixedWidth(430);
    m_dlgPanel->setAutoFillBackground(true);
    QPalette dlgPal = m_dlgPanel->palette();
    dlgPal.setColor(QPalette::Window, QColor(0x0e,0x0e,0x1e));
    m_dlgPanel->setPalette(dlgPal);
    auto *dlgLay = new QVBoxLayout(m_dlgPanel);
    dlgLay->setContentsMargins(10,10,10,10);
    dlgLay->setSpacing(8);

    // Titre type d'élément
    m_lblElement = new QLabel("── Choisir un élément ──");
    m_lblElement->setStyleSheet(
        "font-size:13px;font-weight:700;color:#88ccff;"
        "background:transparent;padding:4px 0 6px 0;"
        "border-bottom:2px solid #2a3a6a;");
    dlgLay->addWidget(m_lblElement);

    // Zone formulaire (remplie dynamiquement par buildForm)
    m_formWidget = new QWidget;
    m_formLay    = new QVBoxLayout(m_formWidget);
    m_formLay->setContentsMargins(0,4,0,0);
    m_formLay->setSpacing(8);
    dlgLay->addWidget(m_formWidget);

    // Bouton ENT — valide tout le formulaire d'un coup
    m_btnEnt = new QPushButton("  ENT ↵  Valider");
    m_btnEnt->setFixedHeight(42);
    m_btnEnt->setStyleSheet(
        "QPushButton{background:#1a50a0;color:#ffffff;border:2px solid #4488ee;"
        "border-radius:5px;font-size:14px;font-weight:700;}"
        "QPushButton:hover{background:#2060bb;}"
        "QPushButton:pressed{background:#0a3070;}");
    dlgLay->addWidget(m_btnEnt);

    // Erreurs (rouge) et état du contour (fermé / ouvert)
    m_lblErr = new QLabel;
    m_lblErr->setWordWrap(true);
    m_lblErr->setStyleSheet("font-size:12px;font-weight:700;color:#ff6060;background:transparent;");
    dlgLay->addWidget(m_lblErr);
    m_lblEtat = new QLabel;
    m_lblEtat->setWordWrap(true);
    m_lblEtat->setStyleSheet("font-size:12px;background:transparent;");
    dlgLay->addWidget(m_lblEtat);
    // Liste des éléments du contour : dans la colonne de gauche,
    // sous la saisie, sur toute la hauteur restante
    m_list = new QListWidget;
    m_list->setStyleSheet(
        "QListWidget{background:#080810;color:#d0d8ff;border:1px solid #2a3a6a;"
        "font-size:13px;font-family:monospace;}"
        "QListWidget::item{padding:4px 6px;border-bottom:1px solid #1a1a2e;}"
        "QListWidget::item:selected{background:#1a50a0;color:#ffffff;}");
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    dlgLay->addWidget(m_list, 1);

    // Astuce curseur
    auto *lblHint2 = new QLabel("Clic droit \u2192 X/Y");
    lblHint2->setStyleSheet("font-size:10px;color:#445566;background:transparent;");
    lblHint2->setAlignment(Qt::AlignCenter);
    dlgLay->addWidget(lblHint2);

    hSplit->addWidget(m_dlgPanel);

    // ── Zone droite : vue + liste ─────────────────────────────
    auto *rightWidget = new QWidget;
    auto *rightLay    = new QVBoxLayout(rightWidget);
    rightLay->setContentsMargins(0,0,0,0);
    rightLay->setSpacing(0);

    // Vue graphique
    m_scene = new QGraphicsScene(this);
    m_view  = new ContourEditorView(this);
    m_view->setScene(m_scene);
    m_view->setMouseTracking(true);
    // Bloquer la propagation de Enter vers le QDialog parent
    setFocusPolicy(Qt::StrongFocus);

    m_view->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    rightLay->addWidget(m_view, 3);

    hSplit->addWidget(rightWidget);
    hSplit->setStretchFactor(0,0);
    hSplit->setStretchFactor(1,1);
    mainLay->addWidget(hSplit, 1);

    // ── Barre de statut ───────────────────────────────────────
    auto *statusBar = new QWidget;
    statusBar->setFixedHeight(22);
    statusBar->setStyleSheet("background:#0a0a14;border-top:1px solid #363650;");
    auto *sLay = new QHBoxLayout(statusBar);
    sLay->setContentsMargins(8,0,8,0);
    m_lblCoords = new QLabel("X: 0.000   Y: 0.000");
    m_lblCoords->setStyleSheet("font-size:11px;color:#667799;font-family:monospace;");
    sLay->addWidget(m_lblCoords);
    sLay->addStretch();
    auto *lblHint = new QLabel("Molette = zoom  |  Bouton milieu = pan  |  F = tout voir");
    lblHint->setStyleSheet("font-size:10px;color:#445566;");
    sLay->addWidget(lblHint);
    mainLay->addWidget(statusBar);

    // ── Connexions ────────────────────────────────────────────
    connect(m_btnEnt, &QPushButton::clicked, this, &ContourEditor::onValidate);
    connect(m_view, &ContourEditorView::cursorMoved, this, [this](QPointF p){
        m_lastCursor = QPointF(p.x(), -p.y());  // coordonnées réelles
        m_lblCoords->setText(QString("X: %1   Y: %2")
                                 .arg(Unites::nb(p.x()),8).arg(Unites::nb(-p.y()),8));
    });
    // Clic droit sur la vue → injecter les coordonnées dans X/Y
    m_view->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_view, &QWidget::customContextMenuRequested, this, [this](const QPoint &vp){
        QPointF sp = m_view->mapToScene(vp);
        double rx = sp.x(), ry = -sp.y();
        if(m_fldX){ m_fldX->setText(Unites::nb(rx)); }
        if(m_fldY){ m_fldY->setText(Unites::nb(ry)); }
        if(m_btnIX) m_btnIX->setChecked(false);
        if(m_btnIY) m_btnIY->setChecked(false);
        if(m_fldPR) m_fldPR->clear();
        if(m_fldPA) m_fldPA->clear();
        if(m_fldLEN) m_fldLEN->clear();
        if(m_fldAN)  m_fldAN->clear();
        if(m_fldX) m_fldX->setFocus();
        drawCurrentPreview();
    });
    // Clic liste → surligner élément dans la scène + centrer
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row){
        m_actDelSel->setEnabled(row >= 0);
        rebuildScene();
        if(row >= 0 && row < m_contour.elements.size()){
            QPointF q = pointElement(row);
            m_view->centerOn(q.x(), -q.y());
        }
    });
    connect(m_list, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item){
        onListDoubleClicked(m_list->row(item));
    });

    // ── Clic sur élément du dessin → sélection liste ─────────────
    connect(m_view, &ContourEditorView::elementClicked, this, [this](int idx){
        if(idx >= 0 && idx < m_contour.elements.size()){
            m_list->setCurrentRow(idx);  // déclenche currentRowChanged → repeint en jaune
        }
    });
    // ── Double-clic sur élément du dessin → édition ──────────────
    connect(m_view, &ContourEditorView::elementDoubleClicked, this, [this](int idx){
        if(idx >= 0 && idx < m_contour.elements.size()){
            m_list->setCurrentRow(idx);
            onListDoubleClicked(idx);
        }
    });

    // Raccourci F = fit all
    auto *actFit = new QAction(this);
    actFit->setShortcut(Qt::Key_F);
    addAction(actFit);
    connect(actFit, &QAction::triggered, this, [this]{ m_view->fitAll(); });
}

void ContourEditor::buildToolbar()
{
    m_toolbar = new QToolBar(this);
    m_toolbar->setStyleSheet(
        "QToolBar{background:#0e0e1e;border-bottom:2px solid #2a2a50;"
        "spacing:4px;padding:4px 8px;}"
        "QToolButton{color:#d0d8ff;background:#181828;border:1px solid #2a2a48;"
        "border-radius:4px;padding:5px 16px;font-size:13px;font-weight:700;""min-width:40px;}"
        "QToolButton:hover{background:#20203c;border-color:#4a4a80;}"
        "QToolButton:checked{background:#1a50a0;border-color:#5090ff;""color:#ffffff;font-size:14px;}"
        );

    auto addAct=[&](const QString &label, const QString &tip, ContourElement::Type t) -> QAction* {
        QAction *a = m_toolbar->addAction(label);
        a->setToolTip(tip);
        a->setCheckable(true);
        connect(a, &QAction::triggered, this, [this,t,a](bool ch){
            if(ch) startElement(t);
            else   cancelElement();
        });
        return a;
    };

    m_actL   = addAct("L",   "Droite — point final X Y",                ContourElement::L);
    m_actCHF = addAct("CHF", "Chanfrein — longueur",                    ContourElement::CHF);
    m_actRND = addAct("RND", "Arrondi d'angle — rayon",                 ContourElement::RND);
    m_actCC  = addAct("CC",  "Centre de cercle — X Y",                  ContourElement::CC);
    m_actC   = addAct("C",   "Arc (centre CC) — X Y DR+/-",             ContourElement::C);
    m_actCR  = addAct("CR",  "Arc (rayon) — X Y R DR+/-",               ContourElement::CR);
    m_actCT  = addAct("CT",  "Arc tangentiel — X Y",                    ContourElement::CT);

    m_toolbar->addSeparator();

    m_actDel = m_toolbar->addAction("← Annuler");
    m_actDel->setToolTip("Supprimer le dernier élément (DEL)");
    connect(m_actDel, &QAction::triggered, this, &ContourEditor::onDeleteLast);

    m_actDelSel = m_toolbar->addAction("⌫ Supprimer");
    m_actDelSel->setToolTip("Supprimer l'élément sélectionné dans la liste");
    m_actDelSel->setEnabled(false);   // activé seulement quand un item est sélectionné
    connect(m_actDelSel, &QAction::triggered, this, [this]{
        int row = m_list->currentRow();
        if(row < 0 || row >= m_contour.elements.size()) return;
        if(m_editing && m_editingRow == row) cancelElement();
        m_contour.elements.removeAt(row);
        rebuildListWidget();
        if(!m_contour.elements.isEmpty())
            m_list->setCurrentRow(qMin(row, m_contour.elements.size()-1));
        rebuildScene();
        majEtat();
        emit contourChanged();
    });

    m_actFermer = m_toolbar->addAction("⟲ Fermer");
    m_actFermer->setToolTip("Fermer le contour : droite jusqu'au point de départ");
    connect(m_actFermer, &QAction::triggered, this, &ContourEditor::fermerContour);

    m_actClr = m_toolbar->addAction("⊘ Tout");
    m_actClr->setToolTip("Effacer tout le contour");
    connect(m_actClr, &QAction::triggered, this, &ContourEditor::onClearAll);

    m_toolbar->addSeparator();

    m_actSave = m_toolbar->addAction("💾 Sauvegarder");
    m_actSave->setToolTip("Sauvegarder le contour (.cnt)");
    connect(m_actSave, &QAction::triggered, this, [this]{
        // Contour déjà nommé : enregistré sous son nom, sans redemander
        if (!m_contour.filePath.isEmpty()) { save(m_contour.filePath); return; }
        QString p = EazyFileDialog::enregistrer(this, "Sauvegarder le contour", m_contour.filePath, ".cnt",
                                                m_contour.filePath);
        if(!p.isEmpty()) save(p);
    });

    // Grouper les actions de type (exclusif)
    QVector<QAction*> typeActs = {m_actL,m_actCHF,m_actRND,m_actCC,m_actC,m_actCR,m_actCT};
    for(QAction *a : typeActs){
        for(QAction *b : typeActs){
            if(a!=b) connect(a, &QAction::triggered, b, [b](bool){ b->setChecked(false); });
        }
    }
}

void ContourEditor::applyStyle()
{
    // Fond sombre global
    QPalette pal = palette();
    pal.setColor(QPalette::Window, QColor(0x0a,0x0a,0x14));
    pal.setColor(QPalette::WindowText, QColor(0xd0,0xd8,0xff));
    setPalette(pal);
    setAutoFillBackground(true);
    setStyleSheet(
        "ContourEditor{background:#0a0a14;}"
        "QSplitter{background:#0a0a14;}"
        "QSplitter::handle{background:#2a2a44;width:3px;}"
        );
}

// ═══════════════════════════════════════════════════════════════
//  buildForm — formulaire tout-en-un par type d'élément
// ═══════════════════════════════════════════════════════════════
static QLabel* mkLbl(const QString &t){
    auto *l = new QLabel(t);
    l->setStyleSheet("font-size:11px;color:#8899bb;background:transparent;");
    return l;
}
static QLineEdit* mkFld(const QString &ph="0"){
    auto *e = new QLineEdit;
    e->setPlaceholderText(ph);
    e->setStyleSheet(
        "QLineEdit{background:#1a1a2e;color:#e8eeff;border:1px solid #3a3a60;"
        "border-radius:4px;padding:5px 8px;font-size:14px;font-family:monospace;}"
        "QLineEdit:focus{border-color:#6688ff;background:#1e1e38;}");
    e->setFixedHeight(34);
    return e;
}

void ContourEditor::clearForm()
{
    // Nullifier les pointeurs membres AVANT tout
    m_fldX = m_fldY = m_fldR = m_fldLen = nullptr;
    m_btnDRplus = m_btnDRminus = nullptr;
    m_btnIX = m_btnIY = nullptr;
    m_fldPR = m_fldPA = nullptr;
    m_btnIPR = m_btnIPA = nullptr;
    m_fldLEN = m_fldAN = nullptr;

    // Approche conteneur : supprimer m_formWidget et en creer un nouveau.
    // Qt gere le cleanup de tous les enfants automatiquement via parent-child.
    // Evite tout probleme de signal pendant la destruction manuelle.
    if (m_formWidget && m_formLay) {
        // Retirer du layout parent avant de detruire
        m_formWidget->hide();
        m_formWidget->setParent(nullptr);
        m_formWidget->deleteLater();
    }

    // Recreer un formWidget vide
    m_formWidget = new QWidget(m_dlgPanel);
    m_formLay    = new QVBoxLayout(m_formWidget);
    m_formLay->setContentsMargins(0,4,0,0);
    m_formLay->setSpacing(8);

    // Reinserer dans le panneau dialogue (apres m_lblElement, avant m_btnEnt)
    // m_dlgPanel layout : lblElement(0), formWidget(1), btnEnt(2), stretch(3), hint(4)
    auto *panLay = qobject_cast<QVBoxLayout*>(m_dlgPanel->layout());
    if (panLay) {
        panLay->insertWidget(1, m_formWidget);
    }
    m_formWidget->show();
}

void ContourEditor::buildForm(ContourElement::Type t)
{
    // Pas de pré-remplissage : les champs restent vides. Si l'utilisateur
    // valide un champ vide, fvX/fvY (dans onValidate) garderont la coord
    // précédente. Permet la saisie partielle (ex: après X=49 Y=0,
    // saisir juste Y=-49 pour ligne droite verticale).
    clearForm();

    auto apercuDiffere = [this]{
        QTimer::singleShot(150, this, &ContourEditor::drawCurrentPreview);
    };
    // Bouton "I" (incrémental), comme sur la TNC
    auto mkI = [&](){
        auto *bI = new QPushButton("I");
        bI->setCheckable(true);
        bI->setFixedSize(34,34);
        bI->setFocusPolicy(Qt::NoFocus);
        bI->setToolTip(QString::fromUtf8("Incrémental : la valeur est ajoutée au point précédent"));
        bI->setStyleSheet(
            "QPushButton{background:#1a1a2e;color:#8899bb;border:1px solid #3a3a60;"
            "border-radius:4px;font-size:13px;font-weight:700;}"
            "QPushButton:checked{background:#c07000;color:#fff;border:2px solid #ffaa30;}");
        connect(bI, &QPushButton::toggled, this, apercuDiffere);
        return bI;
    };
    auto addXY = [&](const QString &lblX, const QString &lblY){
        auto ligne = [&](const QString &lbl, QLineEdit *&fld, QPushButton *&bI){
            auto *row = new QHBoxLayout; row->setSpacing(6);
            auto *l = mkLbl(lbl); l->setMinimumWidth(60);
            fld = mkFld("");
            fld->setPlaceholderText(QString::fromUtf8("inchangé"));
            bI = mkI();
            row->addWidget(l); row->addWidget(fld, 1); row->addWidget(bI);
            m_formLay->addLayout(row);
            connect(fld, &QLineEdit::textChanged, this, apercuDiffere);
        };
        ligne(lblX, m_fldX, m_btnIX);
        ligne(lblY, m_fldY, m_btnIY);
        // Return key passe X→Y→ENT
        connect(m_fldX, &QLineEdit::returnPressed, this, [this]{
            m_fldY->setFocus(); m_fldY->selectAll();
        });
        connect(m_fldY, &QLineEdit::returnPressed, this, [this]{
            if(m_fldR && m_fldR->text().trimmed().isEmpty()){ m_fldR->setFocus(); return; }
            onValidate(); // valide sans propager Enter au dialog parent
        });
    };
    // Coordonnées polaires autour du dernier CC (optionnel)
    // Droite par longueur et angle depuis le point précédent
    auto addLenAn = [&](){
        m_formLay->addWidget(mkLbl(QString::fromUtf8("ou longueur / angle (AN seul + X ou Y possible) :")));
        auto *row = new QHBoxLayout; row->setSpacing(6);
        auto *l1 = mkLbl("LEN"); l1->setMinimumWidth(24);
        m_fldLEN = mkFld(""); m_fldLEN->setPlaceholderText("longueur");
        auto *l2 = mkLbl(QString::fromUtf8("AN°")); l2->setMinimumWidth(24);
        m_fldAN = mkFld(""); m_fldAN->setPlaceholderText("angle");
        row->addWidget(l1); row->addWidget(m_fldLEN, 1);
        row->addWidget(l2); row->addWidget(m_fldAN, 1);
        m_formLay->addLayout(row);
        connect(m_fldLEN, &QLineEdit::textChanged, this, apercuDiffere);
        connect(m_fldAN,  &QLineEdit::textChanged, this, apercuDiffere);
        connect(m_fldLEN, &QLineEdit::returnPressed, this, [this]{ m_fldAN->setFocus(); m_fldAN->selectAll(); });
        connect(m_fldAN,  &QLineEdit::returnPressed, this, &ContourEditor::onValidate);
    };
    auto addPolaire = [&](){
        m_formLay->addWidget(mkLbl(QString::fromUtf8("ou en polaire autour du CC :")));
        auto *row = new QHBoxLayout; row->setSpacing(6);
        auto *l1 = mkLbl("PR"); l1->setMinimumWidth(24);
        m_fldPR = mkFld(""); m_fldPR->setPlaceholderText("rayon");
        auto *l2 = mkLbl(QString::fromUtf8("PA°")); l2->setMinimumWidth(24);
        m_fldPA = mkFld(""); m_fldPA->setPlaceholderText("angle");
        m_btnIPR = mkI(); m_btnIPA = mkI();
        m_btnIPR->setToolTip(QString::fromUtf8("IPR : rayon ajouté à celui du point précédent"));
        m_btnIPA->setToolTip(QString::fromUtf8("IPA : angle ajouté à celui du point précédent"));
        row->addWidget(l1); row->addWidget(m_fldPR, 1); row->addWidget(m_btnIPR);
        row->addWidget(l2); row->addWidget(m_fldPA, 1); row->addWidget(m_btnIPA);
        m_formLay->addLayout(row);
        connect(m_fldPR, &QLineEdit::textChanged, this, apercuDiffere);
        connect(m_fldPA, &QLineEdit::textChanged, this, apercuDiffere);
        connect(m_fldPR, &QLineEdit::returnPressed, this, [this]{ m_fldPA->setFocus(); m_fldPA->selectAll(); });
        connect(m_fldPA, &QLineEdit::returnPressed, this, &ContourEditor::onValidate);
    };

    auto addR = [&](){
        auto *row = new QHBoxLayout; row->setSpacing(6);
        auto *lr = mkLbl("R (mm)"); lr->setMinimumWidth(60);
        m_fldR = mkFld("0.000");
        m_fldR->setToolTip(QString::fromUtf8("R négatif = arc de plus de 180°"));
        row->addWidget(lr); row->addWidget(m_fldR, 1);
        m_formLay->addLayout(row);
        m_formLay->addWidget(mkLbl(QString::fromUtf8("(R négatif = arc de plus de 180°)")));
        connect(m_fldR, &QLineEdit::returnPressed, this, &ContourEditor::onValidate);
        connect(m_fldR, &QLineEdit::textChanged, this, [this]{
            QTimer::singleShot(150, this, &ContourEditor::drawCurrentPreview);
        });
    };

    auto addDR = [&](){
        auto *row = new QHBoxLayout; row->setSpacing(6);
        auto *ldr = mkLbl("Sens"); ldr->setMinimumWidth(60);
        m_btnDRplus  = new QPushButton("DR+  ↺  CCW");
        m_btnDRminus = new QPushButton("DR-  ↻  CW");
        auto drStyle = [](bool active){
            return active
                       ? "QPushButton{background:#1a4a90;color:#fff;border:2px solid #4488ee;"
                         "border-radius:4px;padding:5px 10px;font-size:12px;font-weight:700;}"
                       : "QPushButton{background:#1a1a2e;color:#8899bb;border:1px solid #3a3a60;"
                         "border-radius:4px;padding:5px 10px;font-size:12px;}";
        };
        m_btnDRplus->setStyleSheet(drStyle(true));
        m_btnDRminus->setStyleSheet(drStyle(false));
        m_btnDRplus->setCheckable(true);  m_btnDRplus->setChecked(true);
        m_btnDRminus->setCheckable(true); m_btnDRminus->setChecked(false);
        connect(m_btnDRplus,  &QPushButton::clicked, this, [=]{
            m_btnDRplus->setChecked(true); m_btnDRminus->setChecked(false);
            m_btnDRplus->setStyleSheet(drStyle(true));
            m_btnDRminus->setStyleSheet(drStyle(false));
            drawCurrentPreview();
        });
        connect(m_btnDRminus, &QPushButton::clicked, this, [=]{
            m_btnDRminus->setChecked(true); m_btnDRplus->setChecked(false);
            m_btnDRminus->setStyleSheet(drStyle(true));
            m_btnDRplus->setStyleSheet(drStyle(false));
            drawCurrentPreview();
        });
        row->addWidget(ldr); row->addWidget(m_btnDRplus); row->addWidget(m_btnDRminus);
        m_formLay->addLayout(row);
    };

    switch(t){
    case ContourElement::L:
        m_formLay->addWidget(mkLbl("Point final :"));
        addXY("X fin", "Y fin");
        addLenAn();
        addPolaire();
        break;
    case ContourElement::CHF:
        m_formLay->addWidget(mkLbl(QString::fromUtf8("Chanfrein entre l'élément d'avant et le suivant :")));
        { auto *row=new QHBoxLayout; row->setSpacing(6);
            auto *ll=mkLbl("Long.(mm)"); ll->setMinimumWidth(80);
            m_fldLen = mkFld("1.0");
            row->addWidget(ll); row->addWidget(m_fldLen); row->addStretch();
            m_formLay->addLayout(row);
            connect(m_fldLen,&QLineEdit::returnPressed,this,&ContourEditor::onValidate);
            connect(m_fldLen,&QLineEdit::textChanged,this,apercuDiffere); }
        break;
    case ContourElement::RND:
        m_formLay->addWidget(mkLbl(QString::fromUtf8("Arrondi entre l'élément d'avant et le suivant :")));
        { auto *row=new QHBoxLayout; row->setSpacing(6);
            auto *lr=mkLbl("Rayon(mm)"); lr->setMinimumWidth(80);
            m_fldR = mkFld("1.0");
            row->addWidget(lr); row->addWidget(m_fldR); row->addStretch();
            m_formLay->addLayout(row);
            connect(m_fldR,&QLineEdit::returnPressed,this,&ContourEditor::onValidate);
            connect(m_fldR,&QLineEdit::textChanged,this,apercuDiffere); }
        break;
    case ContourElement::CC:
        m_formLay->addWidget(mkLbl("Centre de cercle :"));
        addXY("X ctr", "Y ctr");
        break;
    case ContourElement::C:
        m_formLay->addWidget(mkLbl("Arc (autour du dernier CC) :"));
        addXY("X fin", "Y fin");
        addPolaire();
        addDR();
        break;
    case ContourElement::CR:
        m_formLay->addWidget(mkLbl("Arc avec rayon :"));
        addXY("X fin", "Y fin");
        addPolaire();
        addR();
        addDR();
        break;
    case ContourElement::CT:
        m_formLay->addWidget(mkLbl("Arc tangentiel :"));
        addXY("X fin", "Y fin");
        addPolaire();
        break;
    }

    // Enter est géré par keyPressEvent() au niveau du ContourEditor
    // Focus sur le premier champ
    if(m_fldX)        { m_fldX->setFocus(); m_fldX->selectAll(); }
    else if(m_fldLen) { m_fldLen->setFocus(); m_fldLen->selectAll(); }
    else if(m_fldR)   { m_fldR->setFocus();  m_fldR->selectAll(); }
    Unites::adapterTextes(this);                       // pouces : « mm » -> « in »
}

// Garde buildParams vide pour compatibilité
void ContourEditor::buildParams(ContourElement::Type t){ Q_UNUSED(t); }

// ═══════════════════════════════════════════════════════════════
//  Position de saisie : modification, insertion après la ligne
//  sélectionnée, ou ajout à la fin
// ═══════════════════════════════════════════════════════════════
int ContourEditor::positionSaisie() const
{
    if (m_editingRow >= 0) return m_editingRow;
    if (m_insertRow  >= 0 && m_insertRow <= m_contour.elements.size()) return m_insertRow;
    return m_contour.elements.size();
}

// Point courant juste avant l'élément n° pos (point de départ de l'élément)
bool ContourEditor::pointAvant(int pos, QPointF &p) const
{
    ContourFile tmp;
    tmp.elements = m_contour.elements.mid(0, qBound(0, pos, (int)m_contour.elements.size()));
    const auto R = tmp.resolve();
    p = R.hasCur ? R.cur : QPointF(0,0);
    return R.hasCur;
}

// Dernier centre CC programmé avant l'élément n° pos
bool ContourEditor::poleAvant(int pos, QPointF &c) const
{
    for (int i = qMin(pos, (int)m_contour.elements.size()) - 1; i >= 0; --i)
        if (m_contour.elements[i].type == ContourElement::CC) {
            c = QPointF(m_contour.elements[i].cx, m_contour.elements[i].cy);
            return true;
        }
    return false;
}

// Point représentatif d'un élément (pour centrer la vue)
QPointF ContourEditor::pointElement(int row) const
{
    if (row < 0 || row >= m_contour.elements.size()) return QPointF(0,0);
    const ContourElement &e = m_contour.elements[row];
    if (e.type == ContourElement::CC) return QPointF(e.cx, e.cy);
    const auto R = m_contour.resolve();
    return (row < R.endPt.size() && R.hasPt[row]) ? R.endPt[row] : QPointF(e.x2, e.y2);
}

// ═══════════════════════════════════════════════════════════════
//  Démarrer un élément
// ═══════════════════════════════════════════════════════════════
void ContourEditor::startElement(ContourElement::Type t)
{
    m_current = ContourElement{};
    m_current.type = t;
    m_editing = true;
    m_editingRow = -1;   // nouveau élément (pas en modification)
    m_paramIdx = 0;

    // Insertion après la ligne sélectionnée (sinon : à la fin)
    const int sel = m_list ? m_list->currentRow() : -1;
    const int n   = m_contour.elements.size();
    m_insertRow = (sel >= 0 && sel < n-1) ? sel+1 : -1;

    static const char* names[] = {"DROITE L","CHANFREIN CHF","ARRONDI RND",
                                  "CENTRE CC","ARC C","ARC CR","ARC CT"};
    if (m_insertRow >= 0)
        m_lblElement->setText(TRF("── %1 — insérer après [%2] ──")
                                  .arg(names[(int)t]).arg(m_insertRow));
    else
        m_lblElement->setText(QString("── %1 ──").arg(trf(names[(int)t])));

    buildForm(t);
    drawCurrentPreview();
}

void ContourEditor::cancelElement()
{
    m_editing = false;
    m_editingRow = -1;
    m_insertRow = -1;
    m_avecApercu = false;
    m_formErr.clear();
    m_params.clear();
    m_paramIdx = 0;
    m_lblElement->setText(QString::fromUtf8("── Choisir un élément ──"));
    m_btnEnt->setText(QString::fromUtf8("  ENT ↵  Valider"));
    clearForm();
    for(QAction *a : {m_actL,m_actCHF,m_actRND,m_actCC,m_actC,m_actCR,m_actCT})
        a->setChecked(false);
    rebuildScene();
    majEtat();
}

// showCurrentParam vide — remplacé par buildForm
void ContourEditor::showCurrentParam(){ }

// ═══════════════════════════════════════════════════════════════
//  lireFormulaire — lit les champs (virgule acceptée, I, polaire).
//  Champ X/Y vide = cote du point précédent. Retourne false + message
//  si la saisie est incomplète ou invalide.
// ═══════════════════════════════════════════════════════════════
bool ContourEditor::lireFormulaire(ContourElement &e, QString &err) const
{
    err.clear();
    const int pos = positionSaisie();
    QPointF ref;  const bool aRef = pointAvant(pos, ref);

    // Lecture d'un nombre : "" = vide ; "12,5" accepté
    // longueur = true : valeur dans l'unité affichée (mm ou pouces) -> mm ; false : angle
    auto nb = [&](QLineEdit *f, double &v, bool &vide, bool longueur = true) -> bool {
        vide = true; v = 0.0;
        if (!f) return true;
        QString t = f->text().trimmed();
        if (t.isEmpty()) return true;
        t.replace(',', '.');
        bool ok = false; v = t.toDouble(&ok);
        if (!ok) { err = QString::fromUtf8("valeur invalide : « %1 »").arg(f->text()); return false; }
        if (longueur) v = Unites::mm(v);
        vide = false; return true;
    };

    switch (e.type) {
    case ContourElement::CHF: {
        double v; bool vide;
        if (!nb(m_fldLen, v, vide)) return false;
        if (vide || v <= 0) { err = QString::fromUtf8("longueur du chanfrein ?"); return false; }
        e.longueur = v; break;
    }
    case ContourElement::RND: {
        double v; bool vide;
        if (!nb(m_fldR, v, vide)) return false;
        if (vide || v <= 0) { err = QString::fromUtf8("rayon de l'arrondi ?"); return false; }
        e.r = v; break;
    }
    default: {
        double x, y, pr, pa, len, an; bool vx, vy, vpr, vpa, vlen, van;
        if (!nb(m_fldX,x,vx) || !nb(m_fldY,y,vy) || !nb(m_fldPR,pr,vpr) || !nb(m_fldPA,pa,vpa,false)
            || !nb(m_fldLEN,len,vlen) || !nb(m_fldAN,an,van,false))
            return false;
        double fx, fy;
        const bool ix = m_btnIX && m_btnIX->isChecked();
        const bool iy = m_btnIY && m_btnIY->isChecked();
        if (!vpr || !vpa) {
            // ── Polaire autour du dernier CC (IPR / IPA : par rapport au point précédent) ──
            QPointF pole;
            if (!poleAvant(pos, pole)) { err = QString::fromUtf8("polaire : il faut un CC avant"); return false; }
            const double prRef = std::hypot(ref.x()-pole.x(), ref.y()-pole.y());
            const double paRef = qRadiansToDegrees(std::atan2(ref.y()-pole.y(), ref.x()-pole.x()));
            const bool ipr = m_btnIPR && m_btnIPR->isChecked();
            const bool ipa = m_btnIPA && m_btnIPA->isChecked();
            if (vpr) {                                   // PR vide
                if ((e.type == ContourElement::C || ipr) && aRef) pr = prRef;
                else { err = QString::fromUtf8("polaire : rayon PR ?"); return false; }
            } else if (ipr) {
                if (!aRef) { err = QString::fromUtf8("IPR : pas de point précédent"); return false; }
                pr += prRef;
            }
            if (vpa) {                                   // PA vide
                if (ipa && aRef) pa = paRef;
                else { err = QString::fromUtf8("polaire : angle PA ?"); return false; }
            } else if (ipa) {
                if (!aRef) { err = QString::fromUtf8("IPA : pas de point précédent"); return false; }
                pa += paRef;
            }
            if (pr <= 0) { err = QString::fromUtf8("polaire : rayon PR doit être > 0"); return false; }
            fx = pole.x() + pr*std::cos(qDegreesToRadians(pa));
            fy = pole.y() + pr*std::sin(qDegreesToRadians(pa));
        } else if (!vlen || !van) {
            // ── Droite par longueur / angle depuis le point précédent ──
            if (!aRef) { err = QString::fromUtf8("LEN / AN : il faut un point de départ"); return false; }
            if (van) { err = QString::fromUtf8("angle AN ?"); return false; }
            const double a = qDegreesToRadians(an), ca = std::cos(a), sa = std::sin(a);
            if (!vlen) {
                if (len <= 0) { err = QString::fromUtf8("longueur LEN doit être > 0"); return false; }
                fx = ref.x() + len*ca;
                fy = ref.y() + len*sa;
            } else if (!vx) {
                // AN + X : on cherche Y
                const double xx = ix ? ref.x()+x : x;
                if (std::abs(ca) < 1e-9) { err = QString::fromUtf8("AN vertical : donner Y ou LEN"); return false; }
                fx = xx; fy = ref.y() + (xx-ref.x())*sa/ca;
            } else if (!vy) {
                // AN + Y : on cherche X
                const double yy = iy ? ref.y()+y : y;
                if (std::abs(sa) < 1e-9) { err = QString::fromUtf8("AN horizontal : donner X ou LEN"); return false; }
                fy = yy; fx = ref.x() + (yy-ref.y())*ca/sa;
            } else { err = QString::fromUtf8("avec AN : donner LEN, ou X, ou Y"); return false; }
        } else {
            fx = vx ? ref.x() : (ix ? ref.x()+x : x);
            fy = vy ? ref.y() : (iy ? ref.y()+y : y);
            if (!aRef && e.type != ContourElement::CC && (vx || vy)) {
                err = QString::fromUtf8("point de départ : X et Y ?"); return false;
            }
        }
        if (e.type == ContourElement::CC) { e.cx = fx; e.cy = fy; }
        else                              { e.x2 = fx; e.y2 = fy; }
        if (e.type == ContourElement::C || e.type == ContourElement::CR)
            e.drPlus = !m_btnDRminus || !m_btnDRminus->isChecked();
        if (e.type == ContourElement::CR) {
            double r; bool vr;
            if (!nb(m_fldR, r, vr)) return false;
            if (vr || std::abs(r) < 1e-9) { err = QString::fromUtf8("rayon R ?"); return false; }
            e.r = r;
        }
        break;
    }
    }
    e.comp  = ContourElement::R0;  // correction rayon dans le bloc
    e.f     = 0.0;
    e.mFunc = -1;
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  onValidate — lit le formulaire et crée l'élément
// ═══════════════════════════════════════════════════════════════
void ContourEditor::onValidate()
{
    if(!m_editing) return;
    QString err;
    if (!lireFormulaire(m_current, err)) {
        m_formErr = err;
        majEtat();
        return;
    }
    // Differer finishElement via QTimer pour sortir du signal returnPressed
    // avant de detruire les widgets — evite delete d'un objet dont le signal
    // est encore sur la pile d'appels (undefined behavior)
    QTimer::singleShot(0, this, [this]{ finishElement(); });
}

void ContourEditor::onSkip()   { /* plus utilisé */ }
void ContourEditor::advanceDialog() { /* plus utilisé */ }
void ContourEditor::onFieldChanged(){ drawCurrentPreview(); }

// ═══════════════════════════════════════════════════════════════
//  Terminer et valider l'élément
// ═══════════════════════════════════════════════════════════════
void ContourEditor::finishElement()
{
    if (!m_editing) return;
    const ContourElement e = m_current;
    int row;
    if (m_editingRow >= 0 && m_editingRow < m_contour.elements.size()) {
        row = m_editingRow;                          // modification
        m_contour.elements[row] = e;
    } else {
        row = positionSaisie();                      // insertion / ajout
        m_contour.elements.insert(row, e);
    }

    // Réinitialiser
    m_editingRow = -1;
    m_insertRow  = -1;
    m_editing = false;
    m_avecApercu = false;
    m_formErr.clear();
    m_params.clear();
    m_paramIdx = 0;
    for(QAction *a : {m_actL,m_actCHF,m_actRND,m_actCC,m_actC,m_actCR,m_actCT})
        a->setChecked(false);
    m_lblElement->setText(QString::fromUtf8("── Choisir le prochain élément ──"));
    m_btnEnt->setText(QString::fromUtf8("  ENT ↵  Valider"));
    clearForm();

    // La liste suit : l'élément saisi devient la ligne courante
    // (le suivant s'insère juste après, comme le curseur de la TNC)
    rebuildListWidget();
    m_list->setCurrentRow(row);
    rebuildScene();
    majEtat();
    emit contourChanged();
}

// Arrondi / chanfrein en dernière position : il attend l'élément suivant
static bool coinEnAttente(const ContourFile &cf, int i)
{
    if (i != cf.elements.size()-1) return false;
    const auto t = cf.elements[i].type;
    return t == ContourElement::RND || t == ContourElement::CHF;
}

// Reconstruire entièrement le QListWidget depuis m_contour.elements
void ContourEditor::rebuildListWidget()
{
    const auto R = m_contour.resolve();
    const QSignalBlocker bloque(m_list);
    m_list->clear();
    for (int i = 0; i < m_contour.elements.size(); ++i) {
        const bool err = i < R.err.size() && !R.err[i].isEmpty() && !coinEnAttente(m_contour, i);
        auto *it = new QListWidgetItem(QString("[%1] %2%3")
                            .arg(i+1)
                            .arg(m_contour.elements[i].summary())
                            .arg(err ? QString::fromUtf8("   ⚠ ") + R.err[i] : QString()));
        if (err) it->setForeground(QColor(255,96,96));
        m_list->addItem(it);
    }
}

// ═══════════════════════════════════════════════════════════════
//  Supprimer / effacer
// ═══════════════════════════════════════════════════════════════
void ContourEditor::onDeleteLast()
{
    if(m_editing){ cancelElement(); return; }
    if(m_contour.elements.isEmpty()) return;
    m_contour.elements.removeLast();
    rebuildListWidget();
    if(!m_contour.elements.isEmpty()) m_list->setCurrentRow(m_contour.elements.size()-1);
    rebuildScene();
    majEtat();
    emit contourChanged();
}

// Fermer le contour : droite du dernier point jusqu'au point de départ
void ContourEditor::fermerContour()
{
    if (m_editing) cancelElement();
    const auto R = m_contour.resolve();
    if (!R.hasStart || R.prims.isEmpty()) { m_formErr = QString::fromUtf8("rien à fermer"); majEtat(); return; }
    if (R.closed()) { m_formErr = QString::fromUtf8("le contour est déjà fermé"); majEtat(); return; }
    ContourElement e;
    e.type = ContourElement::L;
    // Point de départ = 1er élément (avant un éventuel arrondi final)
    QPointF s = R.start;
    for (const ContourElement &x : m_contour.elements)
        if (x.type == ContourElement::L) { s = QPointF(x.x2, x.y2); break; }
    e.x2 = s.x(); e.y2 = s.y();
    m_contour.elements << e;
    rebuildListWidget();
    m_list->setCurrentRow(m_contour.elements.size()-1);
    rebuildScene();
    majEtat();
    emit contourChanged();
}

void ContourEditor::onClearAll()
{
    if(QMessageBox::question(this,"Effacer tout",
                              "Effacer tout le contour ?",
                              QMessageBox::Yes|QMessageBox::No) != QMessageBox::Yes) return;
    m_contour.elements.clear();
    m_list->clear();
    m_formErr.clear();
    cancelElement();
    emit contourChanged();
}

void ContourEditor::onListDoubleClicked(int row)
{
    if(row < 0 || row >= m_contour.elements.size()) return;
    const ContourElement el = m_contour.elements[row];

    // Annuler une saisie en cours si besoin
    if(m_editing) cancelElement();
    m_current   = el;          // le type et les valeurs de l'élément modifié
    m_insertRow = -1;

    // Mémoriser la ligne en édition
    m_editingRow = row;
    m_editing    = true;

    // Activer le bouton de type correspondant
    QAction *acts[] = {m_actL,m_actCHF,m_actRND,m_actCC,m_actC,m_actCR,m_actCT};
    for(QAction *a : acts) a->setChecked(false);
    acts[(int)el.type]->setChecked(true);

    // Titre
    static const char* names[] = {"DROITE L","CHANFREIN CHF","ARRONDI RND",
                                  "CENTRE CC","ARC C","ARC CR","ARC CT"};
    m_lblElement->setText(TRF("── Modifier [%1] %2 ──").arg(row+1).arg(trf(names[(int)el.type])));

    // Construire le formulaire ET le remplir avec les valeurs existantes
    buildForm(el.type);
    populateForm(el);

    // Centrer sur l'élément
    QPointF q = pointElement(row);
    m_view->centerOn(q.x(), -q.y());
}

// populateForm : remplir les champs du formulaire avec un élément existant
void ContourEditor::populateForm(const ContourElement &el)
{
    auto setFld = [](QLineEdit *f, double v){
        if(f) f->setText(Unites::nb(v));   // 0 affiché : un champ vide voudrait dire « inchangé » (mm ou pouces)
    };
    switch(el.type){
    case ContourElement::L:
    case ContourElement::CT:
        setFld(m_fldX, el.x2); setFld(m_fldY, el.y2);
        break;
    case ContourElement::CC:
        setFld(m_fldX, el.cx); setFld(m_fldY, el.cy);
        break;
    case ContourElement::C:
        setFld(m_fldX, el.x2); setFld(m_fldY, el.y2);
        if(m_btnDRplus && m_btnDRminus){
            m_btnDRplus ->setChecked( el.drPlus);
            m_btnDRminus->setChecked(!el.drPlus);
        }
        break;
    case ContourElement::CR:
        setFld(m_fldX, el.x2); setFld(m_fldY, el.y2); setFld(m_fldR, el.r);
        if(m_btnDRplus && m_btnDRminus){
            m_btnDRplus ->setChecked( el.drPlus);
            m_btnDRminus->setChecked(!el.drPlus);
        }
        break;
    case ContourElement::CHF:
        if(m_fldLen) m_fldLen->setText(Unites::nb(el.longueur));
        break;
    case ContourElement::RND:
        setFld(m_fldR, el.r);
        break;
    }

    // Changer le libellé du bouton pour signaler qu'on est en modification
    m_btnEnt->setText("  ✓ Modifier  ");
    if(m_fldX) m_fldX->setFocus();
    drawCurrentPreview();
}

// ═══════════════════════════════════════════════════════════════
//  Dessin
// ═══════════════════════════════════════════════════════════════
void ContourEditor::setWorkArea(double xMin, double xMax,
                                double yMin, double yMax)
{
    m_xMin=xMin; m_xMax=xMax; m_yMin=yMin; m_yMax=yMax;
    rebuildScene();
    QTimer::singleShot(250, this, [this]{ m_view->fitAll(); });
}

void ContourEditor::rebuildScene()
{
    if(m_rebuilding) return;
    m_rebuilding = true;
    m_scene->clear();
    drawWorkArea();
    drawGrid();
    drawAxes();
    drawContour();
    m_rebuilding = false;
}

void ContourEditor::drawWorkArea()
{
    // Rectangle BlkForm — fond légèrement teinté
    double x0=m_xMin, x1=m_xMax, y0=-m_yMax, y1=-m_yMin;
    auto *rect = m_scene->addRect(x0,y0,x1-x0,y1-y0,
                                  QPen(QColor(60,70,100,180),0),
                                  QBrush(QColor(20,25,40,120)));
    rect->setZValue(-10);

    // Texte BlkForm
    // (pas de texte BLK — problèmes font Qt avec coords mm)
}

void ContourEditor::drawGrid()
{
    // Grille légère
    double range = qMax(m_xMax-m_xMin, m_yMax-m_yMin);
    double step = range > 500 ? 50 : range > 200 ? 20 : range > 100 ? 10 : 5;
    QPen gridPen(QColor(40,50,70,120), 0);

    int ixMin = (int)std::ceil(m_xMin/step);
    int ixMax = (int)std::floor(m_xMax/step);
    for(int ix = ixMin; ix <= ixMax; ++ix){
        double x = ix * step;
        auto *l = m_scene->addLine(x,-m_yMax,x,-m_yMin,gridPen);
        l->setZValue(-9);
    }
    int iyMin = (int)std::ceil(m_yMin/step);
    int iyMax = (int)std::floor(m_yMax/step);
    for(int iy = iyMin; iy <= iyMax; ++iy){
        double y = iy * step;
        auto *l = m_scene->addLine(m_xMin,-y,m_xMax,-y,gridPen);
        l->setZValue(-9);
    }
}

void ContourEditor::drawAxes()
{
    QPen xPen(QColor(200,60,60,180),0);
    QPen yPen(QColor(60,200,60,180),0);
    m_scene->addLine(m_xMin,0,m_xMax,0,xPen)->setZValue(-8);
    m_scene->addLine(0,-m_yMax,0,-m_yMin,yPen)->setZValue(-8);
    // Étiquettes
    // Marqueurs d'axes (petits carrés colorés à la place des textes)
    double ms = (m_xMax - m_xMin) * 0.015;  // taille = 1.5% de la zone
    // Flèche X+
    QPolygonF arrowX;
    arrowX << QPointF(m_xMax,    0)
           << QPointF(m_xMax-ms, ms*0.5)
           << QPointF(m_xMax-ms,-ms*0.5);
    m_scene->addPolygon(arrowX, QPen(Qt::NoPen), QBrush(QColor(200,80,80,200)))->setZValue(-7);
    // Flèche Y+
    QPolygonF arrowY;
    arrowY << QPointF(0,    -m_yMax)
           << QPointF(-ms*0.5, -m_yMax+ms)
           << QPointF( ms*0.5, -m_yMax+ms);
    m_scene->addPolygon(arrowY, QPen(Qt::NoPen), QBrush(QColor(80,200,80,200)))->setZValue(-7);
    // Origine
    m_scene->addEllipse(-ms*0.4, -ms*0.4, ms*0.8, ms*0.8,
                        QPen(QColor(200,200,100,180),0), QBrush(QColor(200,200,100,100)))->setZValue(-6);
}

void ContourEditor::drawContour()
{
    // Contour affiché : l'aperçu (avec l'élément en cours) ou le contour validé
    const ContourFile &cf = m_avecApercu ? m_apercu : m_contour;
    const auto R    = cf.resolve();
    const auto segs = cf.toSegments(64);
    const int hiRow = m_avecApercu ? m_apercuElem : (m_list ? m_list->currentRow() : -1);
    const double ds = (m_xMax-m_xMin)*0.008;

    for(const ContourFile::Segment &seg : std::as_const(segs)){
        const int  el    = seg.elem;
        const bool isErr = el >= 0 && el < R.err.size() && !R.err[el].isEmpty();
        const bool isHi  = (el == hiRow);
        QColor col = seg.isArc ? QColor(60,180,255) : QColor(50,220,110);
        if (isErr) col = QColor(255,70,70);
        if (isHi)  col = QColor(255,200,50);   // jaune = sélectionné / en saisie

        if(seg.pts.size() >= 2){
            QPainterPath path;
            path.moveTo(seg.pts[0].x(), -seg.pts[0].y());
            for(int i=1;i<seg.pts.size();++i)
                path.lineTo(seg.pts[i].x(), -seg.pts[i].y());
            QPen pen(col, 0);
            pen.setCosmetic(true);
            pen.setWidth(isHi ? 3 : 2);
            if (isHi && m_avecApercu) pen.setStyle(Qt::DashLine);
            auto *item = m_scene->addPath(path, pen);
            item->setZValue(isHi ? 7 : 5);
            if (!m_avecApercu) item->setData(0, el);  // index pour le clic

            // Flèche directionnelle au milieu
            int mid = seg.pts.size()/2;
            QPointF a = seg.pts[qMax(0,mid-1)];
            QPointF b = seg.pts[mid];
            double dx=b.x()-a.x(), dy=b.y()-a.y();
            double len=std::sqrt(dx*dx+dy*dy);
            if(len>1e-6){
                dx/=len; dy/=len;
                double mx=(a.x()+b.x())/2, my=(a.y()+b.y())/2;
                double sz=4;
                QPolygonF arrow;
                arrow << QPointF(mx+dx*sz, -(my+dy*sz))
                      << QPointF(mx-dx*sz+dy*sz*0.5, -(my-dy*sz-dx*sz*0.5))
                      << QPointF(mx-dx*sz-dy*sz*0.5, -(my-dy*sz+dx*sz*0.5));
                m_scene->addPolygon(arrow,QPen(Qt::NoPen),QBrush(col))->setZValue(8);
            }
            // Petit point sur chaque nœud
            QColor dotC = isHi ? col : QColor(180,200,255,120);
            m_scene->addEllipse(seg.pts[0].x()-ds, -seg.pts[0].y()-ds, ds*2, ds*2,
                                QPen(dotC,0), QBrush(dotC))->setZValue(9);
        }
    }

    // Centres CC : petite croix (cliquable)
    for (int i = 0; i < cf.elements.size(); ++i) {
        const ContourElement &e = cf.elements[i];
        if (e.type != ContourElement::CC) continue;
        const bool isHi = (i == hiRow);
        QPen pc(isHi ? QColor(255,200,50) : QColor(190,140,255), 0); pc.setCosmetic(true);
        pc.setWidth(isHi ? 2 : 1);
        double s = ds*2.5;
        QPainterPath cr;
        cr.moveTo(e.cx-s, -e.cy); cr.lineTo(e.cx+s, -e.cy);
        cr.moveTo(e.cx, -e.cy-s); cr.lineTo(e.cx, -e.cy+s);
        auto *it = m_scene->addPath(cr, pc);
        it->setZValue(10);
        if (!m_avecApercu) it->setData(0, i);
    }

    // Point de départ (anneau vert) et point courant (jaune)
    if (R.hasStart) {
        double ps = (m_xMax-m_xMin)*0.014;
        QPen sp(QColor(60,230,90),0); sp.setCosmetic(true); sp.setWidth(2);
        m_scene->addEllipse(R.start.x()-ps, -R.start.y()-ps, ps*2, ps*2, sp, Qt::NoBrush)->setZValue(12);
    }
    if (R.hasCur && !cf.elements.isEmpty()) {
        QPen ptPen(QColor(255,200,0),0); ptPen.setCosmetic(true);
        double ps = (m_xMax-m_xMin)*0.010;
        m_scene->addEllipse(R.cur.x()-ps, -R.cur.y()-ps, ps*2, ps*2,
                            ptPen, QBrush(QColor(255,200,0,200)))->setZValue(12);
    }
}

// Aperçu en direct : le contour est recalculé avec l'élément en cours,
// exactement comme il sera enregistré (CT, CR, RND… compris)
void ContourEditor::drawCurrentPreview()
{
    if(m_inPreview) return;
    m_inPreview = true;
    m_avecApercu = false;
    m_formErr.clear();
    auto vide = [](QLineEdit *f){ return !f || f->text().trimmed().isEmpty(); };
    const bool formVide = vide(m_fldX) && vide(m_fldY) && vide(m_fldPR) && vide(m_fldPA)
                          && vide(m_fldR) && vide(m_fldLen) && vide(m_fldLEN) && vide(m_fldAN);
    if (m_editing && !formVide) {
        ContourElement e = m_current;
        QString err;
        if (lireFormulaire(e, err)) {
            m_apercu = m_contour;
            const int pos = positionSaisie();
            if (m_editingRow >= 0 && pos < m_apercu.elements.size()) m_apercu.elements[pos] = e;
            else m_apercu.elements.insert(pos, e);
            m_apercuElem = pos;
            m_avecApercu = true;
        } else {
            // Formulaire pas encore complet : pas de message tant qu'on tape,
            // sauf valeur illisible
            if (err.startsWith(QString::fromUtf8("valeur invalide"))) m_formErr = err;
        }
    }
    rebuildScene();
    majEtat();
    m_inPreview = false;
}

// Messages : erreur de saisie, erreurs du contour, fermé / ouvert
void ContourEditor::majEtat()
{
    if (!m_lblErr || !m_lblEtat) return;
    const ContourFile &cf = m_avecApercu ? m_apercu : m_contour;
    const auto R = cf.resolve();
    QStringList msg;
    if (!m_formErr.isEmpty()) msg << m_formErr;
    int nb = 0;
    for (int i = 0; i < R.err.size(); ++i) {
        if (R.err[i].isEmpty() || coinEnAttente(cf, i)) continue;
        if (++nb <= 4) msg << QString("[%1] %2").arg(i+1).arg(R.err[i]);
    }
    if (nb > 4) msg << QString::fromUtf8("… %1 autres erreurs").arg(nb-4);

    // Le contour sort-il du brut (BLK FORM) ? (contour fermé seulement :
    // un contour ouvert entre et sort par le bord du brut, c'est normal)
    if (R.closed()) {
        double x0=1e30, x1=-1e30, y0=1e30, y1=-1e30;
        for (const auto &s : cf.toSegments(64))
            for (const QPointF &q : s.pts) {
                x0 = qMin(x0, q.x()); x1 = qMax(x1, q.x());
                y0 = qMin(y0, q.y()); y1 = qMax(y1, q.y());
            }
        QStringList hors;
        auto fmt = [](double v){ return Unites::nb(v) + " " + Unites::lg(); };
        if (x0 < m_xMin - 0.01) hors << QString::fromUtf8("X− de %1").arg(fmt(m_xMin - x0));
        if (x1 > m_xMax + 0.01) hors << QString::fromUtf8("X+ de %1").arg(fmt(x1 - m_xMax));
        if (y0 < m_yMin - 0.01) hors << QString::fromUtf8("Y− de %1").arg(fmt(m_yMin - y0));
        if (y1 > m_yMax + 0.01) hors << QString::fromUtf8("Y+ de %1").arg(fmt(y1 - m_yMax));
        if (!hors.isEmpty())
            msg << QString::fromUtf8("Le contour sort du brut : %1").arg(hors.join(", "));
    }
    m_lblErr->setText(msg.isEmpty() ? QString() : QString::fromUtf8("⚠ ") + msg.join("\n⚠ "));

    if (cf.elements.isEmpty() || R.prims.isEmpty()) {
        m_lblEtat->setText(QString());
    } else if (R.closed()) {
        m_lblEtat->setStyleSheet("font-size:12px;font-weight:700;color:#50e070;background:transparent;");
        // Sens du dessin = sens d'usinage (aire signée du tracé)
        double aire = 0.0;
        for (const auto &s : cf.toSegments(64))
            for (int k = 1; k < s.pts.size(); ++k)
                aire += s.pts[k-1].x()*s.pts[k].y() - s.pts[k].x()*s.pts[k-1].y();
        m_lblEtat->setText(trf(QString::fromUtf8("✓ Contour fermé — %1 éléments\nDessiné en sens %2\n(M3 + avalant : fraise %3)"))
                               .arg(cf.elements.size())
                               .arg(aire < 0 ? trf(QString::fromUtf8("horaire ↻")) : trf(QString::fromUtf8("trigo ↺")))
                               .arg(aire < 0 ? trf(QString::fromUtf8("à l'extérieur")) : trf(QString::fromUtf8("à l'intérieur"))));
    } else {
        m_lblEtat->setStyleSheet("font-size:12px;font-weight:700;color:#ffb040;background:transparent;");
        m_lblEtat->setText(trf(QString::fromUtf8("Contour ouvert\ndépart X%1 Y%2\nfin    X%3 Y%4"))
                               .arg(Unites::nb(R.start.x()), Unites::nb(R.start.y()),
                                    Unites::nb(R.cur.x()), Unites::nb(R.cur.y())));
    }
}

// ═══════════════════════════════════════════════════════════════
//  keyPressEvent — bloquer Enter/Escape de remonter au QDialog
// ═══════════════════════════════════════════════════════════════
void ContourEditor::keyPressEvent(QKeyEvent *e)
{
    // Enter/Return → valider si on est en saisie
    if(e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter){
        // Dans un champ, Entrée est déjà traitée par le champ (X → Y → ENT).
        // Sans ce test, Entrée dans X validait tout de suite l'élément
        // (et pouvait l'ajouter deux fois).
        if(m_editing && !qobject_cast<QLineEdit*>(QApplication::focusWidget()))
            onValidate();
        e->accept();  // ne pas propager au QDialog
        return;
    }
    // Escape → annuler élément en cours (pas fermer le dialog)
    if(e->key() == Qt::Key_Escape){
        if(m_editing) cancelElement();
        e->accept();
        return;
    }
    QWidget::keyPressEvent(e);
}

// ═══════════════════════════════════════════════════════════════
//  Fichier
// ═══════════════════════════════════════════════════════════════
bool ContourEditor::save(const QString &path)
{
    bool ok = m_contour.save(path);
    if(ok) emit saved(m_contour.filePath);
    return ok;
}

void ContourEditor::loadFile(const QString &path)
{
    if(!m_contour.load(path)) return;
    rebuildListWidget();
    rebuildScene();
    majEtat();
    QTimer::singleShot(250, this, [this]{ m_view->fitAll(); });
}

void ContourEditor::setContourName(const QString &n)
{
    m_contour.name = n;
}
