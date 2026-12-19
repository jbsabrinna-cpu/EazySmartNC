// ═══════════════════════════════════════════════════════════════
//  cadimporter.cpp — Lecteur DXF / STEP / IGES pour EazyNC
// ═══════════════════════════════════════════════════════════════

// ── OCC includes — AVANT tous les autres ──────────────────────
#ifdef WITH_OCC
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <STEPControl_Reader.hxx>
#  include <IGESControl_Reader.hxx>
#  include <IFSelect_ReturnStatus.hxx>
#  include <TopoDS_Shape.hxx>
#  include <TopoDS_Edge.hxx>
#  include <TopoDS_Wire.hxx>
#  include <TopoDS_Face.hxx>
#  include <TopoDS.hxx>
#  include <TopExp_Explorer.hxx>
#  include <TopAbs_ShapeEnum.hxx>
#  include <BRep_Tool.hxx>
#  include <BRepAdaptor_Curve.hxx>
#  include <GeomAbs_CurveType.hxx>
#  include <gp_Pnt.hxx>
#  include <gp_Circ.hxx>
#  include <gp_Lin.hxx>
#  include <GCPnts_UniformAbscissa.hxx>
#  include <BRepMesh_IncrementalMesh.hxx>
#  include <Poly_Triangulation.hxx>
#  include <TopLoc_Location.hxx>
#  include <Bnd_Box.hxx>
#  include <BRepBndLib.hxx>
#  include <TopExp.hxx>
#  include <BRepTools_WireExplorer.hxx>
#  include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#  include <TopTools_ListOfShape.hxx>
#  include <BRepAdaptor_Surface.hxx>
#  include <GeomAbs_SurfaceType.hxx>
#  include <gp_Pln.hxx>
#endif

#include "cadimporter.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QDebug>
#include <QJsonObject>
#include <QJsonArray>
#include <cmath>
#include <algorithm>

// ───────────────────────────────────────────────────────────────
//  CadLayer::colorFromIndex — table couleurs DXF (ACI)
// ───────────────────────────────────────────────────────────────
QColor CadLayer::colorFromIndex(int idx)
{
    // Couleurs ACI standard DXF (les 9 premières)
    static const QColor aci[] = {
        Qt::black,        // 0 = BYBLOCK
        Qt::red,          // 1
        Qt::yellow,       // 2
        Qt::green,        // 3
        Qt::cyan,         // 4
        Qt::blue,         // 5
        QColor(255,0,255),// 6 magenta
        Qt::white,        // 7
        QColor(64,64,64), // 8 gris foncé
        QColor(128,128,128),//9 gris clair
    };
    if(idx<0) return Qt::white;
    if(idx<10) return aci[qBound(0,idx,9)];
    // Pour les autres, palette fixe cyclique
    static const QColor ext[] = {
                                 {255,0,0},{255,127,0},{255,255,0},{0,255,0},
                                 {0,255,255},{0,0,255},{127,0,255},{255,0,127},
                                 };
    return ext[idx % 8];
}

// ───────────────────────────────────────────────────────────────
//  CadSegment — implémentation
// ───────────────────────────────────────────────────────────────
static QPointF polarPt(double cx,double cy,double r,double deg)
{
    double rad = qDegreesToRadians(deg);
    return QPointF(cx + r*std::cos(rad), cy + r*std::sin(rad));
}

QPointF CadSegment::startPt() const
{
    switch(type){
    case Line:   return QPointF(x1,y1);
    case Arc:    return polarPt(x1,y1,radius,angle1);
    case Circle: return polarPt(x1,y1,radius,0.0);
    }
    return {};
}

QPointF CadSegment::endPt() const
{
    switch(type){
    case Line:   return QPointF(x2,y2);
    case Arc:    return polarPt(x1,y1,radius,angle2);
    case Circle: return polarPt(x1,y1,radius,0.0); // fermé
    }
    return {};
}

double CadSegment::length() const
{
    switch(type){
    case Line: {
        double dx=x2-x1,dy=y2-y1;
        return std::sqrt(dx*dx+dy*dy);
    }
    case Arc: {
        double span = angle2 - angle1;
        if(!ccw) span = -span;
        while(span<0) span+=360.0;
        return radius * qDegreesToRadians(span);
    }
    case Circle:
        return 2.0*M_PI*radius;
    }
    return 0;
}

QVector<QPointF> CadSegment::toPolyline(int arcSegments) const
{
    QVector<QPointF> pts;
    switch(type){
    case Line:
        pts << QPointF(x1,y1) << QPointF(x2,y2);
        break;
    case Arc: {
        double a1=angle1, a2=angle2;
        if(ccw){ while(a2<=a1) a2+=360.0; }
        else   { while(a2>=a1) a2-=360.0; }
        double span=qAbs(a2-a1);
        int n=qMax(2,int(arcSegments*span/360.0));
        for(int i=0;i<=n;++i){
            double t=double(i)/n;
            double a=ccw ? a1+t*(a2-a1) : a1+t*(a2-a1);
            pts << polarPt(x1,y1,radius,a);
        }
        break;
    }
    case Circle: {
        for(int i=0;i<=arcSegments;++i){
            double a=360.0*i/arcSegments;
            pts << polarPt(x1,y1,radius,a);
        }
        break;
    }
    }
    return pts;
}

// ───────────────────────────────────────────────────────────────
//  CadContour — implémentation
// ───────────────────────────────────────────────────────────────
QRectF CadContour::bbox() const
{
    if(segments.isEmpty()) return {};
    QVector<QPointF> pts=toPolyline(16);
    if(pts.isEmpty()) return {};
    double xMin=pts[0].x(),xMax=pts[0].x(),yMin=pts[0].y(),yMax=pts[0].y();
    for(const QPointF&p:pts){
        xMin=qMin(xMin,p.x());xMax=qMax(xMax,p.x());
        yMin=qMin(yMin,p.y());yMax=qMax(yMax,p.y());
    }
    return QRectF(xMin,yMin,xMax-xMin,yMax-yMin);
}

double CadContour::length() const
{
    double l=0;
    for(const CadSegment&s:segments) l+=s.length();
    return l;
}

double CadContour::diameter() const
{
    QRectF b=bbox();
    return qMax(b.width(),b.height());
}

QVector<QPointF> CadContour::toPolyline(int arcSegments) const
{
    QVector<QPointF> pts;
    for(const CadSegment&s:segments){
        auto sp=s.toPolyline(arcSegments);
        if(!pts.isEmpty()&&!sp.isEmpty()&&
            (pts.last()-sp.first()).manhattanLength()<0.001)
            sp.removeFirst();
        pts.append(sp);
    }
    return pts;
}

bool CadContour::contains(const QPointF& pt) const
{
    if(!closed) return false;
    QVector<QPointF> poly=toPolyline(32);
    if(poly.size()<3) return false;
    // Ray-casting algorithm
    int n=poly.size(); bool inside=false;
    double x=pt.x(),y=pt.y();
    for(int i=0,j=n-1;i<n;j=i++){
        double xi=poly[i].x(),yi=poly[i].y();
        double xj=poly[j].x(),yj=poly[j].y();
        if(((yi>y)!=(yj>y))&&(x<(xj-xi)*(y-yi)/(yj-yi)+xi))
            inside=!inside;
    }
    return inside;
}

// ───────────────────────────────────────────────────────────────
//  CadDocument — implémentation
// ───────────────────────────────────────────────────────────────
const CadLayer* CadDocument::layerByName(const QString& name) const
{
    for(const CadLayer&l:layers) if(l.name==name) return &l;
    return nullptr;
}

QVector<const CadContour*> CadDocument::contoursInLayer(const QString& ln) const
{
    QVector<const CadContour*> r;
    for(const CadContour&c:contours) if(c.layer==ln) r<<&c;
    return r;
}

QVector<const CadContour*> CadDocument::closedContours() const
{
    QVector<const CadContour*> r;
    for(const CadContour&c:contours) if(c.closed) r<<&c;
    return r;
}

QVector<int> CadDocument::islandsOf(int parentId) const
{
    const CadContour* parent=nullptr;
    for(const CadContour&c:contours) if(c.id==parentId){parent=&c;break;}
    if(!parent||!parent->closed) return {};
    QVector<int> islands;
    for(const CadContour&c:contours){
        if(c.id==parentId||!c.closed) continue;
        // Un contour est un îlot si son centroïde est dans le parent
        QRectF b=c.bbox();
        QPointF ctr=b.center();
        if(parent->contains(ctr)) islands<<c.id;
    }
    return islands;
}

// ───────────────────────────────────────────────────────────────
//  ContourCadData — JSON
// ───────────────────────────────────────────────────────────────
QJsonObject ContourCadData::toJson() const
{
    QJsonObject o;
    o["filePath"]     = filePath;
    o["modeUsinage"]  = (int)modeUsinage;
    o["toolRef"]      = toolRef;
    o["toolByName"]   = toolByName;
    o["spindleVal"]   = spindleVal;
    o["spindleByVc"]  = spindleByVc;
    o["descenteVal"]  = descenteVal;
    o["descenteMode"] = descenteMode;
    o["avanceVal"]    = avanceVal;
    o["avanceMode"]   = avanceMode;
    o["avanceFinVal"] = avanceFinVal;
    o["avanceFinMode"]= avanceFinMode;
    o["brocheCW"]     = brocheCW;
    o["fonctionM1"]   = fonctionM1;
    o["fonctionM2"]   = fonctionM2;
    o["DL"]           = DL;
    o["profondeur"]   = profondeur;
    o["profPasse"]    = profPasse;
    o["surepLat"]     = surepLat;
    o["surepProf"]    = surepProf;
    o["passeFinition"]= passeFinition;
    o["modeFraisage"] = modeFraisage;
    o["origineX"]     = origineX;
    o["origineY"]     = origineY;
    o["origineZ"]     = origineZ;
    o["approche"]     = approche;
    o["sautBride"]    = sautBride;
    QJsonArray lArr; for(const QString&s:selectedLayers) lArr<<s;
    o["selectedLayers"]=lArr;
    QJsonArray iArr; for(int id:selectedContourIds) iArr<<id;
    o["selectedContourIds"]=iArr;
    return o;
}

ContourCadData ContourCadData::fromJson(const QJsonObject& o)
{
    ContourCadData d;
    d.filePath      = o["filePath"].toString();
    d.modeUsinage   = (ModeUsinage)o["modeUsinage"].toInt(0);
    d.toolRef       = o["toolRef"].toString();
    d.toolByName    = o["toolByName"].toBool();
    d.spindleVal    = o["spindleVal"].toDouble();
    d.spindleByVc   = o["spindleByVc"].toBool();
    d.descenteVal   = o["descenteVal"].toDouble();
    d.descenteMode  = o["descenteMode"].toInt();
    d.avanceVal     = o["avanceVal"].toDouble();
    d.avanceMode    = o["avanceMode"].toInt();
    d.avanceFinVal  = o["avanceFinVal"].toDouble();
    d.avanceFinMode = o["avanceFinMode"].toInt();
    d.brocheCW      = o["brocheCW"].toBool(true);
    d.fonctionM1    = o["fonctionM1"].toString();
    d.fonctionM2    = o["fonctionM2"].toString();
    d.DL            = o["DL"].toDouble();
    d.profondeur    = o["profondeur"].toDouble(10.0);
    d.profPasse     = o["profPasse"].toDouble(2.0);
    d.surepLat      = o["surepLat"].toDouble();
    d.surepProf     = o["surepProf"].toDouble();
    d.passeFinition = o["passeFinition"].toDouble();
    d.modeFraisage  = o["modeFraisage"].toInt();
    d.origineX      = o["origineX"].toDouble();
    d.origineY      = o["origineY"].toDouble();
    d.origineZ      = o["origineZ"].toDouble();
    d.approche      = o["approche"].toDouble(2.0);
    d.sautBride     = o["sautBride"].toDouble(50.0);
    for(const auto&v:o["selectedLayers"].toArray())   d.selectedLayers<<v.toString();
    for(const auto&v:o["selectedContourIds"].toArray()) d.selectedContourIds<<v.toInt();
    return d;
}

// ═══════════════════════════════════════════════════════════════
//  CadImporter — chargement unifié
// ═══════════════════════════════════════════════════════════════
QString CadImporter::fileFilter()
{
    return "Fichiers CAD (*.dxf *.DXF *.stp *.STP *.step *.STEP *.igs *.IGS *.iges *.IGES *.stl *.STL);;"
           "DXF (*.dxf *.DXF);;"
           "STEP (*.stp *.STP *.step *.STEP);;"
           "IGES (*.igs *.IGS *.iges *.IGES);;"
           "STL (*.stl *.STL);;"
           "Tous (*)";
}

CadDocument CadImporter::load(const QString& filePath)
{
    QString ext=QFileInfo(filePath).suffix().toLower();
    if(ext=="dxf")  return loadDxf(filePath);
    if(ext=="step"||ext=="stp") return loadStep(filePath);
    if(ext=="iges"||ext=="igs") return loadIges(filePath);
    if(ext=="stl") return loadStl(filePath);
    CadDocument d; d.error="Format non reconnu : "+ext; return d;
}

// ═══════════════════════════════════════════════════════════════
//  PARSER DXF
// ═══════════════════════════════════════════════════════════════
namespace {
// Lire une paire (code, valeur) depuis le fichier DXF
bool readPair(QTextStream& ts, int& code, QString& value)
{
    if(ts.atEnd()) return false;
    QString codeLine=ts.readLine().trimmed();
    if(ts.atEnd()) return false;
    QString valueLine=ts.readLine(); // PAS trimmed — les noms peuvent avoir des espaces
    bool ok=false;
    code=codeLine.toInt(&ok);
    value=valueLine.trimmed();
    return ok;
}
} // namespace

QVector<CadImporter::DxfEntity> CadImporter::parseDxfEntities(
    const QString& filePath, QVector<CadLayer>& layersOut)
{
    QFile f(filePath);
    if(!f.open(QIODevice::ReadOnly|QIODevice::Text)) return {};
    QTextStream ts(&f);
    ts.setEncoding(QStringConverter::Utf8);

    QVector<DxfEntity> entities;
    layersOut.clear();

    // Ajouter calque "0" par défaut
    CadLayer layer0; layer0.name="0"; layer0.color=Qt::white;
    layersOut<<layer0;

    int code=0; QString value;
    bool inEntities=false, inBlocks=false, inTables=false;
    bool inModelSpace=false;
    DxfEntity cur;
    bool parsingEntity=false;
    DxfEntity::Vertex curVertex;
    bool inVertex=false;

    auto commitEntity=[&](){
        if(parsingEntity && !cur.type.isEmpty()){
            if(inVertex){
                cur.vertices<<curVertex;
                curVertex=DxfEntity::Vertex{};
                inVertex=false;
            }
            // Convertir CIRCLE en ARC fermé
            if(cur.type=="CIRCLE"){ cur.angle1=0; cur.angle2=360; }
            // Filtrer les entités sans géométrie utile
            if(cur.type=="LINE"||cur.type=="ARC"||cur.type=="CIRCLE"||
                cur.type=="LWPOLYLINE"||cur.type=="POLYLINE"||cur.type=="SPLINE"){
                entities<<cur;
            }
        }
        cur=DxfEntity{};
        parsingEntity=false;
    };

    while(!ts.atEnd()){
        if(!readPair(ts,code,value)) break;

        // ── Navigation sections ─────────────────────────────
        if(code==0){
            if(value=="SECTION"){}
            else if(value=="ENDSEC"){ inEntities=false; inBlocks=false; inTables=false; inModelSpace=false; }
            else if(value=="EOF") break;
        }
        if(code==2){
            if(value=="ENTITIES") inEntities=true;
            if(value=="BLOCKS")   inBlocks=true;
            if(value=="TABLES")   inTables=true;
            if(value=="*Model_Space"||value=="*MODEL_SPACE") inModelSpace=true;
        }

        // ── Lecture calques (TABLES section) ───────────────
        if(inTables && code==0 && value=="LAYER"){
            CadLayer nl; parsingEntity=false;
            // Lire les attributs du calque
            while(!ts.atEnd()){
                int lc; QString lv;
                if(!readPair(ts,lc,lv)) break;
                if(lc==0){ // fin de cet enregistrement LAYER
                    bool found=false;
                    for(auto&el:layersOut) if(el.name==nl.name){found=true;break;}
                    if(!found && !nl.name.isEmpty()) layersOut<<nl;
                    // Remettre ce token pour l'itération principale
                    // (on ne peut pas "pushback" un token facilement, on traite ici)
                    if(lv=="LAYER"){
                        nl=CadLayer{};
                    } else if(lv=="ENDTAB"||lv=="ENDSEC"){
                        inTables=false; break;
                    } else {
                        break;
                    }
                }
                else if(lc==2) nl.name=lv;
                else if(lc==62) nl.color=CadLayer::colorFromIndex(qAbs(lv.toInt()));
                else if(lc==70){ int fl=lv.toInt(); nl.frozen=(fl&1); nl.visible=!(fl&4); }
            }
        }

        // ── Lecture entités ────────────────────────────────
        bool inScope=(inEntities)||(inBlocks&&inModelSpace);
        if(!inScope) continue;

        if(code==0){
            commitEntity();
            // Nouveaux types d'entité
            static const QStringList supported={"LINE","ARC","CIRCLE","LWPOLYLINE","POLYLINE","SPLINE"};
            if(supported.contains(value)){
                cur.type=value;
                parsingEntity=true;
            }
            // Sommet POLYLINE
            else if(value=="VERTEX"&&parsingEntity&&cur.type=="POLYLINE"){
                if(inVertex) cur.vertices<<curVertex;
                curVertex=DxfEntity::Vertex{};
                inVertex=true;
            }
            else if(value=="SEQEND"&&inVertex){
                cur.vertices<<curVertex;
                inVertex=false;
            }
        }
        else if(parsingEntity){
            // Attributs communs
            if(code==8) { cur.layer=value; }
            else if(code==62) cur.color=value.toInt();
            // Coordonnées
            // code 10/20/30 : comportement selon le type d'entité
            else if(code==10){
                if(inVertex)               curVertex.x=value.toDouble();
                else if(cur.type=="LWPOLYLINE"){ DxfEntity::Vertex v; v.x=value.toDouble(); cur.vertices<<v; }
                else if(cur.type=="SPLINE") cur.splineCtrl<<QPointF(value.toDouble(),0.0);
                else                        cur.x1=value.toDouble();
            }
            else if(code==20){
                if(inVertex)               curVertex.y=value.toDouble();
                else if(cur.type=="LWPOLYLINE"){ if(!cur.vertices.isEmpty()) cur.vertices.last().y=value.toDouble(); }
                else if(cur.type=="SPLINE"){ if(!cur.splineCtrl.isEmpty()) cur.splineCtrl.last().setY(value.toDouble()); }
                else                        cur.y1=value.toDouble();
            }
            else if(code==30){ if(inVertex) curVertex.z=value.toDouble(); else cur.z1=value.toDouble(); }
            else if(code==11) cur.x2=value.toDouble();
            else if(code==21) cur.y2=value.toDouble();
            else if(code==31) cur.z2=value.toDouble();
            // Arc/cercle
            else if(code==40) cur.radius=value.toDouble();
            else if(code==50) cur.angle1=value.toDouble();
            else if(code==51) cur.angle2=value.toDouble();
            else if(code==70) cur.flags=value.toInt();
            else if(code==42 && cur.type=="LWPOLYLINE"){
                if(!cur.vertices.isEmpty()) cur.vertices.last().bulge=value.toDouble();
            }
            // SPLINE : points de contrôle accumulés dans splineCtrl (voir code==10 ci-dessus)
        }
    }
    commitEntity();
    return entities;
}

// ── Chaînage des entités en contours connectés ──────────────────
QVector<CadContour> CadImporter::chainEntities(
    const QVector<DxfEntity>& entities,
    const QVector<CadLayer>& layers,
    double tolerance)
{
    QVector<CadContour> result;
    int nextId=1;

    // 1. Convertir les entités autonomes (CIRCLE, LWPOLYLINE, POLYLINE fermée)
    //    directement en contours
    QVector<int> unchained; // indices des entités LINE/ARC à chaîner

    for(int i=0;i<entities.size();++i){
        const DxfEntity& e=entities[i];

        if(e.type=="CIRCLE"){
            CadContour c=entityToContour(e,nextId++,layers);
            c.closed=true;
            result<<c;
            continue;
        }
        if(e.type=="LWPOLYLINE"||e.type=="POLYLINE"){
            CadContour c=entityToContour(e,nextId++,layers);
            result<<c;
            continue;
        }
        if(e.type=="SPLINE"){
            CadContour c=entityToContour(e,nextId++,layers);
            result<<c;
            continue;
        }
        // LINE et ARC → chaînage
        unchained<<i;
    }

    // 2. Chaîner LINE/ARC par calque
    // Grouper par calque
    QMap<QString, QVector<int>> byLayer;
    for(int idx:unchained) byLayer[entities[idx].layer]<<idx;

    for(auto it=byLayer.begin();it!=byLayer.end();++it){
        QVector<int> pool=it.value();
        QVector<bool> used(pool.size(),false);

        while(true){
            // Trouver le premier non-utilisé
            int startIdx=-1;
            for(int i=0;i<pool.size();++i) if(!used[i]){startIdx=i;break;}
            if(startIdx<0) break;

            // Construire un contour en chaînant
            CadContour c;
            c.id=nextId++;
            c.layer=it.key();
            // Couleur depuis calque
            for(const CadLayer&l:layers) if(l.name==c.layer){c.color=l.color;break;}

            used[startIdx]=true;
            const DxfEntity& first=entities[pool[startIdx]];
            c.segments<<[&]()->CadSegment{
                CadSegment s;
                if(first.type=="LINE"){
                    s.type=CadSegment::Line;
                    s.x1=first.x1;s.y1=first.y1;s.x2=first.x2;s.y2=first.y2;
                } else { // ARC
                    s.type=CadSegment::Arc;
                    s.x1=first.x1;s.y1=first.y1;
                    s.radius=first.radius;
                    s.angle1=first.angle1;s.angle2=first.angle2;
                    s.ccw=true;
                }
                return s;
            }();

            // Chercher continuellement le segment suivant
            bool extended=true;
            while(extended){
                extended=false;
                QPointF ep=c.segments.last().endPt();
                for(int i=0;i<pool.size();++i){
                    if(used[i]) continue;
                    const DxfEntity& e=entities[pool[i]];
                    CadSegment s;
                    if(e.type=="LINE"){
                        s.type=CadSegment::Line;
                        s.x1=e.x1;s.y1=e.y1;s.x2=e.x2;s.y2=e.y2;
                    } else {
                        s.type=CadSegment::Arc;
                        s.x1=e.x1;s.y1=e.y1;
                        s.radius=e.radius;
                        s.angle1=e.angle1;s.angle2=e.angle2;
                        s.ccw=true;
                    }
                    QPointF sp=s.startPt(), ep2=s.endPt();
                    double d1=(ep-sp).manhattanLength();
                    double d2=(ep-ep2).manhattanLength();
                    if(d1<tolerance){
                        c.segments<<s;
                        used[i]=true; extended=true; break;
                    } else if(d2<tolerance){
                        // Inverser le segment
                        if(s.type==CadSegment::Line){
                            std::swap(s.x1,s.x2); std::swap(s.y1,s.y2);
                        } else {
                            std::swap(s.angle1,s.angle2);
                            s.ccw=!s.ccw;
                        }
                        c.segments<<s;
                        used[i]=true; extended=true; break;
                    }
                }
            }

            // Vérifier fermeture
            if(!c.segments.isEmpty()){
                QPointF sp=c.segments.first().startPt();
                QPointF ep=c.segments.last().endPt();
                c.closed=(ep-sp).manhattanLength()<tolerance;
            }

            if(!c.segments.isEmpty()) result<<c;
        }
    }

    return result;
}

CadContour CadImporter::entityToContour(
    const DxfEntity& e, int id, const QVector<CadLayer>& layers)
{
    CadContour c;
    c.id=id;
    c.layer=e.layer;
    for(const CadLayer&l:layers) if(l.name==e.layer){c.color=l.color;break;}

    if(e.type=="CIRCLE"){
        CadSegment s;
        s.type=CadSegment::Circle;
        s.x1=e.x1; s.y1=e.y1;
        s.radius=e.radius;
        s.angle1=0; s.angle2=360; s.ccw=true;
        c.segments<<s;
        c.closed=true;
        return c;
    }

    if(e.type=="LWPOLYLINE"){
        bool closed=(e.flags&1);
        int n=e.vertices.size();
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            if(j==0&&!closed) break;
            const auto& v=e.vertices[i];
            const auto& vn=e.vertices[j];
            double bulge=v.bulge;
            if(qAbs(bulge)<1e-10){
                // Segment droit
                CadSegment s;
                s.type=CadSegment::Line;
                s.x1=v.x; s.y1=v.y; s.x2=vn.x; s.y2=vn.y;
                c.segments<<s;
            } else {
                // Arc depuis le bulge
                // bulge = tan(angle_subtended/4)
                double d=std::sqrt((vn.x-v.x)*(vn.x-v.x)+(vn.y-v.y)*(vn.y-v.y));
                double r=d*(bulge*bulge+1.0)/(4.0*qAbs(bulge));
                double mx=(v.x+vn.x)/2.0, my=(v.y+vn.y)/2.0;
                double dx=vn.x-v.x, dy=vn.y-v.y;
                double nx=-dy, ny=dx; // perpendiculaire
                double nl=std::sqrt(nx*nx+ny*ny);
                if(nl>1e-10){ nx/=nl; ny/=nl; }
                double sagitta=(r-std::sqrt(r*r-d*d/4.0));
                if(bulge<0) sagitta=-sagitta;
                double cx=mx+nx*(r-sagitta)/r; // approx centre
                double cy=my+ny*(r-sagitta)/r; // approx
                // Recalcul exact du centre
                double t=(1.0/bulge - bulge)/2.0;
                cx=mx - t*dy/2.0*(d/d);
                cy=my + t*dx/2.0*(d/d);
                // angles
                double a1=qRadiansToDegrees(std::atan2(v.y-cy,v.x-cx));
                double a2=qRadiansToDegrees(std::atan2(vn.y-cy,vn.x-cx));
                CadSegment s;
                s.type=CadSegment::Arc;
                s.x1=cx; s.y1=cy;
                s.radius=r;
                s.angle1=a1; s.angle2=a2;
                s.ccw=(bulge>0);
                c.segments<<s;
            }
        }
        c.closed=closed;
        return c;
    }

    if(e.type=="POLYLINE"){
        int n=e.vertices.size();
        bool closed=(e.flags&1);
        for(int i=0;i<n;++i){
            int j=(i+1)%n;
            if(j==0&&!closed) break;
            CadSegment s;
            s.type=CadSegment::Line;
            s.x1=e.vertices[i].x; s.y1=e.vertices[i].y;
            s.x2=e.vertices[j].x; s.y2=e.vertices[j].y;
            c.segments<<s;
        }
        c.closed=closed;
        return c;
    }

    if(e.type=="SPLINE"){
        // Approximation B-spline cubique par segments de Bézier
        const QVector<QPointF>& ctrl=e.splineCtrl;
        if(ctrl.size()<2){
            if(!ctrl.isEmpty()){
                CadSegment s; s.type=CadSegment::Line;
                s.x1=ctrl.first().x(); s.y1=ctrl.first().y();
                s.x2=ctrl.last().x();  s.y2=ctrl.last().y();
                c.segments<<s;
            }
            return c;
        }
        // Simple: traiter comme polyligne sur les points de contrôle
        for(int i=0;i<ctrl.size()-1;++i){
            CadSegment s; s.type=CadSegment::Line;
            s.x1=ctrl[i].x(); s.y1=ctrl[i].y();
            s.x2=ctrl[i+1].x(); s.y2=ctrl[i+1].y();
            c.segments<<s;
        }
        c.closed=((ctrl.first()-ctrl.last()).manhattanLength()<0.01);
        return c;
    }

    return c;
}

QRectF CadImporter::computeExtents(const QVector<CadContour>& contours)
{
    if(contours.isEmpty()) return {};
    double xMin=1e18,xMax=-1e18,yMin=1e18,yMax=-1e18;
    for(const CadContour&c:contours){
        QRectF b=c.bbox();
        if(b.isEmpty()) continue;
        xMin=qMin(xMin,b.left());   xMax=qMax(xMax,b.right());
        yMin=qMin(yMin,b.top());    yMax=qMax(yMax,b.bottom());
    }
    if(xMin>xMax) return {};
    return QRectF(xMin,yMin,xMax-xMin,yMax-yMin);
}

// ── loadDxf ─────────────────────────────────────────────────────
CadDocument CadImporter::loadDxf(const QString& filePath)
{
    CadDocument doc;
    doc.filePath=filePath;
    doc.format="DXF";

    if(!QFile::exists(filePath)){
        doc.error="Fichier introuvable : "+filePath;
        return doc;
    }

    QVector<CadLayer> layers;
    QVector<DxfEntity> entities=parseDxfEntities(filePath,layers);

    // Ajouter calques manquants référencés par les entités
    for(const DxfEntity&e:entities){
        bool found=false;
        for(const CadLayer&l:layers) if(l.name==e.layer){found=true;break;}
        if(!found){
            CadLayer nl; nl.name=e.layer;
            nl.color=CadLayer::colorFromIndex(e.color!=256?e.color:7);
            layers<<nl;
        }
    }

    doc.layers=layers;
    doc.contours=chainEntities(entities,layers);
    doc.extents=computeExtents(doc.contours);
    doc.valid=!doc.contours.isEmpty();

    if(doc.contours.isEmpty()&&!entities.isEmpty())
        doc.error="Aucun contour extrait ("+QString::number(entities.size())+" entités brutes)";

    qDebug()<<"[CAD] DXF chargé:"<<filePath
             <<"→"<<entities.size()<<"entités →"<<doc.contours.size()<<"contours";
    return doc;
}

// ═══════════════════════════════════════════════════════════════
//  STEP / IGES via OCC
// ═══════════════════════════════════════════════════════════════
#ifdef WITH_OCC
// Convertit un edge OCC en CadSegment(s)
static QVector<CadSegment> edgeToSegments(const TopoDS_Edge& edge, double tol=0.01)
{
    QVector<CadSegment> segs;
    BRepAdaptor_Curve curve(edge);
    double first=curve.FirstParameter(), last=curve.LastParameter();

    switch(curve.GetType()){
    case GeomAbs_Line: {
        gp_Pnt p1=curve.Value(first), p2=curve.Value(last);
        CadSegment s;
        s.type=CadSegment::Line;
        s.x1=p1.X(); s.y1=p1.Y();
        s.x2=p2.X(); s.y2=p2.Y();
        segs<<s;
        break;
    }
    case GeomAbs_Circle: {
        gp_Circ circ=curve.Circle();
        gp_Pnt ctr=circ.Location();
        double r=circ.Radius();
        CadSegment s;
        s.type=CadSegment::Arc;
        s.x1=ctr.X(); s.y1=ctr.Y();
        s.radius=r;
        // angles depuis les paramètres
        gp_Pnt p1=curve.Value(first), p2=curve.Value(last);
        s.angle1=qRadiansToDegrees(std::atan2(p1.Y()-ctr.Y(),p1.X()-ctr.X()));
        s.angle2=qRadiansToDegrees(std::atan2(p2.Y()-ctr.Y(),p2.X()-ctr.X()));
        // Paramètre croissant = sens trigo autour de l'axe du cercle :
        // axe vers le bas (-Z) → sens horaire vu de dessus
        s.ccw = (last > first) == (circ.Axis().Direction().Z() >= 0.0);
        segs<<s;
        break;
    }
    default: {
        // Courbes complexes (ellipse, spline, etc.) → approximation par segments
        int n=qMax(4,int((last-first)/tol));
        gp_Pnt prev=curve.Value(first);
        for(int i=1;i<=n;++i){
            double t=first+i*(last-first)/n;
            gp_Pnt cur=curve.Value(t);
            CadSegment s;
            s.type=CadSegment::Line;
            s.x1=prev.X(); s.y1=prev.Y();
            s.x2=cur.X();  s.y2=cur.Y();
            if(s.length()>1e-6) segs<<s;
            prev=cur;
        }
        break;
    }
    }
    return segs;
}

CadDocument CadImporter::occLoad(const QString& filePath, const QString& format)
{
    CadDocument doc;
    doc.filePath=filePath;
    doc.format=format;

    TopoDS_Shape shape;
    if(format=="STEP"){
        STEPControl_Reader reader;
        if(reader.ReadFile(filePath.toLocal8Bit().constData())!=IFSelect_RetDone){
            doc.error="Erreur lecture STEP : "+filePath; return doc;
        }
        reader.TransferRoots();
        shape=reader.OneShape();
    } else {
        IGESControl_Reader reader;
        if(reader.ReadFile(filePath.toLocal8Bit().constData())!=IFSelect_RetDone){
            doc.error="Erreur lecture IGES : "+filePath; return doc;
        }
        reader.TransferRoots();
        shape=reader.OneShape();
    }

    if(shape.IsNull()){ doc.error="Shape nulle après lecture"; return doc; }

    // ── Maillage pour la vue 3D ombrée ────────────────────────
    {
        Bnd_Box bb; BRepBndLib::Add(shape, bb);
        if (!bb.IsVoid()) {
            double x0,y0,z0,x1,y1,z1; bb.Get(x0,y0,z0,x1,y1,z1);
            doc.bbMin[0]=float(x0); doc.bbMin[1]=float(y0); doc.bbMin[2]=float(z0);
            doc.bbMax[0]=float(x1); doc.bbMax[1]=float(y1); doc.bbMax[2]=float(z1);
            const double diag = std::sqrt((x1-x0)*(x1-x0)+(y1-y0)*(y1-y0)+(z1-z0)*(z1-z0));
            BRepMesh_IncrementalMesh mesher(shape, qBound(0.002, diag * 0.00002, 0.005), Standard_False, 0.015, Standard_True);   // très fin : pas de facettes visibles en finition   // fin : surfaces lisses pour l'usinage
        }
        int faceNo = 0;
        for (TopExp_Explorer fx(shape, TopAbs_FACE); fx.More(); fx.Next(), ++faceNo) {
            const TopoDS_Face face = TopoDS::Face(fx.Current());
            TopLoc_Location loc;
            Handle(Poly_Triangulation) tri = BRep_Tool::Triangulation(face, loc);
            if (tri.IsNull()) continue;
            const gp_Trsf tr = loc.Transformation();
            const bool inv = (face.Orientation() == TopAbs_REVERSED);
            // Normales lissées : moyenne des triangles autour de chaque
            // sommet, À L'INTÉRIEUR d'une face (les arêtes vives entre
            // faces restent nettes). Évite l'effet « tissage » des galbes.
            const int nbN = tri->NbNodes();
            QVector<gp_Pnt> P(nbN + 1);
            QVector<double> N((nbN + 1) * 3, 0.0);
            for (int i = 1; i <= nbN; ++i) P[i] = tri->Node(i).Transformed(tr);
            struct T3 { int a, b, c; };
            QVector<T3> tris; tris.reserve(tri->NbTriangles());
            for (int t = 1; t <= tri->NbTriangles(); ++t) {
                int n1, n2, n3;
                tri->Triangle(t).Get(n1, n2, n3);
                if (inv) std::swap(n2, n3);
                const gp_Pnt &a = P[n1], &b = P[n2], &c = P[n3];
                const double ux=b.X()-a.X(), uy=b.Y()-a.Y(), uz=b.Z()-a.Z();
                const double vx=c.X()-a.X(), vy=c.Y()-a.Y(), vz=c.Z()-a.Z();
                const double nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;   // pondéré par l'aire
                if (nx*nx + ny*ny + nz*nz < 1e-24) continue;
                for (int k : {n1, n2, n3}) { N[k*3] += nx; N[k*3+1] += ny; N[k*3+2] += nz; }
                tris.append({n1, n2, n3});
            }
            for (const T3 &t3 : tris) {
                for (int k : {t3.a, t3.b, t3.c}) {
                    double nx = N[k*3], ny = N[k*3+1], nz = N[k*3+2];
                    const double ln = std::sqrt(nx*nx + ny*ny + nz*nz);
                    if (ln > 1e-12) { nx /= ln; ny /= ln; nz /= ln; }
                    doc.mesh << float(P[k].X()) << float(P[k].Y()) << float(P[k].Z())
                             << float(nx) << float(ny) << float(nz);
                }
                doc.meshFace << faceNo;
            }
        }
        // Arêtes B-rep (traits noirs sur la vue 3D)
        for (TopExp_Explorer ex(shape, TopAbs_EDGE); ex.More(); ex.Next()) {
            const TopoDS_Edge e = TopoDS::Edge(ex.Current());
            if (BRep_Tool::Degenerated(e)) continue;
            BRepAdaptor_Curve c(e);
            const double a = c.FirstParameter(), b = c.LastParameter();
            const int n = (c.GetType() == GeomAbs_Line) ? 1 : 32;
            if (c.GetType() == GeomAbs_Circle) {               // centre des rayons / cercles
                const gp_Pnt ct = c.Circle().Location();
                bool deja = false;
                for (int k = 0; k + 2 < doc.centres3d.size(); k += 3)
                    if (std::fabs(doc.centres3d[k] - ct.X()) < 1e-3 && std::fabs(doc.centres3d[k + 1] - ct.Y()) < 1e-3
                        && std::fabs(doc.centres3d[k + 2] - ct.Z()) < 1e-3) { deja = true; break; }
                if (!deja) doc.centres3d << float(ct.X()) << float(ct.Y()) << float(ct.Z());
            }
            gp_Pnt prev = c.Value(a);
            for (int i = 1; i <= n; ++i) {
                gp_Pnt cur = c.Value(a + (b - a) * i / n);
                doc.edges3d << float(prev.X()) << float(prev.Y()) << float(prev.Z())
                            << float(cur.X())  << float(cur.Y())  << float(cur.Z());
                prev = cur;
            }
        }
        // Encombrement EXACT depuis le maillage : la boîte d'OpenCASCADE
        // (BRepBndLib) est gonflée sur les surfaces courbes (pôles des
        // B-splines + tolérance) -> ~1 mm de trop sur le dessus du chevalet.
        if (doc.mesh.size() >= 6) {
            for (int k = 0; k < 3; ++k) { doc.bbMin[k] = 1e30f; doc.bbMax[k] = -1e30f; }
            for (int i = 0; i + 5 < doc.mesh.size(); i += 6)
                for (int k = 0; k < 3; ++k) {
                    doc.bbMin[k] = qMin(doc.bbMin[k], doc.mesh[i + k]);
                    doc.bbMax[k] = qMax(doc.bbMax[k], doc.mesh[i + k]);
                }
        }
        qDebug() << "[CAD] maillage :" << doc.meshFace.size() << "triangles,"
                 << doc.edges3d.size() / 6 << "segments d'arêtes"
                 << "encombrement Z" << doc.bbMin[2] << doc.bbMax[2];
    }

    // Ajouter calque par défaut
    CadLayer defLayer; defLayer.name="0"; defLayer.color=Qt::cyan;
    doc.layers<<defLayer;

    // Arêtes à ne PAS mettre dans les contours 2D :
    //  - couture entre deux faces planes du même plan (STEP « maillé » :
    //    chaque face plane coupée en triangles → diagonales parasites)
    //  - arêtes verticales (réduites à un point vues de dessus)
    TopTools_IndexedDataMapOfShapeListOfShape aretesFaces;
    TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, aretesFaces);
    auto aretInutile = [&aretesFaces](const TopoDS_Edge &e) -> bool {
        if (BRep_Tool::Degenerated(e)) return true;
        {   // vue de dessus : longueur projetée nulle (arête verticale droite)
            BRepAdaptor_Curve c(e);
            if (c.GetType() == GeomAbs_Line) {
                const gp_Pnt a = c.Value(c.FirstParameter()), b = c.Value(c.LastParameter());
                if (std::hypot(b.X() - a.X(), b.Y() - a.Y()) < 1e-4) return true;
            }
        }
        const int i = aretesFaces.FindIndex(e);
        if (i <= 0) return false;
        const TopTools_ListOfShape &faces = aretesFaces.FindFromIndex(i);
        if (faces.Extent() != 2) return false;
        const TopoDS_Face f1 = TopoDS::Face(faces.First()), f2 = TopoDS::Face(faces.Last());
        if (f1.IsSame(f2)) return false;                 // couture d'une même face (cylindre)
        BRepAdaptor_Surface s1(f1), s2(f2);
        if (s1.GetType() != GeomAbs_Plane || s2.GetType() != GeomAbs_Plane) return false;
        const gp_Pln p1 = s1.Plane(), p2 = s2.Plane();
        const gp_Dir n1 = p1.Axis().Direction(), n2 = p2.Axis().Direction();
        if (std::fabs(n1.Dot(n2)) < 0.99999) return false;   // pas le même plan
        return p1.Distance(p2.Location()) < 1e-4;            // même plan : couture inutile
    };

    // Extraire toutes les edges
    int id=1;
    TopExp_Explorer expl(shape, TopAbs_EDGE);
    // Grouper les edges en wires (contours)
    // Pour simplifier : chaque wire = un contour
    TopExp_Explorer wireExp(shape, TopAbs_WIRE);
    while(wireExp.More()){
        TopoDS_Wire wire=TopoDS::Wire(wireExp.Current());
        CadContour c;
        c.id=id++;
        c.layer="0";
        c.color=Qt::cyan;

        // Arêtes dans l'ordre du wire et dans son sens (une arête « reversed »
        // est parcourue à l'envers) : sinon les segments se suivaient mal
        for (BRepTools_WireExplorer we(wire); we.More(); we.Next()) {
            const TopoDS_Edge e = we.Current();
            if (aretInutile(e)) continue;
            QVector<CadSegment> segs = edgeToSegments(e);
            if (e.Orientation() == TopAbs_REVERSED) {
                std::reverse(segs.begin(), segs.end());
                for (CadSegment &sg : segs) {
                    if (sg.type == CadSegment::Line) { std::swap(sg.x1, sg.x2); std::swap(sg.y1, sg.y2); }
                    else if (sg.type == CadSegment::Arc) { std::swap(sg.angle1, sg.angle2); sg.ccw = !sg.ccw; }
                }
            }
            c.segments.append(segs);
        }
        if(!c.segments.isEmpty()){
            // Vérifier fermeture
            QPointF sp=c.segments.first().startPt();
            QPointF ep=c.segments.last().endPt();
            c.closed=(ep-sp).manhattanLength()<0.1;
            doc.contours<<c;
        }
        wireExp.Next();
    }

    // Si pas de wires, essayer edges individuelles
    if(doc.contours.isEmpty()){
        while(expl.More()){
            if (aretInutile(TopoDS::Edge(expl.Current()))) { expl.Next(); continue; }
            auto segs=edgeToSegments(TopoDS::Edge(expl.Current()));
            if(!segs.isEmpty()){
                CadContour c;
                c.id=id++;
                c.layer="0";
                c.color=Qt::cyan;
                c.segments=segs;
                doc.contours<<c;
            }
            expl.Next();
        }
    }

    doc.extents=computeExtents(doc.contours);
    doc.valid=!doc.contours.isEmpty();
    qDebug()<<"[CAD]"<<format<<"chargé:"<<filePath<<"→"<<doc.contours.size()<<"contours";
    return doc;
}
#else
CadDocument CadImporter::occLoad(const QString& filePath, const QString& format)
{
    CadDocument doc;
    doc.error=format+" non supporté : compilez avec CONFIG+=WITH_OCC";
    return doc;
}
#endif

CadDocument CadImporter::loadStep(const QString& filePath)
{
    return occLoad(filePath,"STEP");
}

CadDocument CadImporter::loadIges(const QString& filePath)
{
    return occLoad(filePath,"IGES");
}

// ═══════════════════════════════════════════════════════════════
//  STL (binaire ou texte) — maillage direct, sans OpenCASCADE
//  Les triangles sont regroupés en « faces » (zones lisses séparées
//  par une cassure de plus de 60°) : les normales sont lissées dans
//  une face, les arêtes vives restent nettes, et la sélection de
//  faces d'Usinage 3D fonctionne comme sur un STEP.
// ═══════════════════════════════════════════════════════════════
#include <unordered_map>
#include <cstring>

// ── STL : contours des grandes surfaces planes (fond, dessus de cadre...) ──
//  Un STL n'a pas d'arêtes B-rep : on repère les surfaces planes horizontales
//  (pente < 3°, plus de 50 mm² d'un seul tenant) et on ajoute leurs bords, à
//  leur Z, aux traits de la vue 3D. On peut alors les cliquer comme les arêtes
//  d'un STEP (Contournage 3D, poche de contour depuis le modèle 3D).
//  Les bords sont rentrés de 0,08 mm dans le plat : une poche qui les suit
//  ne touche pas le pied des parois.
#include "clipper2/clipper.h"
static int contoursNiveauxPlats(CadDocument &doc)
{
    using namespace Clipper2Lib;
    const double X0 = doc.bbMin[0], Y0 = doc.bbMin[1];
    const double LX = doc.bbMax[0] - X0, LY = doc.bbMax[1] - Y0;
    if (LX <= 0 || LY <= 0 || doc.mesh.size() < 18) return 0;
    const double res = qMax(0.08, std::sqrt(LX * LY / 2.0e6));
    const int nx = int(LX / res) + 1, ny = int(LY / res) + 1;
    const float VIDE = -1e30f;
    std::vector<float> h(size_t(nx) * ny, VIDE);
    // carte de hauteur du dessus (triangles tournés vers le haut)
    for (int t = 0; t + 17 < doc.mesh.size(); t += 18) {
        const float *m = doc.mesh.constData() + t;
        const double ax = m[0], ay = m[1], az = m[2], bx = m[6], by = m[7], bz = m[8], cx = m[12], cy = m[13], cz = m[14];
        const double d = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
        if (std::fabs(d) < 1e-14) continue;
        const double nzz = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        if (nzz <= 0) continue;                                     // dessous / flancs
        const int i0 = qMax(0, int(std::floor((qMin(ax, qMin(bx, cx)) - X0) / res))), i1 = qMin(nx - 1, int(std::ceil((qMax(ax, qMax(bx, cx)) - X0) / res)));
        const int j0 = qMax(0, int(std::floor((qMin(ay, qMin(by, cy)) - Y0) / res))), j1 = qMin(ny - 1, int(std::ceil((qMax(ay, qMax(by, cy)) - Y0) / res)));
        for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) {
            const double px = X0 + i * res, py = Y0 + j * res;
            const double l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / d;
            const double l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / d;
            const double l3 = 1 - l1 - l2;
            if (l1 < -1e-9 || l2 < -1e-9 || l3 < -1e-9) continue;
            const float z = float(l1 * az + l2 * bz + l3 * cz);
            float &hh = h[size_t(j) * nx + i];
            if (z > hh) hh = z;
        }
    }
    auto H = [&](int i, int j) -> double {
        double s = 0; int c = 0;
        for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) {
            const int a = i + di, b = j + dj;
            if (a < 0 || b < 0 || a >= nx || b >= ny) continue;
            const float v = h[size_t(b) * nx + a]; if (v <= VIDE / 2) continue;
            s += v; ++c;
        }
        return c == 9 ? s / c : double(VIDE);
    };
    const double tmax = std::tan(3.0 * M_PI / 180.0);
    std::vector<char> plat(size_t(nx) * ny, 0);
    for (int j = 2; j + 2 < ny; ++j) for (int i = 2; i + 2 < nx; ++i) {
        const double a = H(i - 2, j), b = H(i + 2, j), c = H(i, j - 2), e = H(i, j + 2);
        if (a <= VIDE / 2 || b <= VIDE / 2 || c <= VIDE / 2 || e <= VIDE / 2) continue;
        plat[size_t(j) * nx + i] = std::hypot((b - a) / (4 * res), (e - c) / (4 * res)) < tmax ? 1 : 0;
    }
    std::vector<int> lab(size_t(nx) * ny, 0);
    int nl = 0, nContours = 0;
    const int minN = int(50.0 / (res * res));
    struct Vue { float z; double L, gx, gy; };
    std::vector<Vue> dejaVues;
    size_t fondN = 0; float fondZ = 0; int fi0 = 0, fi1 = -1, fj0 = 0, fj1 = -1;
    std::vector<char> fpAll(size_t(nx) * ny, 0);          // empreintes posées sur les plans inclinés
    PathsD hullsPlans;                                     // plans inclinés (enveloppes agrandies)
    PathsD hullsPres;                                      // ... agrandies de 3,5 mm (bord du fond près du plan)
    std::vector<float> niveaux;
    for (int s0 = 0; s0 < nx * ny; ++s0) {
        if (!plat[s0] || lab[s0]) continue;
        ++nl;
        std::vector<int> pile{s0}, comp;
        lab[s0] = nl;
        while (!pile.empty()) {
            const int c = pile.back(); pile.pop_back(); comp.push_back(c);
            const int ci = c % nx, cj = c / nx;
            const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
            for (int v : vs) if (v >= 0 && plat[v] && !lab[v]) { lab[v] = nl; pile.push_back(v); }
        }
        if (int(comp.size()) < minN) continue;
        // Z du plat : médiane
        std::vector<float> zs; zs.reserve(comp.size());
        for (int c : comp) zs.push_back(h[c]);
        std::nth_element(zs.begin(), zs.begin() + zs.size() / 2, zs.end());
        const float zp = zs[zs.size() / 2];
        if (comp.size() > fondN) {                       // le plus grand plat = le fond (relief)
            fondN = comp.size(); fondZ = zp;
            fi0 = nx; fi1 = -1; fj0 = ny; fj1 = -1;
            for (int c : comp) { fi0 = qMin(fi0, c % nx); fi1 = qMax(fi1, c % nx); fj0 = qMin(fj0, c / nx); fj1 = qMax(fj1, c / nx); }
        }
        // contour : union des segments de ligne de la composante
        std::sort(comp.begin(), comp.end());
        PathsD carres;
        size_t k = 0;
        while (k < comp.size()) {
            const int c = comp[k], j = c / nx; int i = c % nx;
            const int a = i; size_t kk = k + 1;
            while (kk < comp.size() && comp[kk] == comp[kk - 1] + 1 && comp[kk] / nx == j) { ++kk; ++i; }
            const double x0 = X0 + (a - 0.5) * res, x1 = X0 + (i + 0.5) * res;
            const double y0 = Y0 + (j - 0.5) * res, y1 = Y0 + (j + 0.5) * res;
            carres.push_back(PathD{PointD(x0, y0), PointD(x1, y0), PointD(x1, y1), PointD(x0, y1)});
            k = kk;
        }
        PathsD u = Union(carres, FillRule::NonZero, 4);
        u = InflatePaths(u, -(0.5 * res + 0.08), JoinType::Round, EndType::Polygon, 2.0, 4);
        u = SimplifyPaths(u, 0.6 * res);
        for (const PathD &p : u) {
            if (p.size() < 3 || std::fabs(Area(p)) < 2.0) continue;
            for (size_t q = 0; q < p.size(); ++q) {
                const PointD &a = p[q], &b = p[(q + 1) % p.size()];
                doc.edges3d << float(a.x) << float(a.y) << zp << float(b.x) << float(b.y) << zp;
            }
            ++nContours;
        }
        qDebug() << "[CAD] STL : plat a Z" << zp << "surface" << comp.size() * res * res << "mm2";
        if (comp.size() * res * res >= 300.0) niveaux.push_back(zp);   // coupes : seulement aux grands plats
        for (const PathD &p : u) if (p.size() >= 3 && std::fabs(Area(p)) >= 2.0) {
            double L = 0; PointD g(0, 0);
            for (size_t q = 0; q < p.size(); ++q) { const PointD &a = p[q], &b = p[(q + 1) % p.size()]; L += std::hypot(b.x - a.x, b.y - a.y); g.x += a.x; g.y += a.y; }
            g.x /= p.size(); g.y /= p.size();
            dejaVues.push_back({zp, L, g.x, g.y});
        }
    }
    // Coupes aux niveaux des plats : ce qui dépasse au-dessus de chaque plat
    // (ex. le corps au niveau du dessus du cadre) -> îlots pour une poche
    // descendue jusqu'à ce plat. Agrandies de 0,08 mm (la poche ne les touche pas).
    std::sort(niveaux.begin(), niveaux.end());
    std::vector<float> uniques;
    for (float z : niveaux) if (uniques.empty() || z - uniques.back() > 0.05f) uniques.push_back(z);
    const double aireTot = LX * LY;
    for (float zp : uniques) {
        PathsD carres;
        for (int j = 0; j < ny; ++j) {
            int i = 0;
            while (i < nx) {
                const float v = h[size_t(j) * nx + i];
                if (!(v > zp + 0.05f)) { ++i; continue; }
                const int a = i;
                while (i < nx && h[size_t(j) * nx + i] > zp + 0.05f) ++i;
                carres.push_back(PathD{PointD(X0 + (a - 0.5) * res, Y0 + (j - 0.5) * res), PointD(X0 + (i - 0.5) * res, Y0 + (j - 0.5) * res),
                                       PointD(X0 + (i - 0.5) * res, Y0 + (j + 0.5) * res), PointD(X0 + (a - 0.5) * res, Y0 + (j + 0.5) * res)});
            }
        }
        PathsD u = Union(carres, FillRule::NonZero, 4);
        u = InflatePaths(u, 0.08, JoinType::Round, EndType::Polygon, 2.0, 4);
        u = SimplifyPaths(u, 0.6 * res);
        for (const PathD &p : u) {
            if (p.size() < 3) continue;
            const double A = std::fabs(Area(p));
            if (A < 20.0 || A > 0.9 * aireTot) continue;
            double L = 0; PointD g(0, 0);
            for (size_t q = 0; q < p.size(); ++q) { const PointD &a = p[q], &b = p[(q + 1) % p.size()]; L += std::hypot(b.x - a.x, b.y - a.y); g.x += a.x; g.y += a.y; }
            g.x /= p.size(); g.y /= p.size();
            bool doublon = false;
            for (const auto &dv : dejaVues)
                if (std::fabs(dv.z - zp) < 0.05f && std::fabs(dv.L - L) < 0.03 * L && std::hypot(dv.gx - g.x, dv.gy - g.y) < 1.0) { doublon = true; break; }
            if (doublon) continue;
            for (size_t q = 0; q < p.size(); ++q) {
                const PointD &a = p[q], &b = p[(q + 1) % p.size()];
                doc.edges3d << float(a.x) << float(a.y) << zp << float(b.x) << float(b.y) << zp;
            }
            ++nContours;
        }
    }

    // Plans INCLINÉS (ex. dessus d'une table en perspective) : ce qui est posé
    // dessus (coudes...) -> empreinte au contact du plan, en boucle cliquable
    // (Z de chaque point = le plan). Permet d'ajouter « le bas des coudes » à
    // une zone dont la limite passe au bord du plan.
    {
        const double d2max = 0.004;
        std::vector<char> pl(size_t(nx) * ny, 0);
        for (int j = 2; j + 2 < ny; ++j) for (int i = 2; i + 2 < nx; ++i) {
            const size_t c = size_t(j) * nx + i;
            if (plat[c]) continue;                                 // déjà un plat horizontal
            const double h0 = H(i, j), a = H(i - 2, j), b = H(i + 2, j), cc = H(i, j - 2), e = H(i, j + 2);
            const double f1 = H(i - 2, j - 2), f2 = H(i + 2, j + 2), f3 = H(i - 2, j + 2), f4 = H(i + 2, j - 2);
            if (h0 <= VIDE / 2 || a <= VIDE / 2 || b <= VIDE / 2 || cc <= VIDE / 2 || e <= VIDE / 2
                || f1 <= VIDE / 2 || f2 <= VIDE / 2 || f3 <= VIDE / 2 || f4 <= VIDE / 2) continue;
            if (std::fabs(a - 2 * h0 + b) < d2max && std::fabs(cc - 2 * h0 + e) < d2max
                && std::fabs((f2 + f1 - f3 - f4) / 4.0) < d2max) pl[c] = 1;
        }
        std::vector<int> lb(size_t(nx) * ny, 0);
        int nlb = 0;
        const int minP = int(300.0 / (res * res));
        for (int s0 = 0; s0 < nx * ny; ++s0) {
            if (!pl[s0] || lb[s0]) continue;
            ++nlb;
            std::vector<int> pile{s0}, comp;
            lb[s0] = nlb;
            while (!pile.empty()) {
                const int c = pile.back(); pile.pop_back(); comp.push_back(c);
                const int ci = c % nx, cj = c / nx;
                const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
                for (int v : vs) if (v >= 0 && pl[v] && !lb[v]) { lb[v] = nlb; pile.push_back(v); }
            }
            if (int(comp.size()) < minP) continue;
            // plan moyen z = p0 + px x + py y (moindres carrés)
            double S[3][3] = {{0}}, B[3] = {0};
            for (int c : comp) {
                const double x = X0 + (c % nx) * res, y = Y0 + (c / nx) * res, z = h[c];
                const double v[3] = {1, x, y};
                for (int r = 0; r < 3; ++r) { B[r] += v[r] * z; for (int q = 0; q < 3; ++q) S[r][q] += v[r] * v[q]; }
            }
            const double det = S[0][0] * (S[1][1] * S[2][2] - S[1][2] * S[2][1]) - S[0][1] * (S[1][0] * S[2][2] - S[1][2] * S[2][0])
                             + S[0][2] * (S[1][0] * S[2][1] - S[1][1] * S[2][0]);
            if (std::fabs(det) < 1e-12) continue;
            auto detR = [&](int col) {
                double M[3][3]; for (int r = 0; r < 3; ++r) for (int q = 0; q < 3; ++q) M[r][q] = (q == col) ? B[r] : S[r][q];
                return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0])
                     + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
            };
            const double p0 = detR(0) / det, px = detR(1) / det, py = detR(2) / det;
            double rms = 0;
            for (int c : comp) { const double dz = h[c] - (p0 + px * (X0 + (c % nx) * res) + py * (Y0 + (c / nx) * res)); rms += dz * dz; }
            rms = std::sqrt(rms / comp.size());
            if (rms > 0.03) continue;                               // pas un vrai plan
            auto zPlan = [&](double x, double y) { return p0 + px * x + py * y; };
            // enveloppe convexe du plan (les encoches = ce qui est posé dessus)
            std::vector<PointD> pts;
            for (int c : comp) {
                const int ci = c % nx, cj = c / nx;
                bool bord = false;
                for (int v : {c - 1, c + 1, c - nx, c + nx}) if (v < 0 || v >= nx * ny || lb[v] != nlb) { bord = true; break; }
                if (bord || ci == 0 || cj == 0) pts.push_back(PointD(X0 + ci * res, Y0 + cj * res));
            }
            std::sort(pts.begin(), pts.end(), [](const PointD &a, const PointD &b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
            auto cr = [](const PointD &o, const PointD &a, const PointD &b) { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); };
            PathD hull;
            for (int pass = 0; pass < 2; ++pass) {
                const size_t base = hull.size();
                for (size_t q = 0; q < pts.size(); ++q) {
                    const PointD &pt = pass == 0 ? pts[q] : pts[pts.size() - 1 - q];
                    while (hull.size() >= base + 2 && cr(hull[hull.size() - 2], hull.back(), pt) <= 0) hull.pop_back();
                    hull.push_back(pt);
                }
                hull.pop_back();
            }
            if (hull.size() < 3) continue;
            const PathsD hullG = InflatePaths(PathsD{hull}, 1.5, JoinType::Miter, EndType::Polygon, 2.0, 4);
            if (hullG.empty()) continue;
            hullsPlans.push_back(hullG.front());
            { const PathsD hp = InflatePaths(PathsD{hull}, 3.5, JoinType::Miter, EndType::Polygon, 2.0, 4);
              if (!hp.empty()) hullsPres.push_back(hp.front()); }
            // empreinte : au-dessus du plan, dans l'enveloppe agrandie de 1,5 mm
            // (recouvre la limite d'une zone qui passe au bord du plan)
            std::vector<char> fp(size_t(nx) * ny, 0);
            for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
                const size_t c = size_t(j) * nx + i;
                if (h[c] <= VIDE / 2) continue;
                const double x = X0 + i * res, y = Y0 + j * res;
                if (h[c] <= zPlan(x, y) + 0.05) continue;
                if (PointInPolygon(PointD(x, y), hullG.front()) == PointInPolygonResult::IsOutside) continue;
                fp[c] = 1;
            }
            std::vector<int> lf(size_t(nx) * ny, 0);
            int nlf = 0;
            for (int t0 = 0; t0 < nx * ny; ++t0) {
                if (!fp[t0] || lf[t0]) continue;
                ++nlf;
                std::vector<int> pile2{t0}, cf;
                lf[t0] = nlf;
                while (!pile2.empty()) {
                    const int c = pile2.back(); pile2.pop_back(); cf.push_back(c);
                    const int ci = c % nx, cj = c / nx;
                    const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
                    for (int v : vs) if (v >= 0 && fp[v] && !lf[v]) { lf[v] = nlf; pile2.push_back(v); }
                }
                int dedans = 0;
                for (int c : cf)
                    if (PointInPolygon(PointD(X0 + (c % nx) * res, Y0 + (c / nx) * res), hull) != PointInPolygonResult::IsOutside) ++dedans;
                if (dedans * res * res < 20.0) continue;                  // bords, bruit
                for (int c : cf) fpAll[c] = 1;
                std::sort(cf.begin(), cf.end());
                PathsD carres;
                size_t k = 0;
                while (k < cf.size()) {
                    const int c = cf[k], j = c / nx; int i = c % nx;
                    const int a = i; size_t kk = k + 1;
                    while (kk < cf.size() && cf[kk] == cf[kk - 1] + 1 && cf[kk] / nx == j) { ++kk; ++i; }
                    carres.push_back(PathD{PointD(X0 + (a - 0.5) * res, Y0 + (j - 0.5) * res), PointD(X0 + (i + 0.5) * res, Y0 + (j - 0.5) * res),
                                           PointD(X0 + (i + 0.5) * res, Y0 + (j + 0.5) * res), PointD(X0 + (a - 0.5) * res, Y0 + (j + 0.5) * res)});
                    k = kk;
                }
                PathsD u = Union(carres, FillRule::NonZero, 4);
                u = InflatePaths(u, 0.08, JoinType::Round, EndType::Polygon, 2.0, 4);
                u = SimplifyPaths(u, 0.6 * res);
                for (const PathD &p : u) {
                    if (p.size() < 3 || std::fabs(Area(p)) < 5.0) continue;
                    for (size_t q = 0; q < p.size(); ++q) {
                        const PointD &a = p[q], &b = p[(q + 1) % p.size()];
                        doc.edges3d << float(a.x) << float(a.y) << float(zPlan(a.x, a.y))
                                    << float(b.x) << float(b.y) << float(zPlan(b.x, b.y));
                    }
                    ++nContours;
                    qDebug() << "[CAD] STL : empreinte posee sur un plan incline, aire" << std::fabs(Area(p)) << "mm2";
                }
            }
        }
    }

    // Contour du CORPS (relief posé sur le fond et sur les plans inclinés) :
    // ce qui dépasse du fond dans la fenêtre du fond (hors plans inclinés et
    // bord du cadre), plus les empreintes sur les plans -> une seule boucle,
    // cliquable comme un îlot (zone « que le corps »).
    if (fondN > 0 && fi1 > fi0 && fj1 > fj0) {
        const int m = int(std::ceil(1.5 / res));
        const int a0 = fi0 + m, a1 = fi1 - m, b0 = fj0 + m, b1 = fj1 - m;
        std::vector<char> corps(size_t(nx) * ny, 0);
        // fenêtre du fond, sauf près des plans inclinés : là le corps rejoint
        // son empreinte posée sur le plan (sinon un coude est coupé au bord)
        for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) {
            const size_t c = size_t(j) * nx + i;
            if (fpAll[c]) { corps[c] = 1; continue; }
            if (h[c] <= VIDE / 2 || h[c] <= fondZ + 0.1) continue;
            const PointD q(X0 + i * res, Y0 + j * res);
            if (i < a0 || i > a1 || j < b0 || j > b1) {
                bool pres = false;
                for (const PathD &hp : hullsPres) if (PointInPolygon(q, hp) != PointInPolygonResult::IsOutside) { pres = true; break; }
                if (!pres) continue;
            }
            bool surPlan = false;
            for (const PathD &hp : hullsPlans) if (PointInPolygon(q, hp) != PointInPolygonResult::IsOutside) { surPlan = true; break; }
            if (!surPlan) corps[c] = 1;
        }
        for (size_t c = 0; c < fpAll.size(); ++c) if (fpAll[c]) corps[c] = 1;
        // plus grande composante
        std::vector<int> lc(size_t(nx) * ny, 0);
        int nlc = 0; std::vector<int> best;
        for (int t0 = 0; t0 < nx * ny; ++t0) {
            if (!corps[t0] || lc[t0]) continue;
            ++nlc;
            std::vector<int> pile3{t0}, cc;
            lc[t0] = nlc;
            while (!pile3.empty()) {
                const int c = pile3.back(); pile3.pop_back(); cc.push_back(c);
                const int ci = c % nx, cj = c / nx;
                const int vs[4] = {ci > 0 ? c - 1 : -1, ci < nx - 1 ? c + 1 : -1, cj > 0 ? c - nx : -1, cj < ny - 1 ? c + nx : -1};
                for (int v : vs) if (v >= 0 && corps[v] && !lc[v]) { lc[v] = nlc; pile3.push_back(v); }
            }
            if (cc.size() > best.size()) best.swap(cc);
        }
        if (best.size() * res * res >= 300.0) {
            std::sort(best.begin(), best.end());
            PathsD carres;
            size_t k = 0;
            while (k < best.size()) {
                const int c = best[k], j = c / nx; int i = c % nx;
                const int a = i; size_t kk = k + 1;
                while (kk < best.size() && best[kk] == best[kk - 1] + 1 && best[kk] / nx == j) { ++kk; ++i; }
                carres.push_back(PathD{PointD(X0 + (a - 0.5) * res, Y0 + (j - 0.5) * res), PointD(X0 + (i + 0.5) * res, Y0 + (j - 0.5) * res),
                                       PointD(X0 + (i + 0.5) * res, Y0 + (j + 0.5) * res), PointD(X0 + (a - 0.5) * res, Y0 + (j + 0.5) * res)});
                k = kk;
            }
            PathsD u = Union(carres, FillRule::NonZero, 4);
            u = InflatePaths(u, 0.1, JoinType::Round, EndType::Polygon, 2.0, 4);
            u = SimplifyPaths(u, 0.6 * res);
            auto zEn = [&](double x, double y) {           // Z de la pièce au point (le pied du corps)
                const int i = qBound(0, int(std::lround((x - X0) / res)), nx - 1), j = qBound(0, int(std::lround((y - Y0) / res)), ny - 1);
                float z = h[size_t(j) * nx + i];
                if (z <= VIDE / 2) z = fondZ;
                return z;
            };
            double aMax = 0; const PathD *ext = nullptr;
            for (const PathD &p : u) if (std::fabs(Area(p)) > aMax) { aMax = std::fabs(Area(p)); ext = &p; }
            if (ext && ext->size() >= 3) {
                const PathD &p = *ext;                          // le tour extérieur seulement (pas les trous des mèches)
                for (size_t q = 0; q < p.size(); ++q) {
                    const PointD &a = p[q], &b = p[(q + 1) % p.size()];
                    doc.edges3d << float(a.x) << float(a.y) << zEn(a.x, a.y) << float(b.x) << float(b.y) << zEn(b.x, b.y);
                }
                ++nContours;
                qDebug() << "[CAD] STL : contour du corps (fond + plans inclines), aire" << aMax << "mm2";
            }
        }
    }
    return nContours;
}

CadDocument CadImporter::loadStl(const QString& filePath)
{
    CadDocument doc;
    doc.filePath = filePath;
    doc.format = "STL";
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly)) { doc.error = "Impossible d'ouvrir " + filePath; return doc; }
    const QByteArray data = f.readAll();
    f.close();

    std::vector<float> P;                       // 9 floats par triangle
    // Binaire : 80 octets + nb (uint32) + nb * 50 octets. Un STL texte
    // commence par « solid », mais certains binaires aussi : on se fie à la taille.
    bool binaire = false;
    quint32 nb = 0;
    if (data.size() >= 84) {
        memcpy(&nb, data.constData() + 80, 4);
        binaire = (qint64(84) + qint64(nb) * 50 == data.size());
    }
    if (binaire) {
        P.resize(size_t(nb) * 9);
        const char *q = data.constData() + 84;
        for (quint32 t = 0; t < nb; ++t, q += 50) memcpy(&P[size_t(t) * 9], q + 12, 36);
    } else {
        const QList<QByteArray> lignes = data.split('\n');
        for (const QByteArray &l0 : lignes) {
            const QByteArray l = l0.trimmed();
            if (!l.startsWith("vertex")) continue;
            const QList<QByteArray> m = l.simplified().split(' ');
            if (m.size() < 4) continue;
            P.push_back(m[1].toFloat()); P.push_back(m[2].toFloat()); P.push_back(m[3].toFloat());
        }
        P.resize(P.size() / 9 * 9);
    }
    const size_t nT = P.size() / 9;
    if (nT == 0) { doc.error = "STL vide ou illisible : " + filePath; return doc; }

    // ── sommets partagés (soudure à 1 µm) ──
    auto cle = [](const float *v) {
        const qint64 x = qRound64(v[0] * 1000.0), y = qRound64(v[1] * 1000.0), z = qRound64(v[2] * 1000.0);
        return (quint64(x & 0x1FFFFF) << 42) | (quint64(y & 0x1FFFFF) << 21) | quint64(z & 0x1FFFFF);
    };
    std::unordered_map<quint64, int> idx; idx.reserve(nT * 2);
    std::vector<int> T(nT * 3);
    std::vector<float> V; V.reserve(nT * 3);
    for (size_t t = 0; t < nT; ++t)
        for (int k = 0; k < 3; ++k) {
            const float *v = &P[t * 9 + k * 3];
            auto r = idx.emplace(cle(v), int(V.size() / 3));
            if (r.second) { V.push_back(v[0]); V.push_back(v[1]); V.push_back(v[2]); }
            T[t * 3 + k] = r.first->second;
        }
    std::vector<float>().swap(P);
    const int nV = int(V.size() / 3);
    // normales des triangles
    std::vector<float> NT(nT * 3);
    std::vector<char> ok(nT, 1);
    std::vector<float> aire(nT, 0.f);
    for (size_t t = 0; t < nT; ++t) {
        const float *a = &V[T[t*3]*3], *b = &V[T[t*3+1]*3], *c = &V[T[t*3+2]*3];
        const double ux=b[0]-a[0], uy=b[1]-a[1], uz=b[2]-a[2], vx=c[0]-a[0], vy=c[1]-a[1], vz=c[2]-a[2];
        double nx=uy*vz-uz*vy, ny=uz*vx-ux*vz, nz=ux*vy-uy*vx;
        const double ln = std::sqrt(nx*nx+ny*ny+nz*nz);
        if (ln < 1e-12) { ok[t] = 0; continue; }
        aire[t] = float(ln * 0.5);
        NT[t*3] = float(nx/ln); NT[t*3+1] = float(ny/ln); NT[t*3+2] = float(nz/ln);
    }
    // ── adjacence par arête ──
    std::unordered_map<quint64, int> arete; arete.reserve(nT * 2);
    std::vector<int> voisin(nT * 3, -1);
    for (size_t t = 0; t < nT; ++t) {
        if (!ok[t]) continue;
        for (int k = 0; k < 3; ++k) {
            const quint32 a = quint32(T[t*3+k]), b = quint32(T[t*3+(k+1)%3]);
            const quint64 e = (quint64(qMin(a,b)) << 32) | qMax(a,b);
            auto r = arete.emplace(e, int(t*3+k));
            if (!r.second && r.first->second >= 0) {
                const int o = r.first->second;
                voisin[t*3+k] = o / 3; voisin[o] = int(t);
                r.first->second = -1;                      // arête déjà appariée
            }
        }
    }
    std::unordered_map<quint64, int>().swap(arete);
    // ── faces : croissance de région, cassure > 60° ──
    const float cosMax = float(std::cos(60.0 * 3.14159265358979 / 180.0));   // relief : seules les vraies arêtes
    std::vector<int> face(nT, -1);
    int nF = 0;
    std::vector<int> pile;
    for (size_t s = 0; s < nT; ++s) {
        if (!ok[s] || face[s] >= 0) continue;
        face[s] = nF; pile.assign(1, int(s));
        while (!pile.empty()) {
            const int t = pile.back(); pile.pop_back();
            for (int k = 0; k < 3; ++k) {
                const int o = voisin[t*3+k];
                if (o < 0 || face[o] >= 0 || !ok[o]) continue;
                const float d = NT[t*3]*NT[o*3] + NT[t*3+1]*NT[o*3+1] + NT[t*3+2]*NT[o*3+2];
                if (d < cosMax) continue;
                face[o] = nF; pile.push_back(o);
            }
        }
        ++nF;
    }
    // ── micro-faces (quelques triangles sur une paroi raide maillée en
    //    grille) : rattachées à leur plus grande voisine, sinon elles
    //    font des petits triangles noirs et des stries d'ombrage ──
    {
        std::vector<int> taille(nF, 0);
        for (size_t t = 0; t < nT; ++t) if (ok[t]) ++taille[face[t]];
        std::vector<double> surf(nF, 0.0);
        for (size_t t = 0; t < nT; ++t) if (ok[t]) surf[face[t]] += aire[t];
        const int MINI = 200;
        for (int passe = 0; passe < 30; ++passe) {
            bool change = false;
            for (size_t t = 0; t < nT; ++t) {
                if (!ok[t] || taille[face[t]] >= MINI) continue;
                int best = -1, tb = taille[face[t]];
                for (int k = 0; k < 3; ++k) {
                    const int o = voisin[t*3+k];
                    if (o < 0 || !ok[o] || face[o] == face[t]) continue;
                    // jamais à travers un vrai angle droit (dessous / flancs de la plaque)
                    // (sauf une miette de moins de 2 mm² : pointe isolée dans une paroi raide)
                    if (surf[face[t]] > 2.0 && NT[t*3]*NT[o*3] + NT[t*3+1]*NT[o*3+1] + NT[t*3+2]*NT[o*3+2] < 0.035f) continue;
                    if (taille[face[o]] > tb) { tb = taille[face[o]]; best = face[o]; }
                }
                if (best >= 0) { --taille[face[t]]; ++taille[best]; surf[face[t]] -= aire[t]; surf[best] += aire[t]; face[t] = best; change = true; }
            }
            if (!change) break;
        }
        // renumérotation compacte
        std::vector<int> nouv(nF, -1); int n2 = 0;
        for (size_t t = 0; t < nT; ++t) if (ok[t]) { int &r = nouv[face[t]]; if (r < 0) r = n2++; face[t] = r; }
        nF = n2;
    }
    // ── normales lissées par sommet À L'INTÉRIEUR d'une face ──
    // (un sommet sur une arête vive reçoit une normale par face)
    std::unordered_map<quint64, int> sf; sf.reserve(nV * 2);
    std::vector<double> NS;
    std::vector<int> ref(nT * 3);
    for (size_t t = 0; t < nT; ++t) {
        if (!ok[t]) continue;
        for (int k = 0; k < 3; ++k) {
            const quint64 c = (quint64(quint32(T[t*3+k])) << 32) | quint32(face[t]);
            auto r = sf.emplace(c, int(NS.size() / 3));
            if (r.second) { NS.push_back(0); NS.push_back(0); NS.push_back(0); }
            const int i = r.first->second;
            NS[i*3] += NT[t*3]; NS[i*3+1] += NT[t*3+1]; NS[i*3+2] += NT[t*3+2];
            ref[t*3+k] = i;
        }
    }
    // ── « Faces » d'usinage d'un STL : un relief n'a pas de vraies faces.
    //    0 = tout le dessus, 1 = le dessous plat, 2 = les flancs de la boîte.
    //    (sinon la zone « 1 face » d'Usinage 3D ne prenait qu'un morceau
    //    du relief entre deux parois raides, et l'ébauche s'arrêtait)
    float bb0[3] = {1e30f, 1e30f, 1e30f}, bb1[3] = {-1e30f, -1e30f, -1e30f};
    for (int i = 0; i < nV; ++i)
        for (int k = 0; k < 3; ++k) { bb0[k] = qMin(bb0[k], V[i*3+k]); bb1[k] = qMax(bb1[k], V[i*3+k]); }
    std::vector<int> groupe(nT, 0);
    {
        const float tol = 0.01f;
        for (size_t t = 0; t < nT; ++t) {
            if (!ok[t]) continue;
            const float *a = &V[T[t*3]*3], *b = &V[T[t*3+1]*3], *c = &V[T[t*3+2]*3];
            if (NT[t*3+2] < -0.9f && a[2] < bb0[2] + tol && b[2] < bb0[2] + tol && c[2] < bb0[2] + tol) { groupe[t] = 1; continue; }
            if (std::fabs(NT[t*3+2]) < 0.1f) {
                for (int k = 0; k < 2; ++k)
                    if ((a[k] < bb0[k] + tol && b[k] < bb0[k] + tol && c[k] < bb0[k] + tol) ||
                        (a[k] > bb1[k] - tol && b[k] > bb1[k] - tol && c[k] > bb1[k] - tol)) { groupe[t] = 2; break; }
            }
        }
    }
    doc.mesh.reserve(int(nT * 18));
    doc.meshFace.reserve(int(nT));
    for (size_t t = 0; t < nT; ++t) {
        if (!ok[t]) continue;
        for (int k = 0; k < 3; ++k) {
            const float *v = &V[T[t*3+k]*3];
            double nx = NS[ref[t*3+k]*3], ny = NS[ref[t*3+k]*3+1], nz = NS[ref[t*3+k]*3+2];
            const double ln = std::sqrt(nx*nx+ny*ny+nz*nz);
            if (ln > 1e-12) { nx /= ln; ny /= ln; nz /= ln; }
            doc.mesh << v[0] << v[1] << v[2] << float(nx) << float(ny) << float(nz);
        }
        doc.meshFace << groupe[t];
    }
    // ── arêtes vives (entre deux faces) et bords libres → traits de la vue 3D ──
    for (size_t t = 0; t < nT; ++t) {
        if (!ok[t]) continue;
        for (int k = 0; k < 3; ++k) {
            const int o = voisin[t*3+k];
            const bool bord = (o < 0) || (groupe[o] != groupe[t]);
            if (!bord || (o >= 0 && o < int(t))) continue;   // chaque arête une seule fois
            const float *a = &V[T[t*3+k]*3], *b = &V[T[t*3+(k+1)%3]*3];
            doc.edges3d << a[0] << a[1] << a[2] << b[0] << b[1] << b[2];
        }
    }
    for (int k = 0; k < 3; ++k) { doc.bbMin[k] = 1e30f; doc.bbMax[k] = -1e30f; }
    for (int i = 0; i < nV; ++i)
        for (int k = 0; k < 3; ++k) { doc.bbMin[k] = qMin(doc.bbMin[k], V[i*3+k]); doc.bbMax[k] = qMax(doc.bbMax[k], V[i*3+k]); }
    {
        const int n = contoursNiveauxPlats(doc);
        qDebug() << "[CAD] STL :" << n << "contours de surfaces planes ajoutes aux aretes";
    }

    // Contour 2D : le rectangle d'encombrement (pas d'arêtes B-rep dans un STL)
    CadLayer defLayer; defLayer.name = "0"; defLayer.color = Qt::cyan;
    doc.layers << defLayer;
    CadContour c; c.id = 1; c.layer = "0"; c.color = Qt::cyan; c.closed = true;
    const double x0 = doc.bbMin[0], y0 = doc.bbMin[1], x1 = doc.bbMax[0], y1 = doc.bbMax[1];
    const double px[5] = {x0, x1, x1, x0, x0}, py[5] = {y0, y0, y1, y1, y0};
    for (int i = 0; i < 4; ++i) {
        CadSegment s; s.type = CadSegment::Line;
        s.x1 = px[i]; s.y1 = py[i]; s.x2 = px[i+1]; s.y2 = py[i+1];
        c.segments << s;
    }
    doc.contours << c;
    doc.extents = computeExtents(doc.contours);
    doc.valid = true;
    qDebug() << "[CAD] STL chargé :" << filePath << nT << "triangles," << nF << "faces,"
             << "Z" << doc.bbMin[2] << doc.bbMax[2];
    return doc;
}
