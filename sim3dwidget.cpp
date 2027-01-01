// ═══════════════════════════════════════════════════════════════
//  Sim3DWidget v4
//  – GCodeParserFreeCADCompatible (classe locale)
//  – OpenCASCADE : STEP, buildToolShape, applyToolCut, mesh GPU
//  – Heightmap fallback si pas de STEP
//  – tessArcPlane G17/G18/G19
// ═══════════════════════════════════════════════════════════════
// ── OCC includes — confinés ici, n'entrent PAS dans le .h ──────
#ifdef WITH_OCC
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <TopoDS_Shape.hxx>
#  include <TopoDS_Face.hxx>
#  include <TopoDS.hxx>
#  include <TopLoc_Location.hxx>
#  include <TopExp_Explorer.hxx>
#  include <TopAbs_ShapeEnum.hxx>
#  include <BRep_Tool.hxx>
#  include <Poly_Triangulation.hxx>
#  include <BRepMesh_IncrementalMesh.hxx>
#  include <STEPControl_Reader.hxx>
#  include <IFSelect_ReturnStatus.hxx>
#  include <BRepPrimAPI_MakeCylinder.hxx>
#  include <BRepPrimAPI_MakeTorus.hxx>
#  include <BRepPrimAPI_MakeCone.hxx>
#  include <BRepPrimAPI_MakeSphere.hxx>
#  include <BRepPrimAPI_MakeBox.hxx>
#  include <BRepAlgoAPI_Cut.hxx>
#  include <BRepAlgoAPI_Fuse.hxx>
#  include <gp_Ax2.hxx>
#  include <gp_Pnt.hxx>
#  include <gp_Dir.hxx>
#  include <gp_Vec.hxx>
#  include <gp_Trsf.hxx>
#endif // WITH_OCC

#include "sim3dwidget.h"
#include "translator.h"
#include <QSettings>
#include "machinegeo.h"
#include "machinemodel.h"
#include <QFutureWatcher>
#include <climits>
#include <QMouseEvent>
#include <QElapsedTimer>
#include <QWheelEvent>
#include <QRegularExpression>
#include <QThreadPool>
#include <QDebug>
#include <QPainter>
#include <QFontMetrics>
#include <QToolButton>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSignalBlocker>
#include <QStyle>
#include <QDialog>
#include <QTextBrowser>
#include <QPushButton>
#include <cmath>
#include <QThread>
#include <algorithm>
#include <array>
#ifdef Q_OS_WIN
#  include <windows.h>
#endif
#include <GL/gl.h>
#include <GL/glu.h>
#include <QOpenGLShaderProgram>
#include <QVector2D>
#include <QVector4D>

// Constantes OpenGL 3 absentes du gl.h Windows (OpenGL 1.1)
#ifndef GL_R32F
#  define GL_R32F 0x822E
#endif
#ifndef GL_CLAMP_TO_EDGE
#  define GL_CLAMP_TO_EDGE 0x812F
#endif
#ifndef GL_UNPACK_ROW_LENGTH
#  define GL_UNPACK_ROW_LENGTH 0x0CF2
#endif
#ifndef GL_R32I
#  define GL_R32I 0x8235
#endif
#ifndef GL_RED_INTEGER
#  define GL_RED_INTEGER 0x8D94
#endif

// ── OccData — pImpl ───────────────────────────────────────────
struct OccData {
#ifdef WITH_OCC
    TopoDS_Shape shape;
    TopoDS_Shape shapeOriginal;
#endif
};
#ifdef WITH_OCC
#  define OCC_SHAPE          (m_occ->shape)
#  define OCC_SHAPE_ORIGINAL (m_occ->shapeOriginal)
#else
#  define OCC_SHAPE_ORIGINAL (*(int*)nullptr)
#  define OCC_SHAPE          (*(int*)nullptr)
#endif

// ═══════════════════════════════════════════════════════════════
//  GCodeParserFreeCADCompatible
//  Classe locale (visible dans ce .cpp uniquement).
//  Inspirée du moteur FreeCAD Path (PathScripts, PathGeom.py).
//
//  Supporte :
//    G0/G1/G2/G3  – mouvements + arcs (I,J,K ou R)
//    G4           – temporisation (ignorée)
//    G17/18/19    – plan de travail pour arcs 3D
//    G20/G21      – pouces / millimètres
//    G28/G30      – retour machine (position 0,0,0)
//    G54-G59      – sélection WCS (offsets = 0 dans EazyNC)
//    G80/G81/G83  – fin cycle / perçage simple / débourrage
//    G90/G91      – absolu / incrémental
//    G93/G94      – avance inverse-temps / mm·min⁻¹
//    F/T          – avance et outil courant
//    G40/G41/G42  – compensation rayon CRC
// ═══════════════════════════════════════════════════════════════
class GCodeParserFreeCADCompatible
{
public:
    // ── ParsedMove ────────────────────────────────────────────
    struct ParsedMove {
        enum Kind { Rapid, Cut, ArcCW, ArcCCW };
        Kind   kind   = Cut;
        double x=0,y=0,z=0;      // destination absolue (mm)
        double i=0,j=0,k=0;      // offsets centre arc (relatifs)
        double r=0;               // rayon arc signé
        bool   hasR   = false;
        double f      = 0;        // avance effective (mm/min)
        int    toolT  = 0;
        int    lineIdx= -1;
        int    plane  = 17;       // 17=XY 18=ZX 19=YZ
        int    compMode   = 0;    // 0=off 41=G41 42=G42
        double compR  = 0;        // rayon CRC actif (mm)
        bool   isTransition = false;
        PassColor passColor = PassColor::Normal;
    };

    void parse(const QVector<GCodeLine> &lines, double rDefault)
    {
        m_rDefault = rDefault;
        m_moves.clear();
        prescanPassColors(lines);
        reset();
        const MachineGeo geo = MachineGeo::i();     // copie : la lecture peut tourner dans un autre fil
        static const QRegularExpression reM6(R"(\bM0*6\b)"), reTnum(R"(\bT(\d+))"), reG53(R"(\bG53\b)");

        static const QRegularExpression
            reG00(R"(\bG0*0\b)"), reG01(R"(\bG0*1\b)"),
            reG02(R"(\bG0*2\b)"), reG03(R"(\bG0*3\b)"),
            reG04(R"(\bG0*4\b)"),
            reG17(R"(\bG17\b)"),  reG18(R"(\bG18\b)"),  reG19(R"(\bG19\b)"),
            reG20(R"(\bG20\b)"),  reG21(R"(\bG21\b)"),
            reG28(R"(\bG28\b)"),  reG30(R"(\bG30\b)"),
            reG54(R"(\bG5[4-9]\b)"),
            reG80(R"(\bG80\b)"),  reG81(R"(\bG(?:81|82|84|85|86|89|74)\b)"),  reG83(R"(\bG83\b)"),
            reG90(R"(\bG90\b)"),  reG91(R"(\bG91\b)"),
            reG93(R"(\bG93\b)"),  reG94(R"(\bG94\b)"),
            reG40(R"(\bG40\b)"),  reG41(R"(\bG41\b)"),  reG42(R"(\bG42\b)"),
            reG68(R"(\bG68\b)"),  reG69(R"(\bG69\b)"),
            reDval(R"(D\s*=\s*Routil\s*=\s*([\d.]+))",
                   QRegularExpression::CaseInsensitiveOption),
            reDiam(R"(D\s*=\s*([\d.]+)\s*mm)",
                   QRegularExpression::CaseInsensitiveOption),
            reDnum(R"(\bD(\d+)\b)"),
            reTool(R"(\bT\d)"),
            reCfgOnly(R"(\bG(?:2[01]|1[7-9]|8[0-9])\b)");

        for (int li = 0; li < lines.size(); ++li) {
            const GCodeLine &gl = lines[li];

            // Commentaires : extraire D=Routil
            if (gl.type == GCodeLine::Comment || gl.type == GCodeLine::Blank) {
                QString raw = gl.code + ' ' + gl.comment;
                auto m = reDval.match(raw);
                if (m.hasMatch()) m_lastCommentR = m.captured(1).toDouble();
                else { auto m2=reDiam.match(raw); if(m2.hasMatch()) m_lastCommentR=m2.captured(1).toDouble()/2.0; }
                continue;
            }
            // Changement d'outil : la macro M6 emmène l'outil sur le palpeur puis
            // remonte en G53 Z0 -> le parcours repart de là (si la machine est connue)
            {
                const QString upm = gl.code.toUpper();
                if (reM6.match(upm).hasMatch()) {
                    auto mt = reTnum.match(upm);
                    if (mt.hasMatch()) m_T = mt.captured(1).toInt();
                    if (!m_firstMove && geo.offOk && geo.palpOk && geo.coursesOk) {
                        // trajet de la macro : remontée en G53 Z0, puis au-dessus du palpeur
                        const double zH = geo.cMax[2] + geo.off.z();
                        auto ajoute = [&](double x, double y, double z) {
                            ParsedMove mv;
                            mv.kind = ParsedMove::Rapid;
                            mv.x = x; mv.y = y; mv.z = z;
                            mv.toolT = m_T; mv.lineIdx = li; mv.plane = m_plane;
                            mv.f = m_f;
                            mv.passColor = (li < m_lpc.size()) ? m_lpc[li] : PassColor::Normal;
                            m_moves.append(mv);
                            m_x = x; m_y = y; m_z = z;
                        };
                        if (std::fabs(m_z - zH) > 1e-6) ajoute(m_x, m_y, zH);
                        ajoute(geo.palpX + geo.off.x(), geo.palpY + geo.off.y(), zH);
                    }
                    continue;
                }
            }
            if (gl.type==GCodeLine::Spindle||gl.type==GCodeLine::MFunction) continue;

            const QString &code = gl.code;
            QString up = code.toUpper().simplified();

            // Outil
            if (up.contains(reTool)) { double tv; if(parseParam(code,'T',tv)) m_T=int(tv); }
            // Plans
            if (up.contains(reG17)) m_plane=17;
            if (up.contains(reG18)) m_plane=18;
            if (up.contains(reG19)) m_plane=19;
            // Unités
            if (up.contains(reG20)) m_inch=true;
            if (up.contains(reG21)) m_inch=false;
            // Mode avance
            if (up.contains(reG93)) m_g93=true;
            if (up.contains(reG94)) m_g93=false;
            // Absolu/incrémental
            if (up.contains(reG90)) m_g91=false;
            if (up.contains(reG91)) m_g91=true;
            // Rotation G68/G69
            if (up.contains(reG68)){ double rv=0; parseParam(code,'R',rv); m_rotAngle=rv*M_PI/180.0; }
            if (up.contains(reG69)){ m_rotAngle=0; }
            // WCS (offsets = 0 dans EazyNC)
            if (up.contains(reG54)) { /* offsets nuls */ }
            // G80 fin cycle
            if (up.contains(reG80)) m_inCycle=false;
            // CRC
            bool isTrans=false;
            if (up.contains(reG40)) { m_comp=0;  isTrans=true; }
            if (up.contains(reG41)) { m_comp=41; isTrans=true; }
            if (up.contains(reG42)) { m_comp=42; isTrans=true; }
            if (m_comp!=0) resolveCompR(gl,up,reDval,reDiam,reDnum);
            // Avance
            double fv; if(parseParam(code,'F',fv)) m_f=fv;

            // Config pure sans mouvement → skip
            if (up.contains(reCfgOnly)
                && !up.contains(QRegularExpression(R"(\bG0*[0-4]\b)"))
                && !up.contains(QChar('X')) && !up.contains(QChar('Y')) && !up.contains(QChar('Z')))
                continue;
            if (up.contains(reG04)) continue; // dwell
            if (up.contains(reG28)||up.contains(reG30)) { m_x=m_y=m_z=0; continue; }

            // Destination
            double px,py,pz;
            bool hx=false,hy=false,hz=false;
            if(parseParam(code,'X',px)){ m_nx=m_g91?m_x+au(px):au(px); hx=true; } else m_nx=m_x;
            if(parseParam(code,'Y',py)){ m_ny=m_g91?m_y+au(py):au(py); hy=true; } else m_ny=m_y;
            if(parseParam(code,'Z',pz)){ m_nz=m_g91?m_z+au(pz):au(pz); hz=true; } else m_nz=m_z;
            const bool g53 = up.contains(reG53);
            if (g53) {
                // G53 = coordonnées machine : converties si le décalage est connu,
                // sinon la ligne est ignorée (on ne descend pas à Z0 pièce)
                if (!geo.offOk) continue;
                if (hx) m_nx = au(px) + geo.off.x();
                if (hy) m_ny = au(py) + geo.off.y();
                if (hz) m_nz = au(pz) + geo.off.z();
            }
            // Appliquer rotation G68 autour de l'origine
            if(!g53 && m_rotAngle!=0.0 && (hx||hy)){
                double cosA=cos(m_rotAngle), sinA=sin(m_rotAngle);
                double rx=m_nx*cosA - m_ny*sinA;
                double ry=m_nx*sinA + m_ny*cosA;
                m_nx=rx; m_ny=ry;
            }

            // Cycles perçage G81/G83
            if (up.contains(reG81)||up.contains(reG83)) {
                m_inCycle=true; m_cycleIsPeck=up.contains(reG83);
                double rl,zc,qv=2.0;
                parseParam(code,'R',rl); m_cycleR=au(rl);
                parseParam(code,'Z',zc); m_cycleZ=au(zc);
                parseParam(code,'Q',qv); m_cycleQ=au(qv);
                if(hx||hy) addCycle(m_nx,m_ny,li);
                m_x=m_nx; m_y=m_ny; continue;
            }
            if(m_inCycle&&(hx||hy)){ addCycle(m_nx,m_ny,li); m_x=m_nx; m_y=m_ny; continue; }
            if(!hx&&!hy&&!hz) continue;

            // Type de mouvement
            bool isG00=up.contains(reG00), isG01=up.contains(reG01);
            bool isG02=up.contains(reG02), isG03=up.contains(reG03);
            if(isG00) m_modalG1=false;
            if(isG01) m_modalG1=true;
            bool isArc  =(isG02||isG03);
            bool isRapid=g53||isG00||(gl.type==GCodeLine::Rapid&&!isArc&&!isG01&&!m_modalG1);

            ParsedMove mv;
            mv.kind      = isRapid?ParsedMove::Rapid:isG02?ParsedMove::ArcCW:isG03?ParsedMove::ArcCCW:ParsedMove::Cut;
            mv.x=m_nx; mv.y=m_ny; mv.z=m_nz;
            mv.toolT=m_T; mv.lineIdx=li; mv.plane=m_plane;
            mv.compMode=m_comp; mv.compR=m_compR; mv.isTransition=isTrans;
            mv.passColor=(li<m_lpc.size())?m_lpc[li]:PassColor::Normal;
            // Avance G93
            if(m_g93&&m_f>1e-9){ double dl=hypot(hypot(m_nx-m_x,m_ny-m_y),m_nz-m_z); mv.f=dl*m_f; }
            else mv.f=m_inch?m_f*25.4:m_f;     // mm/min (programme en pouces : in/min)
            // Arc I,J,K,R
            if(isArc){ double ii=0,jj=0,kk=0,rr=0; bool hr=parseParam(code,'R',rr);
                parseParam(code,'I',ii); parseParam(code,'J',jj); parseParam(code,'K',kk);
                mv.i=au(ii); mv.j=au(jj); mv.k=au(kk); mv.r=au(rr); mv.hasR=hr; }

            // Mouvements initiaux G0 : skip jusqu'au premier G0 XY inclus
            // Évite le mouvement parasite (0,0,0)→(0,0,Z) visible en simulation
            if (m_firstMove && isRapid) {
                m_x=m_nx; m_y=m_ny; m_z=m_nz;
                if (hx || hy) {
                    m_firstMove = false;
                    // Sauvegarder la position initiale après tous les skips
                    m_initX=m_nx; m_initY=m_ny; m_initZ=m_nz;
                }
                continue;  // pas de mouvement affiché
            }
            if (!isRapid) m_firstMove = false;  // premier G1 → fin du mode init

            m_moves.append(mv);
            m_x=m_nx; m_y=m_ny; m_z=m_nz;
        }
    }

    const QVector<ParsedMove> &moves() const { return m_moves; }
    double initialX() const { return m_initX; }
    double initialY() const { return m_initY; }
    double initialZ() const { return m_initZ; }

private:
    double m_x=0,m_y=0,m_z=0, m_nx=0,m_ny=0,m_nz=0;
    double m_initX=0,m_initY=0,m_initZ=0;  // position après les G0 initiaux skippés
    bool   m_firstMove=true;   // vrai jusqu'au premier G0 XY → initialise position sans mouvement
    double m_f=0, m_rDefault=3, m_lastCommentR=-1;
    int    m_T=0, m_plane=17, m_comp=0;
    double m_compR=0;
    bool   m_g91=false, m_inch=false, m_g93=false, m_modalG1=false;
    bool   m_inCycle=false, m_cycleIsPeck=false;
    double m_rotAngle=0.0;  // angle G68 en radians
    double m_cycleZ=0, m_cycleR=2, m_cycleQ=2;
    QVector<ParsedMove> m_moves;
    QVector<PassColor>  m_lpc;

    void reset(){ m_x=m_y=m_z=0; m_f=0; m_T=0; m_plane=17; m_comp=0; m_compR=0; m_firstMove=true;
        m_g91=m_inch=m_g93=m_modalG1=m_inCycle=false; m_lastCommentR=-1; m_rotAngle=0.0; }
    double au(double v) const { return m_inch?v*25.4:v; }

    void prescanPassColors(const QVector<GCodeLine> &lines){
        m_lpc.assign(lines.size(),PassColor::Normal);
        static const QRegularExpression reG41(R"(\bG41\b)"),reG40(R"(\bG40\b)"),
            reFin(R"(finition|finishing)",QRegularExpression::CaseInsensitiveOption);
        struct Bloc{int s,e;bool fin;};
        QVector<Bloc> blocs; int gs=-1; bool inG41=false;
        for(int li=0;li<lines.size();++li){
            QString up=lines[li].code.toUpper();
            bool isCmt=(lines[li].type==GCodeLine::Comment);
            if(!isCmt&&up.contains(reG41)&&!inG41){inG41=true;gs=li;}
            if(!isCmt&&up.contains(reG40)&&inG41){
                inG41=false; bool f=false;
                for(int k=qMax(0,gs-15);k<=gs;++k){ if(lines[k].type!=GCodeLine::Comment) continue;
                    if(reFin.match(lines[k].code+' '+lines[k].comment).hasMatch()){f=true;break;} }
                blocs.append({gs,li,f}); gs=-1;
            }
        }
        QVector<PassColor> bc(blocs.size(),PassColor::Normal);
        for(int i=0;i<blocs.size();++i) if(blocs[i].fin) bc[i]=PassColor::FinitionFinale;
        for(int i=0;i<blocs.size();){
            if(!blocs[i].fin){ int e=i; while(e+1<blocs.size()&&!blocs[e+1].fin)e++; bc[e]=PassColor::EbaucheFinale; i=e+1; }
            else i++;
        }
        for(int i=0;i<blocs.size();++i) for(int li=blocs[i].s;li<=blocs[i].e;++li) m_lpc[li]=bc[i];
    }

    void resolveCompR(const GCodeLine &gl,const QString &up,
                      const QRegularExpression &reDv,const QRegularExpression &reDm,
                      const QRegularExpression &reDn){
        auto m=reDv.match(gl.comment); auto m2=reDm.match(gl.comment);
        if(m.hasMatch()) m_compR=m.captured(1).toDouble();
        else if(m2.hasMatch()) m_compR=m2.captured(1).toDouble()/2.0;
        if(m_compR<0.1&&m_lastCommentR>0.05) m_compR=m_lastCommentR;
        if(m_compR<0.1){ auto md=reDn.match(up); if(md.hasMatch()){
                int d=md.captured(1).toInt(); if(d>0){ const ToolData *td=ToolDatabase::instance().toolByT(d);
                    if(td&&td->Routil>0.1) m_compR=td->Routil; }}}
        if(m_compR<0.1) m_compR=m_rDefault;
    }

    void addCycle(double nx,double ny,int li){
        auto addMv=[&](ParsedMove::Kind k,double x,double y,double z){
            ParsedMove mv; mv.kind=k; mv.x=x; mv.y=y; mv.z=z;
            mv.toolT=m_T; mv.lineIdx=li; mv.plane=m_plane; m_moves.append(mv); };
        addMv(ParsedMove::Rapid,nx,ny,m_cycleR);
        if(!m_cycleIsPeck){ addMv(ParsedMove::Cut,nx,ny,m_cycleZ); addMv(ParsedMove::Rapid,nx,ny,m_cycleR); }
        else { double q=qMax(0.1,m_cycleQ), zc=m_cycleR-q;
            while(zc>m_cycleZ){ addMv(ParsedMove::Cut,nx,ny,zc); addMv(ParsedMove::Rapid,nx,ny,m_cycleR);
                addMv(ParsedMove::Rapid,nx,ny,zc+0.5); zc-=q; }
            addMv(ParsedMove::Cut,nx,ny,m_cycleZ); addMv(ParsedMove::Rapid,nx,ny,m_cycleR); }
    }

    static bool parseParam(const QString &code,QChar name,double &out){
        QString stripped = code;
        // Supprimer commentaires ( ... )
        { int s=stripped.indexOf('(');
            while(s>=0){ int e=stripped.indexOf(')',s);
                if(e<0) { stripped=stripped.left(s); break; }
                stripped.remove(s,e-s+1); s=stripped.indexOf('('); } }
        // Supprimer commentaires ; ... (style Fanuc/BOSS)
        { int s=stripped.indexOf(';'); if(s>=0) stripped=stripped.left(s); }
        QString up = stripped.toUpper();
        QChar un = name.toUpper();
        int idx = -1;
        for (int i = 0; i < up.size(); i++) if (up[i] == un) { idx = i; break; }
        if (idx < 0) return false;
        int j = idx + 1;
        while (j < up.size() && up[j] == ' ') ++j;
        int st = j;
        if (j < up.size() && (up[j] == '-' || up[j] == '+')) ++j;
        while (j < up.size() && (up[j].isDigit() || up[j] == '.')) ++j;
        if (j == st + (st < up.size() && (up[st] == '-' || up[st] == '+') ? 1 : 0)) return false;
        if (st >= stripped.size() || j > stripped.size() || j < st) return false;
        bool ok; out = stripped.mid(st, j - st).toDouble(&ok); return ok;
    }
};

// ═══════════════════════════════════════════════════════════════
//  Heightmap
// ═══════════════════════════════════════════════════════════════
void Heightmap::init(float x0,float x1,float y0,float y1,float zt,float zb)
{ xMin=x0;xMax=x1;yMin=y0;yMax=y1;zTop=zt;zBot=zb;
    data.assign(res*res,zTop); toolMap.assign(res*res,0); vides.clear(); aVide.clear(); markAllDirty(); }

// Creux sous la surface d'une case (moteur « couches »). Si le creux
// touche la surface, c'est la surface qui descend.
bool Heightmap::ajouterVide(size_t k, float lo, float hi, int T)
{
    float &top = data[k];
    if (lo >= top - 1e-4f || hi <= lo + 1e-4f) return false;
    if (lo < zBot) lo = zBot;
    if (hi >= top - 1e-4f) {
        top = lo;
        if (!toolMap.empty()) toolMap[k] = T;
        normaliserVides(k);
        return true;
    }
    if (aVide.empty()) aVide.assign(size_t(res) * res, 0);
    if (aVide[k]) {                                  // déjà creusé là ? (cas courant : rien à faire)
        for (const Vide &e : vides[uint32_t(k)])
            if (e.lo <= lo + 1e-4f && e.hi >= hi - 1e-4f) return false;
    }
    std::vector<Vide> &v = vides[uint32_t(k)];
    aVide[k] = 1;
    // fusion sur place avec les creux qui se touchent ; liste triée par lo
    Vide n{lo, hi, T};
    size_t w = 0;
    for (size_t r = 0; r < v.size(); ++r) {
        const Vide e = v[r];
        if (e.hi < n.lo - 1e-4f || e.lo > n.hi + 1e-4f) { v[w++] = e; continue; }
        n.lo = qMin(n.lo, e.lo); n.hi = qMax(n.hi, e.hi);
    }
    v.resize(w);
    size_t pos = 0;
    while (pos < v.size() && v[pos].lo < n.lo) ++pos;
    v.insert(v.begin() + pos, n);
    normaliserVides(k);
    return true;
}

void Heightmap::normaliserVides(size_t k)
{
    if (aVide.empty() || !aVide[k]) return;
    auto it = vides.find(uint32_t(k));
    if (it == vides.end()) { aVide[k] = 0; return; }
    std::vector<Vide> &v = it->second;
    float &top = data[k];
    while (!v.empty() && v.back().hi >= top - 1e-4f) {
        if (v.back().lo < top) { top = v.back().lo; if (!toolMap.empty()) toolMap[k] = v.back().T; }
        v.pop_back();
    }
    if (v.empty()) { vides.erase(it); aVide[k] = 0; }
}

// ── Profil d'outil : de combien la matière remonte sous l'outil ──
//  à la distance d de son axe (0 au centre pour une fraise plate).
//  Un seul code pour tous les outils.
static inline float toolProfileZ(const ToolInfo &ti, float d)
{
    const float r = ti.r;
    if (!ti.prof.isEmpty()) {                  // forme réelle (STL) : hauteur où le profil atteint d
        const QVector<QPointF> &p = ti.prof;
        if (d <= p.first().y()) return float(p.first().x());
        for (int i = 1; i < p.size(); ++i)
            if (d <= p[i].y() + 1e-9) {
                const QPointF &a = p[i - 1], &b = p[i];
                return (b.y() - a.y() < 1e-9) ? float(a.x()) : float(a.x() + (d - a.y()) * (b.x() - a.x()) / (b.y() - a.y()));
            }
        return float(p.last().x());
    }
    if (ti.r2 < -0.5f) {                       // pointe conique (foret, chanfrein)
        if (d <= ti.tipR) return 0.f;
        return (d - ti.tipR) / qMax(0.05f, ti.coneTan);
    }
    if (ti.r2 >= r * 0.85f) {                  // fraise boule
        float s = r*r - d*d;
        return r - sqrtf(s > 0.f ? s : 0.f);
    }
    if (ti.r2 > 0.01f) {                       // fraise torique (rayon de bec)
        const float plat = r - ti.r2;
        if (d <= plat) return 0.f;
        const float e = d - plat;
        float s = ti.r2*ti.r2 - e*e;
        return ti.r2 - sqrtf(s > 0.f ? s : 0.f);
    }
    return 0.f;                                // fraise plate
}

// ── cutSegment — coupe d'un déplacement en une seule passe ───────
//  Méthode z-map (CAMotics, simulateur LinuxCNC, VerdierCAM) :
//  chaque case de la boîte englobante du segment (élargie du rayon)
//  est visitée UNE fois. On cherche sur le segment la position de
//  l'outil qui descend le plus bas sur cette case, en tenant compte
//  de la pente (rampes, hélices) et du profil de l'outil.
bool Heightmap::cutSegment(const QVector3D &a,const QVector3D &b,const ToolInfo &ti,int toolT)
{
    if (data.empty() || res < 2) return false;
    const float R = ti.r;
    if (R <= 0.f) return false;
    const float cw = (xMax-xMin)/(res-1), ch = (yMax-yMin)/(res-1);
    if (cw <= 0.f || ch <= 0.f) return false;

    // Bord anti-crénelé : une case que le bord de l'outil ne couvre qu'en
    // partie est creusée en proportion. Le bord de la coupe tombe ainsi
    // au bon endroit à une fraction de case près (plus d'escalier).
    const float hEdge = 0.5f * qMax(cw, ch);
    const float Rx    = R + hEdge;                 // rayon de recherche élargi
    const float Rx2   = Rx*Rx;
    const float minX = qMin(a.x(),b.x()) - Rx, maxX = qMax(a.x(),b.x()) + Rx;
    const float minY = qMin(a.y(),b.y()) - Rx, maxY = qMax(a.y(),b.y()) + Rx;
    const int i0 = qMax(0,     (int)floorf((minX - xMin)/cw));
    const int i1 = qMin(res-1, (int)ceilf ((maxX - xMin)/cw));
    const int j0 = qMax(0,     (int)floorf((minY - yMin)/ch));
    const int j1 = qMin(res-1, (int)ceilf ((maxY - yMin)/ch));
    if (i0 > i1 || j0 > j1) return false;

    const float ax = a.x(), ay = a.y(), az = a.z();
    const float dx = b.x()-ax, dy = b.y()-ay, dz = b.z()-az;
    const float L2 = dx*dx + dy*dy;
    const bool  plunge = (L2 < 1e-10f);           // déplacement vertical pur
    const float invL = plunge ? 0.f : 1.f/sqrtf(L2);
    const float zLow = qMin(az, b.z());

    // Moteur « couches » : au-delà du rayon du col, l'outil n'occupe
    // qu'une ou des bandes de hauteur (dents d'une fraise à fileter,
    // disque d'une fraise en T) : il creuse sous la surface sans l'ouvrir.
    float neckR = R;
    if (couches) {
        if (ti.prof.size() >= 2) {
            bool monte = true;
            for (int k = 1; k < ti.prof.size(); ++k) if (ti.prof[k].x() < ti.prof[k-1].x() - 1e-6) { monte = false; break; }
            if (monte) neckR = qMin(R, float(ti.prof.last().y()));
        } else if (ti.lCoupe > 0.05f && ti.rCol > 0.01f && ti.rCol < R - 1e-3f) {
            neckR = ti.rCol;
        }
    }
    const bool sousDep = neckR < R - 1e-3f;
    // bandes [h0,h1] (hauteur au-dessus de la pointe) où l'outil atteint d
    auto bandesCalc = [&](float d, float *hb, int maxB) -> int {
        int n = 0;
        if (ti.prof.size() >= 2) {
            const QVector<QPointF> &p = ti.prof;
            bool dedans = p[0].y() >= d; float h0 = float(p[0].x());
            for (int k = 1; k < p.size(); ++k) {
                const float ha = float(p[k-1].x()), ra = float(p[k-1].y());
                const float hb2 = float(p[k].x()), rb = float(p[k].y());
                const bool inB = rb >= d;
                if (inB != dedans) {
                    const float hc = (std::fabs(rb - ra) < 1e-9f) ? hb2 : ha + (d - ra) * (hb2 - ha) / (rb - ra);
                    if (inB) h0 = hc;
                    else if (n + 2 <= maxB) { hb[n++] = h0; hb[n++] = hc; }
                    dedans = inB;
                }
            }
            if (dedans && n + 2 <= maxB) { hb[n++] = h0; hb[n++] = float(p.last().x()); }
        } else if (maxB >= 2) {
            hb[n++] = toolProfileZ(ti, qMin(d, R)); hb[n++] = ti.lCoupe;
        }
        return n;
    };
    // Table des bandes selon la distance à l'axe, calculée une fois par
    // outil (la coupe d'une fraise à fileter appelait ce calcul des
    // millions de fois : fin de simulation de 2 minutes).
    struct TableBandes { int T = -1; float R = 0, neck = 0, lc = 0; int np = 0; std::vector<float> h; std::vector<uint8_t> n; };
    thread_local TableBandes tb;
    constexpr int NB = 512, MB = 8;
    if (sousDep && (tb.T != ti.T || tb.R != R || tb.neck != neckR || tb.lc != ti.lCoupe || tb.np != int(ti.prof.size()))) {
        tb.T = ti.T; tb.R = R; tb.neck = neckR; tb.lc = ti.lCoupe; tb.np = int(ti.prof.size());
        tb.h.assign(size_t(NB + 1) * MB, 0.f); tb.n.assign(NB + 1, 0);
        for (int q = 0; q <= NB; ++q) {
            const float d = neckR + (R - neckR) * q / NB;
            tb.n[q] = uint8_t(bandesCalc(qMax(d, neckR + 1e-4f), &tb.h[size_t(q) * MB], MB));
        }
    }
    auto bandes = [&](float d, float *hb, int maxB) -> int {
        int q = int((d - neckR) / (R - neckR) * NB + 0.5f);
        q = qBound(0, q, NB);
        const int n = qMin(int(tb.n[q]), maxB);
        for (int k = 0; k < n; ++k) hb[k] = tb.h[size_t(q) * MB + k];
        return n;
    };

    // Taux de couverture de la case selon sa distance d à l'axe de l'outil
    //  Case creusée si son centre est sous la fraise (z-map classique).
    //  L'ancien bord « à moitié creusé » prenait la case voisine la plus haute
    //  comme référence : au pied d'une couche, c'était la couche du dessus, et il
    //  restait un faux cordon de matière au bord de chaque passe d'ébauche.
    auto coverage = [&](float d)->float {
        return d <= R ? 1.f : 0.f;
    };

    // Hauteur « avant coupe » d'une case de bord : la plus haute des cases
    // voisines. Une case couverte à 40 % vaut toujours 40 % de la coupe,
    // même si 20 petits segments de G1 passent dessus (avant, les coupes
    // partielles s'additionnaient -> bord rongé en dents de scie).
    auto refH = [&](int i, int j, float cur)->float {
        float m = cur;
        for (int di = -1; di <= 1; ++di) {
            const int ii = i + di; if (ii < 0 || ii >= res) continue;
            const float *r2 = &data[size_t(ii)*res];
            for (int dj = -1; dj <= 1; ++dj) {
                const int jj = j + dj; if (jj < 0 || jj >= res) continue;
                if (r2[jj] > m) m = r2[jj];
            }
        }
        return m;
    };

    int ci0 = res, ci1 = -1, cj0 = res, cj1 = -1;
    for (int i = i0; i <= i1; ++i) {
        const float px = xMin + cw*i;
        const float rx = px - ax;
        float *row = &data[size_t(i)*res];
        for (int j = j0; j <= j1; ++j) {
            const float py = yMin + ch*j;
            const float ry = py - ay;
            float &c = row[j];
            const float cur = c;
            float best = 1e30f;
            float zRef = -1e30f;
            if (sousDep) {
                // distance mini à l'axe de l'outil sur le segment
                float t = 0.f, ex = rx, ey = ry;
                if (!plunge) { t = qBound(0.f, (rx*dx + ry*dy) / L2, 1.f); ex = px - (ax + t*dx); ey = py - (ay + t*dy); }
                const float dd = sqrtf(ex*ex + ey*ey);
                if (dd > neckR && dd <= R) {
                    const float zTip = plunge ? zLow : az + t*dz;
                    float hb[16];
                    const int nb = bandes(dd, hb, 16);
                    bool fait = false;
                    for (int k = 0; k + 1 < nb; k += 2)
                        fait |= ajouterVide(size_t(i)*res + j, zTip + hb[k], zTip + hb[k+1], toolT);
                    if (fait) {
                        if (i < ci0) ci0 = i;
                        if (i > ci1) ci1 = i;
                        if (j < cj0) cj0 = j;
                        if (j > cj1) cj1 = j;
                    }
                    continue;
                }
            }
            if (plunge) {
                const float d2 = rx*rx + ry*ry;
                if (d2 > Rx2) continue;
                const float d = sqrtf(d2);
                const float zc = zLow + toolProfileZ(ti, qMin(d, R));
                if (zc < cur) {
                    const float cv = coverage(d);
                    if (cv >= 1.f) best = zc;
                    else { if (zRef < -1e29f) zRef = refH(i, j, cur);
                           best = zc + (1.f - cv) * (zRef - zc); }
                }
            } else {
                // Position du point le plus proche sur la droite, et
                // plage [t0,t1] où la case est sous le diamètre de l'outil
                const float tc = (rx*dx + ry*dy) / L2;
                float h2 = rx*rx + ry*ry - tc*tc*L2;
                if (h2 < 0.f) h2 = 0.f;
                if (h2 > Rx2) continue;
                const float dt = sqrtf(Rx2 - h2) * invL;
                const float t0 = qMax(0.f, tc - dt);
                const float t1 = qMin(1.f, tc + dt);
                if (t0 > t1) continue;
                // 01/01/2027 : case que l'outil ne peut pas atteindre (même au
                // plus bas du segment et au plus près de l'axe, il reste
                // au-dessus) : rien à calculer. Évite la recherche coûteuse
                // des outils toriques sur les hélices (simulation qui ramait).
                if (zLow + toolProfileZ(ti, qMin(sqrtf(h2), R)) >= cur + 0.02f) continue;
                // Le Z varie linéairement : le point le plus bas est à une
                // extrémité de la plage ou au plus près de l'axe.
                // Segment en pente : le point le plus bas de l'outil sur cette
                // case n'est PAS forcément au plus près de l'axe (la pente du
                // segment et le profil de l'outil se compensent). Sans ce
                // point, la simu laissait des bosses / creux réguliers sur
                // les surfaces en pente (finitions 3D à la boule).
                float ts[4] = { t0, t1, qBound(t0, tc, t1), qBound(t0, tc, t1) };
                int nts = 3;
                // segment très court (hélices en petits segments) : la pente ne
                // change rien à l'échelle d'une case, pas de recherche fine
                if (std::fabs(dz) > 1e-7f && L2 > 4.f * qMax(cw, ch) * qMax(cw, ch)) {
                    const float L = sqrtf(L2), m = dz / L;          // pente du segment
                    if (ti.r2 >= R * 0.85f && ti.r2 > -0.5f) {      // boule : minimum exact
                        const float q = R*R - h2;
                        if (q > 0.f) {
                            const float sv = -m * sqrtf(q / (1.f + m*m));
                            ts[3] = qBound(t0, tc + sv / L, t1); nts = 4;
                        }
                    } else if (ti.r2 > 0.01f || ti.r2 < -0.5f) {     // torique / conique : recherche
                        auto f = [&](float t) {
                            const float ex = px - (ax + t*dx), ey = py - (ay + t*dy);
                            return az + t*dz + toolProfileZ(ti, qMin(sqrtf(ex*ex + ey*ey), R));
                        };
                        float lo = t0, hi = t1;
                        for (int it = 0; it < 14; ++it) {   // 14 : largement assez précis
                            const float m1 = lo + (hi - lo) / 3.f, m2 = hi - (hi - lo) / 3.f;
                            if (f(m1) < f(m2)) hi = m2; else lo = m1;
                        }
                        ts[3] = 0.5f * (lo + hi); nts = 4;
                    }
                }
                for (int k = 0; k < nts; ++k) {
                    const float t = ts[k];
                    const float ex = px - (ax + t*dx);
                    const float ey = py - (ay + t*dy);
                    const float d2 = ex*ex + ey*ey;
                    if (d2 > Rx2 * 1.0001f) continue;
                    const float d  = sqrtf(d2);
                    const float zc = az + t*dz + toolProfileZ(ti, qMin(d, R));
                    if (zc >= cur + 0.02f) continue;   // 0.02 : laisse aussi passer les contacts (couleur outil)
                    const float cv = coverage(d);
                    if (cv <= 0.f) continue;               // centre de case hors de la fraise
                    float z;
                    if (cv >= 1.f) z = zc;
                    else { if (zRef < -1e29f) zRef = refH(i, j, cur);
                           z = zc + (1.f - cv) * (zRef - zc); }
                    if (z < best) best = z;
                }
            }
            // 01/01/2027 : l'outil qui descend sous le dessous de la matière (brut
            // ou martyr) ne creuse pas plus bas que ce dessous. Avant : la case
            // passait sous zBot et la paroi de bord pendait sous la pièce
            // (« bout de matière qui traîne dessous », trait sous un trou).
            if (best < zBot) {
                if (c <= zBot + 1e-4f) continue;      // case déjà traversée : rien à enlever, couleur gardée
                best = zBot;
            }
            // Le dernier outil qui touche la surface (meme sans enlever de matiere,
            // a 0.02 mm pres) en prend la couleur : une finition reprend toute la paroi.
            if (best >= c && best < c + 0.02f && !toolMap.empty()
                && toolMap[size_t(i)*res + j] != toolT) {
                toolMap[size_t(i)*res + j] = toolT;
                if (i < ci0) ci0 = i;
                if (i > ci1) ci1 = i;
                if (j < cj0) cj0 = j;
                if (j > cj1) cj1 = j;
            }
            if (best < c) {
                c = best;
                if (!toolMap.empty()) toolMap[size_t(i)*res + j] = toolT;
                if (!aVide.empty()) normaliserVides(size_t(i)*res + j);
                if (i < ci0) ci0 = i;
                if (i > ci1) ci1 = i;
                if (j < cj0) cj0 = j;
                if (j > cj1) cj1 = j;
            }
        }
    }
    if (ci1 >= ci0) {                             // agrandir la zone à renvoyer
        if (!hasDirty()) { dI0=ci0; dI1=ci1; dJ0=cj0; dJ1=cj1; }
        else {
            dI0 = qMin(dI0,ci0); dI1 = qMax(dI1,ci1);
            dJ0 = qMin(dJ0,cj0); dJ1 = qMax(dJ1,cj1);
        }
        return true;                              // de la matière a été enlevée
    }
    return false;
}

void Heightmap::applyTool(float cx,float cy,float r,float z,int toolT)
{
    if(data.empty()||res<2) return;
    float cw=(xMax-xMin)/(res-1),ch=(yMax-yMin)/(res-1);
    int rc=(int)ceilf(r/qMin(cw,ch))+1;
    int ic=qBound(0,(int)((cx-xMin)/(xMax-xMin)*(res-1)),res-1);
    int jc=qBound(0,(int)((cy-yMin)/(yMax-yMin)*(res-1)),res-1);
    for(int i=qMax(0,ic-rc);i<=qMin(res-1,ic+rc);i++){
        float wx=worldX(i),dx2=(wx-cx)*(wx-cx); if(dx2>r*r) continue;
        for(int j=qMax(0,jc-rc);j<=qMin(res-1,jc+rc);j++){
            float wy=worldY(j);
            if(dx2+(wy-cy)*(wy-cy)<=r*r){
                float &c=data[i*res+j];
                if (z < zBot && c <= zBot + 1e-4f) continue;   // case traversée : couleur gardée
                const float zz = qMax(z, zBot);          // pas plus bas que le dessous de la matière
                if(zz<c){ c=zz; if(!toolMap.empty()) toolMap[i*res+j]=toolT; }
                else if(zz<c+0.02f && !toolMap.empty()) toolMap[i*res+j]=toolT;
            }
        }
    }
}

// ═══════════════════════════════════════════════════════════════
//  Ctor / Dtor
// ═══════════════════════════════════════════════════════════════
Sim3DWidget::Sim3DWidget(QWidget *parent):QOpenGLWidget(parent)
{
    setMinimumSize(300,300);
    // 01/01/2027 : moteur de simulation (Configuration → Affichage)
    Heightmap::couches = Heightmap::kCouchesDispo
                         && QSettings("EazyNC", "EazyNC").value("sim/couches", false).toBool();
    instances() << this;
    m_occ = new OccData();
    m_animTimer=new QTimer(this); m_animTimer->setInterval(33); // 30fps — adapté i5-4570T
    connect(m_animTimer,&QTimer::timeout,this,&Sim3DWidget::onAnimTick);
    m_hmapWatcher=new QFutureWatcher<void>(this);
    connect(m_hmapWatcher,&QFutureWatcher<void>::finished,this,[this]{
        m_hmapPending=false; m_progressTimer->stop(); emit progressChanged(100); update();
        if (m_buildPending) { m_buildPending=false; const int r=m_pendingRes;
            QTimer::singleShot(0, this, [this, r]{ requestBuildCurrent(r); }); }
    });
    m_progressTimer=new QTimer(this); m_progressTimer->setInterval(80);
    connect(m_progressTimer,&QTimer::timeout,this,[this]{ emit progressChanged(m_hmapProgress.load()); });
    // ── Timer de rebuild périodique DÉSACTIVÉ ────────────────────
    //    L'ancienne approche rejouait TOUTE l'historique d'usinage à
    //    chaque rafraîchissement (très coûteux quand on est avancé
    //    dans le programme). Maintenant la matière est mise à jour
    //    incrémentalement dans advanceAnimation() → applyToolIncremental,
    //    donc plus besoin de rebuild périodique pendant la simu.
    //    Le timer reste créé pour compatibilité (start/stop dans play/pause)
    //    mais son callback ne fait plus rien.
    m_hmapRefreshTimer=new QTimer(this); m_hmapRefreshTimer->setInterval(120);
    // (callback retiré : plus de rebuild rétro-actif)
    buildTransportBar();
    m_hoverLbl = new QLabel(this);
    m_hoverLbl->setTextFormat(Qt::RichText);
    m_hoverLbl->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_hoverLbl->hide();
    m_lpTimer = new QTimer(this); m_lpTimer->setSingleShot(true); m_lpTimer->setInterval(350);
    connect(m_lpTimer, &QTimer::timeout, this, &Sim3DWidget::computeLoupe);
}
Sim3DWidget::~Sim3DWidget()
{
    instances().removeAll(this);
    m_animTimer->stop();
    stopBuild();
    invalidateCheckpoints();
    cancelLoupe();
    makeCurrent();
    if (m_lpTex)     { glDeleteTextures(1, &m_lpTex);     m_lpTex = 0; }
    if (m_lpToolTex) { glDeleteTextures(1, &m_lpToolTex); m_lpToolTex = 0; }
    if (m_lpVBO)     { glDeleteBuffers(1, &m_lpVBO);      m_lpVBO = 0; }
    if (m_lpIBO)     { glDeleteBuffers(1, &m_lpIBO);      m_lpIBO = 0; }
    if(m_hmapVBO){ glDeleteBuffers(1,&m_hmapVBO); m_hmapVBO=0; }
    if(m_hmTex)    { glDeleteTextures(1,&m_hmTex);    m_hmTex=0; }
    if(m_hmToolTex){ glDeleteTextures(1,&m_hmToolTex); m_hmToolTex=0; }
    if(m_hmMeshVBO){ glDeleteBuffers(1,&m_hmMeshVBO); m_hmMeshVBO=0; }
    if(m_hmIdxFull){ glDeleteBuffers(1,&m_hmIdxFull); m_hmIdxFull=0; }
    if(m_hmIdxLod) { glDeleteBuffers(1,&m_hmIdxLod);  m_hmIdxLod=0; }
    delete m_hmProg; m_hmProg=nullptr;
    doneCurrent();
    delete m_occ;
}

// ═══════════════════════════════════════════════════════════════
//  API publique — stock / G-code
// ═══════════════════════════════════════════════════════════════
// ── Martyr (01/01/2027) ─────────────────────────────────────────
// Carte de hauteurs d'une zone : dessus du brut dans le brut, dessus du
// martyr autour (dans le rectangle du martyr), rien ailleurs.
static void initMatiereZone(Heightmap &h, const StockData &st, float x0, float x1, float y0, float y1)
{
    const float zb = st.zMin - qMax(0.f, st.martyr);
    h.init(x0, x1, y0, y1, st.zMax, zb);
    if (st.martyr <= 0.f || !st.zoneOk || h.res < 2) return;
    const int R = h.res;
    const float cw = (x1 - x0) / float(R - 1), ch = (y1 - y0) / float(R - 1);
    const float e = 1e-4f;
    for (int i = 0; i < R; ++i) {
        const float px = x0 + cw * i;
        const bool inBx = px >= st.xMin - e && px <= st.xMax + e;
        const bool inMx = px >= st.mx0 - e && px <= st.mx1 + e;
        float *row = &h.data[size_t(i) * R];
        for (int j = 0; j < R; ++j) {
            const float py = y0 + ch * j;
            if (inBx && py >= st.yMin - e && py <= st.yMax + e) continue;          // brut
            row[j] = (inMx && py >= st.my0 - e && py <= st.my1 + e) ? st.zMin : zb; // martyr / vide
        }
    }
}
// ── Temps d'usinage simulé ──────────────────────────────────────
void Sim3DWidget::majTemps()
{
    if (m_tCumGen == m_movesGen && m_tCum.size() == m_moves.size() + 1) return;
    m_tCumGen = m_movesGen;
    double vRap = 5000.0;                                  // mm/min
    {
        double vm[3] = {0, 0, 0};
        MachineGeo::vitessesMaxi(vm);
        double v = 0.0;
        for (int a = 0; a < 3; ++a) if (vm[a] > 0.0) v = (v <= 0.0) ? vm[a] : qMin(v, vm[a]);
        if (v > 0.0) vRap = v;
    }
    m_tCum.resize(m_moves.size() + 1);
    m_tMove.resize(m_moves.size());
    double t = 0.0;
    for (int i = 0; i < m_moves.size(); ++i) {
        const SimMove &mv = m_moves[i];
        double L = 0.0;
        for (int k = 1; k < mv.pts.size(); ++k) L += double((mv.pts[k] - mv.pts[k-1]).length());
        const double f = (mv.kind == SimMove::Rapid || mv.feed <= 0.f) ? vRap : double(mv.feed);
        const double d = (f > 0.0) ? L / f * 60.0 : 0.0;
        m_tCum[i] = t; m_tMove[i] = d; t += d;
    }
    m_tCum[m_moves.size()] = t;
}
double Sim3DWidget::tempsTotalSec() { majTemps(); return m_tCum.isEmpty() ? 0.0 : m_tCum.last(); }
double Sim3DWidget::tempsEcouleSec()
{
    majTemps();
    if (m_moves.isEmpty()) return 0.0;
    if (m_curMove >= m_moves.size()) return m_tCum.last();
    const SimMove &mv = m_moves[m_curMove];
    double L = 0.0, Lfait = 0.0;
    for (int k = 1; k < mv.pts.size(); ++k) {
        const double l = double((mv.pts[k] - mv.pts[k-1]).length());
        if (k - 1 < m_curSeg) Lfait += l;
        else if (k - 1 == m_curSeg) Lfait += l * double(m_curSegT);
        L += l;
    }
    const double frac = (L > 1e-9) ? Lfait / L : 0.0;
    return m_tCum[m_curMove] + frac * m_tMove[m_curMove];
}

void Sim3DWidget::initMatiere(Heightmap &h, const StockData &st)
{
    if (st.zoneOk) initMatiereZone(h, st, st.hx0, st.hx1, st.hy0, st.hy1);
    else           initMatiereZone(h, st, st.xMin, st.xMax, st.yMin, st.yMax);
}
// Rectangle du martyr en repère pièce, et zone de la carte de hauteurs :
// le brut, plus un bord de martyr où l'outil peut descendre (rayon du plus
// gros outil + 5 mm), sans sortir du martyr.
void Sim3DWidget::majZoneMatiere()
{
    StockData &s = m_stock;
    s.hx0 = s.xMin; s.hx1 = s.xMax; s.hy0 = s.yMin; s.hy1 = s.yMax;
    s.zoneOk = false;
    if (!s.valid || s.martyr <= 0.f) return;
    const MachineGeo &g = MachineGeo::i();
    const bool offOk = g.valide();
    const float ox = offOk ? g.off.x() : 0.f, oy = offOk ? g.off.y() : 0.f;
    // x0 / y0 = coin X− / Y− du martyr (repère machine). Saisie : un coin
    // depuis l'origine machine, puis longueur et largeur signées.
    float L, W, x0, y0;
    if (s.martyrCourses && g.coursesOk) {
        x0 = float(g.cMin[0]); y0 = float(g.cMin[1]);
        L = float(g.cMax[0] - g.cMin[0]); W = float(g.cMax[1] - g.cMin[1]);
    } else if (s.martyrCourses) {
        // Sans CNC12 : dernière zone de travail connue (mémorisée), sinon le
        // martyr du BLK FORM ; placé sous le brut plus bas (origine inconnue)
        QSettings cfg("EazyNC", "EazyNC");
        const QStringList mn = cfg.value("machine/coursesMin").toString().split(';');
        const QStringList mx = cfg.value("machine/coursesMax").toString().split(';');
        if (mn.size() == 3 && mx.size() == 3) {
            L = float(std::fabs(mx[0].toDouble() - mn[0].toDouble()));
            W = float(std::fabs(mx[1].toDouble() - mn[1].toDouble()));
        } else { L = std::fabs(s.martyrL); W = std::fabs(s.martyrW); }
        if (L < 1.f || W < 1.f) { L = 600.f; W = 400.f; }
        x0 = 0.f; y0 = 0.f;
    } else {
        // 01/01/2027 (Jb) : dimensions avec leur signe, depuis le coin déclaré
        // (+ ou − en X, + ou − en Y) : chacun selon le sens de ses axes
        L = s.martyrL; W = s.martyrW;
        x0 = qMin(s.martyrX, s.martyrX + L); y0 = qMin(s.martyrY, s.martyrY + W);
        L = std::fabs(L); W = std::fabs(W);
    }
    if (L <= 0.f || W <= 0.f) { L = s.xMax - s.xMin + 40.f; W = s.yMax - s.yMin + 40.f; }
    if (offOk && (!s.martyrCourses || g.coursesOk) && std::fabs(s.martyrL) + std::fabs(s.martyrW) > 0.f) {
        s.mx0 = x0 + ox; s.my0 = y0 + oy;            // pièce = machine + décalage
    } else {
        // Sans la machine (origine inconnue) : martyr centré sous le brut
        s.mx0 = 0.5f * (s.xMin + s.xMax) - 0.5f * L;
        s.my0 = 0.5f * (s.yMin + s.yMax) - 0.5f * W;
    }
    s.mx1 = s.mx0 + L; s.my1 = s.my0 + W;
    // Zone d'usinage : le brut + tout ce que les outils balaient (trajets de
    // coupe + rayon), dans le martyr. Avant : un bord fixe autour du brut, qui
    // coupait net le cercle d'une fraise qui sortait plus loin.
    float ex0 = s.xMin, ex1 = s.xMax, ey0 = s.yMin, ey1 = s.yMax;
    for (const SimMove &mv : std::as_const(m_moves)) {
        if (mv.kind != SimMove::Cut || mv.pts.isEmpty()) continue;
        const float r = resolveToolInfo(mv.toolT).r + 1.f;
        for (const QVector3D &p : mv.pts) {
            if (p.z() > s.zMax + 0.01f) continue;          // au-dessus du brut : ne coupe rien
            ex0 = qMin(ex0, p.x() - r); ex1 = qMax(ex1, p.x() + r);
            ey0 = qMin(ey0, p.y() - r); ey1 = qMax(ey1, p.y() + r);
        }
    }
    s.hx0 = qMin(s.xMin, qMax(s.mx0, ex0)); s.hx1 = qMax(s.xMax, qMin(s.mx1, ex1));
    s.hy0 = qMin(s.yMin, qMax(s.my0, ey0)); s.hy1 = qMax(s.yMax, qMin(s.my1, ey1));
    s.zoneOk = true;
    if (m_autoRes) {
        const float maxDim = qMax(s.hx1 - s.hx0, s.hy1 - s.hy0);
        m_hmapRes = qBound(512, int(ceilf(maxDim/0.06f))+1, 3072);
        m_animRes = qMin(m_hmapRes, qBound(256, int(ceilf(maxDim/0.25f))+1, 1024));
    }
}

void Sim3DWidget::setStock(const StockData &s)
{
    m_stock=s; m_stock.valid=true;
    majZoneMatiere();
    if(m_autoRes){
        // Résolution selon la taille du brut : ~0,06 mm par case,
        // bornée entre 512 et 3072 cases de côté (= grille 3D max).
        const float maxDim = qMax(m_stock.hx1-m_stock.hx0, m_stock.hy1-m_stock.hy0);
        m_hmapRes = qBound(512, int(ceilf(maxDim/0.06f))+1, 3072);
    }
    {
        const float maxDim = qMax(m_stock.hx1-m_stock.hx0, m_stock.hy1-m_stock.hy0);
        m_animRes = qMin(m_hmapRes, qBound(256, int(ceilf(maxDim/0.25f))+1, 1024));
    }
    m_hmap.res=m_hmapRes;
    initMatiere(m_hmap, m_stock);
    m_pivot={(s.xMin+s.xMax)/2.f,(s.yMin+s.yMax)/2.f,(s.zMin+s.zMax)/2.f}; m_dRefOk=false;
    float d=sqrtf(powf(s.xMax-s.xMin,2)+powf(s.yMax-s.yMin,2)+powf(s.zMax-s.zMin,2));
    m_dist=d*1.1f;
    // ── Plus de bascule OCC en mode plein ─────────────────────
    // Heightmap utilisée dans tous les cas (cf setStockOpaque)
    m_useOcc = false;
    { QMutexLocker lk(&m_occMeshMutex); m_occMesh.clear(); }
    update();
    if (!m_moves.isEmpty()) startCheckpoints(); else invalidateCheckpoints();
}
void Sim3DWidget::setLines(const QVector<GCodeLine> &lines,double rDefault)
{
    m_rDefault=rDefault;
    buildMoves(lines,rDefault);
    if (m_stock.valid && m_stock.martyr > 0.f) majZoneMatiere();   // bord du martyr selon les outils
    // ── Heightmap = brut intact au chargement ───────────────────
    // Plus de buildHeightmapAsync() ici : c'était le bug "matière en
    // avance". Cette fonction calculait par défaut TOUS les moves
    // (upTo=-1 quand m_playing=false) → la pièce apparaissait déjà
    // entièrement usinée avant le clic Play. La simulation progressive
    // se fait maintenant via applyToolIncremental dans advanceAnimation.
    if (m_stock.valid) {
        QMutexLocker lk(&m_hmapMutex);
        m_hmap.res = m_hmapRes;
        initMatiere(m_hmap, m_stock);
        m_hmapNormalsDirty = true;
        m_hmapVBODirty     = true;
    }
    // Reset état incrémental → prochain creusement partira de la
    // position courante de l'outil sans rejouer d'historique
    m_lastIncrValid = false;
    m_lastIncrPos   = QVector3D();
    update();
    startCheckpoints();
}
void Sim3DWidget::buildMovesOnly(const QVector<GCodeLine> &lines,double rDefault)
{
    stopBuild();
    m_rDefault=rDefault; buildMoves(lines,rDefault);
    if (m_stock.valid && m_stock.martyr > 0.f) majZoneMatiere();
    resetSim(); update();
    startCheckpoints();
}
void Sim3DWidget::clear()
{
    pause();
    stopBuild();
    invalidateCheckpoints();
    m_moves.clear(); m_ebaucheContour.clear(); m_finitionContour.clear();
    m_curMove=0; m_curSeg=0; m_curSegT=0.f;
    m_lastIncrValid = false;
    m_lastIncrPos   = QVector3D();
    m_hmap.res=m_hmapRes;
    if(m_stock.valid) initMatiere(m_hmap, m_stock);
    update();
}

// ═══════════════════════════════════════════════════════════════
//  OCC — brut STEP
// ═══════════════════════════════════════════════════════════════
// ── setStockFromBox — crée boîte OCC depuis StockData ─────────
bool Sim3DWidget::setStockFromBox(const StockData &s)
{
#ifdef WITH_OCC
    if(!s.valid) return false;
    // BRepPrimAPI_MakeBox : coin min → dimensions
    gp_Pnt pMin(s.xMin, s.yMin, s.zMin);
    BRepPrimAPI_MakeBox box(pMin,
                            double(s.xMax-s.xMin),
                            double(s.yMax-s.yMin),
                            double(s.zMax-s.zMin));
    TopoDS_Shape sh = box.Shape();
    if(sh.IsNull()) return false;
    OCC_SHAPE = sh;
    OCC_SHAPE_ORIGINAL = sh;
    m_useOcc = true;
    triangulateOccShape(0);  // brut intact → toolT=0 = gris aluminium
    qDebug()<<"[OCC] setStockFromBox:"<<m_occMesh.size()/3<<"triangles";
    update(); return true;
#else
    Q_UNUSED(s)
    qWarning()<<"[OCC] setStockFromBox: OCC non compilé";
    return false;
#endif
}

bool Sim3DWidget::setStockFromStep(const QString &path)
{
#ifdef WITH_OCC
    STEPControl_Reader reader;
    if(reader.ReadFile(path.toLocal8Bit().constData())!=IFSelect_RetDone){
        qWarning()<<"[OCC] setStockFromStep: lecture échouée:"<<path; return false;
    }
    if(reader.NbRootsForTransfer()==0){
        qWarning()<<"[OCC] setStockFromStep: aucune racine STEP"; return false;
    }
    reader.TransferRoots();
    TopoDS_Shape sh=reader.OneShape();
    if(sh.IsNull()){ qWarning()<<"[OCC] setStockFromStep: shape nulle"; return false; }
    OCC_SHAPE=sh; OCC_SHAPE_ORIGINAL=sh; m_useOcc=true;
    triangulateOccShape(0);
    qDebug()<<"[OCC] STEP chargé:"<<path<<"  triangles:"<<m_occMesh.size()/3;
    update(); return true;
#else
    Q_UNUSED(path)
    qWarning()<<"[OCC] setStockFromStep: OCC non compilé (CONFIG+=WITH_OCC)";
    return false;
#endif
}

void Sim3DWidget::clearOccShape()
{
#ifdef WITH_OCC
    OCC_SHAPE=OCC_SHAPE_ORIGINAL;
    m_useOcc=!OCC_SHAPE.IsNull();
    triangulateOccShape(0);
#else
    m_useOcc=false; QMutexLocker lk(&m_occMeshMutex); m_occMesh.clear();
#endif
    update();
}

// ── triangulateOccShape ────────────────────────────────────────
// BRepMesh_IncrementalMesh → parcours TopExp → m_occMesh (flat).
// Chaque triangle = 3 MeshVertex consécutifs dans le vecteur.
void Sim3DWidget::triangulateOccShape(int toolT)
{
#ifdef WITH_OCC
    QVector<MeshVertex> newMesh;  // déclaration locale — FIX bug newMesh non déclarée
    if(!OCC_SHAPE.IsNull()){
        BRepMesh_IncrementalMesh mesher(OCC_SHAPE,0.05);
        mesher.Perform();
        for(TopExp_Explorer ex(OCC_SHAPE,TopAbs_FACE);ex.More();ex.Next()){
            TopoDS_Face face=TopoDS::Face(ex.Current());
            TopLoc_Location loc;
            Handle(Poly_Triangulation) tri=BRep_Tool::Triangulation(face,loc);
            if(tri.IsNull()) continue;
            bool rev=(face.Orientation()==TopAbs_REVERSED);
            const gp_Trsf trsf=loc.IsIdentity()?gp_Trsf():loc.Transformation();
            for(int t=1;t<=tri->NbTriangles();++t){
                int n1,n2,n3; tri->Triangle(t).Get(n1,n2,n3);
                if(rev) std::swap(n1,n3);
                gp_Pnt p1=tri->Node(n1).Transformed(trsf);
                gp_Pnt p2=tri->Node(n2).Transformed(trsf);
                gp_Pnt p3=tri->Node(n3).Transformed(trsf);
                gp_Vec v12(p1,p2),v13(p1,p3),n=v12.Crossed(v13);
                double mag=n.Magnitude(); if(mag<1e-14) continue;
                n/=mag;
                auto push=[&](const gp_Pnt &p){
                    MeshVertex mv;
                    mv.x=float(p.X());mv.y=float(p.Y());mv.z=float(p.Z());
                    mv.nx=float(n.X());mv.ny=float(n.Y());mv.nz=float(n.Z());
                    mv.toolT=toolT;
                    newMesh.append(mv);
                };
                push(p1); push(p2); push(p3);
            }
        }
    }
    { QMutexLocker lk(&m_occMeshMutex); m_occMesh=std::move(newMesh); }
    qDebug()<<"[OCC] triangulateOccShape:"<<m_occMesh.size()/3<<"triangles"
             <<m_occMesh.size()*int(sizeof(MeshVertex))/1024<<"KB";
#else
    QMutexLocker lk(&m_occMeshMutex); m_occMesh.clear(); Q_UNUSED(toolT)
#endif
}

// ── buildToolShape ─────────────────────────────────────────────
// Fraise OCC positionnée pointe en (cx,cy,z), queue vers +Z.
//   ToolData::Foret : cône 118° + cylindre
//   r2 ≈ r          : ball-nose (sphère + cylindre)
//   r2 > 0          : bull-nose (cylindre, approx.)
//   sinon           : cylindre classique
#ifdef WITH_OCC
static TopoDS_Shape buildToolShapeImpl(const ToolInfo &tool,
                                       float cx,float cy,float z)
{
    double r  =qMax(0.01,double(tool.r));
    double len=qMax(r,double(tool.len));
    double r2 =double(tool.r2);
    gp_Ax2 ax(gp_Pnt(cx,cy,z),gp_Dir(0,0,1));

    ToolData::ToolType ttype=ToolData::Fraise4T;
    if(tool.T>0){ const ToolData *td=ToolDatabase::instance().toolByT(tool.T); if(td) ttype=td->toolType; }

    if(ttype==ToolData::Foret){
        double ha=59.0*M_PI/180.0, ch=r/std::tan(ha);
        BRepPrimAPI_MakeCone cone(ax,0.0,r,ch);
        if(len>ch){
            BRepPrimAPI_MakeCylinder cyl(gp_Ax2(gp_Pnt(cx,cy,z+ch),gp_Dir(0,0,1)),r,len-ch);
            return BRepAlgoAPI_Fuse(cone.Shape(),cyl.Shape()).Shape();
        }
        return cone.Shape();
    }
    if(r2>=r-0.01){
        BRepPrimAPI_MakeSphere sph(gp_Ax2(gp_Pnt(cx,cy,z+r2),gp_Dir(0,0,1)),r2);
        if(len>r2){
            BRepPrimAPI_MakeCylinder cyl(gp_Ax2(gp_Pnt(cx,cy,z+r2),gp_Dir(0,0,1)),r,len-r2);
            return BRepAlgoAPI_Fuse(sph.Shape(),cyl.Shape()).Shape();
        }
        return sph.Shape();
    }
    if(r2>0.01){
        // Torique : disque de fond (r-r2) + tore au rayon r2 + cylindre au-dessus
        const double rc=r-r2;
        TopoDS_Shape sh=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(cx,cy,z+r2),gp_Dir(0,0,1)),r,qMax(0.01,len-r2)).Shape();
        sh=BRepAlgoAPI_Fuse(sh,BRepPrimAPI_MakeTorus(gp_Ax2(gp_Pnt(cx,cy,z+r2),gp_Dir(0,0,1)),qMax(0.01,rc),r2).Shape()).Shape();
        if(rc>0.01)
            sh=BRepAlgoAPI_Fuse(sh,BRepPrimAPI_MakeCylinder(ax,rc,r2).Shape()).Shape();
        return sh;
    }
    return BRepPrimAPI_MakeCylinder(ax,r,len).Shape();
}
#endif

// ── applyToolCut ──────────────────────────────────────────────
void Sim3DWidget::applyToolCut(float cx,float cy,float r,float z)
{
#ifdef WITH_OCC
    if(OCC_SHAPE.IsNull()||r<0.01f) return;
    ToolInfo ti; ti.r=r; ti.len=r*5.f; ti.r2=0.f; ti.T=0;
    TopoDS_Shape tsh=buildToolShapeImpl(ti,cx,cy,z);
    if(tsh.IsNull()) return;
    BRepAlgoAPI_Cut cut(OCC_SHAPE,tsh);
    cut.SetRunParallel(Standard_False);
    cut.Build();
    if(!cut.IsDone()||cut.Shape().IsNull()) return;
    OCC_SHAPE=cut.Shape();
#else
    Q_UNUSED(cx) Q_UNUSED(cy) Q_UNUSED(r) Q_UNUSED(z)
#endif
}

// ── applyAllOccCuts ───────────────────────────────────────────
// Rejoue tous les moves Cut sur le brut OCC.
// Sous-échantillonnage : 1 coupe tous les 2×rayon (CSG n'a pas besoin de plus).
void Sim3DWidget::applyAllOccCuts()
{
#ifdef WITH_OCC
    if(!m_useOcc||OCC_SHAPE_ORIGINAL.IsNull()){
        qWarning()<<"[OCC] applyAllOccCuts: pas de brut OCC"; return; }
    emit occProgressChanged(0);
    OCC_SHAPE=OCC_SHAPE_ORIGINAL;  // reset
    int total=0;
    for(const SimMove &mv:std::as_const(m_moves)) if(mv.kind==SimMove::Cut) total+=mv.pts.size()-1;
    int done=0;
    for(const SimMove &mv:std::as_const(m_moves)){
        if(mv.kind!=SimMove::Cut) continue;
        ToolInfo ti=resolveToolInfo(mv.toolT);
        for(int i=1;i<mv.pts.size();i++){
            const QVector3D &a=mv.pts[i-1],&b=mv.pts[i];
            float sl=a.distanceToPoint(b);
            int ns=qMax(1,int(sl/(ti.r*2.0f)));
            for(int k=0;k<=ns;k++){
                float t=float(k)/float(ns);
                applyToolCut(a.x()+(b.x()-a.x())*t, a.y()+(b.y()-a.y())*t,
                             ti.r, a.z()+(b.z()-a.z())*t);
            }
            ++done; if(total>0) emit occProgressChanged(done*95/total);
        }
    }
    // Trianguler avec toolT = dernier outil utilisé
    int lastToolT = m_moves.isEmpty() ? 0 : m_moves.last().toolT;
    triangulateOccShape(lastToolT);
    emit occProgressChanged(100);
    qDebug()<<"[OCC] applyAllOccCuts terminé:"<<m_occMesh.size()/3<<"triangles";
    update();
#else
    qWarning()<<"[OCC] applyAllOccCuts: OCC non compilé";
#endif
}

QString Sim3DWidget::occInfo() const
{
    if(!m_useOcc||m_occMesh.isEmpty()) return "OCC désactivé (heightmap active)";
    return QString("OCC mesh : %1 triangles — %2 KB")
        .arg(m_occMesh.size()/3)
        .arg(m_occMesh.size()*int(sizeof(MeshVertex))/1024);
}

// ═══════════════════════════════════════════════════════════════
//  Animation
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::play()
{
    if(m_moves.isEmpty()) return;
    // Grille légère pendant l'animation : on y repasse en rejouant (vite,
    // elle est petite) les déplacements déjà faits.
    if (m_rwMul > 0) { m_rwMul = 0; m_rwTimer->stop(); }
    m_fineTimer->stop();
    if (m_stock.valid && m_animRes > 1 && (m_hmap.res != m_animRes || m_needSyncRebuild)) {
        stopBuild();
        m_buildPending = false; m_needSyncRebuild = false;
        m_buildRes = m_animRes;
        m_bpMove = (m_curSeg > 0 || m_curSegT > 0.f) ? m_curMove : -1;
        m_bpSeg = m_curSeg; m_bpPos = m_toolPos;
        buildHeightmapSync(m_curMove > 0 ? m_curMove - 1 : -3);   // moves terminés + morceau en cours
    }
    m_playing=true; m_animTimer->start(); m_hmapRefreshTimer->start(); emit playingChanged(true);
    updateTransportUi();
}
void Sim3DWidget::pause()
{
    m_playing=false; m_animTimer->stop(); m_hmapRefreshTimer->stop(); emit playingChanged(false);
    if (m_ffMul != 1) { m_ffMul = 1; setSpeed(m_speed); }
    updateTransportUi();
    // Arrêt en cours de programme : la pièce passe sur la grille fine,
    // calculée en tâche de fond jusqu'au déplacement en cours.
    // (En fin de programme, advanceAnimation lance déjà le calcul final.)
    if (m_stock.valid && m_curMove > 0 && m_curMove < m_moves.size()
        && m_hmap.res != m_hmapRes)
    {
        m_bpMove = (m_curSeg > 0 || m_curSegT > 0.f) ? m_curMove : -1;
        m_bpSeg = m_curSeg; m_bpPos = m_toolPos;
        buildHeightmapAsync(m_curMove - 1, m_hmapRes);
    }
}
void Sim3DWidget::resetSim()
{
    m_curMove=0;            // avant pause() : pas de calcul fin inutile
    pause();
    stopBuild();
    m_curMove=0; m_curSeg=0; m_curSegT=0.f; m_lastEmittedLine=-1;
    m_dlDirty=true; m_hmapVBODirty=true; m_buildPending=false; m_needSyncRebuild=false;
    ++m_matVer;
    if (m_rwMul > 0) { m_rwMul = 0; m_rwTimer->stop(); }
    { QMutexLocker lk(&m_hmapMutex);
        if(m_stock.valid){ m_hmap.res=m_hmapRes; initMatiere(m_hmap, m_stock); }
        m_hmapNormalsDirty=true; m_hmapVBODirty=true; }
    // ── Reset état incrémental ────────────────────────────────
    // La heightmap est vide → prochain applyToolIncremental partira
    // de la position courante de l'outil sans rejouer d'historique.
    m_lastIncrValid = false;
    m_lastIncrPos   = QVector3D();
    // Remettre l'outil au-dessus du brut après reset
    {
        float zTop = m_stock.valid ? m_stock.zMax : 0.f;
        ToolInfo ti = (!m_moves.isEmpty()) ? resolveToolInfo(m_moves.front().toolT) : resolveToolInfo(0);
        m_toolPos = QVector3D(0.f, 0.f, zTop + ti.len + 20.f);
    }
    updateTransportUi();
    update();
}
void Sim3DWidget::setSpeed(int v)
{
    m_speed = qBound(1, v, 300);
    // Courbe de vitesse CONTINUE et progressive (aucun saut) :
    //   pas d'avance exponentiel. Lent et fin en bas, très rapide en haut.
    double tnorm = double(m_speed - 1) / 299.0;          // 0..1
    // 0.05 → 500 mm par image : une seule courbe de 1x à 300x
    // (avant, au-dessus de 60x on enchaînait en plus des pas pendant
    // 12 ms à chaque image : ça faisait un palier, ça accélérait d'un coup)
    m_stepMM = float(0.05 * std::pow(10000.0, tnorm));   // 0.05 → 500 mm
    m_animTimer->setInterval(16);                         // 60 fps affichage
    m_hmapRealtime = false;
    m_stepMM = qMax(0.01f, m_stepMM);
    m_stepBase = m_stepMM;
    m_stepMM *= float(qMax(1, m_ffMul));       // avance rapide (barre de lecture)
}
void Sim3DWidget::applyResolution()
{
    if(!m_stock.valid) return;
    stopBuild();
    m_hmap.res=m_hmapRes; initMatiere(m_hmap, m_stock); m_hmapVBODirty=true;
    // Heightmap reinit → reset état incrémental
    m_lastIncrValid = false;
    m_lastIncrPos   = QVector3D();
    // Si on est avancé dans le programme, rejouer l'historique pour
    // que la nouvelle heightmap reflète l'état actuel
    if (m_curMove > 0) buildHeightmapAsync();
    update();
}
QString Sim3DWidget::resolutionInfo() const
{ int r=m_hmapRes; return QString("%1×%2  —  %3 MB").arg(r).arg(r).arg(float(r)*float(r)*4.f/1024.f/1024.f,0,'f',1); }
void Sim3DWidget::fitAll()
{
    // Aperçu de la page Configuration : on cadre toujours la machine dessinée
    const bool apercuMachine = m_apercuHorsLigne && MachineModel::i().pret();
    if(!m_stock.valid || apercuMachine) {
        // Pas de programme : on cadre la machine (courses), fraise comprise
        const MachineGeo &g = MachineGeo::i();
        MachineModel &mm = MachineModel::i();
        const bool horsLigne = apercuMachine;
        if (!g.coursesOk || horsLigne) {
            // Aperçu Configuration sans prises d'origine : on cadre la machine dessinée
            if (!horsLigne) return;
            QVector3D lo(1e9f, 1e9f, 1e9f), hi(-1e9f, -1e9f, -1e9f);
            for (int k = 0; k < MachineModel::NbPieces; ++k) {
                const MachineModel::Maillage &m = mm.pieces[k];
                const int pas = qMax(3, m.pas);
                for (int n = 0; n + 2 < m.v.size(); n += pas) {
                    const QVector3D q(m.v[n], m.v[n + 1], m.v[n + 2]);
                    lo = QVector3D(qMin(lo.x(), q.x()), qMin(lo.y(), q.y()), qMin(lo.z(), q.z()));
                    hi = QVector3D(qMax(hi.x(), q.x()), qMax(hi.y(), q.y()), qMax(hi.z(), q.z()));
                }
            }
            if (hi.x() < lo.x()) return;
            // Même placement que drawModeleMachine (repère pièce)
            const QVector3D o = g.valide() ? g.off : QVector3D();
            QVector2D tc;                                    // sans POM : broche au centre de la table
            if (g.valide()) {
                if (g.palpOk && mm.palpeurConnu) tc = QVector2D(float(g.palpX) - mm.palpeurStep.x(), float(g.palpY) - mm.palpeurStep.y());
                else if (mm.centreConnu)         tc = mm.centreMachine;
                else tc = QVector2D(float(g.coinX() + g.tableL * 0.5), float(g.coinY() - g.tableW * 0.5));
            }
            const QVector3D T(tc.x() + o.x(), tc.y() + o.y(), o.z() - mm.nez.z());
            m_dist = (hi - lo).length() * (m_ortho ? 1.1f : 2.1f); m_azimuth = 235.f; m_elevation = 24.f;
            m_pivot = T + (lo + hi) * 0.5f; m_dRefOk = false;
            rebuildCamera(); update();
            return;
        }
        const QVector3D a(float(g.cMin[0]) + g.off.x(), float(g.cMin[1]) + g.off.y(), float(g.cMin[2]) + g.off.z());
        const QVector3D b(float(g.cMax[0]) + g.off.x(), float(g.cMax[1]) + g.off.y(), float(g.cMax[2]) + g.off.z());
        // Machine dessinée : plus large que les courses (bâti, portique), on recule
        const bool machine = MachineModel::i().pret();
        m_dist = (b - a).length() * (m_ortho ? 1.0f : (machine ? 2.4f : 1.6f)); m_azimuth = 225.f; m_elevation = 35.f;
        m_pivot = (a + b) * 0.5f + QVector3D(0, 0, machine ? 120.f : 0.f); m_dRefOk = false;
        rebuildCamera(); update();
        return;
    }
    float d=sqrtf(powf(m_stock.xMax-m_stock.xMin,2)+powf(m_stock.yMax-m_stock.yMin,2)+powf(m_stock.zMax-m_stock.zMin,2));
    m_dist=d*(m_ortho ? 1.1f : 2.0f); m_azimuth=225.f; m_elevation=35.f;
    m_pivot={(m_stock.xMin+m_stock.xMax)/2.f,(m_stock.yMin+m_stock.yMax)/2.f,(m_stock.zMin+m_stock.zMax)/2.f}; m_dRefOk=false;
    rebuildCamera(); update();
}
void Sim3DWidget::viewPreset(ViewPreset v)
{
    switch(v){ case ViewTop:m_azimuth=270.f;m_elevation=89.9f;break;
    case ViewFront:m_azimuth=270.f;m_elevation=0.f;break;
    case ViewLeft:m_azimuth=180.f;m_elevation=0.f;break;
    case ViewRight:m_azimuth=0.f;m_elevation=0.f;break;
    default:m_azimuth=225.f;m_elevation=35.f;break; }
    rebuildCamera(); update();
}
void Sim3DWidget::onAnimTick()
{
    if(m_moves.isEmpty()){pause();return;}
    QElapsedTimer tickT; tickT.start();
    m_rapidCollision = false;
    advanceAnimation();
    m_perfTickNs += tickT.nsecsElapsed(); ++m_perfTicks;
    m_rapidCollisionShown = m_rapidCollision;
    emitAnimStatus(false);
    update();
}
// La fraise est-elle sous la surface de la matière (déplacement rapide
// dans la matière = collision) ? Test au centre et sur 4 points du bord.
bool Sim3DWidget::toolBelowSurface(const QVector3D &p, int toolT)
{
    if (m_hmap.data.empty() || m_hmap.res < 2) return false;
    const ToolInfo ti = resolveToolInfo(toolT);
    const Heightmap &h = m_hmap;
    auto hAt = [&](float x, float y)->float {
        if (x < h.xMin || x > h.xMax || y < h.yMin || y > h.yMax) return -1e30f;
        int i = qBound(0, int((x-h.xMin)/(h.xMax-h.xMin)*(h.res-1)+0.5f), h.res-1);
        int j = qBound(0, int((y-h.yMin)/(h.yMax-h.yMin)*(h.res-1)+0.5f), h.res-1);
        return h.data[size_t(i)*h.res + j];
    };
    const float r = ti.r * 0.7f;
    const float pts[5][2] = {{0,0},{r,0},{-r,0},{0,r},{0,-r}};
    for (auto &q : pts)
        if (p.z() < hAt(p.x()+q[0], p.y()+q[1]) - 0.05f) return true;
    return false;
}

void Sim3DWidget::advanceAnimation()
{
    float rem=m_stepMM;
    while(rem>0.f){
        if(m_curMove>=m_moves.size()){
            emitAnimStatus(true);
            pause(); emit animProgressChanged(100);
            if(!m_hmapRealtime){
                if(m_useOcc && m_stockOpaque)
                    QThreadPool::globalInstance()->start([this]{ applyAllOccCuts(); });
                else
                    buildHeightmapAsync();  // heightmap finale pleine résolution
            } else {
                // Même si realtime : rebuild final à la résolution complète
                // (pendant l'animation on était peut-être en LOD réduit)
                if(m_hmap.res != m_hmapRes) buildHeightmapAsync();
            }
            return;
        }
        const SimMove &mv=m_moves[m_curMove];
        if(mv.pts.size()<2){m_curMove++;m_curSeg=0;m_curSegT=0.f;continue;}
        int sm=mv.pts.size()-2;
        if(m_curSeg>sm){m_curMove++;m_curSeg=0;m_curSegT=0.f;continue;}
        const QVector3D &a=mv.pts[m_curSeg],&b=mv.pts[m_curSeg+1];
        float sl=a.distanceToPoint(b);
        if(sl<1e-6f){m_curSeg++;if(m_curSeg>sm){m_curMove++;m_curSeg=0;}m_curSegT=0.f;continue;}
        // Rapides (G0) : beaucoup plus vite que l'usinage, comme sur la
        // machine (au moins 5 mm par image, soit ~300 mm/s à 60 images/s,
        // et jamais moins de 10 fois la vitesse de coupe affichée)
        const float fac = (mv.kind == SimMove::Rapid)
                          ? qMax(10.f, 5.f / qMax(0.01f, m_stepBase)) : 1.f;
        float newT=m_curSegT+rem*fac/sl;
        if(newT>=1.f){
            rem-=(1.f-m_curSegT)*sl/fac; m_curSegT=0.f; m_toolPos=b;
            // ── Heightmap incrémentale : creuse pile entre l'ancienne
            //    position et la nouvelle (synchro parfaite outil/matière).
            //    Seulement pour les moves de coupe (Cut), pas les G0.
            if (mv.kind == SimMove::Cut)
                applyToolIncremental(b, mv.toolT);
            else {
                // Mouvement rapide (G0) : on ne creuse pas, mais on
                // met à jour la position de référence pour le prochain
                // segment de coupe.
                m_lastIncrPos = b;
                m_lastIncrValid = true;
                if (toolBelowSurface(b, mv.toolT)) m_rapidCollision = true;
            }
            m_curSeg++; if(m_curSeg>sm){m_curMove++;m_curSeg=0; m_dlDirty=true;}
        } else {
            m_curSegT=newT; m_toolPos=a+(b-a)*newT; rem=0.f;
            // Position intermédiaire : creuse aussi pour suivre l'outil
            // en temps réel pendant les longs segments.
            if (mv.kind == SimMove::Cut)
                applyToolIncremental(m_toolPos, mv.toolT);
            else {
                m_lastIncrPos = m_toolPos;
                m_lastIncrValid = true;
                if (toolBelowSurface(m_toolPos, mv.toolT)) m_rapidCollision = true;
            }
        }
    }
    // (ligne courante et progression : signalées une fois par image
    //  dans onAnimTick, pas à chaque petit pas — voir emitAnimStatus)
}

// Signale la ligne G-code courante et la progression à l'interface,
// au plus ~12 fois par seconde : surligner une ligne dans la liste
// coûte cher, inutile de le faire à chaque pas de calcul.
void Sim3DWidget::emitAnimStatus(bool force)
{
    if(m_moves.isEmpty()) return;
    if(!force && m_uiEmitClock.isValid() && m_uiEmitClock.elapsed()<80) return;
    m_uiEmitClock.start();
    // En fin de programme : dernière ligne (sinon la liste restait figée)
    const int mi = qMin(m_curMove, (int)m_moves.size()-1);
    int li=m_moves[mi].lineIdx;
    // Programme terminé : on va jusqu'à la DERNIÈRE ligne (M30), pas
    // seulement au dernier déplacement (les M5/M30 ne bougent pas l'outil)
    if (m_curMove >= m_moves.size()) li = INT_MAX;
    if(li!=m_lastEmittedLine){m_lastEmittedLine=li;emit currentLineChanged(li);}
    if(m_moves.size()>0) emit animProgressChanged(m_curMove*100/m_moves.size());
    updateTransportUi();
}

// ═══════════════════════════════════════════════════════════════
//  OpenGL
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.07f,0.07f,0.10f,1.f);
    glEnable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH); glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    GLfloat amb[]={0.3f,0.3f,0.3f,1.f},dif[]={0.85f,0.85f,0.85f,1.f},lp[]={1.f,1.5f,2.f,0.f};
    glLightfv(GL_LIGHT0,GL_AMBIENT,amb); glLightfv(GL_LIGHT0,GL_DIFFUSE,dif); glLightfv(GL_LIGHT0,GL_POSITION,lp);
}
void Sim3DWidget::resizeGL(int w,int h){ glViewport(0,0,w,h); rebuildProjection(); positionTransportBar(); }
void Sim3DWidget::rebuildProjection()
{
    int w=width(),h=qMax(height(),1); float asp=float(w)/float(h);
    m_proj.setToIdentity();
    if(m_ortho){ float hH=m_dist*0.35f,hW=hH*asp; m_proj.ortho(-hW,hW,-hH,hH,-50000.f,50000.f); }
    else m_proj.perspective(25.f,asp,qMax(0.5f,m_dist*0.01f),m_dist*20.f+10000.f);  // FOV 25° : naturel, sans effet trapèze inversé
}
void Sim3DWidget::rebuildCamera()
{
    float az=qDegreesToRadians(m_azimuth),el=qDegreesToRadians(m_elevation);
    QVector3D eye(m_pivot.x()+m_dist*cosf(el)*cosf(az),m_pivot.y()+m_dist*cosf(el)*sinf(az),m_pivot.z()+m_dist*sinf(el));
    // Fraiseuse à console (24/12/2026) : le bâti reste fixe à l'écran et c'est
    // la table (avec la pièce, le brut, les parcours) qui bouge en X / Y.
    // Au cadrage, la vue est la même qu'avant ; ensuite la table se déplace de
    // (position − position au cadrage).
    const QVector2D dv = decalageFraiseuse();
    QVector3D ref(0, 0, 0);
    if (!dv.isNull()) {
        if (!m_dRefOk) { m_dRef = dv; m_dRefOk = true; }
        ref = QVector3D(m_dRef.x(), m_dRef.y(), 0.f);
    }
    m_view.setToIdentity(); m_view.lookAt(eye - ref, m_pivot - ref, QVector3D(0,0,1));
    if (!dv.isNull()) m_view.translate(-dv.x(), -dv.y(), 0.f);
    rebuildProjection();
}

// ── paintGL — bascule OCC/heightmap ───────────────────────────
void Sim3DWidget::paintGL()
{
    QElapsedTimer paintT; paintT.start();
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    rebuildCamera();
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(m_proj.constData());
    glMatrixMode(GL_MODELVIEW);  glLoadMatrixf(m_view.constData());
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
    drawMachine();

    // ── Affichage brut (bloc + surface usinée) ─────────────────
    // Le bouton "Brut" (m_showStock) contrôle TOUT ce qui représente
    // la matière : le bloc enveloppe ET la heightmap de la surface usinée.
    // L'icône plein/transparent (m_stockOpaque) choisit le style.
    if(m_showStock){
        // ── Pipeline unique : brut d'abord, matière (heightmap) par-dessus ──
        // Brut transparent ou opaque selon m_stockAlpha (slider − Brut +).
        // Matière TOUJOURS opaque → on la voit nettement à toute opacité
        // du brut, et en mode 100% elle occupe l'espace au-dessus du brut.
        glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);
        drawStock();
        if(!m_gpuTried) initHeightmapGPU();
        if(m_gpuOk && !Heightmap::couches){
            // Nouveau rendu : texture GPU + éclairage au pixel
            drawHeightmapGPU();
            drawEdgeLines();
        } else {
            // Ancien rendu (secours si les shaders ne compilent pas), ou moteur
            // « couches » : toujours le même rendu, pas de traits noirs de passe
            if (Heightmap::couches) {
                drawHeightmapSolid();            // opaque, sans traits noirs
            } else {
                drawHeightmap();
                // Wireframe noir DERNIER : toujours visible par-dessus tout
                drawHeightmapWireframe();
            }
        }
    }
    // Si m_showStock=false → ni bloc ni heightmap : on voit seulement
    // le parcours outil et la fraise en mouvement

    { QElapsedTimer pt; pt.start();
      if(m_showPath)  drawToolPath();
      m_perfPathNs += pt.nsecsElapsed(); }
    if(m_showTool)  drawTool();
    if(!m_faceRegion.isEmpty()) drawFaceHighlight();
    if(m_measureMode||!m_measurePts.isEmpty()) drawMeasurePoints();
    if(m_measureMode && m_hoverValid) drawHoverProbe();
    drawAxes();                       // repères par-dessus tout (après la table et la pièce)
    drawEtiquettesOrigines();
    drawAlertesTexte();

    // ── Chronométrage : résumé une fois par seconde pendant la simu ──
    glFinish();                       // attendre la carte graphique (mesure réelle)
    m_perfPaintNs += paintT.nsecsElapsed();
    ++m_perfFrames;
    if(!m_perfClock.isValid()) m_perfClock.start();
    if(m_perfClock.elapsed() >= 1000){
        if(m_playing)
            qDebug().noquote() << QString("[SIM] %1 img/s | image totale %2 ms/s | calcul anim %3 ms/s (%4 ticks) | dont coupe %5 | parcours %6 | envoi GPU %7 | matiere %8 | grille %9")
                                  .arg(m_perfFrames)
                                  .arg(m_perfPaintNs/1e6,0,'f',1)
                                  .arg(m_perfTickNs/1e6,0,'f',1)
                                  .arg(m_perfTicks)
                                  .arg(m_perfCutNs/1e6,0,'f',1)
                                  .arg(m_perfPathNs/1e6,0,'f',1)
                                  .arg(m_perfUploadNs/1e6,0,'f',1)
                                  .arg(m_perfDrawNs/1e6,0,'f',1)
                                  .arg(m_hmap.res);
        m_perfFrames=0; m_perfCutNs=0; m_perfUploadNs=0; m_perfDrawNs=0;
        m_perfPaintNs=0; m_perfTickNs=0; m_perfPathNs=0; m_perfTicks=0;
        m_perfClock.restart();
    }
}

// ═══════════════════════════════════════════════════════════════
//  Rendu GPU de la heightmap
// ═══════════════════════════════════════════════════════════════
//  Grille : (G+2)×(G+2) sommets. Les indices 0 et G+1 forment une
//  « jupe » qui descend jusqu'au fond du brut → parois latérales.
//  Chaque sommet ne porte que ses indices (gi,gj) ; sa hauteur est
//  lue dans la texture par le vertex shader.
static const char *kHmVert = R"GLSL(
#version 130
in vec2 aGrid;
uniform mat4  uMVP;
uniform mat4  uView;
uniform vec4  uBounds;   // xMin, xMax, yMin, yMax
uniform float uZBot;
uniform float uG;        // nb de nœuds de la grille par côté
uniform float uRes;      // nb de cases de la texture par côté
uniform vec2  uCell;     // taille d'une case en X, Y (mm)
uniform sampler2D uHeight;
uniform float uNoSkirt;  // 1 = loupe : pas de parois de bord
uniform float uBottom;   // 1 = dessous de la pièce (grille à plat à uZBot)
out vec3  vWorld;
out vec3  vViewPos;
out vec2  vTC;
out float vSkirt;
void main(){
    bool skirt = (uNoSkirt < 0.5) && (uBottom < 0.5) &&
                 (aGrid.x < 0.5 || aGrid.x > uG + 0.5 ||
                  aGrid.y < 0.5 || aGrid.y > uG + 0.5);
    float fi = clamp(aGrid.x - 1.0, 0.0, uG - 1.0) / (uG - 1.0);   // 0..1 en X
    float fj = clamp(aGrid.y - 1.0, 0.0, uG - 1.0) / (uG - 1.0);   // 0..1 en Y
    // Texture : s = Y (j), t = X (i) — centre des cases
    vec2 tc = vec2((fj*(uRes-1.0)+0.5)/uRes, (fi*(uRes-1.0)+0.5)/uRes);
    float h = textureLod(uHeight, tc, 0.0).r;
    vec3 w = vec3(mix(uBounds.x, uBounds.y, fi),
                  mix(uBounds.z, uBounds.w, fj),
                  (skirt || uBottom > 0.5) ? uZBot : h);

    // ── Parois nettes (méthode VerdierCAM) ──────────────────────
    //  Un sommet à moitié coupé au bord d'une paroi raide n'est pas
    //  descendu à mi-hauteur (ça fait des dents sur le bord) : il reste
    //  en haut ou en bas, et glisse à l'HORIZONTALE jusqu'au vrai bord.
    if (!skirt && uBottom < 0.5) {
        float t = 1.0 / uRes;
        float hxp = textureLod(uHeight, tc + vec2(0.0,  t), 0.0).r;
        float hxm = textureLod(uHeight, tc + vec2(0.0, -t), 0.0).r;
        float hyp = textureLod(uHeight, tc + vec2( t, 0.0), 0.0).r;
        float hym = textureLod(uHeight, tc + vec2(-t, 0.0), 0.0).r;
        float d1  = textureLod(uHeight, tc + vec2( t,  t), 0.0).r;
        float d2  = textureLod(uHeight, tc + vec2(-t,  t), 0.0).r;
        float d3  = textureLod(uHeight, tc + vec2( t, -t), 0.0).r;
        float d4  = textureLod(uHeight, tc + vec2(-t, -t), 0.0).r;
        float hmax = max(max(max(hxp, hxm), max(hyp, hym)), max(max(d1, d2), max(d3, d4)));
        float hmin = min(min(min(hxp, hxm), min(hyp, hym)), min(min(d1, d2), min(d3, d4)));
        hmax = max(hmax, h);  hmin = min(hmin, h);
        float span = hmax - hmin;
        float cellLen = 0.5 * (uCell.x + uCell.y);
        if (span > 3.0 * cellLen) {
            float f = (hmax - h) / span;            // part coupée de la case
            if (f > 0.02 && f < 0.98) {
                // Direction de glissement : gradient lissé (Sobel sur 2 cases)
                // au lieu de la différence d'une case, qui hésite entre X et
                // Y sur les parois courbes -> paroi en dents de scie
                // (effet crémaillère vertical).
                float u2 = 2.0 * t;
                float b00 = textureLod(uHeight, tc + vec2(-u2, -u2), 0.0).r;
                float b10 = textureLod(uHeight, tc + vec2(-u2, 0.0), 0.0).r;
                float b20 = textureLod(uHeight, tc + vec2(-u2,  u2), 0.0).r;
                float b01 = textureLod(uHeight, tc + vec2(0.0, -u2), 0.0).r;
                float b21 = textureLod(uHeight, tc + vec2(0.0,  u2), 0.0).r;
                float b02 = textureLod(uHeight, tc + vec2( u2, -u2), 0.0).r;
                float b12 = textureLod(uHeight, tc + vec2( u2, 0.0), 0.0).r;
                float b22 = textureLod(uHeight, tc + vec2( u2,  u2), 0.0).r;
                vec2 g = vec2(((b20 + 2.0*b21 + b22) - (b00 + 2.0*b01 + b02)) / uCell.x,
                              ((b02 + 2.0*b12 + b22) - (b00 + 2.0*b10 + b20)) / uCell.y);
                g += 4.0 * vec2((hxp - hxm) / uCell.x, (hyp - hym) / uCell.y);
                float gl = length(g);
                if (gl > 1e-6) {
                    vec2 up = g / gl;                // vers le haut de la paroi
                    w.xy += up * (f - 0.5) * cellLen;
                    w.z   = (f < 0.5) ? hmax : hmin;
                }
            }
        }
    }
    vWorld   = w;
    vViewPos = (uView * vec4(w, 1.0)).xyz;
    vTC      = tc;
    vSkirt   = skirt ? 1.0 : 0.0;
    gl_Position = uMVP * vec4(w, 1.0);
}
)GLSL";

static const char *kHmFrag = R"GLSL(
#version 130
in vec3  vWorld;
in vec3  vViewPos;
in vec2  vTC;
in float vSkirt;
uniform sampler2D uHeight;
uniform mat4  uView;
uniform float uRes;
uniform vec2  uCell;     // taille d'une case en X, Y (mm)
uniform float uZTop;
uniform vec3  uColor;
uniform float uAlpha;
uniform float uRelief;   // 1 = relief 3D : pas de traits de cassure
uniform float uOrtho;
uniform isampler2D uTool;   // numéro d'outil qui a usiné chaque case
uniform vec4  uHole;        // zone XY dessinée par la loupe (à ne pas dessiner ici)
uniform float uZBot;        // fond du brut
uniform float uBottom;      // 1 = dessous de la pièce
uniform float uZMartyr;     // dessus du martyr (dessous du brut), -1e9 = pas de martyr
uniform vec4  uBrut;        // rectangle du brut (xMin, xMax, yMin, yMax)
out vec4 fragColor;

// Teinte par outil, mélangée à l'aluminium (T1 bleu, T2 vert, T3 orange...)
vec3 toolTint(int t) {
    int k = (t - 1) - 8 * ((t - 1) / 8);
    if (k == 0) return vec3(0.35, 0.55, 0.90);
    if (k == 1) return vec3(0.40, 0.78, 0.45);
    if (k == 2) return vec3(0.95, 0.60, 0.25);
    if (k == 3) return vec3(0.68, 0.45, 0.88);
    if (k == 4) return vec3(0.30, 0.78, 0.82);
    if (k == 5) return vec3(0.92, 0.82, 0.30);
    if (k == 6) return vec3(0.88, 0.40, 0.45);
    return vec3(0.50, 0.68, 0.55);
}
// Arête sur une face à plat, testée à une distance px (coord. texture)
// autour du point : 1 = sur l'arête, 0 = non
float edgeFlat(vec2 tc, float h0, vec2 px) {
    float n1 = texture(uHeight, tc + vec2( px.x, 0.0)).r;
    float n2 = texture(uHeight, tc + vec2(-px.x, 0.0)).r;
    float n3 = texture(uHeight, tc + vec2(0.0,  px.y)).r;
    float n4 = texture(uHeight, tc + vec2(0.0, -px.y)).r;
    float n5 = texture(uHeight, tc + px).r;
    float n6 = texture(uHeight, tc - px).r;
    float n7 = texture(uHeight, tc + vec2(px.x, -px.y)).r;
    float n8 = texture(uHeight, tc + vec2(-px.x, px.y)).r;
    float lo = min(min(min(n1, n2), min(n3, n4)), min(min(n5, n6), min(n7, n8)));
    float hi = max(max(max(n1, n2), max(n3, n4)), max(max(n5, n6), max(n7, n8)));
    float wMM = max(px.x * uCell.x * uRes, px.y * uCell.y * uRes);
    float thr = max(0.08, 2.2 * wMM);
    const float eps = 0.04;
    // Marche (haut / pied de paroi) : tracée en vraies lignes fines et
    // lisses (drawEdgeLines), pas ici -> pas de trait « éponge »
    if (hi - lo > thr) return 0.0;
    // Cassure de pente sans marche (dessus -> chanfrein 45°, chanfrein
    // -> fond...) : la pente change d'un coup -> trait aussi.
    // Sur une forme courbe (boule, congé) la pente varie doucement : pas de trait.
    {
        float hc0 = texture(uHeight, tc).r;
        float d2  = max(abs(n1 + n2 - 2.0 * hc0), abs(n3 + n4 - 2.0 * hc0));
        float dd  = max(abs(n5 + n6 - 2.0 * hc0), abs(n7 + n8 - 2.0 * hc0)) * 0.5;
        if (max(d2, dd) > max(0.55 * wMM, 0.003)) return 1.0;
    }

    return 0.0;
}
// Gradient de hauteur (Sobel) avec un pas d (en coordonnées texture)
vec2 sobelDir(vec2 tc, float d) {
    float a00 = texture(uHeight, tc + vec2(-d, -d)).r;
    float a10 = texture(uHeight, tc + vec2(-d, 0.0)).r;
    float a20 = texture(uHeight, tc + vec2(-d,  d)).r;
    float a01 = texture(uHeight, tc + vec2(0.0, -d)).r;
    float a21 = texture(uHeight, tc + vec2(0.0,  d)).r;
    float a02 = texture(uHeight, tc + vec2( d, -d)).r;
    float a12 = texture(uHeight, tc + vec2( d, 0.0)).r;
    float a22 = texture(uHeight, tc + vec2( d,  d)).r;
    // même convention que H(ix,iy) = tc + (iy*d, ix*d)
    vec2 g = vec2((a20 + 2.0*a21 + a22) - (a00 + 2.0*a01 + a02),
                  (a02 + 2.0*a12 + a22) - (a00 + 2.0*a10 + a20));
    return g / uCell;
}
void main(){
    if (vWorld.x > uHole.x && vWorld.x < uHole.y && vWorld.y > uHole.z && vWorld.y < uHole.w) discard;
    // 01/01/2027 : l'outil est descendu jusqu'au fond du brut (ou plus bas) :
    // la pièce est coupée de part en part -> vide, pas de fond dessiné
    if (uBottom > 0.5) {
        ivec2 cb = ivec2(clamp(vTC * uRes, vec2(0.0), vec2(uRes - 1.0)));
        if (texelFetch(uHeight, cb, 0).r <= uZBot + 0.002) discard;
        fragColor = vec4((uZMartyr > -1e8 ? vec3(0.80, 0.66, 0.45) : uColor) * 0.62, uAlpha);
        return;
    }
    if (vSkirt < 0.0001 && vWorld.z <= uZBot + 0.002) discard;
    vec3 nW;
    bool top = (vSkirt < 0.0001);
    ivec2 cell = ivec2(clamp(vTC * uRes, vec2(0.0), vec2(uRes - 1.0)));
    ivec2 maxC = ivec2(int(uRes) - 1);
    // Hauteurs min / max des cases autour du point (3x3, sans filtrage).
    // C'est la HAUTEUR du point qui dit s'il est sur une paroi (entre le
    // haut et le bas) ou sur une face à plat (dessus, fond) — pas l'angle
    // des triangles, qui alterne d'une colonne à l'autre sur une paroi
    // courbe et donnait l'effet crémaillère.
    float lo3 = 1e30, hi3 = -1e30;
    if (top) {
        // 5x5 : le point d'une paroi peut tomber sur une case du bord dont
        // les voisines immédiates n'atteignent pas encore le fond (case à
        // moitié coupée) -> il était pris pour un fond et peint en noir
        // (fines rayures verticales). Rayon 2 = sûr d'encadrer la paroi.
        for (int dy = -2; dy <= 2; ++dy)
            for (int dx = -2; dx <= 2; ++dx) {
                float hc = texelFetch(uHeight, clamp(cell + ivec2(dx, dy), ivec2(0), maxC), 0).r;
                lo3 = min(lo3, hc); hi3 = max(hi3, hc);
            }
    }
    bool nearWall = top && (hi3 - lo3 > 0.08);
    bool isWall   = nearWall && vWorld.z < hi3 - 0.02 && vWorld.z > lo3 + 0.02;
    bool steepWall = false;   // paroi quasi verticale (calculé plus bas)
    if (top) {
        // Normale au pixel : filtre de Sobel 3x3 sur la carte de hauteurs
        const float k = 1.5;
        float d = k / uRes;
        #define H(ix,iy) texture(uHeight, vTC + vec2(float(iy)*d, float(ix)*d)).r
        float h00 = H(-1,-1), h10 = H(0,-1), h20 = H(1,-1);
        float h01 = H(-1, 0),                h21 = H(1, 0);
        float h02 = H(-1, 1), h12 = H(0, 1), h22 = H(1, 1);
        #undef H
        float gx = (h20 + 2.0*h21 + h22) - (h00 + 2.0*h01 + h02);   // le long de X
        float gy = (h02 + 2.0*h12 + h22) - (h00 + 2.0*h10 + h20);   // le long de Y
        float dzdx = gx / (8.0 * k * uCell.x);
        float dzdy = gy / (8.0 * k * uCell.y);
        nW = normalize(vec3(-dzdx, -dzdy, 1.0));
        // Pente locale : une paroi d'usinage (fraise droite) est presque
        // verticale ; une forme d'outil (boule, chanfrein) donne des pentes
        // douces qui doivent garder leur vraie normale (sinon le fond
        // arrondi d'une gorge paraît plat / en marches).
        float slopeG = length(vec2(dzdx, dzdy));
        steepWall = isWall && slopeG > 2.5;
        if (isWall) {
            vec3 sobelN = nW;
            // Paroi : verticale, direction moyennée sur 3 échelles (4, 8,
            // 12 cases = 0,25 à 0,7 mm) -> lisse sur les parois courbes
            vec2 acc = vec2(0.0);
            // Astuce VerdierCAM : quand une case devient plus petite qu'un
            // pixel, le filtre s'élargit avec le pixel (fwidth) -> le détail
            // se fond en moyenne au lieu de faire du moiré (rayures de loin)
            vec2  fw   = fwidth(vTC);
            float pxTC = max(fw.x, fw.y);
            // Centre « déphasé » : on moyenne aussi 4 points décalés d'une
            // demi-case, pour que la direction ne dépende plus de la place
            // du pixel dans sa case (sinon elle ondule de colonne en colonne)
            float hcell = 0.5 / uRes;
            vec2 s4  = sobelDir(vTC, max( 4.0 / uRes, 1.5 * pxTC));
            vec2 s8  = sobelDir(vTC, max( 8.0 / uRes, 3.0 * pxTC));
            vec2 s12 = sobelDir(vTC, max(12.0 / uRes, 4.5 * pxTC));
            s8 += sobelDir(vTC + vec2( hcell,  hcell), max(8.0 / uRes, 3.0 * pxTC))
                + sobelDir(vTC + vec2(-hcell,  hcell), max(8.0 / uRes, 3.0 * pxTC))
                + sobelDir(vTC + vec2( hcell, -hcell), max(8.0 / uRes, 3.0 * pxTC))
                + sobelDir(vTC + vec2(-hcell, -hcell), max(8.0 / uRes, 3.0 * pxTC));
            if (length(s4)  > 1e-6) acc += normalize(s4);
            if (length(s8)  > 1e-6) acc += normalize(s8);
            if (length(s12) > 1e-6) acc += normalize(s12);
            if (length(acc) < 1e-6) acc = vec2(dzdx, dzdy);
            if (length(acc) > 1e-6)
                nW = normalize(mix(sobelN, vec3(-normalize(acc), 0.0),
                                   smoothstep(1.8, 3.5, slopeG)));
            // Côtés de la pièce posée sur le martyr : face plane, arête vive
            // avec la paroi d'un usinage qui débouche (le lissage des normales
            // arrondissait l'arête)
            if (uZMartyr > -1e8 && vWorld.z > uZMartyr + 0.01) {
                float cl = 2.0 * max(uCell.x, uCell.y);
                float d0 = vWorld.x - uBrut.x, d1 = uBrut.y - vWorld.x;
                float d2 = vWorld.y - uBrut.z, d3 = uBrut.w - vWorld.y;
                float dm = min(min(d0, d1), min(d2, d3));
                if (dm < cl && dm > -cl) {
                    if      (dm == d0) nW = vec3(-1.0, 0.0, 0.0);
                    else if (dm == d1) nW = vec3( 1.0, 0.0, 0.0);
                    else if (dm == d2) nW = vec3(0.0, -1.0, 0.0);
                    else               nW = vec3(0.0,  1.0, 0.0);
                }
            }
        } else if (nearWall) {
            // Dessus ou fond juste au bord d'une paroi : face à plat
            nW = vec3(0.0, 0.0, 1.0);
        }
    } else {
        // Parois extérieures : normale géométrique
        nW = normalize(cross(dFdx(vWorld), dFdy(vWorld)));
    }
    vec3 n = normalize(mat3(uView) * nW);
    vec3 V = (uOrtho > 0.5) ? vec3(0.0, 0.0, 1.0) : normalize(-vViewPos);
    if (dot(n, V) < 0.0) n = -n;                 // éclairage deux faces

    // Lumières attachées à la caméra : principale en biais + débouchage
    vec3 L1 = normalize(vec3(-0.35, 0.55, 0.75));
    vec3 L2 = normalize(vec3( 0.60,-0.30, 0.40));
    float dif  = 0.72 * max(dot(n, L1), 0.0) + 0.25 * max(dot(n, L2), 0.0);
    float hemi = 0.5 + 0.5 * abs(nW.z);
    float amb  = mix(0.16, 0.30, hemi);
    vec3  H    = normalize(L1 + V);
    float spec = pow(max(dot(n, H), 0.0), 48.0) * 0.30;
    // Paroi : reflet très doux. Un reflet serré (puissance 48) grossit le
    // moindre écart de normale et dessine des rayures verticales.
    if (steepWall) spec = pow(max(dot(n, H), 0.0), 8.0) * 0.06;

    vec3 base = uColor;
    // Outil : parmi les 4 cases autour du point, celle dont la hauteur est
    // la plus proche de celle du point. Le bord de couleur suit alors la
    // forme réelle (cercle, chanfrein) au lieu de faire des marches de case.
    int tNum = texelFetch(uTool, cell, 0).r;
    // Côtés extérieurs du brut (« jupe ») : sous la coupe, la matière n'a
    // pas été touchée -> toujours couleur brut. Avant, tout le côté prenait
    // la couleur de l'outil dès qu'il avait effleuré le bord du dessus.
    if (vSkirt >= 0.0001) tNum = 0;
    if (top) {
        ivec2 c0 = ivec2(floor(vTC * uRes - 0.5));
        float best = 1e30; int tBest = tNum; bool anyRaw = false;
        for (int j = 0; j < 2; ++j)
            for (int i = 0; i < 2; ++i) {
                ivec2 c = clamp(c0 + ivec2(i, j), ivec2(0), maxC);
                int   t = texelFetch(uTool, c, 0).r;
                float d = abs(texelFetch(uHeight, c, 0).r - vWorld.z);
                if (t == 0) anyRaw = true;
                if (d < best) { best = d; tBest = t; }
            }
        tNum = tBest;
        // Bord du dessus brut : c'est la hauteur qui décide (trait net)
        if (anyRaw && vWorld.z >= uZTop - 0.004) tNum = 0;
    }
    // Parois des usinages : le pixel tombe souvent sur la case NON usinée
    // du bord (la paroi relie le haut au fond). S'il est sous le dessus du
    // brut, on prend l'outil de la case voisine la plus basse (rayon 2).
    // Paroi : la couleur est celle de l'outil qui a creusé JUSTE SOUS ce
    // point (la case voisine la plus haute parmi celles plus basses que
    // lui). Avant, on prenait l'outil de la case du bord : quand une
    // gorge passe sur le bord d'une poche, toute la paroi de la poche
    // en dessous prenait la couleur de la gorge.
    if (top && (isWall || (tNum == 0 && vWorld.z < uZTop - 0.01))) {
        float hBelow = -1e30; int tBelow = 0;
        float hLow = 1e30;    int tLow = 0;
        for (int dy = -2; dy <= 2; ++dy)
            for (int dx = -2; dx <= 2; ++dx) {
                ivec2 c = clamp(cell + ivec2(dx, dy), ivec2(0), maxC);
                int t = texelFetch(uTool, c, 0).r;
                float hc = texelFetch(uHeight, c, 0).r;
                // case plus basse que le point : la plus haute d'entre elles dit
                // qui a fait ce morceau de paroi (0 = brut : côté de la pièce
                // au-dessus du martyr, pas une paroi d'usinage)
                if (hc < vWorld.z - 0.01 && hc > hBelow) { hBelow = hc; tBelow = t; }
                if (t > 0 && hc < hLow) { hLow = hc; tLow = t; }
            }
        if (hBelow > -1e29)  tNum = tBelow;
        else if (tNum == 0)  tNum = tLow;
    }
    // surface usinée (en mode transparent : couleur plus franche, sinon
    // elle se noie dans le gris du brut -> effet de fumée)
    if (tNum > 0) base = mix(uColor, toolTint(tNum), (uAlpha < 0.999) ? 0.85 : 0.55);
    if (top) {
        // Dessus brut non usiné : plus mat. On teste la hauteur RÉELLE du
        // point (vWorld.z) et pas la texture : sur une paroi, la texture
        // lissée donnait « brut » une colonne sur deux -> crémaillère.
        if (vWorld.z >= uZTop - 0.001 && tNum == 0) { base *= 0.93; spec *= 0.5; }
    }
    // Martyr (sous le brut) : bois ; là où l'outil l'a creusé, teinte de l'outil
    bool horsBrut = vWorld.x < uBrut.x - 0.01 || vWorld.x > uBrut.y + 0.01
                 || vWorld.y < uBrut.z - 0.01 || vWorld.y > uBrut.w + 0.01;
    if (vWorld.z < uZMartyr - 0.002 || (uZMartyr > -1e8 && horsBrut && vWorld.z <= uZMartyr + 0.002)) {
        vec3 bois = vec3(0.80, 0.66, 0.45);
        base = (tNum > 0) ? mix(bois, toolTint(tNum), 0.45) : bois;
    }
    vec3 col = base * (amb + dif) + vec3(spec);
    // ── Arêtes noires (haut et bas des parois usinées) ──────────────
    // On regarde la hauteur à ~1,5 pixel écran autour du point : si le
    // point est le plus haut (ou le plus bas) et que ça chute (monte)
    // brusquement à côté, il est sur une arête -> trait foncé d'épaisseur
    // constante à l'écran, quel que soit le zoom. Les pixels de la paroi
    // elle-même (entre haut et bas) ne sont pas touchés.
    float edge = 0.0;
    if (top && !isWall) {
        // Face à plat : on regarde la hauteur à ~1 pixel écran autour ;
        // si le point est le plus haut (ou le plus bas) et que ça chute
        // (monte) brusquement à côté -> arête, trait d'épaisseur constante
        // Rayon d'analyse : 1 pixel, mais jamais moins de 0,6 case -> en zoom
        // serré le trait reste continu (avant : pointillé entre les cases)
        // Trait net et bien noir : cœur testé à ~1 pixel, puis liseré
        // testé à ~2 pixels en demi-teinte -> le trait est plus épais,
        // continu (moins « éponge ») et ses bords sont adoucis.
        vec2 pxB = fwidth(vTC);
        vec2 pxMin = vec2(0.6 / uRes);
        float e1 = edgeFlat(vTC, vWorld.z, max(pxB * 1.0, pxMin));
        // Près d'une grande marche, ce sont les vraies lignes qui tracent :
        // ici on ne mettrait que des points parasites
        edge = (hi3 - lo3 > 1.0 || uRelief > 0.5) ? 0.0 : e1;
    }
    col = mix(col, vec3(0.01, 0.01, 0.015), edge * 0.97);
    // Mode transparent : le brut s'efface, les usinages restent bien visibles
    float aOut = uAlpha;
    if (uAlpha < 0.999) aOut = (tNum > 0) ? max(uAlpha, 0.88) : min(uAlpha, 0.30);
    fragColor = vec4(col, max(aOut, edge * 0.9));
}
)GLSL";

// Plaque du martyr hors zone d'usinage : même éclairage que le shader de la
// matière, sinon on voit un rectangle plus clair / plus foncé autour du brut
static const char *kPlaqueVert = R"GLSL(
#version 130
uniform mat4 uMVP;
uniform mat4 uView;
out vec3 vViewPos;
out vec3 vN;
out vec3 vCol;
void main(){
    vViewPos = (uView * gl_Vertex).xyz;
    vN = gl_Normal;
    vCol = gl_Color.rgb;
    gl_Position = uMVP * gl_Vertex;
}
)GLSL";
static const char *kPlaqueFrag = R"GLSL(
#version 130
in vec3 vViewPos;
in vec3 vN;
in vec3 vCol;
uniform mat4  uView;
uniform float uOrtho;
uniform float uAlpha;
out vec4 fragColor;
void main(){
    vec3 nW = normalize(vN);
    vec3 n = normalize(mat3(uView) * nW);
    vec3 V = (uOrtho > 0.5) ? vec3(0.0, 0.0, 1.0) : normalize(-vViewPos);
    if (dot(n, V) < 0.0) n = -n;
    vec3 L1 = normalize(vec3(-0.35, 0.55, 0.75));
    vec3 L2 = normalize(vec3( 0.60,-0.30, 0.40));
    float dif  = 0.72 * max(dot(n, L1), 0.0) + 0.25 * max(dot(n, L2), 0.0);
    float hemi = 0.5 + 0.5 * abs(nW.z);
    float amb  = mix(0.16, 0.30, hemi);
    vec3  H    = normalize(L1 + V);
    float spec = pow(max(dot(n, H), 0.0), 48.0) * 0.30;
    fragColor = vec4(vCol * (amb + dif) + vec3(spec), uAlpha);
}
)GLSL";

bool Sim3DWidget::initHeightmapGPU()
{
    delete m_plaqueProg;
    m_plaqueProg = new QOpenGLShaderProgram();
    if (!(m_plaqueProg->addShaderFromSourceCode(QOpenGLShader::Vertex, kPlaqueVert)
          && m_plaqueProg->addShaderFromSourceCode(QOpenGLShader::Fragment, kPlaqueFrag)
          && m_plaqueProg->link())) {
        qWarning() << "[SIM] shader de la plaque du martyr indisponible :" << m_plaqueProg->log();
        delete m_plaqueProg; m_plaqueProg = nullptr;
    }
    m_gpuTried = true;
    m_gpuOk = false;
    delete m_hmProg;
    m_hmProg = new QOpenGLShaderProgram();
    bool ok = m_hmProg->addShaderFromSourceCode(QOpenGLShader::Vertex,   kHmVert)
           && m_hmProg->addShaderFromSourceCode(QOpenGLShader::Fragment, kHmFrag);
    if (ok) {
        m_hmProg->bindAttributeLocation("aGrid", 0);
        ok = m_hmProg->link();
    }
    if (!ok) {
        qWarning() << "[SIM] Shaders heightmap indisponibles, ancien rendu utilisé :"
                   << m_hmProg->log();
        delete m_hmProg; m_hmProg = nullptr;
        return false;
    }
    m_gpuOk = true;
    qDebug() << "[SIM] Rendu GPU de la heightmap actif";
    return true;
}

// Appelé sous m_hmapMutex : envoie à la carte graphique uniquement la
// zone modifiée depuis la dernière image (ou tout, si la taille a changé).
void Sim3DWidget::uploadHeightmapTexture()
{
    const int R = m_hmap.res;
    if (!m_hmTex) glGenTextures(1, &m_hmTex);
    if (!m_hmToolTex) glGenTextures(1, &m_hmToolTex);
    const bool toolOk = (int(m_hmap.toolMap.size()) >= R*R);
    // Texture des numéros d'outil (entiers, sans filtrage)
    glBindTexture(GL_TEXTURE_2D, m_hmToolTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    if (m_hmTexRes != R) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32I, R, R, 0, GL_RED_INTEGER, GL_INT,
                     toolOk ? (const void*)m_hmap.toolMap.data() : nullptr);
    } else if (m_hmap.hasDirty() && toolOk) {
        const int i0 = m_hmap.dI0, i1 = m_hmap.dI1, j0 = m_hmap.dJ0, j1 = m_hmap.dJ1;
        glPixelStorei(GL_UNPACK_ROW_LENGTH, R);
        glTexSubImage2D(GL_TEXTURE_2D, 0, j0, i0, j1-j0+1, i1-i0+1,
                        GL_RED_INTEGER, GL_INT, &m_hmap.toolMap[size_t(i0)*R + j0]);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    }
    glBindTexture(GL_TEXTURE_2D, m_hmTex);
    if (m_hmTexRes != R) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, R, R, 0, GL_RED, GL_FLOAT, m_hmap.data.data());
        m_hmTexRes = R;
        m_hmap.clearDirty();
    } else if (m_hmap.hasDirty()) {
        const int i0 = m_hmap.dI0, i1 = m_hmap.dI1, j0 = m_hmap.dJ0, j1 = m_hmap.dJ1;
        glPixelStorei(GL_UNPACK_ROW_LENGTH, R);
        glTexSubImage2D(GL_TEXTURE_2D, 0, j0, i0, j1-j0+1, i1-i0+1,
                        GL_RED, GL_FLOAT, &m_hmap.data[size_t(i0)*R + j0]);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        m_hmap.clearDirty();
    }
}

// Grille fixe (G+2)² + deux jeux d'indices : complet, et allégé (1 nœud
// sur 2) utilisé pendant la rotation à la souris.
void Sim3DWidget::buildHeightmapMesh(int G)
{
    const int M = G + 2;
    std::vector<float> v; v.reserve(size_t(M)*M*2);
    for (int a = 0; a < M; ++a)
        for (int b = 0; b < M; ++b) { v.push_back(float(a)); v.push_back(float(b)); }

    auto buildIdx = [&](int step, std::vector<GLuint> &idx){
        std::vector<int> L;
        L.push_back(0);
        for (int k = 1; k <= G; k += step) L.push_back(k);
        if (L.back() != G) L.push_back(G);
        L.push_back(G + 1);
        const int n = int(L.size());
        idx.clear(); idx.reserve(size_t(n-1)*(n-1)*6);
        for (int ia = 0; ia < n-1; ++ia)
            for (int ib = 0; ib < n-1; ++ib) {
                const GLuint p00 = GLuint(L[ia]*M   + L[ib]);
                const GLuint p10 = GLuint(L[ia+1]*M + L[ib]);
                const GLuint p01 = GLuint(L[ia]*M   + L[ib+1]);
                const GLuint p11 = GLuint(L[ia+1]*M + L[ib+1]);
                idx.push_back(p00); idx.push_back(p10); idx.push_back(p11);
                idx.push_back(p00); idx.push_back(p11); idx.push_back(p01);
            }
    };
    std::vector<GLuint> full, lod, lod4;
    buildIdx(1, full);
    buildIdx(2, lod);
    buildIdx(4, lod4);

    if (!m_hmMeshVBO) glGenBuffers(1, &m_hmMeshVBO);
    if (!m_hmIdxFull) glGenBuffers(1, &m_hmIdxFull);
    if (!m_hmIdxLod)  glGenBuffers(1, &m_hmIdxLod);
    if (!m_hmIdxLod4) glGenBuffers(1, &m_hmIdxLod4);
    glBindBuffer(GL_ARRAY_BUFFER, m_hmMeshVBO);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size()*sizeof(float)), v.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_hmIdxFull);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(full.size()*sizeof(GLuint)), full.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_hmIdxLod);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(lod.size()*sizeof(GLuint)), lod.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_hmIdxLod4);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(lod4.size()*sizeof(GLuint)), lod4.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    m_hmIdxLod4Count = int(lod4.size());
    m_hmIdxFullCount = int(full.size());
    m_hmIdxLodCount  = int(lod.size());
    m_hmMeshG = G;
}

void Sim3DWidget::drawHeightmapGPU()
{
    if (!m_hmProg) return;
    int R; float xMin,xMax,yMin,yMax,zTop,zBot;
    {
        QMutexLocker lk(&m_hmapMutex);
        R = m_hmap.res;
        if (R < 2 || int(m_hmap.data.size()) < R*R) return;
        if (m_hmap.hasDirty() || R != m_edgeRes) m_edgeDirty = true;
        QElapsedTimer up; up.start();
        uploadHeightmapTexture();
        m_perfUploadNs += up.nsecsElapsed();
        xMin=m_hmap.xMin; xMax=m_hmap.xMax; yMin=m_hmap.yMin; yMax=m_hmap.yMax;
        zTop=m_hmap.zTop; zBot=m_hmap.zBot;
    }
    QElapsedTimer dt; dt.start();

    // Grille de sommets aussi fine que la carte de hauteurs (jusqu'à 1600
    // nœuds par côté) : chaque sommet tombe pile sur une case, pas entre
    // deux (sinon facettes et stries sur les parois)
    // Maillage toujours à la résolution fine (pas de reconstruction quand
    // on bascule entre grille d'animation et grille fine)
    const int G = qMin(qMax(R, m_hmapRes), 3072);
    if (G != m_hmMeshG) buildHeightmapMesh(G);
    // Densité de la grille à l'écran : si plusieurs cases tombent dans un
    // même pixel, la grille fine « crénelle » (stries verticales sur les
    // parois vues de loin). On prend alors 1 nœud sur 2 ou sur 4.
    const float cellMM   = (xMax - xMin) / float(qMax(1, G - 1));
    const float mmPerPx  = (m_ortho ? 0.70f : 0.443f) * m_dist / float(qMax(1, height()));
    const float cellsPx  = mmPerPx / qMax(1e-6f, cellMM);   // cases par pixel
    // (essai : maillage allégé de loin -> parois cassées, abandonné)
    Q_UNUSED(cellsPx);
    int step = (m_orbiting || m_panning) ? 2 : 1;
    const GLuint ibo = (step == 4) ? m_hmIdxLod4 : (step == 2) ? m_hmIdxLod : m_hmIdxFull;
    const int    cnt = (step == 4) ? m_hmIdxLod4Count : (step == 2) ? m_hmIdxLodCount : m_hmIdxFullCount;

    // Même règle d'opacité que l'ancien rendu (curseur « Brut »)
    const float aEff  = (m_stockAlpha >= 0.974f) ? 1.0f : qMax(0.05f, m_stockAlpha);
    const bool  blend = (aEff < 0.999f);
    glDisable(GL_LIGHTING);
    if (blend) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(GL_FALSE); }
    else       { glDisable(GL_BLEND); glDepthMask(GL_TRUE); }

    m_hmProg->bind();
    m_hmProg->setUniformValue("uMVP",   m_proj * m_view);
    m_hmProg->setUniformValue("uView",  m_view);
    m_hmProg->setUniformValue("uBounds", QVector4D(xMin, xMax, yMin, yMax));
    m_hmProg->setUniformValue("uZBot",  zBot);
    m_hmProg->setUniformValue("uZTop",  zTop);
    m_hmProg->setUniformValue("uG",     float(G));
    m_hmProg->setUniformValue("uRes",   float(R));
    m_hmProg->setUniformValue("uCell",  QVector2D((xMax-xMin)/(R-1), (yMax-yMin)/(R-1)));
    m_hmProg->setUniformValue("uColor", QVector3D(0.72f, 0.74f, 0.77f));   // aluminium
    m_hmProg->setUniformValue("uAlpha", aEff);
    m_hmProg->setUniformValue("uRelief", m_relief3D ? 1.0f : 0.0f);
    m_hmProg->setUniformValue("uOrtho", m_ortho ? 1.0f : 0.0f);
    m_hmProg->setUniformValue("uHeight", 0);
    m_hmProg->setUniformValue("uTool", 1);
    m_hmProg->setUniformValue("uNoSkirt", 0.0f);
    m_hmProg->setUniformValue("uBottom", 0.0f);
    m_hmProg->setUniformValue("uZMartyr", (m_stock.valid && m_stock.martyr > 0.f) ? m_stock.zMin : -1e9f);
    m_hmProg->setUniformValue("uBrut", QVector4D(m_stock.xMin, m_stock.xMax, m_stock.yMin, m_stock.yMax));
    // Loupe active : la pièce globale laisse un trou que la loupe remplit
    const bool loupeOn = m_lpValid && m_lpVerBuilt == m_matVer.load()
                         && !m_playing && m_rwMul == 0 && !m_sliderDrag;
    if (loupeOn)
        m_hmProg->setUniformValue("uHole", QVector4D(float(m_lpRegion.left()), float(m_lpRegion.right()),
                                                     float(m_lpRegion.top()),  float(m_lpRegion.bottom())));
    else
        m_hmProg->setUniformValue("uHole", QVector4D(1.f, -1.f, 1.f, -1.f));

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_hmToolTex);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_hmTex);
    glBindBuffer(GL_ARRAY_BUFFER, m_hmMeshVBO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glDrawElements(GL_TRIANGLES, cnt, GL_UNSIGNED_INT, nullptr);
    // Dessous de la pièce, troué là où l'outil a traversé (remplace le
    // dessous plein de drawStock)
    m_hmProg->setUniformValue("uBottom", 1.0f);
    m_hmProg->setUniformValue("uHole", QVector4D(1.f, -1.f, 1.f, -1.f));
    glDrawElements(GL_TRIANGLES, cnt, GL_UNSIGNED_INT, nullptr);
    m_hmProg->setUniformValue("uBottom", 0.0f);
    if (loupeOn)
        m_hmProg->setUniformValue("uHole", QVector4D(float(m_lpRegion.left()), float(m_lpRegion.right()),
                                                     float(m_lpRegion.top()),  float(m_lpRegion.bottom())));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDisableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // ── Loupe : la zone visible en grille fine ────────────────────
    if (loupeOn) {
        int LR = 0; float lx0=0, lx1=0, ly0=0, ly1=0;
        {
            QMutexLocker lk(&m_hmapMutex);
            LR = m_loupe.res;
            if (LR >= 2 && int(m_loupe.data.size()) >= LR*LR) {
                if (!m_lpTex)     glGenTextures(1, &m_lpTex);
                if (!m_lpToolTex) glGenTextures(1, &m_lpToolTex);
                if (!m_lpUploaded) {
                    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
                    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
                    glBindTexture(GL_TEXTURE_2D, m_lpToolTex);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32I, LR, LR, 0, GL_RED_INTEGER, GL_INT,
                                 (int(m_loupe.toolMap.size()) >= LR*LR) ? (const void*)m_loupe.toolMap.data() : nullptr);
                    glBindTexture(GL_TEXTURE_2D, m_lpTex);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_R32F, LR, LR, 0, GL_RED, GL_FLOAT, m_loupe.data.data());
                    m_lpUploaded = true;
                }
                lx0 = m_loupe.xMin; lx1 = m_loupe.xMax; ly0 = m_loupe.yMin; ly1 = m_loupe.yMax;
            } else LR = 0;
        }
        if (LR >= 2) {
            if (m_lpMeshG != LR) {              // maillage : 1 sommet par case de la loupe
                const int M = LR + 2;
                std::vector<float> v; v.reserve(size_t(M)*M*2);
                for (int a = 0; a < M; ++a) for (int b = 0; b < M; ++b) { v.push_back(float(a)); v.push_back(float(b)); }
                std::vector<GLuint> idx; idx.reserve(size_t(M-1)*(M-1)*6);
                for (int a = 0; a < M-1; ++a)
                    for (int b = 0; b < M-1; ++b) {
                        const GLuint p00 = GLuint(a*M + b), p10 = GLuint((a+1)*M + b);
                        const GLuint p01 = GLuint(a*M + b + 1), p11 = GLuint((a+1)*M + b + 1);
                        idx.push_back(p00); idx.push_back(p10); idx.push_back(p11);
                        idx.push_back(p00); idx.push_back(p11); idx.push_back(p01);
                    }
                if (!m_lpVBO) glGenBuffers(1, &m_lpVBO);
                if (!m_lpIBO) glGenBuffers(1, &m_lpIBO);
                glBindBuffer(GL_ARRAY_BUFFER, m_lpVBO);
                glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size()*sizeof(float)), v.data(), GL_STATIC_DRAW);
                glBindBuffer(GL_ARRAY_BUFFER, 0);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_lpIBO);
                glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(idx.size()*sizeof(GLuint)), idx.data(), GL_STATIC_DRAW);
                glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
                m_lpMeshG = LR; m_lpIdxCount = int(idx.size());
            }
            m_hmProg->setUniformValue("uBounds", QVector4D(lx0, lx1, ly0, ly1));
            m_hmProg->setUniformValue("uG",     float(LR));
            m_hmProg->setUniformValue("uRes",   float(LR));
            m_hmProg->setUniformValue("uCell",  QVector2D((lx1-lx0)/(LR-1), (ly1-ly0)/(LR-1)));
            m_hmProg->setUniformValue("uNoSkirt", 1.0f);
            m_hmProg->setUniformValue("uHole", QVector4D(1.f, -1.f, 1.f, -1.f));
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, m_lpToolTex);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, m_lpTex);
            glBindBuffer(GL_ARRAY_BUFFER, m_lpVBO);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_lpIBO);
            glDrawElements(GL_TRIANGLES, m_lpIdxCount, GL_UNSIGNED_INT, nullptr);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
            glDisableVertexAttribArray(0);
            glBindBuffer(GL_ARRAY_BUFFER, 0);
        }
    }
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    m_hmProg->release();

    // ── Arêtes noires du brut (contour extérieur) ──────────────────
    // Le haut suit la carte de hauteurs (si on usine le bord, le trait
    // descend avec la matière). Tracé légèrement devant la surface.
    {
        QMutexLocker lk(&m_hmapMutex);
        const int Rr = m_hmap.res;
        // martyr autour du brut : le bord de la carte n'est plus le bord du brut
        if (Rr >= 2 && int(m_hmap.data.size()) >= Rr*Rr && !(m_stock.martyr > 0.f && m_stock.zoneOk)) {
            auto hz = [&](int i, int j){ return m_hmap.data[size_t(i)*Rr + j]; };
            auto px = [&](int i){ return xMin + (xMax-xMin)*float(i)/float(Rr-1); };
            auto py = [&](int j){ return yMin + (yMax-yMin)*float(j)/float(Rr-1); };
            const int step = qMax(1, Rr / 512);
            glDepthRange(0.0, 0.99995);
            glDepthMask(GL_FALSE);
            glEnable(GL_LINE_SMOOTH);
            glLineWidth(1.4f);
            glColor4f(0.03f, 0.03f, 0.04f, 0.95f);
            // 4 bords du dessus et du fond, sauf là où un usinage traverse la
            // pièce (case au fond) : pas de trait en travers du trou (01/01/2027)
            const float zT = zBot + 0.002f;
            auto bord = [&](auto pt, auto h, int n) {    // pt(k) -> (x,y), h(k) -> hauteur
                glBegin(GL_LINES);
                for (int k = 0; k + step <= n - 1 || k < n - 1; k += step) {
                    const int k2 = qMin(n - 1, k + step);
                    const float h1 = h(k), h2 = h(k2);
                    if (h1 <= zT || h2 <= zT) { if (k2 == n - 1) break; continue; }
                    const QPointF a1 = pt(k), a2 = pt(k2);
                    glVertex3f(a1.x(), a1.y(), h1); glVertex3f(a2.x(), a2.y(), h2);      // dessus
                    glVertex3f(a1.x(), a1.y(), zBot); glVertex3f(a2.x(), a2.y(), zBot);  // fond
                    if (k2 == n - 1) break;
                }
                glEnd();
            };
            bord([&](int i){ return QPointF(px(i), yMin); }, [&](int i){ return hz(i, 0); },    Rr);
            bord([&](int i){ return QPointF(px(i), yMax); }, [&](int i){ return hz(i, Rr-1); }, Rr);
            bord([&](int j){ return QPointF(xMin, py(j)); }, [&](int j){ return hz(0, j); },    Rr);
            bord([&](int j){ return QPointF(xMax, py(j)); }, [&](int j){ return hz(Rr-1, j); }, Rr);
            // 4 arêtes verticales des coins (sauf coin traversé)
            glBegin(GL_LINES);
            auto coin = [&](float x, float y, float h){ if (h > zT) { glVertex3f(x, y, zBot); glVertex3f(x, y, h); } };
            coin(xMin, yMin, hz(0, 0));       coin(xMax, yMin, hz(Rr-1, 0));
            coin(xMax, yMax, hz(Rr-1, Rr-1)); coin(xMin, yMax, hz(0, Rr-1));
            glEnd();
            glLineWidth(1.f);
            glDepthRange(0.0, 1.0);
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_perfDrawNs += dt.nsecsElapsed();

    // Loupe : recalcul ~0,35 s après le dernier mouvement de caméra
    if (m_lpTimer && !m_playing && m_rwMul == 0 && !m_sliderDrag) {
        const QVector<float> k = camKey();
        if (k != m_lpLastCam) { m_lpLastCam = k; m_lpTimer->start(); }
        else if ((k != m_lpBuiltCam || m_lpVerBuilt != m_matVer.load())
                 && !m_lpFuture.isRunning() && !m_lpTimer->isActive()) m_lpTimer->start();
    }
}

// ═══════════════════════════════════════════════════════════════
//  Dessin
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::drawAxes()
{
    // Repères bien visibles (dessinés par-dessus tout) :
    //  - origine pièce : trièdre X rouge / Y vert / Z bleu + cible orange
    //  - origine machine : trièdre plus petit et plus pâle + carré gris
    const MachineGeo &g = MachineGeo::i();
    float L = 30.f;
    if (m_stock.valid) L = qMax(m_stock.xMax - m_stock.xMin, m_stock.yMax - m_stock.yMin) * 0.15f;
    else if (g.valide()) L = float(qMax(g.tableL, g.tableW)) * 0.07f;
    L = qMax(L, 15.f);
    m_axeLen = L;
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    glEnable(GL_LINE_SMOOTH);
    auto triedre = [&](const QVector3D &o, float l, float w, float k) {
        const QVector3D ax[3] = {{1,0,0},{0,1,0},{0,0,1}};
        const float col[3][3] = {{.95f,.25f,.22f},{.30f,.85f,.30f},{.35f,.60f,.98f}};
        glLineWidth(w);
        glBegin(GL_LINES);
        for (int i = 0; i < 3; ++i) {
            glColor4f(col[i][0], col[i][1], col[i][2], k);
            const QVector3D b = o + ax[i] * l;
            glVertex3f(o.x(), o.y(), o.z()); glVertex3f(b.x(), b.y(), b.z());
            // pointe de flèche
            const QVector3D n = ax[(i + 1) % 3] * (l * 0.08f), d = ax[i] * (l * 0.16f);
            const QVector3D p1 = b - d + n, p2 = b - d - n;
            glVertex3f(b.x(), b.y(), b.z()); glVertex3f(p1.x(), p1.y(), p1.z());
            glVertex3f(b.x(), b.y(), b.z()); glVertex3f(p2.x(), p2.y(), p2.z());
        }
        glEnd();
    };
    // Origine machine
    if (g.afficher && g.valide() && g.prisOrigine) {
        const QVector3D m(g.off.x(), g.off.y(), g.off.z());
        triedre(m, L * 0.7f, 2.0f, 0.75f);
        const float c = L * 0.10f;
        glColor4f(.80f, .82f, .86f, .9f); glLineWidth(2.f);
        glBegin(GL_LINE_LOOP);
        glVertex3f(m.x() - c, m.y() - c, m.z()); glVertex3f(m.x() + c, m.y() - c, m.z());
        glVertex3f(m.x() + c, m.y() + c, m.z()); glVertex3f(m.x() - c, m.y() + c, m.z());
        glEnd();
    }
    // Origine pièce : cible (cercle + croix) dans le plan XY
    {
        const float r = L * 0.18f;
        glColor4f(1.f, .60f, .18f, 1.f); glLineWidth(2.2f);
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 40; ++i) { const float a = float(i) / 40 * 2.f * float(M_PI); glVertex3f(r * cosf(a), r * sinf(a), 0.f); }
        glEnd();
        glBegin(GL_LINES);
        glVertex3f(-r * 1.3f, 0, 0); glVertex3f(r * 1.3f, 0, 0);
        glVertex3f(0, -r * 1.3f, 0); glVertex3f(0, r * 1.3f, 0);
        glEnd();
    }
    triedre(QVector3D(0, 0, 0), L, 3.2f, 1.f);
    glLineWidth(1.f); glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
}

// Noms des axes et des origines (texte à l'écran, au bout des repères)
void Sim3DWidget::drawEtiquettesOrigines()
{
    const QMatrix4x4 pv = m_proj * m_view;
    auto ecran = [&](const QVector3D &p, QPointF &out) {
        const QVector4D c = pv * QVector4D(p, 1.f);
        if (c.w() <= 1e-6f) return false;
        out = QPointF((c.x() / c.w() + 1.f) * 0.5f * width(), (1.f - c.y() / c.w()) * 0.5f * height());
        return true;
    };
    const float L = m_axeLen;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont f = p.font(); f.setPointSizeF(10); f.setBold(true); p.setFont(f);
    auto texte = [&](const QVector3D &pt, const QString &t, const QColor &c, int dx = 4, int dy = -4) {
        QPointF s; if (!ecran(pt, s)) return;
        const QString tt = trf(t);
        p.setPen(QColor(0, 0, 0, 170)); p.drawText(s + QPointF(dx + 1, dy + 1), tt);
        p.setPen(c); p.drawText(s + QPointF(dx, dy), tt);
    };
    texte(QVector3D(L * 1.08f, 0, 0), "X", QColor(255, 90, 80));
    texte(QVector3D(0, L * 1.08f, 0), "Y", QColor(110, 230, 110));
    texte(QVector3D(0, 0, L * 1.08f), "Z", QColor(120, 170, 255));
    QFont f2 = f; f2.setPointSizeF(8.5); p.setFont(f2);
    texte(QVector3D(0, 0, 0), QString::fromUtf8("Origine pièce"), QColor(255, 170, 70), 8, 16);
    const MachineGeo &g = MachineGeo::i();
    if (g.afficher && g.valide() && g.prisOrigine)
        texte(QVector3D(g.off.x(), g.off.y(), g.off.z()), "Origine machine", QColor(215, 220, 228), 8, 16);
    p.end();
}
void Sim3DWidget::drawStock()
{
    if(!m_stock.valid) return;
    float x0=m_stock.xMin,x1=m_stock.xMax,y0=m_stock.yMin,y1=m_stock.yMax,z0=zBasMatiere(),z1=m_stock.zMax;
    glDisable(GL_CULL_FACE);

    // ── Rendu unique avec opacité variable m_stockAlpha ────────
    // Slider plage 0..0.975 (97.5% max). À 97.5%, on snappe à 1.0
    // pour avoir un rendu opaque sans artefacts (z-fighting fin).
    const float aEff = (m_stockAlpha >= 0.974f) ? 1.0f : m_stockAlpha;
    const float A   = qBound(0.05f, aEff,         1.0f);
    const float Ai  = qBound(0.05f, aEff * 0.55f, 1.0f);
    // Dessous du brut : même aluminium que la matière (plus de vert)
    const float R=0.50f, G=0.52f, B=0.55f;
    const float Ri=0.45f, Gi=0.47f, Bi=0.50f;
    const bool  blend = (A < 0.999f);

    glDisable(GL_LIGHTING);
    if(blend){
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    } else {
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    }
    glBegin(GL_QUADS);
    // ── Parois latérales NON dessinées ici ─────────────────────
    //  Les 4 parois étaient des quads pleins de zMin à zMax. Elles
    //  masquaient la matière érodée par l'outil au bord du brut
    //  (heightmap modifiée mais paroi fixe → on ne voyait pas le creux).
    //  Désormais les parois latérales sont dessinées par la heightmap
    //  elle-même (PASS 3 dans rebuildHeightmapVBO), avec hauteurs
    //  réelles cellule par cellule → s'érodent quand l'outil passe juste
    //  à côté. Voir aussi rebuildHeightmapVBO::PASS 3.
    // Dessous (couleur foncée). Rendu GPU : le dessous est dessiné par la
    // heightmap (troué là où l'outil a traversé la pièce)
    if (!m_gpuOk && !Heightmap::couches) {   // GPU et Couches dessinent un dessous troué
    glColor4f(R,G,B,A * 0.8f);
    glVertex3f(x0,y0,z0);glVertex3f(x0,y1,z0);glVertex3f(x1,y1,z0);glVertex3f(x1,y0,z0);
    // Face inférieure interne (vue par dessous en transparent)
    glColor4f(Ri,Gi,Bi,Ai);
    glVertex3f(x1,y0,z0);glVertex3f(x1,y1,z0);glVertex3f(x0,y1,z0);glVertex3f(x0,y0,z0);
    }
    glEnd();
    if(blend) glDepthMask(GL_TRUE);

    // ── Martyr (01/01/2027) : plaque bois, sauf la zone de la carte de
    //  hauteurs (brut + bord) qui dessine elle-même le martyr creusé ──
    // Origine pièce connue / changée (machine connectée) : martyr à sa vraie place
    if (m_stock.martyr > 0.f && m_zoneGeoVer != MachineGeo::i().version) {
        m_zoneGeoVer = MachineGeo::i().version;
        const float a0 = m_stock.mx0, a1 = m_stock.my0, a2 = m_stock.hx0, a3 = m_stock.hy0;
        majZoneMatiere();
        if (std::fabs(a0 - m_stock.mx0) + std::fabs(a1 - m_stock.my0)
            + std::fabs(a2 - m_stock.hx0) + std::fabs(a3 - m_stock.hy0) > 0.01f)
            QTimer::singleShot(0, this, [this]{ onRebuildHeightmap(); });
    }
    if (m_stock.martyr > 0.f && m_stock.zoneOk) {
        const float zt = m_stock.zMin, zb = zBasMatiere();
        const float X0 = m_stock.mx0, X1 = m_stock.mx1, Y0 = m_stock.my0, Y1 = m_stock.my1;
        const float hx0 = m_stock.hx0, hx1 = m_stock.hx1, hy0 = m_stock.hy0, hy1 = m_stock.hy1;
        const float Ab = qBound(0.05f, aEff, 1.0f);
        auto rectTrou = [&](float z, float r, float g, float b) {   // plaque moins la zone
            glColor4f(r, g, b, Ab);
            auto q = [&](float a0, float a1, float b0, float b1) {
                if (a1 <= a0 || b1 <= b0) return;
                glVertex3f(a0, b0, z); glVertex3f(a1, b0, z); glVertex3f(a1, b1, z); glVertex3f(a0, b1, z);
            };
            q(X0, X1, Y0, qMin(Y1, hy0));                 // devant
            q(X0, X1, qMax(Y0, hy1), Y1);                 // derrière
            q(X0, qMin(X1, hx0), qMax(Y0, hy0), qMin(Y1, hy1));   // gauche
            q(qMax(X0, hx1), X1, qMax(Y0, hy0), qMin(Y1, hy1));   // droite
        };
        if (blend) glDepthMask(GL_FALSE);
        const bool sh = m_plaqueProg && m_gpuOk && !Heightmap::couches;
        if (sh) {
            m_plaqueProg->bind();
            m_plaqueProg->setUniformValue("uMVP", m_proj * m_view);
            m_plaqueProg->setUniformValue("uView", m_view);
            m_plaqueProg->setUniformValue("uOrtho", m_ortho ? 1.0f : 0.0f);
            m_plaqueProg->setUniformValue("uAlpha", Ab);
        }
        const float wr = 0.80f, wg = 0.66f, wb = 0.45f;   // bois, comme le shader de la matière
        glBegin(GL_QUADS);
        glNormal3f(0, 0, 1);
        rectTrou(zt, wr, wg, wb);                                           // dessus
        glNormal3f(0, 0, -1);
        rectTrou(zb, sh ? wr : 0.50f, sh ? wg : 0.41f, sh ? wb : 0.28f);    // dessous
        // côtés
        if (sh) glColor4f(wr, wg, wb, Ab); else glColor4f(0.68f, 0.56f, 0.38f, Ab);
        glNormal3f(0, -1, 0);
        glVertex3f(X0,Y0,zb); glVertex3f(X1,Y0,zb); glVertex3f(X1,Y0,zt); glVertex3f(X0,Y0,zt);
        glNormal3f(0, 1, 0);
        glVertex3f(X0,Y1,zb); glVertex3f(X1,Y1,zb); glVertex3f(X1,Y1,zt); glVertex3f(X0,Y1,zt);
        if (!sh) glColor4f(0.60f, 0.50f, 0.34f, Ab);
        glNormal3f(-1, 0, 0);
        glVertex3f(X0,Y0,zb); glVertex3f(X0,Y1,zb); glVertex3f(X0,Y1,zt); glVertex3f(X0,Y0,zt);
        glNormal3f(1, 0, 0);
        glVertex3f(X1,Y0,zb); glVertex3f(X1,Y1,zb); glVertex3f(X1,Y1,zt); glVertex3f(X1,Y0,zt);
        glEnd();
        if (sh) m_plaqueProg->release();
        if (blend) glDepthMask(GL_TRUE);
        glColor4f(0.05f,0.05f,0.05f,0.90f); glLineWidth(1.5f);
        for (float z : {zt, zb}) {
            glBegin(GL_LINE_LOOP);
            glVertex3f(X0,Y0,z); glVertex3f(X1,Y0,z); glVertex3f(X1,Y1,z); glVertex3f(X0,Y1,z);
            glEnd();
        }
        glBegin(GL_LINES);
        for (float x : {X0, X1}) for (float y : {Y0, Y1}) { glVertex3f(x,y,zb); glVertex3f(x,y,zt); }
        glEnd();
        glLineWidth(1.f);
    }

    // Arêtes noires du brut — uniquement les arêtes du bas (le haut suit
    // la heightmap qui a son propre wireframe Marching Squares).
    glDisable(GL_LIGHTING);
    glColor4f(0.05f,0.05f,0.05f,0.90f); glLineWidth(1.5f);
    glBegin(GL_LINES);
    // 4 arêtes du fond uniquement (avec martyr : la carte de hauteurs trace
    // elle-même le pied du brut, y compris là où il est coupé)
    if (!(m_stock.martyr > 0.f && m_stock.zoneOk) && !(m_gpuOk && !Heightmap::couches)) { const float zf = m_stock.zMin;
    glVertex3f(x0,y0,zf);glVertex3f(x1,y0,zf);glVertex3f(x1,y0,zf);glVertex3f(x1,y1,zf);
    glVertex3f(x1,y1,zf);glVertex3f(x0,y1,zf);glVertex3f(x0,y1,zf);glVertex3f(x0,y0,zf); }
    glEnd();
    glLineWidth(1.f); glEnable(GL_LIGHTING);
}

// Forward declarations — définies plus bas
static void toolPastelColor(int T, float &r, float &g, float &b);
static void toolFaceColor(int T, float &r, float &g, float &b, float &a, bool opaque);

// ── drawMeshGPU ────────────────────────────────────────────────
// Rendu du mesh OCC triangulé. Palette colorForZ identique à
// drawHeightmap pour continuité visuelle.
// Appelé depuis paintGL sous m_occMeshMutex déjà verrouillé.
void Sim3DWidget::drawMeshGPU()
{
    if(m_occMesh.isEmpty()) return;
    bool opaque = m_stockOpaque;
    glEnable(GL_LIGHTING); glShadeModel(GL_SMOOTH);
    GLfloat sp[]={0.4f,0.4f,0.4f,1.f};
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,sp);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,40.f);
    glEnable(GL_COLOR_MATERIAL); glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    if(opaque){
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    } else {
        glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    }
    glBegin(GL_TRIANGLES);
    for(const MeshVertex &v:m_occMesh){
        float r,g,b,a;
        toolFaceColor(v.toolT,r,g,b,a,opaque);
        glColor4f(r,g,b,a);
        glNormal3f(v.nx,v.ny,v.nz);
        glVertex3f(v.x,v.y,v.z);
    }
    glEnd();
    if(!opaque) glDepthMask(GL_TRUE);
}

void Sim3DWidget::rebuildNormalCache()
{
    // Appelé depuis rebuildHeightmapVBO (déjà sous mutex) — pas de double lock
    const int R=m_hmap.res;
    if(R<2||m_hmap.data.empty()){ m_hmapNormalsDirty=false; return; }
    const float dx=2.f*(m_hmap.xMax-m_hmap.xMin)/(R-1);
    const float dy=2.f*(m_hmap.yMax-m_hmap.yMin)/(R-1);
    m_normalCache.resize(R*R);
    const Heightmap &h=m_hmap;

    // ── Pass 1 : gradient Sobel brut ──────────────────────────
    std::vector<QVector3D> raw(R*R);
    for(int i=0;i<R;i++) for(int j=0;j<R;j++){
            float gx=(h.safe(i+1,j-1)+2.f*h.safe(i+1,j)+h.safe(i+1,j+1))
            -(h.safe(i-1,j-1)+2.f*h.safe(i-1,j)+h.safe(i-1,j+1));
            float gy=(h.safe(i-1,j+1)+2.f*h.safe(i,j+1)+h.safe(i+1,j+1))
                       -(h.safe(i-1,j-1)+2.f*h.safe(i,j-1)+h.safe(i+1,j-1));
            gx/=(4.f*dx); gy/=(4.f*dy);
            float l=sqrtf(gx*gx+gy*gy+1.f);
            raw[i*R+j]={-gx/l,-gy/l,1.f/l};
        }

    // ── Pass 2 : lissage des normales par moyenne 3x3 ─────────
    // Gomme les micro-marches crénelées sans toucher aux bords francs
    auto safeN=[&](int ii,int jj)->const QVector3D&{
        int i2=ii<0?0:(ii>=R?R-1:ii);
        int j2=jj<0?0:(jj>=R?R-1:jj);
        return raw[i2*R+j2];
    };
    for(int i=0;i<R;i++) for(int j=0;j<R;j++){
            QVector3D sum(0,0,0);
            for(int di=-1;di<=1;di++)
                for(int dj=-1;dj<=1;dj++)
                    sum+=safeN(i+di,j+dj);
            sum/=9.f;
            float l=sqrtf(sum.x()*sum.x()+sum.y()*sum.y()+sum.z()*sum.z());
            if(l>1e-6f) sum/=l;
            m_normalCache[i*R+j]=sum;
        }
    m_hmapNormalsDirty=false;
}


// ═══════════════════════════════════════════════════════════════
//  rebuildHeightmapVBO — construit/met à jour le VBO heightmap
//  Appelé 1x/changement de données, pas à chaque frame.
//  Format vertex interleaved : pos(3f)+normal(3f)+color(4f) = 40 bytes
//  Strips : (R-1) x R*2 vertices → glDrawArrays GL_TRIANGLE_STRIP
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::rebuildHeightmapVBO()
{
    QMutexLocker lk(&m_hmapMutex);
    const int R = m_hmap.res;
    if (R < 2 || m_hmap.data.empty()) { m_hmapVBODirty=false; return; }
    if (Heightmap::couches) { construireColonnesVBO(); return; }

    // ── Lissage avec préservation des arêtes ─────────────────────
    // Le bruit de discrétisation crée des variations < 1mm sur les
    // bords des passes (silhouette crénelée des parois). On les
    // moyenne avec un noyau 3x3, MAIS on préserve les arêtes franches
    // (variations > 1mm) pour ne pas arrondir les rebords de poche.
    //
    // La heightmap d'origine est swappée temporairement ; restaurée
    // à la fin → le lissage n'est que pour le rendu, pas pour les
    // calculs incrémentaux suivants.
    std::vector<float> smoothed(R * R);
    {
        const float edgeThresh = 1.0f;  // mm — arêtes franches au-dessus
        const std::vector<float> &src = m_hmap.data;
        for (int i = 0; i < R; i++) {
            for (int j = 0; j < R; j++) {
                float c = src[i*R + j];
                // Déterminer si la cellule est près d'une arête franche
                float zMin = c, zMax = c;
                for (int di = -1; di <= 1; di++) {
                    for (int dj = -1; dj <= 1; dj++) {
                        int ii = qBound(0, i+di, R-1);
                        int jj = qBound(0, j+dj, R-1);
                        float v = src[ii*R + jj];
                        if (v < zMin) zMin = v;
                        if (v > zMax) zMax = v;
                    }
                }
                if (zMax - zMin > edgeThresh) {
                    // Près d'une arête franche → ne pas lisser
                    smoothed[i*R + j] = c;
                } else {
                    // Variations modérées → moyenne 3x3 (lisse les passes)
                    float sum = 0.f; int n = 0;
                    for (int di = -1; di <= 1; di++) {
                        for (int dj = -1; dj <= 1; dj++) {
                            int ii = qBound(0, i+di, R-1);
                            int jj = qBound(0, j+dj, R-1);
                            sum += src[ii*R + jj];
                            n++;
                        }
                    }
                    smoothed[i*R + j] = sum / float(n);
                }
            }
        }
    }
    // Swap temporaire : m_hmap.data ← smoothed pour la durée du rebuild
    std::vector<float> origData;
    origData.swap(m_hmap.data);
    m_hmap.data.swap(smoothed);
    // Forcer le recalcul des normales sur la version lissée
    m_hmapNormalsDirty = true;
    if (m_hmapNormalsDirty) rebuildNormalCache();

    const float dx      = (R>1) ? (m_hmap.xMax-m_hmap.xMin)/(R-1) : 1.f;
    const float dy      = (R>1) ? (m_hmap.yMax-m_hmap.yMin)/(R-1) : 1.f;

    // Format vertex : pos(3f) + normal(3f) + color(4f) = 40 bytes
    struct Vtx { float x,y,z, nx,ny,nz, r,g,b,a; };
    std::vector<Vtx> verts;
    verts.reserve(R*R*18);  // surface + murs (borne large)

    // ── Helper : couleur d'un point ──────────────────────────
    // Mêmes couleurs en opaque et transparent — seul l'alpha diffère
    auto getColor = [&](int i, int j, float &cr, float &cg, float &cb, float &ca) {
        // ── Détection zone usinée par Z (pas par toolMap) ──
        // Le toolMap n'est pas lissé par le filtre 3x3 du dessus,
        // donc les cellules à Z intermédiaire (lissé entre zone usinée
        // et brut) peuvent rester à T=0 → couleur brut sur mi-paroi.
        // On regarde plutôt si le Z de la cellule est descendu sous
        // zTop : si oui, c'est de la matière retirée.
        const float z    = m_hmap.safe(i,j);
        const float zTop = m_stock.zMax;
        const bool  usine = (z < zTop - 0.05f);
        // Récupère l'outil dominant : celui de la cellule, ou si T=0
        // (cellule pas marquée à cause du lissage), celui d'un voisin
        // usiné — pour avoir une couleur cohérente au lieu du vert brut.
        int T = m_hmap.toolMap.empty() ? 0 : m_hmap.toolMap[i*R+j];
        if (usine && T <= 0) {
            // Cherche un voisin avec un toolT valide
            for (int di=-1; di<=1 && T<=0; di++)
                for (int dj=-1; dj<=1 && T<=0; dj++) {
                    int ii=qBound(0,i+di,R-1), jj=qBound(0,j+dj,R-1);
                    int Tn = m_hmap.toolMap[ii*R+jj];
                    if (Tn > 0) T = Tn;
                }
        }
        // Alpha effectif : à 97.5% (= max du slider), on force 1.0 dans
        // le VBO pour avoir un rendu vraiment opaque sans blend bizarre.
        const float aEff = (m_stockAlpha >= 0.974f) ? 1.0f : m_stockAlpha;
        if (usine) {
            // Zone usinée : couleur outil, alpha suit m_stockAlpha
            toolFaceColor(T,cr,cg,cb,ca,false);
            ca = aEff;
        } else {
            // Zone brute non usinée
            cr=0.38f; cg=0.55f; cb=0.38f;
            ca = aEff;
        }
    };
    auto addV = [&](float x,float y,float z,
                    float nx,float ny,float nz,
                    float r,float g,float b,float a){
        verts.push_back({x,y,z,nx,ny,nz,r,g,b,a});
    };

    // ════════════════════════════════════════════════════════
    //  PASS 1A — Cellules BRUTES (4 coins non usinés)
    //  → constituent le "top du brut" visible au-dessus de la pièce.
    //  Stockées EN PREMIER dans le VBO. Plage [0..m_hmapBrutCount[
    //  dessinée séparément avec opacité = m_stockAlpha.
    //
    //  Critère "brute" : tous les Z des 4 coins sont >= zTop - 0.05
    //  (= aucune cellule du quad n'a été creusée par l'outil).
    // ════════════════════════════════════════════════════════
    const float zTopBrut = m_stock.zMax;
    auto cellEstBrute = [&](int i, int j) -> bool {
        const float thr = zTopBrut - 0.05f;
        return (m_hmap.safe(i,  j  ) >= thr) &&
               (m_hmap.safe(i+1,j  ) >= thr) &&
               (m_hmap.safe(i,  j+1) >= thr) &&
               (m_hmap.safe(i+1,j+1) >= thr);
    };

    for (int i = 0; i < R-1; i++) {
        for (int j = 0; j < R-1; j++) {
            if (!cellEstBrute(i,j)) continue;
            float x0=m_hmap.worldX(i),   x1=m_hmap.worldX(i+1);
            float y0=m_hmap.worldY(j),   y1=m_hmap.worldY(j+1);
            float z00=m_hmap.safe(i,j),  z10=m_hmap.safe(i+1,j);
            float z01=m_hmap.safe(i,j+1),z11=m_hmap.safe(i+1,j+1);
            const QVector3D &n00=m_normalCache[i*R+j];
            const QVector3D &n10=m_normalCache[(i+1)*R+j];
            const QVector3D &n01=m_normalCache[i*R+j+1];
            const QVector3D &n11=m_normalCache[(i+1)*R+j+1];
            float r00,g00,b00,a00; getColor(i,  j,  r00,g00,b00,a00);
            float r10,g10,b10,a10; getColor(i+1,j,  r10,g10,b10,a10);
            float r01,g01,b01,a01; getColor(i,  j+1,r01,g01,b01,a01);
            float r11,g11,b11,a11; getColor(i+1,j+1,r11,g11,b11,a11);
            addV(x0,y0,z00, n00.x(),n00.y(),n00.z(), r00,g00,b00,a00);
            addV(x1,y0,z10, n10.x(),n10.y(),n10.z(), r10,g10,b10,a10);
            addV(x1,y1,z11, n11.x(),n11.y(),n11.z(), r11,g11,b11,a11);
            addV(x0,y0,z00, n00.x(),n00.y(),n00.z(), r00,g00,b00,a00);
            addV(x1,y1,z11, n11.x(),n11.y(),n11.z(), r11,g11,b11,a11);
            addV(x0,y1,z01, n01.x(),n01.y(),n01.z(), r01,g01,b01,a01);
        }
    }
    // Marqueur : nb de vertices "brut" dans le VBO
    m_hmapBrutCount = (int)verts.size();

    // ════════════════════════════════════════════════════════
    //  PASS 1B — Cellules USINÉES (au moins 1 coin creusé)
    //  Stockées APRÈS les cellules brutes. Toujours opaques.
    // ════════════════════════════════════════════════════════
    for (int i = 0; i < R-1; i++) {
        for (int j = 0; j < R-1; j++) {
            if (cellEstBrute(i,j)) continue;
            float x0=m_hmap.worldX(i),   x1=m_hmap.worldX(i+1);
            float y0=m_hmap.worldY(j),   y1=m_hmap.worldY(j+1);
            float z00=m_hmap.safe(i,j),  z10=m_hmap.safe(i+1,j);
            float z01=m_hmap.safe(i,j+1),z11=m_hmap.safe(i+1,j+1);
            const QVector3D &n00=m_normalCache[i*R+j];
            const QVector3D &n10=m_normalCache[(i+1)*R+j];
            const QVector3D &n01=m_normalCache[i*R+j+1];
            const QVector3D &n11=m_normalCache[(i+1)*R+j+1];
            float r00,g00,b00,a00; getColor(i,  j,  r00,g00,b00,a00);
            float r10,g10,b10,a10; getColor(i+1,j,  r10,g10,b10,a10);
            float r01,g01,b01,a01; getColor(i,  j+1,r01,g01,b01,a01);
            float r11,g11,b11,a11; getColor(i+1,j+1,r11,g11,b11,a11);
            addV(x0,y0,z00, n00.x(),n00.y(),n00.z(), r00,g00,b00,a00);
            addV(x1,y0,z10, n10.x(),n10.y(),n10.z(), r10,g10,b10,a10);
            addV(x1,y1,z11, n11.x(),n11.y(),n11.z(), r11,g11,b11,a11);
            addV(x0,y0,z00, n00.x(),n00.y(),n00.z(), r00,g00,b00,a00);
            addV(x1,y1,z11, n11.x(),n11.y(),n11.z(), r11,g11,b11,a11);
            addV(x0,y1,z01, n01.x(),n01.y(),n01.z(), r01,g01,b01,a01);
        }
    }

    // ════════════════════════════════════════════════════════
    //  PASS 2 — Murs verticaux lissés (Marching Squares 2D)
    //
    //  Au lieu de générer un quad par arête de cellule (escalier),
    //  on extrait l'iso-contour Marching Squares pour chaque
    //  transition entre paliers Z. Chaque segment de la polyligne
    //  est ensuite extrudé verticalement de zBas à zHaut.
    //
    //  Résultat : les murs suivent la VRAIE courbe de la pièce,
    //  plus l'escalier de la grille. Les segments voisins se
    //  rejoignent en formant une polyligne continue (proche d'une
    //  spline) → plus de dents, plus de picots.
    //
    //  Couleur : option A — une couleur par palier (couleur de
    //  l'outil dominant sur le palier inférieur).
    // ════════════════════════════════════════════════════════

    // Détecter les paliers Z (clusters de hauteur stables)
    QVector<float> paliers;
    {
        const float zMinBrut = m_stock.zMin, zMaxBrut = m_stock.zMax;
        const float histRange = zMaxBrut - zMinBrut;
        if (histRange >= 0.1f) {
            const int histN = 200;
            std::vector<int> hist(histN, 0);
            for (float z : m_hmap.data) {
                int b = int((z - zMinBrut) / histRange * (histN - 1) + 0.5f);
                b = qBound(0, b, histN - 1);
                hist[b]++;
            }
            const int totalCells = R * R;
            const int threshold  = totalCells / 80;   // palier = >1.25% des cellules
            for (int b = 0; b < histN; b++) {
                if (hist[b] >= threshold) {
                    float z = zMinBrut + float(b) / (histN - 1) * histRange;
                    // Écart minimum entre paliers relevé à 1.0mm (au lieu de
                    // 0.5) : pendant l'usinage en cours, les cellules sont à
                    // des Z variés et créaient trop de paliers proches → murs
                    // qui se chevauchent en pics verticaux (crénelure). En
                    // regroupant, les parois sont plus lisses.
                    if (!paliers.isEmpty() && qAbs(z - paliers.last()) < 1.0f) continue;
                    paliers.append(z);
                }
            }
        }
    }

    // Pour chaque palier, déterminer l'outil dominant sur ce palier
    // (= couleur du palier). On parcourt les cellules dont Z est dans
    // [palier - 0.25, palier + 0.25] et on fait un mode des toolT.
    auto paletteForLevel = [&](float zLevel, float &cr, float &cg, float &cb) {
        // Couleur de la paroi = couleur de l'outil qui a usiné à ce niveau.
        // On compte les outils des cellules dont le Z est proche de zLevel
        // ET qui sont réellement usinées (Z sous le brut). Fenêtre élargie
        // (0.6) pour bien capter les cellules de la paroi malgré le lissage.
        const float zTopB = m_stock.zMax;
        std::array<int, 16> count = {};
        for (int k = 0; k < (int)m_hmap.data.size(); k++) {
            if (m_hmap.data[k] >= zTopB - 0.05f) continue;      // ignore brut
            if (qAbs(m_hmap.data[k] - zLevel) < 0.6f) {
                int T = m_hmap.toolMap[k];
                if (T >= 0 && T < (int)count.size()) count[T]++;
            }
        }
        int bestT = 0, bestC = 0;
        for (int t = 1; t < (int)count.size(); t++)   // t=1 : ignore T=0 (brut)
            if (count[t] > bestC) { bestC = count[t]; bestT = t; }
        float a;
        toolFaceColor(bestT, cr, cg, cb, a, false);
    };

    // Extraction Marching Squares — polylignes XY pour chaque transition.
    // Helper local : interp linéaire sur arête.
    auto interp2 = [](float zA, float zB, float a, float b, float zSeuil) -> float {
        float dz = zB - zA;
        if (qAbs(dz) < 1e-6f) return (a + b) * 0.5f;
        float t = (zSeuil - zA) / dz;
        t = qBound(0.f, t, 1.f);
        return a + (b - a) * t;
    };

    // Parcours par paire de paliers (zBas, zHaut)
    for (int p = 0; p < paliers.size() - 1; p++) {
        const float zLow  = paliers[p];
        const float zHigh = paliers[p + 1];
        const float zSeuil = (zLow + zHigh) * 0.5f;

        // Couleur du mur = couleur du palier inférieur (cellule usinée)
        float wr, wg, wb;
        paletteForLevel(zLow, wr, wg, wb);
        // Alpha effectif identique au reste : 97.5%+ → 1.0
        const float wa = (m_stockAlpha >= 0.974f) ? 1.0f : m_stockAlpha;

        for (int i = 0; i < R - 1; i++) {
            for (int j = 0; j < R - 1; j++) {
                float z00 = m_hmap.data[i*R + j];
                float z10 = m_hmap.data[(i+1)*R + j];
                float z11 = m_hmap.data[(i+1)*R + j+1];
                float z01 = m_hmap.data[i*R + j+1];

                int idx = 0;
                if (z00 >= zSeuil) idx |= 1;
                if (z10 >= zSeuil) idx |= 2;
                if (z11 >= zSeuil) idx |= 4;
                if (z01 >= zSeuil) idx |= 8;
                if (idx == 0 || idx == 15) continue;

                float x0 = m_hmap.xMin + i * dx;
                float x1 = x0 + dx;
                float y0 = m_hmap.yMin + j * dy;
                float y1 = y0 + dy;

                float xBas  = interp2(z00, z10, x0, x1, zSeuil);
                float yDr   = interp2(z10, z11, y0, y1, zSeuil);
                float xHaut = interp2(z01, z11, x0, x1, zSeuil);
                float yGa   = interp2(z00, z01, y0, y1, zSeuil);

                // Helper : extruder un segment 2D en quad vertical
                // de zLow à zHigh, avec normale = perpendiculaire 2D
                auto pushWall = [&](float ax, float ay, float bx, float by) {
                    float ex = bx - ax, ey = by - ay;
                    float l = sqrtf(ex*ex + ey*ey);
                    if (l < 1e-6f) return;
                    // Normale = perpendiculaire à droite (cohérent avec
                    // sens Marching Squares : matière à droite du segment)
                    float nx = ey / l, ny = -ex / l;
                    addV(ax,ay,zLow,  nx,ny,0, wr,wg,wb,wa);
                    addV(bx,by,zLow,  nx,ny,0, wr,wg,wb,wa);
                    addV(bx,by,zHigh, nx,ny,0, wr,wg,wb,wa);
                    addV(ax,ay,zLow,  nx,ny,0, wr,wg,wb,wa);
                    addV(bx,by,zHigh, nx,ny,0, wr,wg,wb,wa);
                    addV(ax,ay,zHigh, nx,ny,0, wr,wg,wb,wa);
                };

                switch (idx) {
                case 1:  case 14: pushWall(xBas,y0, x0,yGa); break;
                case 2:  case 13: pushWall(xBas,y0, x1,yDr); break;
                case 3:  case 12: pushWall(x0,yGa,  x1,yDr); break;
                case 4:  case 11: pushWall(x1,yDr,  xHaut,y1); break;
                case 6:  case 9:  pushWall(xBas,y0, xHaut,y1); break;
                case 7:  case 8:  pushWall(x0,yGa,  xHaut,y1); break;
                case 5:
                    pushWall(xBas,y0, x1,yDr);
                    pushWall(x0,yGa,  xHaut,y1);
                    break;
                case 10:
                    pushWall(xBas,y0, x0,yGa);
                    pushWall(x1,yDr,  xHaut,y1);
                    break;
                }
            }
        }
    }

    // ════════════════════════════════════════════════════════
    //  PASS 3 — Murs latéraux du brut (4 bords de la heightmap)
    //
    //  Ces murs remplacent les 4 parois fixes de drawStock(). Pour
    //  chaque cellule du bord (i=0, i=R-1, j=0, j=R-1), on dessine
    //  un quad vertical de zMinBrut à la hauteur réelle de la cellule.
    //  Quand l'outil grignote le bord, la cellule baisse → le mur
    //  s'érode visuellement.
    //
    //  Couleur : vert brut (comme l'ancien drawStock).
    //  Normale : sortante (vers l'extérieur du brut).
    // ════════════════════════════════════════════════════════
    {
        const float zBot = zBasMatiere();
        // Couleur brut (identique à drawStock)
        const float wr = 0.42f, wg = 0.62f, wb = 0.42f;
        const float wa = (m_stockAlpha >= 0.974f) ? 1.0f : m_stockAlpha;

        auto pushBordMur = [&](float ax, float ay, float zA,
                               float bx, float by, float zB,
                               float nx, float ny) {
            // Quad : (ax,ay,zBot)-(bx,by,zBot)-(bx,by,zB)-(ax,ay,zA)
            // Si zA ou zB <= zBot+eps, ne pas dessiner ce mur (rien à montrer)
            if (zA <= zBot + 0.01f && zB <= zBot + 0.01f) return;
            addV(ax,ay,zBot, nx,ny,0, wr,wg,wb,wa);
            addV(bx,by,zBot, nx,ny,0, wr,wg,wb,wa);
            addV(bx,by,zB,   nx,ny,0, wr,wg,wb,wa);
            addV(ax,ay,zBot, nx,ny,0, wr,wg,wb,wa);
            addV(bx,by,zB,   nx,ny,0, wr,wg,wb,wa);
            addV(ax,ay,zA,   nx,ny,0, wr,wg,wb,wa);
        };

        // ── Bord Y- (j=0) : normale (0,-1,0) ──────────────
        for (int i = 0; i < R - 1; i++) {
            float x0 = m_hmap.worldX(i),   x1 = m_hmap.worldX(i+1);
            float y  = m_hmap.worldY(0);
            float zA = m_hmap.data[i*R + 0];
            float zB = m_hmap.data[(i+1)*R + 0];
            pushBordMur(x0,y,zA, x1,y,zB, 0.f,-1.f);
        }
        // ── Bord Y+ (j=R-1) : normale (0,+1,0) ────────────
        for (int i = 0; i < R - 1; i++) {
            float x0 = m_hmap.worldX(i),   x1 = m_hmap.worldX(i+1);
            float y  = m_hmap.worldY(R-1);
            float zA = m_hmap.data[i*R + (R-1)];
            float zB = m_hmap.data[(i+1)*R + (R-1)];
            // Inverser ordre pour normale sortante
            pushBordMur(x1,y,zB, x0,y,zA, 0.f,+1.f);
        }
        // ── Bord X- (i=0) : normale (-1,0,0) ──────────────
        for (int j = 0; j < R - 1; j++) {
            float x  = m_hmap.worldX(0);
            float y0 = m_hmap.worldY(j),   y1 = m_hmap.worldY(j+1);
            float zA = m_hmap.data[0*R + j];
            float zB = m_hmap.data[0*R + (j+1)];
            // Inverser pour normale -X
            pushBordMur(x,y1,zB, x,y0,zA, -1.f,0.f);
        }
        // ── Bord X+ (i=R-1) : normale (+1,0,0) ────────────
        for (int j = 0; j < R - 1; j++) {
            float x  = m_hmap.worldX(R-1);
            float y0 = m_hmap.worldY(j),   y1 = m_hmap.worldY(j+1);
            float zA = m_hmap.data[(R-1)*R + j];
            float zB = m_hmap.data[(R-1)*R + (j+1)];
            pushBordMur(x,y0,zA, x,y1,zB, +1.f,0.f);
        }
    }

    // ── Upload GPU ───────────────────────────────────────────
    if (m_hmapVBO==0) glGenBuffers(1,&m_hmapVBO);
    glBindBuffer(GL_ARRAY_BUFFER,m_hmapVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 (GLsizeiptr)(verts.size()*sizeof(Vtx)),
                 verts.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER,0);

    m_hmapTotalCount = (int)verts.size();
    m_hmapVBODirty   = false;
    m_hmapVBORes     = R;

    // ── Restaurer la heightmap d'origine (non lissée) ────────────
    // Le lissage n'était que pour le mesh visuel ; les calculs
    // incrémentaux suivants (applyToolIncremental, applyTool, etc.)
    // doivent travailler sur les vraies valeurs de profondeur.
    m_hmap.data.swap(origData);
}

// ── Moteur « couches » (01/01/2027) : chaque case est une colonne de
// matière (du fond du brut à la surface, moins ses creux). On dessine le
// dessus et le dessous de chaque morceau, et les côtés là où la case
// voisine n'a pas de matière. Rendu en escalier, mais les creux sous la
// surface (rainure en T, filetage) se voient.
void Sim3DWidget::construireColonnesVBO()
{
    const int R = m_hmap.res;
    struct Vtx { float x,y,z, nx,ny,nz, r,g,b,a; };
    std::vector<Vtx> verts;
    verts.reserve(size_t(R) * 64);   // les dessus plats sont fusionnés par rangée
    const float dx = (m_hmap.xMax - m_hmap.xMin) / (R - 1), dy = (m_hmap.yMax - m_hmap.yMin) / (R - 1);
    const float zTopB = m_stock.zMax, zBot = m_hmap.zBot;
    const float aEff = 1.0f;   // matière toujours opaque (comme le rendu normal)

    // morceaux de matière d'une case : [zBot, top] moins ses creux
    auto morceaux = [&](int i, int j, float *m) -> int {
        if (i < 0 || j < 0 || i >= R || j >= R) return 0;
        const size_t k = size_t(i) * R + j;
        float lo = zBot; int n = 0;
        if (const auto *vv = m_hmap.videsDe(k))
            for (const Heightmap::Vide &v : *vv) {
                if (v.lo > lo + 1e-4f && n < 254) { m[n++] = lo; m[n++] = v.lo; }
                lo = qMax(lo, v.hi);
            }
        const float top = m_hmap.data[k];
        if (top > lo + 1e-4f && n < 256) { m[n++] = lo; m[n++] = top; }
        return n;
    };
    // Mêmes couleurs que le rendu normal (shader) : aluminium, teinté par
    // la couleur de l'outil, et le même éclairage (deux lumières + ambiant).
    auto couleur = [&](int T, bool usine, float f, float &r, float &g, float &b) {
        static const float tint[8][3] = {{0.35f,0.55f,0.90f},{0.40f,0.78f,0.45f},{0.95f,0.60f,0.25f},{0.68f,0.45f,0.88f},
                                         {0.30f,0.78f,0.82f},{0.92f,0.82f,0.30f},{0.88f,0.40f,0.45f},{0.50f,0.68f,0.55f}};
        float br = 0.72f, bg = 0.74f, bb = 0.77f;
        if (usine && T > 0) {
            const float *t = tint[(T - 1) % 8];
            const float k = (aEff < 0.999f) ? 0.85f : 0.55f;
            br += (t[0] - br) * k; bg += (t[1] - bg) * k; bb += (t[2] - bb) * k;
        } else if (!usine) { br *= 0.93f; bg *= 0.93f; bb *= 0.93f; }
        r = br * f; g = bg * f; b = bb * f;
    };
    // éclairage d'une face selon sa normale (comme le shader)
    auto lum = [](float nx, float ny, float nz) -> float {
        const QVector3D L1 = QVector3D(-0.35f, 0.55f, 0.75f).normalized(), L2 = QVector3D(0.60f, -0.30f, 0.40f).normalized();
        const QVector3D n(nx, ny, nz);
        const float dif = 0.72f * qMax(0.f, QVector3D::dotProduct(n, L1)) + 0.25f * qMax(0.f, QVector3D::dotProduct(n, L2));
        const float hemi = 0.5f + 0.5f * std::fabs(nz);
        // lumières fixes (le shader les suit avec la caméra) : plancher pour
        // que les parois ne tombent pas dans le noir
        return qMax(0.62f, 0.16f + (0.30f - 0.16f) * hemi + dif);
    };
    const float lumHaut = lum(0, 0, 1), lumBas = lum(0, 0, -1);
    const float lumCote[4] = {lum(1, 0, 0), lum(-1, 0, 0), lum(0, 1, 0), lum(0, -1, 0)};
    auto quad = [&](const QVector3D &p0, const QVector3D &p1, const QVector3D &p2, const QVector3D &p3,
                    const QVector3D &n, float r, float g, float b) {
        const QVector3D q[6] = {p0, p1, p2, p0, p2, p3};
        for (const QVector3D &p : q) verts.push_back({p.x(), p.y(), p.z(), n.x(), n.y(), n.z(), r, g, b, aEff});
    };
    static const int di4[4] = {1, -1, 0, 0}, dj4[4] = {0, 0, 1, -1};
    // 01/01/2027 : 128 morceaux par case (avant 16 : un filetage de 30 filets
    // ne montrait que les 15 du bas, « zone morte » au-dessus)
    float m[256], mn[256];
    for (int i = 0; i < R; ++i) {
        const float x0 = m_hmap.worldX(i) - dx * 0.5f, x1 = x0 + dx;
        // Dessus de surface : les cases voisines de même hauteur et même
        // couleur forment une seule bande (sinon des millions de triangles
        // sur une grille fine : la carte graphique refusait, pièce vide).
        int runJ0 = -1, runT = 0; float runHi = 0.f, runR = 0.f, runG = 0.f, runB = 0.f; bool runUs = false;
        auto fermer = [&](int jFin) {
            if (runJ0 < 0) return;
            const float ya = m_hmap.worldY(runJ0) - dy * 0.5f, yb = m_hmap.worldY(jFin) + dy * 0.5f;
            quad({x0,ya,runHi}, {x1,ya,runHi}, {x1,yb,runHi}, {x0,yb,runHi}, {0,0,1}, runR, runG, runB);
            runJ0 = -1;
        };
        // Dessous de la pièce (01/01/2027) : bandes de cases posées sur le fond,
        // trouées là où un usinage traverse (avant : dessous plein du brut)
        int runB0 = -1;
        auto fermerDessous = [&](int jFin) {
            if (runB0 < 0) return;
            const float ya = m_hmap.worldY(runB0) - dy * 0.5f, yb = m_hmap.worldY(jFin) + dy * 0.5f;
            float r, g, b; couleur(0, false, lumBas, r, g, b);
            quad({x0,yb,zBot}, {x1,yb,zBot}, {x1,ya,zBot}, {x0,ya,zBot}, {0,0,-1}, r, g, b);
            runB0 = -1;
        };
        for (int j = 0; j < R; ++j) {
            const float y0 = m_hmap.worldY(j) - dy * 0.5f, y1 = y0 + dy;
            const size_t k = size_t(i) * R + j;
            const int T = m_hmap.toolMap.empty() ? 0 : m_hmap.toolMap[k];
            const int n = morceaux(i, j, m);
            if (n == 0) fermer(j - 1);
            if (n > 0 && m[0] <= zBot + 1e-3f) { if (runB0 < 0) runB0 = j; }
            else fermerDessous(j - 1);
            for (int s = 0; s + 1 < n; s += 2) {
                const float lo = m[s], hi = m[s + 1];
                // outil du creux juste au-dessus / au-dessous (couleur)
                int Tv = T;
                if (const auto *vv = m_hmap.videsDe(k))
                    for (const Heightmap::Vide &v : *vv) if (std::fabs(v.lo - hi) < 1e-3f || std::fabs(v.hi - lo) < 1e-3f) Tv = v.T;
                float r, g, b;
                const bool dessusSurface = (s + 2 >= n);
                const bool us = !dessusSurface || hi < zTopB - 0.05f;
                couleur(dessusSurface ? T : Tv, us, lumHaut, r, g, b);
                if (dessusSurface) {
                    if (runJ0 >= 0 && (std::fabs(runHi - hi) > 1e-4f || runT != T || runUs != us)) fermer(j - 1);
                    if (runJ0 < 0) { runJ0 = j; runHi = hi; runT = T; runUs = us; runR = r; runG = g; runB = b; }
                } else {
                    quad({x0,y0,hi}, {x1,y0,hi}, {x1,y1,hi}, {x0,y1,hi}, {0,0,1}, r, g, b);
                }
                if (lo > zBot + 1e-3f) {
                    couleur(Tv, true, lumBas, r, g, b);
                    quad({x0,y1,lo}, {x1,y1,lo}, {x1,y0,lo}, {x0,y0,lo}, {0,0,-1}, r, g, b);
                }
                // côtés : parties de [lo,hi] sans matière chez le voisin
                for (int d = 0; d < 4; ++d) {
                    const int ni = i + di4[d], nj = j + dj4[d];
                    const bool dedans = ni >= 0 && nj >= 0 && ni < R && nj < R;
                    // outil qui a enlevé la matière du voisin (0 = bord de la pièce, brut)
                    const int Tn = (dedans && !m_hmap.toolMap.empty()) ? m_hmap.toolMap[size_t(ni) * R + nj] : 0;
                    const int nn = morceaux(ni, nj, mn);
                    float z = lo;
                    int idx = 0;
                    while (z < hi - 1e-4f) {
                        while (idx + 1 < nn && mn[idx + 1] <= z + 1e-4f) idx += 2;
                        float zFin;
                        if (idx + 1 < nn && mn[idx] <= z + 1e-4f) { z = qMin(hi, mn[idx + 1]); continue; }  // voisin plein
                        zFin = (idx + 1 < nn) ? qMin(hi, mn[idx]) : hi;
                        if (zFin > z + 1e-4f) {
                            // paroi laissée par l'outil du voisin ; côté de la pièce (voisin
                            // hors grille ou jamais usiné) : couleur brut
                            couleur(Tn, Tn > 0, lumCote[d], r, g, b);
                            QVector3D nrm(float(di4[d]), float(dj4[d]), 0.f);
                            if (d == 0)      quad({x1,y0,z}, {x1,y1,z}, {x1,y1,zFin}, {x1,y0,zFin}, nrm, r, g, b);
                            else if (d == 1) quad({x0,y1,z}, {x0,y0,z}, {x0,y0,zFin}, {x0,y1,zFin}, nrm, r, g, b);
                            else if (d == 2) quad({x1,y1,z}, {x0,y1,z}, {x0,y1,zFin}, {x1,y1,zFin}, nrm, r, g, b);
                            else             quad({x0,y0,z}, {x1,y0,z}, {x1,y0,zFin}, {x0,y0,zFin}, nrm, r, g, b);
                        }
                        z = zFin;
                    }
                }
            }
        }
        fermer(R - 1);
        fermerDessous(R - 1);
    }
    if (m_hmapVBO == 0) glGenBuffers(1, &m_hmapVBO);
    glBindBuffer(GL_ARRAY_BUFFER, m_hmapVBO);
    glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(verts.size() * sizeof(Vtx)), verts.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    m_hmapTotalCount = (int)verts.size();
    m_hmapBrutCount  = 0;
    m_hmapVBODirty   = false;
    m_hmapNormalsDirty = false;
    m_hmapVBORes     = R;
    m_hmapVBOOpaque  = m_stockOpaque;
}

// ── drawHeightmapWireframe — contours noirs sur toutes les transitions ──
// Pour chaque frontière entre deux cellules de hauteurs différentes (dz
// significatif), trace un trait noir HORIZONTAL au niveau de la cellule
// la plus haute. Comme le segment est dans un plan horizontal, il ne
// peut jamais "zigzaguer" le long d'une paroi : il fait toujours le
// pourtour des plateaux à chaque palier de hauteur (top du brut, top
// d'une passe, top d'un fond, top des trous, etc.).
//
// Effet visuel : style TNC640 — contour net autour de chaque marche,
// chaque trou, chaque épaulement.
// ── extractIsoContour — Marching Squares 2D ─────────────────────
// Pour chaque carré 2x2 de cellules de la heightmap, calcule où la
// ligne de niveau Z=zSeuil le coupe par interpolation linéaire.
// Retourne un tableau plat de paires de QPointF : pts[2k], pts[2k+1]
// = un segment du contour. Les segments ne sont pas chaînés (on les
// laisse en GL_LINES pour rester simple et rapide).
//
// Note : pas de protection mutex ici — appelée depuis des fonctions
// qui ont déjà pris m_hmapMutex.
QVector<QPointF> Sim3DWidget::extractIsoContour(float zSeuil) const
{
    QVector<QPointF> segs;
    const int R = m_hmap.res;
    if (R < 2 || (int)m_hmap.data.size() < R * R) return segs;

    const float cw = (m_hmap.xMax - m_hmap.xMin) / float(R - 1);
    const float ch = (m_hmap.yMax - m_hmap.yMin) / float(R - 1);

    // Estimation : ~2*R segments par contour (borne large)
    segs.reserve(R * 4);

    // Helper : interpolation linéaire — où se trouve zSeuil entre zA et zB ?
    auto interp = [zSeuil](float zA, float zB, float a, float b) -> float {
        float dz = zB - zA;
        if (qAbs(dz) < 1e-6f) return (a + b) * 0.5f;
        float t = (zSeuil - zA) / dz;
        t = qBound(0.f, t, 1.f);
        return a + (b - a) * t;
    };

    for (int i = 0; i < R - 1; i++) {
        for (int j = 0; j < R - 1; j++) {
            float z00 = m_hmap.data[i*R + j];
            float z10 = m_hmap.data[(i+1)*R + j];
            float z11 = m_hmap.data[(i+1)*R + j+1];
            float z01 = m_hmap.data[i*R + j+1];

            int idx = 0;
            if (z00 >= zSeuil) idx |= 1;
            if (z10 >= zSeuil) idx |= 2;
            if (z11 >= zSeuil) idx |= 4;
            if (z01 >= zSeuil) idx |= 8;
            if (idx == 0 || idx == 15) continue;

            float x0 = m_hmap.xMin + i * cw;
            float x1 = x0 + cw;
            float y0 = m_hmap.yMin + j * ch;
            float y1 = y0 + ch;

            // 4 points d'intersection possibles sur les 4 arêtes
            float xBas  = interp(z00, z10, x0, x1);   // arête y=y0, entre i,j et i+1,j
            float yDr   = interp(z10, z11, y0, y1);   // arête x=x1, entre i+1,j et i+1,j+1
            float xHaut = interp(z01, z11, x0, x1);   // arête y=y1, entre i,j+1 et i+1,j+1
            float yGa   = interp(z00, z01, y0, y1);   // arête x=x0, entre i,j et i,j+1

            // Table Marching Squares : pour chaque cas, segments à émettre
            switch (idx) {
            case 1:  case 14: segs.append({xBas,y0}); segs.append({x0,yGa}); break;
            case 2:  case 13: segs.append({xBas,y0}); segs.append({x1,yDr}); break;
            case 3:  case 12: segs.append({x0,yGa});  segs.append({x1,yDr}); break;
            case 4:  case 11: segs.append({x1,yDr});  segs.append({xHaut,y1}); break;
            case 6:  case 9:  segs.append({xBas,y0}); segs.append({xHaut,y1}); break;
            case 7:  case 8:  segs.append({x0,yGa});  segs.append({xHaut,y1}); break;
            case 5:  // ambiguïté
                segs.append({xBas,y0}); segs.append({x1,yDr});
                segs.append({x0,yGa}); segs.append({xHaut,y1});
                break;
            case 10: // ambiguïté
                segs.append({xBas,y0}); segs.append({x0,yGa});
                segs.append({x1,yDr}); segs.append({xHaut,y1});
                break;
            }
        }
    }
    return segs;
}

// ── drawHeightmapWireframe — contours noirs lisses Marching Squares ──
//
// Au lieu de tracer un trait par frontière entre cellules (escalier),
// on extrait l'iso-contour Marching Squares pour chaque transition
// entre paliers Z. Chaque transition donne DEUX traits :
//   - un en haut, posé sur le palier supérieur (zHaut + 0.05)
//   - un en bas, posé sur le palier inférieur (zBas + 0.05)
// → ressemble au style TNC640 : rebord du haut ET pied de paroi soulignés.
// ── Traits noirs des marches (haut et pied des parois) ───────────
// Vraies lignes (iso-contours Marching Squares) : fines, nettes et
// lisses grâce à l'anti-crénelage MSAA. Calculées seulement quand la
// matière a changé (et au plus toutes les 0,3 s pendant l'animation).
void Sim3DWidget::rebuildEdgeLines()
{
    QMutexLocker lk(&m_hmapMutex);
    m_edgeVerts.clear();
    m_relief3D = false;
    const int R = m_hmap.res;
    m_edgeRes = R;
    if (R < 2 || (int)m_hmap.data.size() < R * R) return;
    const float zMinBrut = m_stock.zMin, zMaxBrut = m_stock.zMax;
    const float histRange = zMaxBrut - zMinBrut;
    if (histRange < 0.1f) return;
    const int histN = 400;
    std::vector<int> hist(histN, 0);
    for (float z : m_hmap.data) {
        int b = int((z - zMinBrut) / histRange * (histN - 1) + 0.5f);
        hist[qBound(0, b, histN - 1)]++;
    }
    const int threshold = qMax(20, R * R / 1000);   // palier : > 0,1 % des cases
    QVector<float> paliers;
    for (int b = 0; b < histN; b++) {
        if (hist[b] < threshold) continue;
        float z = zMinBrut + float(b) / (histN - 1) * histRange;
        if (!paliers.isEmpty() && qAbs(z - paliers.last()) < 0.3f) continue;
        paliers.append(z);
        if (paliers.size() >= 16) break;
    }
    // Relief 3D (portrait, forme libre) : la plupart des cases ne sont sur
    // aucun palier. Les traits d'arêtes (faits pour les poches 2D) y
    // dessinent des gribouillis noirs sur chaque cassure de pente -> rien.
    {
        long surPalier = 0, usine = 0;
        for (float z : m_hmap.data) {
            if (z >= zMaxBrut - 0.02f) continue;          // dessus brut non touché
            ++usine;
            for (float pz : paliers) if (qAbs(z - pz) < 0.08f) { ++surPalier; break; }
        }
        m_relief3D = (usine > R * R / 20) && (surPalier < usine * 0.5);
        if (m_relief3D) return;
    }
    if (paliers.size() < 2) return;
    const float cellMM = (m_hmap.xMax - m_hmap.xMin) / float(R - 1);
    const float probe  = 2.5f * cellMM;
    // Pied de paroi : on se pose 1,5 case côté fond. Plus près, la surface
    // remonte encore vers la paroi (interpolation) et cachait le trait.
    const float inset  = qMax(0.08f, 1.5f * cellMM);
    auto sampleZ = [&](float wx, float wy) -> float {
        int ix = qBound(0, int((wx - m_hmap.xMin) / (m_hmap.xMax - m_hmap.xMin) * (R - 1) + 0.5f), R - 1);
        int iy = qBound(0, int((wy - m_hmap.yMin) / (m_hmap.yMax - m_hmap.yMin) * (R - 1) + 0.5f), R - 1);
        return m_hmap.data[size_t(ix) * R + iy];
    };
    // Même règle que le vertex shader (« parois nettes ») : un sommet à
    // moitié coupé est posé en haut ou en bas et glissé à l'horizontale.
    // Les traits suivent donc EXACTEMENT le bord dessiné (pas de décalage).
    const float cwX = (m_hmap.xMax - m_hmap.xMin) / float(R - 1);
    const float chY = (m_hmap.yMax - m_hmap.yMin) / float(R - 1);
    const float cellLen = 0.5f * (cwX + chY);
    auto Hd = [&](int i, int j) -> float {
        return m_hmap.data[size_t(qBound(0, i, R - 1)) * R + qBound(0, j, R - 1)];
    };
    struct Snap { float x, y, z; };
    auto snap = [&](int i, int j, float upx, float upy) -> Snap {
        const float h = Hd(i, j);
        float hmax = h, hmin = h;
        for (int di = -1; di <= 1; ++di)
            for (int dj = -1; dj <= 1; ++dj) {
                const float v = Hd(i + di, j + dj);
                hmax = qMax(hmax, v); hmin = qMin(hmin, v);
            }
        Snap s{ m_hmap.xMin + i * cwX, m_hmap.yMin + j * chY, h };
        const float span = hmax - hmin;
        if (span > 3.0f * cellLen) {
            const float f = (hmax - h) / span;
            if (f > 0.02f && f < 0.98f) {
                s.x += upx * (f - 0.5f) * cellLen;
                s.y += upy * (f - 0.5f) * cellLen;
                s.z = (f < 0.5f) ? hmax : hmin;
            }
        }
        return s;
    };
    // Point d'iso-contour (sur une arête de la grille) -> point du haut et
    // point du pied tels que dessinés. (sx,sy) = direction vers le bas.
    auto placer = [&](float x, float y, float sx, float sy, float zMid,
                      float &tx, float &ty, float &fx, float &fy) {
        const float gx = (x - m_hmap.xMin) / cwX, gy = (y - m_hmap.yMin) / chY;
        int ia, ja, ib, jb;
        if (qAbs(gx - std::round(gx)) < 1e-3f) { ia = ib = int(std::round(gx)); ja = int(std::floor(gy)); jb = ja + 1; }
        else                                    { ja = jb = int(std::round(gy)); ia = int(std::floor(gx)); ib = ia + 1; }
        const Snap A = snap(ia, ja, -sx, -sy), B = snap(ib, jb, -sx, -sy);
        auto proj = [&](const Snap &s) { return s.x * sx + s.y * sy; };
        tx = x; ty = y; fx = x; fy = y;
        bool hasT = false, hasF = false; float bestT = 0, bestF = 0;
        for (const Snap *s : {&A, &B}) {
            if (s->z >= zMid) {   // en haut : le plus avancé vers le bas = le bord
                if (!hasT || proj(*s) > bestT) { hasT = true; bestT = proj(*s); tx = s->x; ty = s->y; }
            } else {              // en bas : le plus avancé vers le haut = le pied
                if (!hasF || proj(*s) < bestF) { hasF = true; bestF = proj(*s); fx = s->x; fy = s->y; }
            }
        }
    };
    auto push = [&](float x, float y, float z) {
        m_edgeVerts.push_back(x); m_edgeVerts.push_back(y); m_edgeVerts.push_back(z);
    };
    for (int p = 0; p + 1 < paliers.size(); p++) {
        const float zSeuil = (paliers[p] + paliers[p + 1]) * 0.5f;
        const QVector<QPointF> segs = extractIsoContour(zSeuil);
        for (int k = 0; k + 1 < segs.size(); k += 2) {
            const float ax = float(segs[k].x()),   ay = float(segs[k].y());
            const float bx = float(segs[k+1].x()), by = float(segs[k+1].y());
            const float ex = bx - ax, ey = by - ay, l = std::sqrt(ex*ex + ey*ey);
            if (l < 1e-6f) continue;
            const float nx = -ey / l, ny = ex / l;
            const float mx = (ax + bx) * 0.5f, my = (ay + by) * 0.5f;
            const float zP = sampleZ(mx + nx*probe, my + ny*probe);
            const float zM = sampleZ(mx - nx*probe, my - ny*probe);
            const float zH = qMax(zP, zM), zB = qMin(zP, zM);
            if (zH - zB < 0.1f) continue;
            // Vraie paroi seulement : sur une pente lisse (finition boule) la
            // hauteur varie régulièrement, trois fois plus loin elle varie trois
            // fois plus ; sur une marche, presque tout le saut est concentré ici.
            // Sans ce test, la pente se couvrait de traits « fantômes » aux
            // anciennes cotes des couches d'ébauche.
            {
                const float zP3 = sampleZ(mx + nx*probe*3.f, my + ny*probe*3.f);
                const float zM3 = sampleZ(mx - nx*probe*3.f, my - ny*probe*3.f);
                if ((zH - zB) < 0.6f * qAbs(zP3 - zM3)) continue;
            }
            // Si la marche traverse plusieurs paliers, un seul trait par
            // marche : celui de l'iso-contour juste sous le haut
            if (zSeuil < zH - (paliers[p + 1] - paliers[p])) {
                bool dejaTrace = false;
                for (int q = p + 1; q + 1 < paliers.size(); ++q)
                    if ((paliers[q] + paliers[q + 1]) * 0.5f < zH - 0.01f) { dejaTrace = true; break; }
                if (dejaTrace) continue;
            }
            const float sx = (zP < zM) ? nx : -nx, sy = (zP < zM) ? ny : -ny;  // vers le bas
            const float zMid = 0.5f * (zH + zB);
            float tax, tay, fax, fay, tbx, tby, fbx, fby;
            placer(ax, ay, sx, sy, zMid, tax, tay, fax, fay);
            placer(bx, by, sx, sy, zMid, tbx, tby, fbx, fby);
            // Haut de la paroi (rebord), posé sur le dessus
            push(tax, tay, zH + 0.04f); push(tbx, tby, zH + 0.04f);
            // Pied de la paroi, posé sur le fond (légèrement au-dessus,
            // sinon le fond le cache)
            push(fax + sx*inset*0.3f, fay + sy*inset*0.3f, zB + 0.08f);
            push(fbx + sx*inset*0.3f, fby + sy*inset*0.3f, zB + 0.08f);
        }
    }
}

void Sim3DWidget::drawEdgeLines()
{
    // Traits des arêtes : recalculés sur toute la pièce. Pendant la lecture,
    // s'ils ne peuvent pas suivre chaque image (calcul > 6 ms), on ne les
    // montre pas : des traits en retard sur la matière donnaient l'impression
    // d'un enlèvement en avance / en retard, avec des traits qui disparaissent.
    // Ils reviennent dès la pause et en fin de programme.
    static double dureeMs = 0.0;
    glUseProgram(0);   // le shader de la matière ne doit pas rester actif (sinon la fraise est mal placée)
    if (m_edgeDirty) {
        if (!m_playing || dureeMs < 6.0) {
            QElapsedTimer t; t.start();
            rebuildEdgeLines();
            dureeMs = t.nsecsElapsed() / 1e6;
            m_edgeDirty = false;
            m_edgeTimer.restart();
        } else return;
    }
    if (m_edgeVerts.empty()) return;
    glUseProgram(0);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_LINE_SMOOTH);
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glLineWidth(1.3f);
    glBegin(GL_LINES);
    const size_t n = m_edgeVerts.size();
    for (size_t i = 0; i + 2 < n; i += 3)
        glVertex3f(m_edgeVerts[i], m_edgeVerts[i+1], m_edgeVerts[i+2]);
    glEnd();
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}

void Sim3DWidget::drawHeightmapWireframe()
{
    QMutexLocker lk(&m_hmapMutex);
    const int R = m_hmap.res;
    if (R < 2 || (int)m_hmap.data.size() < R * R) return;

    // ── Détection des paliers Z (clusters de hauteur stables) ──
    const float zMinBrut = m_stock.zMin, zMaxBrut = m_stock.zMax;
    const float histRange = zMaxBrut - zMinBrut;
    if (histRange < 0.1f) return;
    const int histN = 200;
    std::vector<int> hist(histN, 0);
    for (float z : m_hmap.data) {
        int b = int((z - zMinBrut) / histRange * (histN - 1) + 0.5f);
        b = qBound(0, b, histN - 1);
        hist[b]++;
    }
    const int totalCells = R * R;
    const int threshold  = totalCells / 100;  // >1% des cellules
    QVector<float> paliers;
    for (int b = 0; b < histN; b++) {
        if (hist[b] >= threshold) {
            float z = zMinBrut + float(b) / (histN - 1) * histRange;
            if (!paliers.isEmpty() && qAbs(z - paliers.last()) < 0.5f) continue;
            paliers.append(z);
        }
    }
    if (paliers.size() < 2) return;  // brut intact

    // ── Tracé de tous les iso-contours ──
    glDisable(GL_LIGHTING);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    // ── glPolygonOffset : traits dessinés "devant" les surfaces ──
    // Sans ça, en mode 100% opaque le trait du fond de poche était
    // mangé par le maillage du fond (z-fighting). Avec un offset
    // négatif, OpenGL pousse les lignes vers la caméra dans le
    // depth buffer → elles passent toujours par-dessus.
    glEnable(GL_POLYGON_OFFSET_LINE);
    // Offset renforcé : en mode 97.5%+ (opaque), le maillage du fond
    // mangeait le trait noir du fond de poche malgré l'offset -1.
    // On pousse plus fort vers la caméra pour que les contours tiennent
    // dans tous les modes (transparent ET opaque).
    glPolygonOffset(-3.0f, -3.0f);
    glColor3f(0.05f, 0.05f, 0.05f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);

    for (int p = 0; p < paliers.size() - 1; p++) {
        const float zBas  = paliers[p];
        const float zHaut = paliers[p + 1];
        const float zSeuil = (zBas + zHaut) * 0.5f;
        QVector<QPointF> segs = extractIsoContour(zSeuil);

        // Trait HAUT — posé sur le palier supérieur (rebord)
        const float zTop = zHaut + 0.05f;
        for (int k = 0; k < segs.size(); k += 2) {
            const QPointF &a = segs[k];
            const QPointF &b = segs[k+1];
            glVertex3f((float)a.x(), (float)a.y(), zTop);
            glVertex3f((float)b.x(), (float)b.y(), zTop);
        }
        // Trait BAS — posé sur le palier inférieur (fond de poche)
        // Décalé horizontalement de 0.06 mm vers l'intérieur de la poche
        // (= côté de la cellule basse) pour ne pas être masqué par la
        // paroi vue de dessus.
        const float zDown   = zBas + 0.05f;
        const float inset   = 0.06f;  // mm
        for (int k = 0; k < segs.size(); k += 2) {
            const QPointF &a = segs[k];
            const QPointF &b = segs[k+1];
            // Direction le long du segment, normale 2D perpendiculaire
            float ex = (float)(b.x() - a.x());
            float ey = (float)(b.y() - a.y());
            float l  = sqrtf(ex*ex + ey*ey);
            if (l < 1e-6f) continue;
            // Normale gauche (perpendiculaire) : (-ey, ex) / l
            // On test à mi-segment dans les 2 sens, on prend celui où
            // Z est PLUS BAS (= intérieur de la poche).
            float mx = (float)(a.x() + b.x()) * 0.5f;
            float my = (float)(a.y() + b.y()) * 0.5f;
            float nx = -ey / l, ny = ex / l;
            // Échantillonner Z dans la heightmap aux 2 points perp
            auto sampleZ = [&](float wx, float wy) -> float {
                float fx = (wx - m_hmap.xMin) / (m_hmap.xMax - m_hmap.xMin) * (R - 1);
                float fy = (wy - m_hmap.yMin) / (m_hmap.yMax - m_hmap.yMin) * (R - 1);
                int ix = qBound(0, int(fx), R - 1);
                int iy = qBound(0, int(fy), R - 1);
                return m_hmap.data[ix*R + iy];
            };
            const float probeDist = qMax(0.5f, inset * 4.f);
            float zPlus  = sampleZ(mx + nx*probeDist, my + ny*probeDist);
            float zMinus = sampleZ(mx - nx*probeDist, my - ny*probeDist);
            // Si zPlus < zMinus → +n est vers la poche, sinon −n
            float sx = (zPlus < zMinus) ? +nx : -nx;
            float sy = (zPlus < zMinus) ? +ny : -ny;
            float ax = (float)a.x() + sx * inset;
            float ay = (float)a.y() + sy * inset;
            float bx = (float)b.x() + sx * inset;
            float by = (float)b.y() + sy * inset;
            glVertex3f(ax, ay, zDown);
            glVertex3f(bx, by, zDown);
        }
    }

    glEnd();
    glDisable(GL_POLYGON_OFFSET_LINE);
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}

void Sim3DWidget::drawHeightmap()
{
    const int R = m_hmap.res;
    if (R < 2 || m_hmap.data.empty()) return;

    // Throttle : pendant la simu, le VBO change à chaque tick (incrémental).
    // On rebuild au max toutes les 50ms pour préserver les FPS, sauf si la
    // structure du VBO a changé (résolution) → rebuild immédiat.
    bool structuralChange = (m_hmapVBORes!=R);
    bool dataChange       = (m_hmapNormalsDirty || m_hmapVBODirty);
    bool throttleOk = !m_playing
                      || !m_vboLastBuild.isValid()
                      || m_vboLastBuild.elapsed() >= kVboMinIntervalMs;
    if (structuralChange || (dataChange && throttleOk)) {
        rebuildHeightmapVBO();
        m_vboLastBuild.start();
    }
    if (!m_hmapVBO || m_hmapTotalCount==0) return;

    // ── Rendu unique : tout suit m_stockAlpha ──
    // Brut, matière et murs ont tous le même alpha = m_stockAlpha.
    // Toute la pièce s'affiche avec une opacité uniforme.
    glDisable(GL_LIGHTING);
    // Note : le slider va de 0% à 97.5% (max 0.975). On considère
    // "opaque" dès que l'alpha atteint 97.5% — pas de blend dans ce cas
    // (évite les artefacts de rendu vus à 100% strict).
    const bool blend = (m_stockAlpha < 0.974f);
    if (blend) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
    } else {
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
    }

    const int stride = 10*sizeof(float);
    glBindBuffer(GL_ARRAY_BUFFER, m_hmapVBO);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, (const void*)(0));
    glNormalPointer(   GL_FLOAT, stride, (const void*)(3*sizeof(float)));
    glColorPointer (4, GL_FLOAT, stride, (const void*)(6*sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, m_hmapTotalCount);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDepthMask(GL_TRUE);

    // Wireframe NON dessiné ici : appelé depuis paintGL après tout
}


// ── drawHeightmapSolid — mode opaque, réutilise le même VBO ──────
void Sim3DWidget::drawHeightmapSolid()
{
    const int R = m_hmap.res;
    if (R < 2 || m_hmap.data.empty()) return;

    // Throttle (cf drawHeightmap)
    bool structuralChange = (m_hmapVBORes!=R || m_hmapVBOOpaque!=m_stockOpaque);
    bool dataChange       = (m_hmapNormalsDirty || m_hmapVBODirty);
    bool throttleOk = !m_playing
                      || !m_vboLastBuild.isValid()
                      || m_vboLastBuild.elapsed() >= kVboMinIntervalMs;
    if (structuralChange || (dataChange && throttleOk)) {
        rebuildHeightmapVBO();
        m_vboLastBuild.start();
    }
    if (!m_hmapVBO || m_hmapTotalCount==0) return;

    glDisable(GL_BLEND); glDepthMask(GL_TRUE); glEnable(GL_DEPTH_TEST);
    // ── Pas d'éclairage : couleurs pures à l'écran ──
    // Identique au mode transparent → cohérence visuelle parfaite
    // entre les deux modes (juste l'alpha qui change).
    glDisable(GL_LIGHTING);

    const int stride = 10*sizeof(float);
    glBindBuffer(GL_ARRAY_BUFFER, m_hmapVBO);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);
    glVertexPointer(3, GL_FLOAT, stride, (const void*)(0));
    glNormalPointer(   GL_FLOAT, stride, (const void*)(3*sizeof(float)));
    glColorPointer (4, GL_FLOAT, stride, (const void*)(6*sizeof(float)));
    glDrawArrays(GL_TRIANGLES, 0, m_hmapTotalCount);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // ── Rebord noir sur le contour de la poche ──
    if (!Heightmap::couches) drawHeightmapWireframe();
}


// Chaque outil a une couleur distincte et saturée.
// T1=vert TNC, T2=brun/marron, T3=bleu, T4=orange, T5=violet...
static void toolFaceColor(int T, float &r, float &g, float &b, float &a, bool opaque)
{
    a = opaque ? 1.0f : 0.75f;
    if(T <= 0){
        // Brut non usiné : gris aluminium
        r=0.55f; g=0.58f; b=0.62f; return;
    }
    static const float pal[][3] = {
        {0.50f, 0.72f, 0.17f},  // T1 vert TNC (#A6CE39 assombri)
        {0.52f, 0.32f, 0.15f},  // T2 marron/brun
        {0.20f, 0.45f, 0.75f},  // T3 bleu acier
        {0.80f, 0.45f, 0.10f},  // T4 orange
        {0.55f, 0.20f, 0.65f},  // T5 violet
        {0.15f, 0.65f, 0.55f},  // T6 cyan vert
        {0.75f, 0.65f, 0.10f},  // T7 jaune doré
        {0.70f, 0.20f, 0.25f},  // T8 rouge brique
    };
    int idx = (T-1) % 8;
    r = pal[idx][0]; g = pal[idx][1]; b = pal[idx][2];
}
static void toolPastelColor(int T, float &r, float &g, float &b)
{
    // Palettes pastel : bleu poudre, vert sauge, rose, lavande,
    // pêche, menthe, lilas, sable — puis on boucle
    static const float pal[][3] = {
        {0.55f, 0.73f, 0.90f},  // T1 bleu poudre
        {0.60f, 0.82f, 0.68f},  // T2 vert sauge
        {0.92f, 0.68f, 0.72f},  // T3 rose poudré
        {0.76f, 0.70f, 0.90f},  // T4 lavande
        {0.95f, 0.78f, 0.58f},  // T5 pêche
        {0.58f, 0.88f, 0.80f},  // T6 menthe
        {0.82f, 0.70f, 0.88f},  // T7 lilas
        {0.88f, 0.82f, 0.65f},  // T8 sable doré
    };
    int idx = (T > 0) ? ((T-1) % 8) : 0;
    r = pal[idx][0]; g = pal[idx][1]; b = pal[idx][2];
}

// ── Display list : compile le parcours exécuté en un seul bloc GL ──
void Sim3DWidget::rebuildDoneList()
{
    if(m_dlDone==0) m_dlDone=glGenLists(1);
    const int done=qMin(m_curMove+1,(int)m_moves.size());
    glNewList(m_dlDone, GL_COMPILE);
    glDisable(GL_LIGHTING);
    for(int mi=0;mi<done;mi++){
        const SimMove &mv=m_moves[mi];
        const QVector<QVector3D>&p=mv.pts;
        if(p.size()<2) continue;
        if(mv.kind==SimMove::Rapid&&!m_showRapids) continue;
        int sl=(mi==m_curMove)?m_curSeg+2:(int)p.size();
        sl=qMin(sl,(int)p.size());
        if(mv.kind==SimMove::Rapid){
            glLineWidth(3.5f); glEnable(GL_LINE_STIPPLE); glLineStipple(1,0xF0F0);
            glColor4f(1.f,.05f,.05f,1.f);  // rouge vif
        } else {
            // ── Toutes les coupes G1 en BLANC, peu importe l'outil ──
            // (les couleurs ébauche/finition seront réactivées plus tard
            //  quand l'unit contournage générera l'offset Clipper2 et
            //  annotera correctement les passes)
            glDisable(GL_LINE_STIPPLE);
            glLineWidth(3.0f); glColor4f(1.f,1.f,1.f,1.f);
        }
        glBegin(GL_LINE_STRIP);
        for(int s=0;s<sl;s++) glVertex3f(p[s].x(),p[s].y(),p[s].z());
        glEnd();
    }
    glDisable(GL_LINE_STIPPLE); glLineWidth(1.f); glEnable(GL_LIGHTING);
    glEndList();
    m_dlDoneUpTo=m_curMove;
    m_dlDirty=false;
}

void Sim3DWidget::drawToolPath()
{
    if(m_moves.isEmpty()) return;
    glDisable(GL_LIGHTING);
    const int tot=(int)m_moves.size();

    // ── Passe 1 : fantôme — tout le programme visible
    const int ghostStart  = 0;
    const int ghostEnd    = tot;
    for(int mi=ghostStart;mi<ghostEnd;mi++){
        const SimMove &mv=m_moves[mi];
        const QVector<QVector3D>&p=mv.pts;
        if(p.size()<2) continue;
        if(mv.kind==SimMove::Rapid&&!m_showRapids) continue;
        if(mv.kind==SimMove::Rapid){
            glLineWidth(2.5f); glEnable(GL_LINE_STIPPLE); glLineStipple(1,0xF0F0);
            glColor4f(1.f,.05f,.05f,.60f);  // rouge vif semi-transparent
        } else {
            // ── Fantôme G1 en blanc semi-transparent (uniforme) ──
            glDisable(GL_LIGHTING);
            glDisable(GL_LINE_STIPPLE); glLineWidth(1.8f);
            glColor4f(1.f,1.f,1.f,.30f);
        }
        glBegin(GL_LINE_STRIP);
        for(const QVector3D &pt:std::as_const(p)) glVertex3f(pt.x(),pt.y(),pt.z());
        glEnd();
    }
    glDisable(GL_LINE_STIPPLE);

    // ── Passe 2 : parcours exécuté via display list ───────────
    if(m_dlDirty || m_dlDoneUpTo!=m_curMove) rebuildDoneList();
    if(m_dlDone) glCallList(m_dlDone);
}
void Sim3DWidget::drawContours()
{
    if(m_ebaucheContour.isEmpty()&&m_finitionContour.isEmpty()) return;
    glDisable(GL_LIGHTING); glDisable(GL_LINE_STIPPLE);
    auto dc=[&](const QVector<QVector3D>&pts){ if(pts.isEmpty()) return;
        glBegin(GL_LINE_STRIP); for(const QVector3D&p:pts){if(p.x()>1e8f){glEnd();glBegin(GL_LINE_STRIP);continue;} glVertex3f(p.x(),p.y(),p.z());} glEnd(); };
    if(!m_ebaucheContour.isEmpty()){glLineWidth(2.4f);glColor4f(.45f,.78f,.55f,1.f);dc(m_ebaucheContour);}
    if(!m_finitionContour.isEmpty()){glLineWidth(2.4f);glColor4f(.88f,.80f,.45f,1.f);dc(m_finitionContour);}
    glLineWidth(1.f); glEnable(GL_LIGHTING);
}
void Sim3DWidget::drawTool()
{
    if (m_moves.isEmpty() && m_liveToolT <= 0 && !m_liveClock.isValid()) return;
    const int toolT = outilAffiche();
    ToolInfo ti=resolveToolInfo(toolT);

    // ── Couleur outil 3D : gris uniforme, peu importe l'outil ──
    // Volonté UI : tous les outils s'affichent identiques (corps gris).
    // Seule la matière retirée change de couleur selon l'outil
    // (cf toolFaceColor dans getColor du heightmap).
    // Rouge : la fraise enlève de la matière (ou rapide en collision)
    // Vert  : la fraise est dans le vide
    // À l'arrêt (pause / fin de programme) : on teste la position réelle,
    // sinon l'état de la dernière image restait affiché (fraise rouge à Z50)
    const bool touching = m_playing
        ? (m_rapidCollisionShown ||
           (m_lastCutClock.isValid() && m_lastCutClock.elapsed() < 150))
        : toolBelowSurface(m_toolPos, toolT);
    const float pr = touching ? 0.90f : 0.25f;
    const float pg = touching ? 0.22f : 0.72f;
    const float pb = touching ? 0.20f : 0.32f;

    glPushMatrix(); glTranslatef(m_toolPos.x(),m_toolPos.y(),m_toolPos.z());
    glEnable(GL_LIGHTING);
    GLfloat sp[]={.9f,.9f,.9f,1.f};
    glMaterialfv(GL_FRONT,GL_SPECULAR,sp);
    glMaterialf(GL_FRONT,GL_SHININESS,55.f);

    // Géométrie selon type d'outil (depuis ToolDatabase via resolveToolInfo)
    // ToolInfo.r2 : 0=fraise plate, >0=bull-nose, ≈r=ball-nose, -1=foret
    const float r   = ti.r;
    const float len = ti.len;
    const float r2  = ti.r2;
    // Partie coupante jusqu'à LCUTS, puis col (rayon d'épaulement) jusqu'à Lu
    const float lc  = (ti.lCoupe > 0.1f && ti.lCoupe < len) ? ti.lCoupe : len;

    glColor4f(pr,pg,pb,.90f);

    if (!ti.prof.isEmpty()) {
        // ── Forme réelle (STL) : surface de révolution du profil, jusqu'à len ──
        const int Nc = 40;
        const QVector<QPointF> &pf = ti.prof;
        if (pf.first().y() > 0.005) { glColor4f(pr*.85f,pg*.85f,pb*.85f,.95f); drawDisk(float(pf.first().y())); glColor4f(pr,pg,pb,.90f); }
        for (int k = 1; k < pf.size(); ++k) {
            const float h0 = float(pf[k-1].x()), r0 = float(pf[k-1].y());
            float h1 = float(pf[k].x()), r1 = float(pf[k].y());
            if (h0 >= len) break;
            if (h1 > len) { r1 = r0 + (r1 - r0) * (len - h0) / qMax(1e-6f, h1 - h0); h1 = len; }
            const float dh = h1 - h0, dr = r1 - r0, nl = qMax(1e-6f, sqrtf(dh*dh + dr*dr));
            glBegin(GL_TRIANGLE_STRIP);
            for (int i = 0; i <= Nc; ++i) {
                const float a = float(i) / Nc * 2.f * float(M_PI), ca = cosf(a), sa = sinf(a);
                glNormal3f(dh/nl*ca, dh/nl*sa, -dr/nl);
                glVertex3f(r0*ca, r0*sa, h0);
                glVertex3f(r1*ca, r1*sa, h1);
            }
            glEnd();
        }
    } else if(r2 < -0.5f){
        // ── Pointe conique (foret 118°, fraise à chanfreiner 90°...) ──
        //    rayon ti.tipR à Z=0, rayon r à Z=coneH, puis cylindre
        const float tipR  = qMin(ti.tipR, r);
        const float coneH = (r - tipR) / qMax(0.05f, ti.coneTan);
        const int Nc=32;
        float nl=sqrtf(coneH*coneH+(r-tipR)*(r-tipR)); if(nl<1e-6f) nl=1.f;
        glBegin(GL_TRIANGLE_STRIP);
        for(int i=0;i<=Nc;i++){
            float a=float(i)/Nc*2.f*float(M_PI);
            float ca=cosf(a),sa=sinf(a);
            glNormal3f(coneH/nl*ca,coneH/nl*sa,-(r-tipR)/nl);
            glVertex3f(tipR*ca,tipR*sa,0.f);
            glVertex3f(r*ca,r*sa,coneH);
        }
        glEnd();
        if (tipR > 0.01f) { glColor4f(pr*.85f,pg*.85f,pb*.85f,.95f); drawDisk(tipR); glColor4f(pr,pg,pb,.90f); }
        // Cylindre de Z=coneH à Z=lc
        if(lc > coneH){
            glPushMatrix(); glTranslatef(0,0,coneH);
            drawCylinder(r, lc - coneH);
            glPopMatrix();
        }
        // Disk de fermeture au sommet
        glPushMatrix(); glTranslatef(0,0,lc);
        glColor4f(pr*.85f,pg*.85f,pb*.85f,.95f); drawDisk(r);
        glPopMatrix();
    } else if(r2 >= r * 0.85f){
        // ── Ball-nose : hémisphère (tip Z=0) + cylindre (Z=r2 → Z=len) ──
        // La POINTE de la bille est à Z=0 (point de contact pièce).
        // Le centre de la bille est à Z=r2.
        // L'équateur est à Z=r2 (transition bille→cylindre).
        const int Ns=20, Nc2=32;
        // Cylindre de Z=r2 à Z=len
        if(lc > r2){
            glPushMatrix(); glTranslatef(0,0,r2);
            drawCylinder(r, lc - r2);
            glPopMatrix();
        }
        // Disque de fermeture au sommet (Z=lc)
        glPushMatrix(); glTranslatef(0,0,lc);
        glColor4f(pr*.80f,pg*.80f,pb*.80f,.95f); drawDisk(r);
        glPopMatrix();
        glColor4f(pr,pg,pb,.90f);
        // Hémisphère : de phi=0 (tip Z=0) à phi=pi/2 (équateur Z=r2)
        // Centre à (0,0,r2), rayon=r2
        // Vertex : (r2*sin(phi)*cos(th), r2*sin(phi)*sin(th), r2 - r2*cos(phi))
        //   phi=0   → (0,0,0)   = tip ✓
        //   phi=pi/2 → (r2*cos,r2*sin, r2) = équateur ✓
        glBegin(GL_TRIANGLE_STRIP);
        for(int j=0;j<Ns;j++){
            float phi0 = float(j)  /Ns * float(M_PI/2.0);
            float phi1 = float(j+1)/Ns * float(M_PI/2.0);
            float s0=sinf(phi0), c0=cosf(phi0);
            float s1=sinf(phi1), c1=cosf(phi1);
            for(int i=0;i<=Nc2;i++){
                float th=float(i)/Nc2*2.f*float(M_PI);
                float ct=cosf(th),st=sinf(th);
                // Normale pointe vers l'extérieur de la sphère
                glNormal3f(s0*ct, s0*st, -c0);
                glVertex3f(r2*s0*ct, r2*s0*st, r2*(1.f-c0));
                glNormal3f(s1*ct, s1*st, -c1);
                glVertex3f(r2*s1*ct, r2*s1*st, r2*(1.f-c1));
            }
        }
        glEnd();
    } else if(r2 > 0.01f){
        // ── Torique (rayon de bec R2) : fond plat de rayon r-r2, quart de
        //    tore jusqu'à (r, Z=r2), puis cylindre jusqu'à lc ──
        const float rc = r - r2;                 // rayon du centre du tore
        const int Ns=12, Nc2=40;
        glColor4f(pr*.85f,pg*.85f,pb*.85f,.95f); if(rc > 0.01f) drawDisk(rc);
        glColor4f(pr,pg,pb,.90f);
        glBegin(GL_TRIANGLE_STRIP);
        for(int j=0;j<Ns;j++){
            float a0=float(j)/Ns*float(M_PI/2.0), a1=float(j+1)/Ns*float(M_PI/2.0);
            for(int i=0;i<=Nc2;i++){
                float th=float(i)/Nc2*2.f*float(M_PI), ct=cosf(th), st=sinf(th);
                float s0=sinf(a0), c0=cosf(a0), s1=sinf(a1), c1=cosf(a1);
                glNormal3f(s0*ct, s0*st, -c0);
                glVertex3f((rc+r2*s0)*ct, (rc+r2*s0)*st, r2*(1.f-c0));
                glNormal3f(s1*ct, s1*st, -c1);
                glVertex3f((rc+r2*s1)*ct, (rc+r2*s1)*st, r2*(1.f-c1));
            }
        }
        glEnd();
        if(lc > r2){
            glPushMatrix(); glTranslatef(0,0,r2);
            drawCylinder(r, lc - r2);
            glPopMatrix();
        }
        glPushMatrix(); glTranslatef(0,0,lc);
        glColor4f(pr*.80f,pg*.80f,pb*.80f,.95f); drawDisk(r);
        glPopMatrix();
    } else {
        // ── Fraise plate : cylindre de Z=0 à Z=lc, faces à Z=0 et Z=lc ──
        drawCylinder(r, lc);
        // Face de coupe (bas, Z=0)
        glColor4f(pr*.85f,pg*.85f,pb*.85f,.95f); drawDisk(r);
        // Fermeture sommet (Z=lc)
        glPushMatrix(); glTranslatef(0,0,lc);
        glColor4f(pr*.80f,pg*.80f,pb*.80f,.95f); drawDisk(r);
        glPopMatrix();
    }
    // ── Col entre LCUTS et Lu (rayon d'épaulement, sinon rayon outil) ──
    if(lc < len - 0.05f){
        const float rn = ti.rCol > 0.01f ? ti.rCol : r;
        glColor4f(pr*.75f,pg*.75f,pb*.75f,.90f);
        glPushMatrix(); glTranslatef(0,0,lc);
        drawCylinder(rn, len - lc);
        glTranslatef(0,0,len - lc); drawDisk(rn);
        glPopMatrix();
    }

    // Anneau de contact (cercle au niveau Z=0 — contact avec la pièce)
    glDisable(GL_LIGHTING);
    float ar=pr*.7f+.15f, ag=pg*.7f+.15f, ab=pb*.7f+.15f;
    glColor4f(ar,ag,ab,1.f); glLineWidth(1.8f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<48;i++){
        float a=float(i)/48*2.f*float(M_PI);
        glVertex3f(r*cosf(a),r*sinf(a),0.f);
    }
    glEnd();
    glLineWidth(1.f); glEnable(GL_LIGHTING);
    // Machine dessinée : queue de la fraise jusqu'au nez de broche (sortie sous pince)
    if (ti.sortie > len + 0.1f) {
        glColor4f(0.72f, 0.74f, 0.77f, 1.f);
        glPushMatrix(); glTranslatef(0, 0, len);
        drawCylinder(ti.rQueue, ti.sortie - len);
        glPopMatrix();
    }
    // Écrou de pince entre le nez de broche et le corps de broche (machine.json « ecrouH »)
    if (MachineModel::i().pret()) {
        const float s = qMax(ti.sortie, len);
        glColor4f(0.25f, 0.26f, 0.28f, 1.f);
        glPushMatrix(); glTranslatef(0, 0, s);
        drawCylinder(17.f, MachineModel::i().ecrouH);
        glPopMatrix();
    }
    // Vue « en direct » (page Manuel, Exécution) : nez de broche au-dessus de
    // l'outil, sinon une petite fraise est invisible quand on voit toute la table
    if (m_liveClock.isValid() && !MachineModel::i().pret()) {
        const float rb = qMax(18.f, 3.f * r);
        glColor4f(0.62f, 0.66f, 0.70f, 1.f);
        glPushMatrix(); glTranslatef(0, 0, len);
        drawCylinder(qMax(r * 1.6f, 5.f), 12.f);                 // pince
        glTranslatef(0, 0, 12.f);
        glColor4f(0.45f, 0.49f, 0.54f, 1.f);
        drawCylinder(rb, 90.f);                                  // broche
        glTranslatef(0, 0, 90.f);
        glColor4f(0.38f, 0.42f, 0.46f, 1.f); drawDisk(rb);
        glPopMatrix();
        // Repère vertical jusqu'à la table : on voit où tombe l'outil en XY
        glDisable(GL_LIGHTING);
        glEnable(GL_LINE_STIPPLE); glLineStipple(2, 0xAAAA);
        glColor4f(0.95f, 0.60f, 0.18f, 0.9f); glLineWidth(1.4f);
        const float zTable = (m_stock.valid ? zBasMatiere() : 0.f) - m_toolPos.z();
        glBegin(GL_LINES); glVertex3f(0, 0, 0); glVertex3f(0, 0, zTable); glEnd();
        glDisable(GL_LINE_STIPPLE); glLineWidth(1.f); glEnable(GL_LIGHTING);
    }
    glPopMatrix();
}
void Sim3DWidget::drawCylinder(float r,float len)
{
    const int N=24; glBegin(GL_TRIANGLE_STRIP);
    for(int i=0;i<=N;i++){float a=float(i)/N*2.f*float(M_PI),ca=cosf(a),sa=sinf(a);
        glNormal3f(ca,sa,0.f);glVertex3f(r*ca,r*sa,0.f);glVertex3f(r*ca,r*sa,len);}
    glEnd(); glNormal3f(0,0,1); glBegin(GL_TRIANGLE_FAN); glVertex3f(0,0,len);
    for(int i=0;i<=N;i++){float a=float(i)/N*2.f*float(M_PI);glVertex3f(r*cosf(a),r*sinf(a),len);} glEnd();
}
void Sim3DWidget::drawDisk(float r)
{
    const int N=24; glNormal3f(0,0,-1); glBegin(GL_TRIANGLE_FAN); glVertex3f(0,0,0);
    for(int i=0;i<=N;i++){float a=float(i)/N*2.f*float(M_PI);glVertex3f(r*cosf(a),r*sinf(a),0.f);} glEnd();
}
QVector3D Sim3DWidget::colorForZ(float z,float zMin,float zMax)
{
    // Gradient pastel doux : surface (blanc bleuté) → profondeur (bleu-vert pastel)
    // Complète la couleur de l'outil qui est mixée à 65%
    float t=qAbs(zMax-zMin)<0.001f?0.f:qBound(0.f,(zMax-z)/(zMax-zMin),1.f);
    float r = .92f*(1-t)*(1-t) + 2*.70f*t*(1-t) + .50f*t*t;
    float g = .95f*(1-t)*(1-t) + 2*.80f*t*(1-t) + .65f*t*t;
    float b = .98f*(1-t)*(1-t) + 2*.88f*t*(1-t) + .78f*t*t;
    return {r, g, b};
}
ToolInfo Sim3DWidget::resolveToolInfo(int T) const
{
    ToolInfo ti; ti.T=T;
    ti.r = float(m_rDefault); ti.len = ti.r * 10.f; ti.r2 = 0.f;
    const ToolData *td = ToolDatabase::instance().toolByT(T);
    if(td){
        if(td->Routil  > 0.01) ti.r   = float(td->Routil);
        if(td->Lu > 0.1) ti.len = float(td->Lu);
        else ti.len = ti.r * 10.f;
        // Tableau outil : sortie sous pince (sinon longueur utile, sinon
        // longueur totale) et rayon de queue -> la fraise va jusqu'au nez de broche
        ti.sortie = td->LsousPince > 0.1 ? float(td->LsousPince)
                  : td->Ltotale > 0.1   ? float(td->Ltotale) * 0.7f
                  : td->Long > 0.1      ? float(td->Long) * 0.7f
                                        : ti.len;
        ti.sortie = qMax(ti.sortie, ti.len);
        ti.rQueue = td->rayonQueue > 0.01 ? float(td->rayonQueue) : ti.r;
        ti.lCoupe = (td->Lcoupe > 0.1 && td->Lcoupe < ti.len) ? float(td->Lcoupe) : 0.f;
        ti.rCol   = td->REpaulement > 0.01 ? float(td->REpaulement) : 0.f;
        if (td->profil.size() >= 2) {          // forme réelle (STL) : elle prime sur le type
            ti.prof = td->profil;
            float rMax = 0.f; for (const QPointF &q : ti.prof) rMax = qMax(rMax, float(q.y()));
            float hQ = float(ti.prof.last().x());
            for (const QPointF &q : ti.prof) if (q.y() >= rMax - 1e-3) { hQ = float(q.x()); break; }
            ti.r = rMax; ti.r2 = -2.f; ti.tipR = float(ti.prof.first().y());
            ti.len = qMax(hQ, 0.1f); ti.lCoupe = 0.f; ti.rCol = 0.f; ti.rQueue = rMax;
            ti.sortie = qMax(ti.sortie, ti.len);
            return ti;
        }
        // ── Fraise à fileter (24/12/2026) : un filet ou plusieurs, dents en V
        //    (angle de la dent, pas) sur un col fin. Profil de révolution :
        //    (hauteur au-dessus de la pointe, rayon).
        if (td->toolType == ToolData::FraiseFileter && ti.r > 0.05f) {
            const int   n   = qMax(1, td->nbFilets);
            const float ang = (td->AnglePointe > 10.0 && td->AnglePointe < 170.0) ? float(td->AnglePointe) : 60.f;
            const float t2  = std::tan(ang * 0.5f * float(M_PI) / 180.f);
            float pas = (n > 1 && td->pitch > 0.01) ? float(td->pitch) : 0.f;
            // hauteur de la dent : d'après le pas (multi-filets), sinon d'après la
            // longueur de coupe (largeur de la dent d'une fraise à un filet)
            float hd  = pas > 0 ? 0.6134f * pas
                      : (td->Lcoupe > 0.1 ? float(td->Lcoupe) * 0.5f / qMax(0.05f, t2) : qMax(0.3f, ti.r * 0.35f));
            hd = qMin(hd, ti.r * 0.6f);
            const float w = 2.f * hd * t2;                                     // largeur de la dent à sa base
            if (pas < w) pas = w;
            const float rr = ti.r - hd;                                        // fond des dents
            const float rCou = ti.rCol > 0.01f ? qMin(ti.rCol, rr) : rr * 0.85f;
            QVector<QPointF> pf;
            pf << QPointF(0, rr);
            for (int k = 0; k < n; ++k) {
                const float b = k * pas;
                pf << QPointF(b + w * 0.5f, ti.r) << QPointF(b + w, rr);
                if (pas > w + 1e-3f && k < n - 1) pf << QPointF(b + pas, rr);
            }
            const float haut = (n - 1) * pas + w;
            pf << QPointF(haut, rCou);
            ti.len = qMax(ti.len, haut + 2.f);
            pf << QPointF(ti.len, rCou);
            ti.prof = pf;
            ti.r2 = -2.f; ti.tipR = rr; ti.lCoupe = 0.f; ti.rCol = 0.f;
            ti.sortie = qMax(ti.sortie, ti.len);
            return ti;
        }
        // ── Géométrie de la pointe depuis toolType + Routil2 ──────────
        // Convention Routil2 dans le tableau outil EazyNC :
        //   Routil2 = 0            → fraise plane (fond plat)
        //   0 < Routil2 < Routil   → bull-nose (rayon de bec)
        //   Routil2 >= Routil      → ball-nose (Routil2 = rayon ou diamètre bille)
        //                        l'utilisateur peut entrer le diamètre outil
        //                        → on clamp à r (bille = demi-sphère complète)
        switch(td->toolType){
        case ToolData::Foret:
            ti.r2 = -1.f;                           // foret : cône 118°
            break;
        case ToolData::Conique: {                   // fraise à chanfreiner / pointe
            ti.r2 = -1.f;
            const double ang = (td->AnglePointe > 1.0 && td->AnglePointe < 179.0)
                                   ? td->AnglePointe : 90.0;
            ti.coneTan = float(std::tan(ang * 0.5 * M_PI / 180.0));
            ti.tipR    = float(qBound(0.0, td->rayonPointe, td->Routil));
            break;
        }
        case ToolData::Boule:
            ti.r2 = ti.r;                           // ball-nose : bille complète
            break;
        default:{
            float dr2 = float(td->Routil2);
            if(dr2 >= ti.r * 0.85f)
                ti.r2 = ti.r;                       // ball-nose (Routil2 ≥ r → bille complète)
            else if(dr2 > 0.01f)
                ti.r2 = dr2;                        // bull-nose (rayon de bec)
            else
                ti.r2 = 0.f;                        // fraise plane
            break;
        }
        }
    }
    return ti;
}

// ═══════════════════════════════════════════════════════════════
//  Souris
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton && m_alertRect.isValid() && m_alertRect.contains(e->pos())) {
        montrerCompteRenduAlertes();          // clic sur l'encadré « ALERTE MACHINE »
        return;
    }
    if(m_measureMode&&e->button()==Qt::LeftButton){
        QVector3D pt=pickSurface(e->pos());
        if(pt.isNull()){m_lastMouse=e->pos();return;}
        if(m_measurePts.size()>=2) m_measurePts.clear();
        m_measurePts.append(pt); emit measureResult(formatMeasure()); detectFace(pt); update(); return;
    }
    m_lastMouse=e->pos();
    if(e->button()==Qt::LeftButton)  m_orbiting=true;
    if(e->button()==Qt::RightButton) m_panning=true;
    // Pendant qu'on tourne la vue : la simu se met en pause pour laisser
    // toute la puissance à l'affichage, et repart au relâchement.
    if((m_orbiting||m_panning) && m_playing && m_animTimer->isActive()){
        m_animTimer->stop();
        m_mousePaused = true;
    }
}
void Sim3DWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (m_measureMode && !m_orbiting && !m_panning) updateHover(e->pos());
    QPoint d=e->pos()-m_lastMouse; m_lastMouse=e->pos();
    if(m_orbiting){m_azimuth-=d.x()*.5f;m_elevation+=d.y()*.5f;m_elevation=qBound(-89.f,m_elevation,89.f);update();}
    if(m_panning){
        float az=qDegreesToRadians(m_azimuth),el=qDegreesToRadians(m_elevation);
        QVector3D right(-sinf(az),cosf(az),0.f),up(-sinf(el)*cosf(az),-sinf(el)*sinf(az),cosf(el));
        float sc=m_dist/qMax(height(),1)*2.f;
        m_pivot-=right*(d.x()*sc); m_pivot+=up*(d.y()*sc); update();
    }
}
void Sim3DWidget::mouseReleaseEvent(QMouseEvent*)
{
    m_orbiting=false; m_panning=false;
    if(m_mousePaused){
        m_mousePaused=false;
        if(m_playing) m_animTimer->start();   // la simu reprend où elle était
    }
    update();                                  // repasse en pleine résolution
}
void Sim3DWidget::mouseDoubleClickEvent(QMouseEvent*){fitAll();}
void Sim3DWidget::wheelEvent(QWheelEvent *e)
{m_dist=qMax(minZoomDist(),m_dist*(e->angleDelta().y()>0?.85f:1.15f));rebuildProjection();update();}

// ═══════════════════════════════════════════════════════════════
//  Tessellation arcs
// ═══════════════════════════════════════════════════════════════
bool Sim3DWidget::parseParam(const QString &code,QChar name,double &out)
{
    // Supprimer les commentaires ( ... ) avant de chercher le paramètre
    QString stripped = code;
    { int s=stripped.indexOf('(');
        while(s>=0){ int e=stripped.indexOf(')',s);
            if(e<0) { stripped=stripped.left(s); break; }
            stripped.remove(s,e-s+1); s=stripped.indexOf('('); } }
    QString up = stripped.toUpper();
    QChar un = name.toUpper();
    int idx = -1;
    for (int i = 0; i < up.size(); i++) if (up[i] == un) { idx = i; break; }
    if (idx < 0) return false;
    int j = idx + 1;
    while (j < up.size() && up[j] == ' ') ++j;
    int st = j;
    if (j < up.size() && (up[j] == '-' || up[j] == '+')) ++j;
    while (j < up.size() && (up[j].isDigit() || up[j] == '.')) ++j;
    if (j == st + (st < up.size() && (up[st] == '-' || up[st] == '+') ? 1 : 0)) return false;
    if (st >= stripped.size() || j > stripped.size() || j < st) return false;
    bool ok; out = stripped.mid(st, j - st).toDouble(&ok); return ok;
}
QVector<QVector3D> Sim3DWidget::tessArc(QVector3D from,QVector3D to,double cx,double cy,bool cw,int steps)
{
    QVector<QVector3D> pts; pts.reserve(steps+1);
    double r=sqrt(pow(from.x()-cx,2)+pow(from.y()-cy,2));
    double a0=atan2(from.y()-cy,from.x()-cx),a1=atan2(to.y()-cy,to.x()-cx);
    if(cw){if(a1>=a0)a1-=2*M_PI;}else{if(a1<=a0)a1+=2*M_PI;}
    double span=a1-a0; pts.append(from);
    for(int i=1;i<steps;i++){double t=double(i)/steps,a=a0+span*t;float z=from.z()+(to.z()-from.z())*float(t);
        pts.append(QVector3D(float(cx+r*cos(a)),float(cy+r*sin(a)),z));}
    pts.append(to); return pts;
}
QVector<QVector3D> Sim3DWidget::tessArcR(QVector3D from,QVector3D to,double R,bool cw,int steps)
{
    double dx=to.x()-from.x(),dy=to.y()-from.y(),d2=dx*dx+dy*dy;
    if(d2<1e-12) return {from,to};
    double r=qAbs(R),h=sqrt(qMax(0.0,r*r-d2/4.0));
    bool longArc=(R<0); double mx=(from.x()+to.x())/2,my=(from.y()+to.y())/2;
    double nx2=-dy/sqrt(d2),ny2=dx/sqrt(d2),cx,cy;
    bool flip=(cw!=longArc); if(flip){cx=mx-h*nx2;cy=my-h*ny2;}else{cx=mx+h*nx2;cy=my+h*ny2;}
    return tessArc(from,to,cx,cy,cw,steps);
}
// ── tessArcPlane — G17/G18/G19 ────────────────────────────────
QVector<QVector3D> Sim3DWidget::tessArcPlane(QVector3D from,QVector3D to,
                                             double ci,double cj,double ck,
                                             bool cw,int plane,int steps)
{
    QVector<QVector3D> pts; pts.reserve(steps+1);
    if(plane==17) return tessArc(from,to,from.x()+ci,from.y()+cj,cw,steps);
    if(plane==18){  // ZX : axes=X,Z
        double cx3=from.x()+ci,cz3=from.z()+ck;
        double r=sqrt(pow(from.x()-cx3,2)+pow(from.z()-cz3,2));
        double a0=atan2(from.z()-cz3,from.x()-cx3),a1=atan2(to.z()-cz3,to.x()-cx3);
        bool aCW=!cw; if(aCW){if(a1>=a0)a1-=2*M_PI;}else{if(a1<=a0)a1+=2*M_PI;}
        double span=a1-a0; pts.append(from);
        for(int i=1;i<steps;i++){double t=double(i)/steps,a=a0+span*t;float y=from.y()+(to.y()-from.y())*float(t);
            pts.append(QVector3D(float(cx3+r*cos(a)),y,float(cz3+r*sin(a))));}
        pts.append(to); return pts;
    }
    if(plane==19){  // YZ : axes=Y,Z
        double cy3=from.y()+cj,cz3=from.z()+ck;
        double r=sqrt(pow(from.y()-cy3,2)+pow(from.z()-cz3,2));
        double a0=atan2(from.z()-cz3,from.y()-cy3),a1=atan2(to.z()-cz3,to.y()-cy3);
        bool aCW=!cw; if(aCW){if(a1>=a0)a1-=2*M_PI;}else{if(a1<=a0)a1+=2*M_PI;}
        double span=a1-a0; pts.append(from);
        for(int i=1;i<steps;i++){double t=double(i)/steps,a=a0+span*t;float x=from.x()+(to.x()-from.x())*float(t);
            pts.append(QVector3D(x,float(cy3+r*cos(a)),float(cz3+r*sin(a))));}
        pts.append(to); return pts;
    }
    return {from,to};
}

// ═══════════════════════════════════════════════════════════════
//  buildMoves — via GCodeParserFreeCADCompatible
// ═══════════════════════════════════════════════════════════════
static QVector3D perpLeft2D(const QVector3D &f,const QVector3D &t)
{
    float dx=t.x()-f.x(),dy=t.y()-f.y(),l=sqrtf(dx*dx+dy*dy);
    if(l<1e-6f) return {0,0,0}; return {-dy/l,dx/l,0.f};
}
static QVector<QVector3D> applyRadiusComp(const QVector<QVector3D>&pts,float r,bool left)
{
    if(pts.size()<2||r<0.01f) return pts;
    QVector<QVector3D> out; out.reserve(pts.size());
    for(int i=0;i<pts.size();i++){
        QVector3D off{0,0,0};int cnt=0;
        if(i>0){auto p=perpLeft2D(pts[i-1],pts[i]);if(!left)p=-p;off+=p;cnt++;}
        if(i<pts.size()-1){auto p=perpLeft2D(pts[i],pts[i+1]);if(!left)p=-p;off+=p;cnt++;}
        if(cnt>0){off/=float(cnt);float l=sqrtf(off.x()*off.x()+off.y()*off.y());if(l>0.01f)off=off/l;}
        out.append(pts[i]+off*r);
    }
    return out;
}
// Lecture du G-code en trajets : sans état, peut tourner dans un autre fil
Sim3DWidget::Parcours Sim3DWidget::calculerParcours(const QVector<GCodeLine> &lines,double rDefault)
{
    Parcours p;
    GCodeParserFreeCADCompatible parser;
    parser.parse(lines,rDefault);
    const auto &parsed=parser.moves();

    for(int li=0;li<parsed.size();++li){
        const GCodeParserFreeCADCompatible::ParsedMove &pm=parsed[li];
        // Pour li=0 : utiliser la position après les G0 initiaux skippés
        // (pas (0,0,0) qui cause la diagonale parasite en simulation)
        double x0=(li>0)?parsed[li-1].x:parser.initialX();
        double y0=(li>0)?parsed[li-1].y:parser.initialY();
        double z0=(li>0)?parsed[li-1].z:parser.initialZ();
        bool isArc=(pm.kind==GCodeParserFreeCADCompatible::ParsedMove::ArcCW||
                      pm.kind==GCodeParserFreeCADCompatible::ParsedMove::ArcCCW);
        bool isCW =(pm.kind==GCodeParserFreeCADCompatible::ParsedMove::ArcCW);
        QVector3D ptF{(float)x0,(float)y0,(float)z0};
        QVector3D ptT{(float)pm.x,(float)pm.y,(float)pm.z};

        SimMove mv;
        mv.kind=(pm.kind==GCodeParserFreeCADCompatible::ParsedMove::Rapid)?SimMove::Rapid:SimMove::Cut;
        mv.zMid=float((z0+pm.z)/2.0); mv.toolT=pm.toolT; mv.lineIdx=pm.lineIdx; mv.passColor=pm.passColor;
        mv.feed=(mv.kind==SimMove::Rapid)?0.f:float(pm.f);

        if(isArc){
            mv.kind=SimMove::Cut;
            // Nombre de pas selon la LONGUEUR de l'arc (corde ≤ 0,25 mm).
            // Avant : 64 pas fixes -> un cercle Ø40 devenait un polygone de
            // 64 facettes de 2 mm, chacune éclairée différemment = rayures
            // verticales (effet crémaillère) sur les parois rondes.
            int steps = 64;
            {
                double r = 0.0, span = 2.0 * M_PI;
                if (pm.hasR && qAbs(pm.r) > 1e-6) {
                    r = qAbs(pm.r);
                    const double c = std::hypot(ptT.x() - ptF.x(), ptT.y() - ptF.y());
                    span = 2.0 * std::asin(qMin(1.0, c / (2.0 * r)));
                    if (pm.r < 0) span = 2.0 * M_PI - span;
                } else if (pm.plane == 17) {
                    const double cx = ptF.x() + pm.i, cy = ptF.y() + pm.j;
                    r = std::hypot(pm.i, pm.j);
                    double a0 = std::atan2(ptF.y() - cy, ptF.x() - cx);
                    double a1 = std::atan2(ptT.y() - cy, ptT.x() - cx);
                    if (isCW) { if (a1 >= a0) a1 -= 2.0 * M_PI; }
                    else      { if (a1 <= a0) a1 += 2.0 * M_PI; }
                    span = std::abs(a1 - a0);
                } else {
                    r = std::sqrt(pm.i*pm.i + pm.j*pm.j + pm.k*pm.k);
                }
                steps = qBound(8, int(std::ceil(span * r / 0.25)), 4000);
            }
            if(pm.hasR&&qAbs(pm.r)>1e-6) mv.pts=tessArcR(ptF,ptT,pm.r,isCW,steps);
            else mv.pts=tessArcPlane(ptF,ptT,pm.i,pm.j,pm.k,isCW,pm.plane,steps);
        } else mv.pts={ptF,ptT};

        // EazyNC génère du G-code profil pièce avec G41/G42.
        // Le CNC Centroid applique lui-même la CRC → pas de double compensation
        // dans le G-code. Pour la SIMULATION seule, on doit recalculer le
        // chemin réel du centre outil, sinon le rayon affiché est celui de la
        // pièce (nominal) et non celui parcouru par la fraise.
        // rawPts = coords brutes (profil programmé) pour affichage contours
        // verts/jaunes existants ; mv.pts devient le VRAI centre outil.
        // Fonctionne pour tout type d'élément (arc ou ligne) car
        // applyRadiusComp() travaille uniquement sur les points tessellés.
        if(pm.compMode!=0 && pm.compR>0.05){
            mv.rawPts = mv.pts;
            mv.pts = applyRadiusComp(mv.pts, float(pm.compR), pm.compMode==41);
        }
        if(mv.pts.size()>=2) p.moves.append(mv);
    }

    qDebug()<<"[Sim3D] buildMoves:"<<p.moves.size()<<"moves";  // log réduit

    // Post-process 1a : aligner Rapid→Cut
    for(int mi=0;mi<p.moves.size()-1;mi++)
        if(p.moves[mi].kind==SimMove::Rapid&&p.moves[mi+1].kind==SimMove::Cut
            &&!p.moves[mi].pts.isEmpty()&&!p.moves[mi+1].pts.isEmpty())
            p.moves[mi].pts.last()=p.moves[mi+1].pts.first();

    // Post-process 1b : coins G41
    for(int mi=0;mi<p.moves.size()-1;mi++){
        SimMove &m0=p.moves[mi]; SimMove &m1=p.moves[mi+1];
        if(m0.kind!=SimMove::Cut||m1.kind!=SimMove::Cut||m0.pts.size()<2||m1.pts.size()<2) continue;
        const QVector3D &A=m0.pts[m0.pts.size()-2],&B=m0.pts.last(),&C=m1.pts.first(),&D=m1.pts[1];
        float gap=(B-C).length(); if(gap<0.05f||gap>30.f) continue;
        QVector2D d1(B.x()-A.x(),B.y()-A.y()),d2(D.x()-C.x(),D.y()-C.y());
        float d1l=d1.length(),d2l=d2.length(); if(d1l<1e-6f||d2l<1e-6f) continue;
        d1/=d1l; d2/=d2l;
        float det=d1.x()*(-d2.y())-d1.y()*(-d2.x()); if(qAbs(det)<1e-6f) continue;
        float dxx=C.x()-B.x(),dyy=C.y()-B.y(),t=(dxx*(-d2.y())-dyy*(-d2.x()))/det;
        float ix=B.x()+t*d1.x(),iy=B.y()+t*d1.y();
        if(qSqrt((ix-B.x())*(ix-B.x())+(iy-B.y())*(iy-B.y()))>gap*3.f) continue;
        QVector3D inter(ix,iy,B.z()); m0.pts.last()=inter; m1.pts.first()=inter;
    }

    // Post-process 2 : contours permanents vert/jaune
    float lzE=1e9f,lzF=1e9f;
    for(const SimMove &mv:std::as_const(p.moves)){
        if(mv.kind==SimMove::Rapid) continue;
        const QVector<QVector3D>&src=mv.rawPts.isEmpty()?mv.pts:mv.rawPts;
        if(src.isEmpty()) continue;
        float z=src.first().z();
        if(mv.passColor==PassColor::EbaucheFinale){
            if(!p.eb.isEmpty()&&qAbs(z-lzE)>0.05f) p.eb.append(QVector3D(1e9f,1e9f,1e9f));
            p.eb.append(src); lzE=z;
        } else if(mv.passColor==PassColor::FinitionFinale){
            if(!p.fin.isEmpty()&&qAbs(z-lzF)>0.05f) p.fin.append(QVector3D(1e9f,1e9f,1e9f));
            p.fin.append(src); lzF=z;
        }
    }
    return p;
}

void Sim3DWidget::buildMoves(const QVector<GCodeLine> &lines,double rDefault)
{
    invalidateCheckpoints();
    ++m_parcoursGen;                                  // annule une lecture en cours dans l'autre fil
    appliquerParcours(calculerParcours(lines, rDefault));
}

void Sim3DWidget::buildMovesOnlyAsync(const QVector<GCodeLine> &lines,double rDefault)
{
    stopBuild();
    invalidateCheckpoints();
    m_rDefault = rDefault;
    pause();
    m_moves.clear(); m_ebaucheContour.clear(); m_finitionContour.clear();   // plus d'ancien programme pendant la lecture
    m_curMove = 0; m_curSeg = 0; m_curSegT = 0.f;
    update();
    const int gen = ++m_parcoursGen;
    auto *w = new QFutureWatcher<Parcours>(this);
    connect(w, &QFutureWatcher<Parcours>::finished, this, [this, w, gen]{
        Parcours p = w->result();
        w->deleteLater();
        if (gen != m_parcoursGen) return;             // un autre programme a été demandé entre-temps
        appliquerParcours(std::move(p));
        resetSim(); update();
        startCheckpoints();
        emit parcoursPret();
    });
    w->setFuture(QtConcurrent::run([lines, rDefault]{ return calculerParcours(lines, rDefault); }));
}

void Sim3DWidget::appliquerParcours(Parcours &&p)
{
    m_moves = std::move(p.moves);
    ++m_movesGen;
    // zone d'usinage du martyr selon les trajets du programme (avant : celle
    // du programme d'avant, ou le brut seul à la première simulation)
    if (m_stock.valid && m_stock.martyr > 0.f) majZoneMatiere();
    m_ebaucheContour = std::move(p.eb);
    m_finitionContour = std::move(p.fin);
    // Position initiale : au-dessus du brut (zMax + longueur outil)
    // pour que l'outil soit visible arrivant d'en haut
    {
        float zTop = m_stock.valid ? m_stock.zMax : 0.f;
        float toolLen = 30.f;
        if(!m_moves.isEmpty()){
            int T = m_moves.isEmpty() ? 0 : m_moves.front().toolT;
            ToolInfo ti = resolveToolInfo(T);
            toolLen = ti.len;
        }
        m_toolPos = QVector3D(0.f, 0.f, zTop + toolLen + 20.f);
    }
    setSpeed(m_speed);
}

// ═══════════════════════════════════════════════════════════════
//  Heightmap async
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::buildHeightmapAsync(int upToArg, int res)
{
    if(!m_stock.valid) return;
    stopBuild();
    m_buildPending = false;                     // ce calcul remplace celui qui attendait
    m_buildRes = (res > 1) ? res : m_hmapRes;   // par défaut : grille fine
    m_hmapPending=true; m_hmapProgress.store(0); emit progressChanged(0); m_progressTimer->start();
    int upTo = (upToArg != -2) ? upToArg
                               : (m_playing ? m_curMove : -1);  // heightmap suit le move courant
    m_hmapWatcher->setFuture(QtConcurrent::run([this,upTo]{buildHeightmapSync(upTo);}));
}
void Sim3DWidget::buildHeightmapSync(int upTo)
{
    if(!m_stock.valid||m_buildRes<2) return;
    // Construire entièrement dans m_hmapBack (thread pool uniquement)
    // Jamais de race : paintGL lit m_hmap, buildHeightmapSync écrit m_hmapBack
    // Résolution : m_buildRes (grille légère d'animation ou grille fine)
    m_hmapBack.res = m_buildRes;
    initMatiere(m_hmapBack, m_stock);
    int limit = (upTo == -1) ? (int)m_moves.size() : qMax(0, qMin(upTo+1, (int)m_moves.size()));
    // Point de sauvegarde le plus proche (grille légère) : on repart de
    // là au lieu de tout recalculer depuis le brut → recherche instantanée
    int startMi = 0;
    // Pièce finie en grille fine déjà en cours de calcul en fond (lancé au
    // chargement) : on l'attend au lieu de refaire le même calcul en double
    // (les deux se partageaient le processeur -> « Fin » très long).
    if (m_buildRes == m_hmapRes && limit == m_moves.size() && limit > 0) {
        for (;;) {
            {
                QMutexLocker ck(&m_ckptMutex);
                if (m_finalFineValid && m_finalFine.res == m_buildRes) break;
            }
            if (!m_ckptFuture.isRunning()) break;
            if (m_buildCancel.load(std::memory_order_relaxed)) return;
            const int p = m_ckptFineProg.load();
            m_hmapProgress.store(p < 0 ? 0 : p);
            QThread::msleep(50);
        }
    }
    if (m_buildRes == m_hmapRes && limit == m_moves.size() && limit > 0) {
        QMutexLocker ck(&m_ckptMutex);
        if (m_finalFineValid && m_finalFine.res == m_buildRes) { m_hmapBack = m_finalFine; startMi = limit; }
    }
    if (startMi == 0 && m_buildRes == m_ckptRes && limit > 0) {
        QMutexLocker ck(&m_ckptMutex);
        const HmCkpt *best = nullptr;
        for (const HmCkpt &c : m_ckpts) if (c.next <= limit && (!best || c.next > best->next)) best = &c;
        if (best) { m_hmapBack = best->hm; startMi = best->next; }
    }
    int total=0;
    for(int mi=startMi;mi<limit;mi++) if(m_moves[mi].kind==SimMove::Cut) total+=m_moves[mi].pts.size()-1;
    int done=0;
    for(int mi=startMi;mi<limit;mi++){
        if (m_buildCancel.load(std::memory_order_relaxed)) { return; }   // calcul abandonné
        const SimMove &mv=m_moves[mi];
        if(mv.kind!=SimMove::Cut) continue;
        ToolInfo ti=resolveToolInfo(mv.toolT);
        // Coupe exacte de chaque segment en une passe (plus de tampons
        // de disques, donc plus de « tenons fantômes » à filtrer)
        for(int i=1;i<mv.pts.size();i++){
            m_hmapBack.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
            ++done;
            if ((done & 63) == 0 && m_buildCancel.load(std::memory_order_relaxed)) { return; }
        }
        if(total>0) m_hmapProgress.store(done*100/total);
    }

    // Morceau du déplacement en cours, jusqu'à la position de l'outil
    // (sinon une bande de matière resterait derrière lui à la reprise)
    if (m_bpMove >= 0 && m_bpMove < m_moves.size() && limit == m_bpMove) {
        const SimMove &mv = m_moves[m_bpMove];
        if (mv.kind == SimMove::Cut && mv.pts.size() >= 2) {
            ToolInfo ti = resolveToolInfo(mv.toolT);
            const int sMax = qMin(m_bpSeg, int(mv.pts.size()) - 1);
            for (int i = 1; i <= sMax; ++i)
                m_hmapBack.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
            if (sMax < mv.pts.size())
                m_hmapBack.cutSegment(mv.pts[sMax], m_bpPos, ti, mv.toolT);
        }
    }
    m_bpMove = -1;
    // Pièce finie calculée en grille fine : on la garde pour « Fin »
    if (m_buildRes == m_hmapRes && limit == m_moves.size() && startMi < limit) {
        QMutexLocker ck(&m_ckptMutex);
        m_finalFine = m_hmapBack; m_finalFineValid = true;
    }

    // Swap atomique : back → front sous mutex (très court)
    QMutexLocker lk(&m_hmapMutex);
    std::swap(m_hmap, m_hmapBack);
    ++m_matVer;
    m_hmap.markAllDirty();                // toute la texture est à renvoyer
    m_hmapNormalsDirty = true;
    m_hmapVBODirty     = true;
    m_lastIncrPos      = QVector3D();   // reset : prochain incrémental partira de m_toolPos
    m_lastIncrValid    = false;
}

// ═══════════════════════════════════════════════════════════════
//  applyToolIncremental — enlèvement de matière en temps réel
//
//  Appelée depuis advanceAnimation() à chaque tick d'animation,
//  pour creuser la matière sous l'outil EXACTEMENT à sa position
//  actuelle (synchro parfaite outil ↔ matière).
//
//  Sample le segment [m_lastIncrPos → curPos] avec un pas suffisant
//  pour ne sauter aucune cellule, même à grande vitesse de simu.
//  Coût constant : ~10–50 cellules touchées par tick, peu importe
//  où on en est dans le programme.
//
//  Si m_lastIncrValid == false (premier appel ou après rebuild
//  global), on applique seulement le point courant.
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::applyToolIncremental(const QVector3D &curPos, int toolT)
{
    if (!m_stock.valid || m_hmap.data.empty() || m_hmap.res < 2) return;

    ToolInfo ti = resolveToolInfo(toolT);
    if (ti.r <= 0.f) return;

    QElapsedTimer perf; perf.start();
    QMutexLocker lk(&m_hmapMutex);

    // Coupe du morceau parcouru depuis le dernier point, en une passe
    const QVector3D a = m_lastIncrValid ? m_lastIncrPos : curPos;
    if (m_hmap.cutSegment(a, curPos, ti, toolT))
        m_lastCutClock.start();                   // la fraise est dans la matière
    m_perfCutNs += perf.nsecsElapsed();

    m_lastIncrPos   = curPos;
    m_lastIncrValid = true;
    ++m_matVer;
    m_hmapNormalsDirty = true;
    m_hmapVBODirty     = true;
}

// ═══════════════════════════════════════════════════════════════
//  Mesure 3D
// ═══════════════════════════════════════════════════════════════
QVector3D Sim3DWidget::pickSurface(const QPoint &sp) const
{
    if(!m_stock.valid||m_hmap.data.empty()||m_hmap.res<2) return {};
    float nX=2.f*sp.x()/float(width())-1.f,nY=-2.f*sp.y()/float(height())+1.f;
    QMatrix4x4 inv=(m_proj*m_view).inverted();
    QVector4D nH=inv*QVector4D(nX,nY,-1.f,1.f),fH=inv*QVector4D(nX,nY,1.f,1.f);
    if(qAbs(nH.w())<1e-6f||qAbs(fH.w())<1e-6f) return {};
    QVector3D rayO=nH.toVector3D()/nH.w(),rayD=(fH.toVector3D()/fH.w())-rayO; rayD.normalize();
    float tMax=m_dist*3.f,step=qMin((m_stock.xMax-m_stock.xMin)/float(m_hmap.res),.5f),prevT=0.f;
    bool hit=false; float hitT=0.f;
    for(int _ti=1;;++_ti){ float t=_ti*step; if(t>=tMax) break;
        QVector3D p=rayO+rayD*t;
        if(p.x()<m_stock.xMin||p.x()>m_stock.xMax||p.y()<m_stock.yMin||p.y()>m_stock.yMax){prevT=t;continue;}
        float fx=(p.x()-m_hmap.xMin)/(m_hmap.xMax-m_hmap.xMin)*(m_hmap.res-1);
        float fy=(p.y()-m_hmap.yMin)/(m_hmap.yMax-m_hmap.yMin)*(m_hmap.res-1);
        int ix=qBound(0,int(fx),m_hmap.res-2),iy=qBound(0,int(fy),m_hmap.res-2);
        float tx=fx-ix,ty=fy-iy;
        float hz=m_hmap.safe(ix,iy)*(1-tx)*(1-ty)+m_hmap.safe(ix+1,iy)*tx*(1-ty)
                   +m_hmap.safe(ix,iy+1)*(1-tx)*ty+m_hmap.safe(ix+1,iy+1)*tx*ty;
        if(p.z()<=hz){ float lo=prevT,hi=t;
            for(int bi=0;bi<8;bi++){ float mid=(lo+hi)*.5f; QVector3D pm=rayO+rayD*mid;
                float fxm=(pm.x()-m_hmap.xMin)/(m_hmap.xMax-m_hmap.xMin)*(m_hmap.res-1);
                float fym=(pm.y()-m_hmap.yMin)/(m_hmap.yMax-m_hmap.yMin)*(m_hmap.res-1);
                int ixm=qBound(0,int(fxm),m_hmap.res-2),iym=qBound(0,int(fym),m_hmap.res-2);
                float txm=fxm-ixm,tym=fym-iym;
                float hzm=m_hmap.safe(ixm,iym)*(1-txm)*(1-tym)+m_hmap.safe(ixm+1,iym)*txm*(1-tym)
                            +m_hmap.safe(ixm,iym+1)*(1-txm)*tym+m_hmap.safe(ixm+1,iym+1)*txm*tym;
                if(pm.z()<=hzm)hi=mid;else lo=mid; }
            hitT=(lo+hi)*.5f;hit=true;break; }
        prevT=t; }
    if(!hit) return {}; return rayO+rayD*hitT;
}
void Sim3DWidget::drawMeasurePoints()
{
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
    for(int i=0;i<m_measurePts.size();i++){
        const QVector3D &p=m_measurePts[i]; float s=m_dist*.015f;
        glLineWidth(2.5f); glColor4f(1.f,.9f,0.f,1.f);
        glBegin(GL_LINES);
        glVertex3f(p.x()-s,p.y(),p.z());glVertex3f(p.x()+s,p.y(),p.z());
        glVertex3f(p.x(),p.y()-s,p.z());glVertex3f(p.x(),p.y()+s,p.z());
        glVertex3f(p.x(),p.y(),p.z()-s);glVertex3f(p.x(),p.y(),p.z()+s); glEnd();
        glColor4f(1.f,.7f,0.f,.85f);glLineWidth(1.5f);
        glBegin(GL_LINE_LOOP); for(int k=0;k<24;k++){float a=float(k)/24*2.f*float(M_PI);glVertex3f(p.x()+s*cosf(a)*.7f,p.y()+s*sinf(a)*.7f,p.z());} glEnd();
    }
    if(m_measurePts.size()==2){
        glLineWidth(2.f);glColor4f(0.f,1.f,1.f,.9f);glEnable(GL_LINE_STIPPLE);glLineStipple(2,0xF0F0);
        glBegin(GL_LINES);glVertex3f(m_measurePts[0].x(),m_measurePts[0].y(),m_measurePts[0].z());
        glVertex3f(m_measurePts[1].x(),m_measurePts[1].y(),m_measurePts[1].z());glEnd();glDisable(GL_LINE_STIPPLE);}
    if(!m_measurePts.isEmpty()){
        glColor4f(.5f,.8f,1.f,.5f);glLineWidth(1.f);glEnable(GL_LINE_STIPPLE);glLineStipple(2,0xAAAA);
        glBegin(GL_LINES);glVertex3f(0,0,0);glVertex3f(m_measurePts[0].x(),m_measurePts[0].y(),m_measurePts[0].z());glEnd();glDisable(GL_LINE_STIPPLE);}
    glLineWidth(1.f);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);
}
QString Sim3DWidget::formatMeasure() const
{
    if(m_measurePts.isEmpty()) return {};
    const QVector3D &p1=m_measurePts[0];
    float d1=sqrtf(p1.x()*p1.x()+p1.y()*p1.y()+p1.z()*p1.z());
    QString s=QString("<b>Point 1</b> : X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance origine : <b>%4 mm</b>")
                    .arg(p1.x(),0,'f',3).arg(p1.y(),0,'f',3).arg(p1.z(),0,'f',3).arg(d1,0,'f',3);
    if(m_measurePts.size()==2){
        const QVector3D &p2=m_measurePts[1];
        float d2=sqrtf(p2.x()*p2.x()+p2.y()*p2.y()+p2.z()*p2.z());
        QVector3D dv=p2-p1; float dist=dv.length(),dxy=sqrtf(dv.x()*dv.x()+dv.y()*dv.y());
        s+=QString("<br><b>Point 2</b> : X=<b>%1</b>  Y=<b>%2</b>  Z=<b>%3</b> mm<br>Distance origine : <b>%4 mm</b><br>"
                     "<hr style='margin:4px 0'>ΔX=<b>%5</b>  ΔY=<b>%6</b>  ΔZ=<b>%7</b> mm<br>"
                     "Distance 3D : <b>%8 mm</b>   Distance XY : <b>%9 mm</b>")
                 .arg(p2.x(),0,'f',3).arg(p2.y(),0,'f',3).arg(p2.z(),0,'f',3).arg(d2,0,'f',3)
                 .arg(dv.x(),0,'f',3).arg(dv.y(),0,'f',3).arg(dv.z(),0,'f',3).arg(dist,0,'f',3).arg(dxy,0,'f',3);
    }
    return s;
}
void Sim3DWidget::detectFace(const QVector3D &clickPt)
{
    m_faceRegion.clear(); m_faceType=0;
    if(!m_stock.valid||m_hmap.data.empty()||m_hmap.res<2) return;
    const int R=m_hmap.res;
    float px=(clickPt.x()-m_hmap.xMin)/(m_hmap.xMax-m_hmap.xMin)*(R-1);
    float py=(clickPt.y()-m_hmap.yMin)/(m_hmap.yMax-m_hmap.yMin)*(R-1);
    int cx=qBound(1,int(px),R-2),cy=qBound(1,int(py),R-2);
    float zClick=clickPt.z(),tol=qMax(0.1f,qAbs(m_hmap.zTop-m_hmap.zBot)*.015f);
    QVector<QPoint> stk; stk.reserve(1024);
    QVector<QVector<bool>> vis(R,QVector<bool>(R,false));
    stk.append({cx,cy}); vis[cx][cy]=true;
    QVector<QVector3D> reg; int mx=8000;
    while(!stk.isEmpty()&&reg.size()<mx){
        QPoint pt=stk.takeLast(); float z=m_hmap.safe(pt.x(),pt.y());
        if(qAbs(z-zClick)>tol) continue;
        reg.append({m_hmap.worldX(pt.x()),m_hmap.worldY(pt.y()),z});
        const int dx[]={1,-1,0,0},dy[]={0,0,1,-1};
        for(int k=0;k<4;k++){ int nx=pt.x()+dx[k],ny=pt.y()+dy[k];
            if(nx<0||nx>=R||ny<0||ny>=R||vis[nx][ny]) continue;
            vis[nx][ny]=true; if(qAbs(m_hmap.safe(nx,ny)-zClick)<=tol) stk.append({nx,ny}); }
    }
    if(reg.size()<4) return; m_faceRegion=reg;
    float zMn=1e9f,zMx=-1e9f,xMn=1e9f,xMx=-1e9f,yMn=1e9f,yMx=-1e9f;
    for(const QVector3D &pt:std::as_const(reg)){zMn=qMin(zMn,pt.z());zMx=qMax(zMx,pt.z());xMn=qMin(xMn,pt.x());xMx=qMax(xMx,pt.x());yMn=qMin(yMn,pt.y());yMx=qMax(yMx,pt.y());}
    float dz=zMx-zMn,dx2=xMx-xMn,dy2=yMx-yMn,sp=sqrtf(dx2*dx2+dy2*dy2);
    if(dz<tol*2) m_faceType=1; else if(sp<dz*1.5f) m_faceType=2; else m_faceType=3;
    emit faceDetected(analyzeFaceRegion());
}
QString Sim3DWidget::analyzeFaceRegion() const
{
    if(m_faceRegion.isEmpty()) return {};
    float xMn=1e9f,xMx=-1e9f,yMn=1e9f,yMx=-1e9f,zMn=1e9f,zMx=-1e9f;
    for(const QVector3D &p:m_faceRegion){xMn=qMin(xMn,p.x());xMx=qMax(xMx,p.x());yMn=qMin(yMn,p.y());yMx=qMax(yMx,p.y());zMn=qMin(zMn,p.z());zMx=qMax(zMx,p.z());}
    float w=xMx-xMn,h=yMx-yMn,dp=qAbs(zMx-zMn),cx2=(xMn+xMx)/2,cy2=(yMn+yMx)/2;
    float rSum=0,r2Sum=0,n=float(m_faceRegion.size());
    for(const QVector3D &p:m_faceRegion){float dx=p.x()-cx2,dy=p.y()-cy2,r=sqrtf(dx*dx+dy*dy);rSum+=r;r2Sum+=r*r;}
    float rMoy=rSum/n,rVar=sqrtf(r2Sum/n-rMoy*rMoy);
    bool isCircle=(rMoy>0.5f&&rVar/rMoy<0.25f&&n>20);
    if(m_faceType==1){
        if(isCircle) return QString("<b style='color:#7cf'>CERCLE</b><br>Centre X=<b>%1</b> Y=<b>%2</b><br>Ø<b>%3</b> mm  Z=<b>%4</b>").arg(cx2,0,'f',3).arg(cy2,0,'f',3).arg(2*rMoy,0,'f',3).arg(zMx,0,'f',3);
        return QString("<b style='color:#afc'>FACE PLANE</b><br>X[%1…%2] L=<b>%3</b><br>Y[%4…%5] L=<b>%6</b><br>Z=<b>%7</b>").arg(xMn,0,'f',3).arg(xMx,0,'f',3).arg(w,0,'f',3).arg(yMn,0,'f',3).arg(yMx,0,'f',3).arg(h,0,'f',3).arg(zMx,0,'f',3);
    }
    if(m_faceType==2) return QString("<b style='color:#fca'>PAROI</b><br>Z[%1…%2] prof=<b>%3</b>").arg(zMn,0,'f',3).arg(zMx,0,'f',3).arg(dp,0,'f',3);
    return QString("<b style='color:#ccc'>RÉGION</b><br>X[%1…%2] Y[%3…%4]").arg(xMn,0,'f',3).arg(xMx,0,'f',3).arg(yMn,0,'f',3).arg(yMx,0,'f',3);
}
void Sim3DWidget::drawFaceHighlight()
{
    if(m_faceRegion.isEmpty()) return;
    glDisable(GL_LIGHTING);glDisable(GL_DEPTH_TEST);glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float cr,cg,cb; switch(m_faceType){case 1:cr=.5f;cg=.9f;cb=.5f;break;case 2:cr=.9f;cg=.6f;cb=.2f;break;default:cr=.5f;cg=.7f;cb=.9f;break;}
    glColor4f(cr,cg,cb,.35f);glPointSize(3.5f);
    glBegin(GL_POINTS); for(const QVector3D &p:std::as_const(m_faceRegion)) glVertex3f(p.x(),p.y(),p.z()+.05f); glEnd();
    float xMn=1e9f,xMx=-1e9f,yMn=1e9f,yMx=-1e9f,zV=-1e9f;
    for(const QVector3D &p:std::as_const(m_faceRegion)){xMn=qMin(xMn,p.x());xMx=qMax(xMx,p.x());yMn=qMin(yMn,p.y());yMx=qMax(yMx,p.y());zV=qMax(zV,p.z());}
    glColor4f(cr,cg,cb,.85f);glLineWidth(2.f);
    glBegin(GL_LINE_LOOP);glVertex3f(xMn,yMn,zV+.1f);glVertex3f(xMx,yMn,zV+.1f);glVertex3f(xMx,yMx,zV+.1f);glVertex3f(xMn,yMx,zV+.1f);glEnd();
    glLineWidth(1.f);glPointSize(1.f);glEnable(GL_DEPTH_TEST);glEnable(GL_LIGHTING);
}

// ═══════════════════════════════════════════════════════════════
//  Barre de lecture (overlay blanc dans la vue 3D)
// ═══════════════════════════════════════════════════════════════
namespace {
enum TpIcon { IcStart, IcRewind, IcStepBack, IcPlay, IcPause, IcStepFwd, IcFast, IcEnd };
QIcon tpIcon(TpIcon k)
{
    const int S = 44;                      // dessin en 2x pour la netteté
    QPixmap pm(S, S); pm.fill(Qt::transparent);
    QPainter p(&pm); p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen); p.setBrush(QColor(255,255,255));
    auto triR = [&](float x, float w){ QPolygonF t; t<<QPointF(x,10)<<QPointF(x+w,22)<<QPointF(x,34); p.drawPolygon(t); };
    auto triL = [&](float x, float w){ QPolygonF t; t<<QPointF(x+w,10)<<QPointF(x,22)<<QPointF(x+w,34); p.drawPolygon(t); };
    auto bar  = [&](float x){ p.drawRect(QRectF(x,10,4,24)); };
    switch (k) {
    case IcStart:    bar(9);  triL(14,10); triL(24,10); break;
    case IcRewind:   triL(8,13); triL(21,13); break;
    case IcStepBack: bar(11); triL(17,15); break;
    case IcPlay:     triR(14,18); break;
    case IcPause:    p.drawRect(QRectF(13,10,6,24)); p.drawRect(QRectF(25,10,6,24)); break;
    case IcStepFwd:  triR(12,15); bar(29); break;
    case IcFast:     triR(10,13); triR(23,13); break;
    case IcEnd:      triR(10,10); triR(20,10); bar(31); break;
    }
    p.end();
    return QIcon(pm);
}
}

void Sim3DWidget::buildTransportBar()
{
    m_tpBar = new QWidget(this);
    m_tpBar->setObjectName("tpBar");
    m_tpBar->setAttribute(Qt::WA_StyledBackground, true);
    m_tpBar->setStyleSheet(
        "#tpBar{background:rgba(15,15,20,160);border-radius:8px;}"
        "QToolButton{background:transparent;border:none;border-radius:5px;padding:2px;}"
        "QToolButton:hover{background:rgba(255,255,255,45);}"
        "QToolButton:pressed{background:rgba(255,255,255,80);}"
        "QToolButton:checked{background:rgba(255,255,255,60);}"
        "QLabel{color:white;font-size:11px;font-weight:600;}"
        "QSlider::groove:horizontal{height:4px;background:rgba(255,255,255,70);border-radius:2px;}"
        "QSlider::sub-page:horizontal{background:white;border-radius:2px;}"
        "QSlider::handle:horizontal{background:white;width:14px;height:14px;margin:-5px 0;border-radius:7px;}");
    auto *v = new QVBoxLayout(m_tpBar); v->setContentsMargins(10,6,10,4); v->setSpacing(2);
    m_tpSlider = new QSlider(Qt::Horizontal, m_tpBar);
    m_tpSlider->setRange(0, 0); m_tpSlider->setFocusPolicy(Qt::NoFocus);
    m_tpSlider->installEventFilter(this);
    v->addWidget(m_tpSlider);
    auto *h = new QHBoxLayout; h->setSpacing(4); v->addLayout(h);
    auto mk = [&](TpIcon ic, const QString &tip){
        auto *b = new QToolButton(m_tpBar); b->setIcon(tpIcon(ic)); b->setIconSize(QSize(22,22));
        b->setToolTip(tip); b->setFocusPolicy(Qt::NoFocus); b->setAutoRaise(true); h->addWidget(b); return b; };
    auto *bStart = mk(IcStart,   "Debut du programme");
    auto *bRew   = mk(IcRewind,  "Rembobiner (x1, x2, x4, x8)");
    auto *bSb    = mk(IcStepBack,"Passe precedente");
    m_tpPlay     = mk(IcPlay,    "Lecture / Pause");
    auto *bSf    = mk(IcStepFwd, "Passe suivante");
    for (QToolButton *b : {bSb, bSf}) { b->setAutoRepeat(true); b->setAutoRepeatDelay(500); b->setAutoRepeatInterval(250); }
    auto *bFf    = mk(IcFast,    "Avance rapide (x2, x4, x8, x16)");
    auto *bEnd   = mk(IcEnd,     "Fin du programme");
    m_tpLbl = new QLabel(m_tpBar); m_tpLbl->setMinimumWidth(42); m_tpLbl->setAlignment(Qt::AlignCenter);
    h->addWidget(m_tpLbl);
    h->addStretch(1);
    // Temps d'usinage simulé (01/01/2027, Jb) : écoulé / total, dans la barre
    m_tpTemps = new QLabel(m_tpBar);
    m_tpTemps->setStyleSheet("QLabel{color:white;font-size:12px;font-weight:600;}");
    m_tpTemps->setToolTip(QString::fromUtf8("Temps d'usinage : écoulé / total du programme\n"
                                            "(longueur des trajets / avance ; rapides à la vitesse maxi de la machine)"));
    h->addWidget(m_tpTemps);
    h->addSpacing(10);
    {
        auto *tTemps = new QTimer(m_tpTemps);
        connect(tTemps, &QTimer::timeout, this, [this]{
            if (!m_tpTemps || !isVisible()) return;
            auto hms = [](double s){ const qint64 n = qint64(s + 0.5);
                return QString("%1:%2:%3").arg(n / 3600).arg((n / 60) % 60, 2, 10, QChar('0')).arg(n % 60, 2, 10, QChar('0')); };
            m_tpTemps->setText(m_moves.isEmpty() ? QString()
                               : QString::fromUtf8("⏱ %1 / %2").arg(hms(tempsEcouleSec()), hms(tempsTotalSec())));
        });
        tTemps->start(250);
    }
    m_tpPersp = new QToolButton(m_tpBar); m_tpPersp->setFocusPolicy(Qt::NoFocus);
    m_tpPersp->setToolTip("Vue en perspective / orthogonale");
    m_tpPersp->setStyleSheet("QToolButton{color:white;font-size:11px;font-weight:600;padding:3px 8px;"
                             "border:1px solid rgba(255,255,255,120);border-radius:5px;}");
    h->addWidget(m_tpPersp);

    connect(bStart, &QToolButton::clicked, this, &Sim3DWidget::goToStart);
    connect(bRew,   &QToolButton::clicked, this, &Sim3DWidget::rewind);
    connect(bSb,    &QToolButton::clicked, this, &Sim3DWidget::stepBackward);
    connect(m_tpPlay,&QToolButton::clicked,this, &Sim3DWidget::togglePlayPause);
    connect(bSf,    &QToolButton::clicked, this, &Sim3DWidget::stepForward);
    connect(bFf,    &QToolButton::clicked, this, &Sim3DWidget::fastForward);
    connect(bEnd,   &QToolButton::clicked, this, &Sim3DWidget::goToEnd);
    connect(m_tpPersp,&QToolButton::clicked,this,[this]{ setOrtho(!m_ortho); });

    // Barre de temps : glisser = aperçu rapide, relâcher = position exacte
    connect(m_tpSlider, &QSlider::sliderPressed, this, [this]{
        m_sliderDrag = true; stopRewind(false);
        if (m_playing) { m_playing=false; m_animTimer->stop(); m_hmapRefreshTimer->stop(); emit playingChanged(false); }
        updateTransportUi();
    });
    connect(m_tpSlider, &QSlider::sliderMoved, this, [this](int v){
        if (m_moves.isEmpty()) return;
        v = qBound(0, v, int(m_moves.size()));
        m_curMove = v; m_curSeg = 0; m_curSegT = 0.f; m_dlDirty = true; m_needSyncRebuild = true;
        if (v < m_moves.size() && !m_moves[v].pts.isEmpty()) m_toolPos = m_moves[v].pts.first();
        else if (!m_moves.last().pts.isEmpty())               m_toolPos = m_moves.last().pts.last();
        emitAnimStatus(true);
        requestBuildCurrent(m_animRes);
        update();
    });
    connect(m_tpSlider, &QSlider::sliderReleased, this, [this]{
        m_sliderDrag = false; seekToMove(m_tpSlider->value());
    });
    // Clic dans la barre (sans glisser) : saut direct
    connect(m_tpSlider, &QSlider::valueChanged, this, [this](int v){
        if (!m_sliderDrag) seekToMove(v);
    });

    m_rwTimer = new QTimer(this); m_rwTimer->setInterval(16);
    connect(m_rwTimer, &QTimer::timeout, this, &Sim3DWidget::onRewindTick);
    m_fineTimer = new QTimer(this); m_fineTimer->setSingleShot(true); m_fineTimer->setInterval(600);
    connect(m_fineTimer, &QTimer::timeout, this, [this]{
        if (m_playing || m_rwMul > 0 || m_sliderDrag) return;
        if (m_hmap.res != m_hmapRes || m_buildRes != m_hmapRes) requestBuildCurrent(m_hmapRes);
    });
    updateTransportUi();
}

bool Sim3DWidget::eventFilter(QObject *obj, QEvent *ev)
{
    if (obj == m_tpSlider && ev->type() == QEvent::MouseButtonPress) {
        auto *me = static_cast<QMouseEvent*>(ev);
        if (me->button() == Qt::LeftButton && m_tpSlider->maximum() > 0) {
            const int span = qMax(1, m_tpSlider->width() - 14);
            const int v = QStyle::sliderValueFromPosition(m_tpSlider->minimum(), m_tpSlider->maximum(),
                                                          int(me->position().x()) - 7, span);
            m_tpSlider->setValue(v);   // saut direct ; la poignée arrive sous la souris → glisser possible
        }
    }
    return QOpenGLWidget::eventFilter(obj, ev);
}

void Sim3DWidget::positionTransportBar()
{
    if (!m_tpBar) return;
    const int w = qMin(560, width() - 20), hgt = 74;
    m_tpBar->setGeometry((width() - w) / 2, height() - hgt - 10, w, hgt);
    m_tpBar->raise();
}

void Sim3DWidget::updateTransportUi()
{
    if (!m_tpBar) return;
    m_tpPlay->setIcon(tpIcon(m_playing ? IcPause : IcPlay));
    m_tpPersp->setText(m_ortho ? "Ortho" : "Persp.");
    QString t;
    if (m_rwMul > 0)                 t = QString("◀ x%1").arg(m_rwMul);
    else if (m_playing && m_ffMul>1) t = QString("x%1 ▶").arg(m_ffMul);
    m_tpLbl->setText(t);
    if (!m_sliderDrag) {
        QSignalBlocker b(m_tpSlider);
        m_tpSlider->setRange(0, int(m_moves.size()));
        m_tpSlider->setValue(qMin(m_curMove, int(m_moves.size())));
    }
}

void Sim3DWidget::launchBuildCurrent(int res)
{
    if (m_moves.isEmpty() || !m_stock.valid) return;
    if (m_curMove >= m_moves.size()) { m_bpMove = -1; buildHeightmapAsync(-1, res); return; }
    m_bpMove = (m_curSeg > 0 || m_curSegT > 0.f) ? m_curMove : -1;
    m_bpSeg = m_curSeg; m_bpPos = m_toolPos;
    buildHeightmapAsync(m_curMove > 0 ? m_curMove - 1 : -3, res);
}

// Lance le calcul tout de suite, ou dès que le calcul en cours se termine
// (jamais d'attente bloquante pendant qu'on fait glisser la barre)
void Sim3DWidget::requestBuildCurrent(int res)
{
    if (m_hmapWatcher->isRunning()) {
        // Un calcul fin (lent) est périmé dès qu'on bouge : on l'abandonne
        if (m_buildRes > m_animRes) { stopBuild(); launchBuildCurrent(res); return; }
        m_buildPending = true; m_pendingRes = res; return;   // calcul léger : on enchaîne
    }
    launchBuildCurrent(res);
}

void Sim3DWidget::togglePlayPause()
{
    stopRewind(false);
    if (m_playing) pause();
    else {
        m_ffMul = 1; setSpeed(m_speed);
        if (m_curMove >= m_moves.size()) resetSim();
        play();
    }
    updateTransportUi();
}

void Sim3DWidget::seekToMove(int idx)
{
    if (m_moves.isEmpty()) return;
    stopRewind(false);
    if (m_playing) { m_playing=false; m_animTimer->stop(); m_hmapRefreshTimer->stop(); emit playingChanged(false); }
    idx = qBound(0, idx, int(m_moves.size()));
    m_curMove = idx; m_curSeg = 0; m_curSegT = 0.f; m_dlDirty = true; m_lastEmittedLine = -1;
    if (idx < m_moves.size() && !m_moves[idx].pts.isEmpty()) m_toolPos = m_moves[idx].pts.first();
    else if (!m_moves.last().pts.isEmpty())                  m_toolPos = m_moves.last().pts.last();
    m_needSyncRebuild = true;
    requestBuildCurrent(m_animRes < m_hmapRes ? m_animRes : m_hmapRes);
    m_fineTimer->start();
    emitAnimStatus(true);
    updateTransportUi();
    update();
}

bool Sim3DWidget::suivreMachine(const QVector3D &p, int ligneMax)
{
    if (m_moves.isEmpty() || m_playing || !m_stock.valid) return false;
    // dernier move dont la ligne n'est pas après celle lue par CNC12
    int hi = int(m_moves.size()) - 1;
    {
        int a = 0, b = int(m_moves.size());           // lignes croissantes : recherche binaire
        while (a < b) { const int m = (a + b) / 2; if (m_moves[m].lineIdx > ligneMax) b = m; else a = m + 1; }
        hi = qMin(hi, a);                              // + le move en cours de lecture
    }
    int best = -1, bestSeg = 0; float bestT = 0.f, bestD = 1e9f;
    const int lo = qMax(0, hi - 6000);
    for (int i = hi; i >= lo; --i) {
        const QVector<QVector3D> &pts = m_moves[i].pts;
        for (int s = 0; s + 1 < pts.size(); ++s) {
            const QVector3D a = pts[s], ab = pts[s + 1] - a;
            const float L2 = QVector3D::dotProduct(ab, ab);
            const float t = L2 > 1e-12f ? qBound(0.f, QVector3D::dotProduct(p - a, ab) / L2, 1.f) : 0.f;
            const float d = (a + ab * t - p).length();
            if (d < bestD - 1e-4f) { bestD = d; best = i; bestSeg = s; bestT = t; }
        }
        if (bestD < 0.05f) break;                      // le plus récent bout où est la fraise
    }
    if (best < 0 || bestD > 1.0f) return false;        // hors trajectoire (changement d'outil...)
    if (best == m_curMove && bestSeg == m_curSeg && std::fabs(bestT - m_curSegT) < 0.01f) return true;
    m_curMove = best; m_curSeg = bestSeg; m_curSegT = bestT;
    m_dlDirty = true; m_lastEmittedLine = -1;
    m_needSyncRebuild = true;
    requestBuildCurrent(m_animRes < m_hmapRes ? m_animRes : m_hmapRes);
    update();
    return true;
}

void Sim3DWidget::seekToLine(int lineIdx)
{
    if (m_moves.isEmpty()) return;
    int idx = int(m_moves.size());
    for (int i = 0; i < m_moves.size(); ++i)
        if (m_moves[i].lineIdx >= lineIdx) { idx = i; break; }
    seekToMove(idx);
}

// Position réelle de la machine (~40 lectures/s). Entre deux lectures, la
// fraise glisse de l'ancienne position vers la nouvelle (une image toutes
// les 16 ms) : le mouvement est fluide au lieu d'avancer par petits sauts.
void Sim3DWidget::setLiveToolPos(const QVector3D &p)
{
    if (m_playing) { if (m_liveTimer) m_liveTimer->stop(); return; }
    if (!m_liveClock.isValid()) m_liveClock.start();
    const qint64 now = m_liveClock.elapsed();
    if (!m_liveTimer) {
        m_liveTimer = new QTimer(this);
        m_liveTimer->setTimerType(Qt::PreciseTimer);
        m_liveTimer->setInterval(16);
        connect(m_liveTimer, &QTimer::timeout, this, [this]{
            if (m_playing) { m_liveTimer->stop(); return; }
            const qint64 t = m_liveClock.elapsed();
            const float f = qBound(0.f, float(t - m_liveTRecu) / float(qMax(1, m_liveDt)), 1.f);
            const QVector3D np = m_livePrev + (m_liveCur - m_livePrev) * f;
            if ((np - m_toolPos).lengthSquared() > 1e-10f) { m_toolPos = np; update(); }
            if (f >= 1.f && t - m_liveTRecu > 400) m_liveTimer->stop();   // machine arrêtée
        });
    }
    if ((p - m_liveCur).lengthSquared() < 1e-8f && m_liveTimer->isActive()) return;   // même position
    if ((p - m_toolPos).lengthSquared() < 1e-8f && !m_liveTimer->isActive()) { m_liveCur = m_livePrev = p; return; }
    // Saut (premier affichage, changement d'origine…) : pas de glissement
    const bool saut = (p - m_toolPos).length() > 50.f;
    m_livePrev = saut ? p : m_toolPos;
    m_liveCur  = p;
    m_liveDt   = int(qBound(qint64(10), qint64(now - m_liveTRecu), qint64(60)));
    m_liveTRecu = now;
    if (saut) { m_toolPos = p; update(); }
    if (!m_liveTimer->isActive()) m_liveTimer->start();
}

void Sim3DWidget::goToStart()
{
    stopRewind(false);
    resetSim();
    m_needSyncRebuild = false;
    emitAnimStatus(true);
    updateTransportUi();
}

void Sim3DWidget::goToEnd() { seekToMove(int(m_moves.size())); }

void Sim3DWidget::stepForward()
{
    if (m_moves.isEmpty() || m_curMove >= m_moves.size()) return;
    stopRewind(false);
    if (m_playing) { m_playing=false; m_animTimer->stop(); m_hmapRefreshTimer->stop(); emit playingChanged(false); }
    if (m_needSyncRebuild) {                  // la pièce doit être à jour avant de creuser
        stopBuild();
        m_buildPending = false;
        m_bpMove = (m_curSeg > 0 || m_curSegT > 0.f) ? m_curMove : -1;
        m_bpSeg = m_curSeg; m_bpPos = m_toolPos;
        m_buildRes = (m_animRes > 1) ? m_animRes : m_hmapRes;   // grille légère : rapide
        buildHeightmapSync(m_curMove > 0 ? m_curMove - 1 : -3);
        m_needSyncRebuild = false;
    }
    // Une PASSE = suite de déplacements en coupe, jusqu'au prochain rapide (remontée).
    // 2 essais : si on est déjà (à quelques centièmes près) en fin de passe,
    // on enchaîne directement sur la passe suivante.
    for (int attempt = 0; attempt < 2 && m_curMove < m_moves.size(); ++attempt) {
    int target = m_curMove;
    bool seenCut = false;
    while (target < m_moves.size()) {
        if (m_moves[target].kind == SimMove::Cut) seenCut = true;
        else if (seenCut) break;
        ++target;
    }
    double rem = 0.0;
    for (int mi = m_curMove; mi < target; ++mi) {
        const SimMove &mv = m_moves[mi];
        for (int s = (mi == m_curMove ? m_curSeg : 0); s + 1 < mv.pts.size(); ++s) {
            const float l = mv.pts[s].distanceToPoint(mv.pts[s+1]);
            rem += (mi == m_curMove && s == m_curSeg) ? (1.f - m_curSegT) * l : l;
        }
    }
    if (rem < 0.05) {
        m_curMove = target; m_curSeg = 0; m_curSegT = 0.f; m_dlDirty = true;
        if (m_curMove < m_moves.size() && !m_moves[m_curMove].pts.isEmpty()) m_toolPos = m_moves[m_curMove].pts.first();
        continue;                              // presque rien fait : passe suivante
    }
    const float save = m_stepMM;
    m_stepMM = float(rem) + 0.02f;            // la matière est creusée tout le long
    advanceAnimation();
    m_stepMM = save;
    break;
    }
    if (m_hmap.res != m_hmapRes) m_fineTimer->start();
    emitAnimStatus(true);
    updateTransportUi();
    update();
}

void Sim3DWidget::stepBackward()
{
    if (m_moves.isEmpty()) return;
    // Début de la passe (groupe de coupes) qui précède la position actuelle
    auto groupStartBefore = [&](int i) -> int {   // i = dernier move déjà (au moins en partie) fait
        while (i >= 0 && m_moves[i].kind != SimMove::Cut) --i;   // remonte les rapides
        if (i < 0) return -1;
        while (i > 0 && m_moves[i-1].kind == SimMove::Cut) --i;  // remonte la passe
        return i;
    };
    const bool midMove = (m_curSeg > 0 || m_curSegT > 0.f);
    int last = qMin(int(m_moves.size()) - 1, midMove ? m_curMove : m_curMove - 1);
    int target = groupStartBefore(last);
    if (target >= 0 && target == m_curMove && !midMove) target = groupStartBefore(target - 1);  // déjà au début : passe d'avant
    if (target <= 0) { goToStart(); return; }
    seekToMove(target);
}

void Sim3DWidget::fastForward()
{
    if (m_moves.isEmpty()) return;
    stopRewind(false);
    m_ffMul = (m_ffMul >= 16 || !m_playing) ? 2 : m_ffMul * 2;
    setSpeed(m_speed);
    if (!m_playing) { if (m_curMove >= m_moves.size()) resetSim(); play(); }
    updateTransportUi();
}

void Sim3DWidget::rewind()
{
    if (m_moves.isEmpty() || (m_curMove == 0 && m_curSeg == 0 && m_curSegT <= 0.f)) return;
    if (m_playing) { m_playing=false; m_animTimer->stop(); m_hmapRefreshTimer->stop(); emit playingChanged(false); }
    m_ffMul = 1; setSpeed(m_speed);
    m_rwMul = (m_rwMul <= 0 || m_rwMul >= 8) ? 1 : m_rwMul * 2;
    m_needSyncRebuild = true;
    if (!m_rwTimer->isActive()) { m_rwBuildClock.start(); m_rwTimer->start(); }
    updateTransportUi();
}

void Sim3DWidget::stopRewind(bool refine)
{
    if (m_rwMul <= 0 && !m_rwTimer->isActive()) return;
    m_rwMul = 0; m_rwTimer->stop();
    requestBuildCurrent(m_animRes < m_hmapRes ? m_animRes : m_hmapRes);
    if (refine) m_fineTimer->start();
    updateTransportUi();
}

// Recule l'outil de dist mm le long du trajet. Retourne true au début du programme.
bool Sim3DWidget::retreat(float dist)
{
    if (m_moves.isEmpty()) return true;
    if (m_curMove >= m_moves.size()) {
        m_curMove = int(m_moves.size()) - 1;
        m_curSeg = qMax(0, int(m_moves[m_curMove].pts.size()) - 2); m_curSegT = 1.f;
    }
    int guard = 0;
    while (dist > 0.f && guard++ < 200000) {
        const SimMove &mv = m_moves[m_curMove];
        const bool segOk = mv.pts.size() >= 2 && m_curSeg + 1 < mv.pts.size();
        const float sl = segOk ? mv.pts[m_curSeg].distanceToPoint(mv.pts[m_curSeg+1]) : 0.f;
        if (!segOk || sl < 1e-6f || m_curSegT <= 0.f) {
            if (segOk && m_curSeg > 0) { m_curSeg--; m_curSegT = 1.f; continue; }
            if (m_curMove == 0) {
                m_curSeg = 0; m_curSegT = 0.f;
                if (!mv.pts.isEmpty()) m_toolPos = mv.pts.first();
                return true;
            }
            m_curMove--; m_dlDirty = true;
            m_curSeg = qMax(0, int(m_moves[m_curMove].pts.size()) - 2); m_curSegT = 1.f;
            continue;
        }
        const QVector3D &a = mv.pts[m_curSeg], &b = mv.pts[m_curSeg+1];
        const float back = m_curSegT * sl;
        if (dist >= back) { dist -= back; m_curSegT = 0.f; m_toolPos = a; }
        else { m_curSegT -= dist / sl; m_toolPos = a + (b - a) * m_curSegT; dist = 0.f; }
    }
    return false;
}

void Sim3DWidget::onRewindTick()
{
    if (m_rwMul <= 0) { m_rwTimer->stop(); return; }
    const bool atStart = retreat(m_stepBase * float(m_rwMul));
    // Matière remise à jour ~6 fois par seconde, sans bloquer
    if (!m_hmapWatcher->isRunning() && m_rwBuildClock.elapsed() > 160) {
        m_rwBuildClock.start();
        launchBuildCurrent(m_animRes < m_hmapRes ? m_animRes : m_hmapRes);
    }
    emitAnimStatus(false);
    updateTransportUi();
    update();
    if (atStart) { m_rwMul = 0; m_rwTimer->stop(); goToStart(); }
}

// ═══════════════════════════════════════════════════════════════
//  Calculs de pièce : annulation + points de sauvegarde
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::stopBuild()
{
    if (!m_hmapWatcher || !m_hmapWatcher->isRunning()) return;
    m_buildCancel.store(true);
    m_hmapWatcher->waitForFinished();      // le calcul s'arrête au prochain segment
    m_buildCancel.store(false);
}

void Sim3DWidget::changerMoteur(bool couches)
{
    if (!Heightmap::kCouchesDispo) couches = false;
    if (Heightmap::couches == couches) return;
    Heightmap::couches = couches;
    for (Sim3DWidget *w : instances()) {
        w->startCheckpoints();           // les états gardés n'ont pas les creux : recalcul
        w->m_hmapVBODirty = true;
        w->onRebuildHeightmap();
        w->update();
    }
}

void Sim3DWidget::invalidateCheckpoints()
{
    ++m_matVer;
    ++m_ckptGen;
    if (m_ckptFuture.isRunning()) m_ckptFuture.waitForFinished();
    QMutexLocker ck(&m_ckptMutex);
    m_ckpts.clear(); m_ckptRes = 0;
    m_finalFine = Heightmap(); m_finalFineValid = false;
}

// Calcule en tâche de fond, sur la grille légère, l'état de la pièce à
// intervalles réguliers du programme (~100 Mo au maximum).
void Sim3DWidget::startCheckpoints()
{
    invalidateCheckpoints();
    if (!m_stock.valid || m_moves.isEmpty() || m_animRes < 2) return;
    const int gen = m_ckptGen.load();
    const int res = m_animRes;
    const QVector<SimMove> moves = m_moves;          // copie partagée
    const StockData st = m_stock;
    qint64 total = 0;
    for (const SimMove &mv : moves) if (mv.kind == SimMove::Cut) total += qMax(0, int(mv.pts.size()) - 1);
    if (total <= 0) return;
    const double perCk = double(res) * res * 8.0;
    const int nCk = qBound(6, int(100e6 / perCk), 48);
    const qint64 interval = qMax<qint64>(150, total / nCk);
    const int fineRes = m_hmapRes;
    m_ckptFuture = QtConcurrent::run([this, gen, res, fineRes, moves, st, interval]{
        Heightmap hm; hm.res = res; initMatiere(hm, st);
        QVector<HmCkpt> local;
        qint64 acc = 0;
        for (int mi = 0; mi < moves.size(); ++mi) {
            if (m_ckptGen.load() != gen) return;
            const SimMove &mv = moves[mi];
            if (mv.kind != SimMove::Cut) continue;
            const ToolInfo ti = resolveToolInfo(mv.toolT);
            for (int i = 1; i < mv.pts.size(); ++i) hm.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
            acc += qMax(0, int(mv.pts.size()) - 1);
            if (acc >= interval) { acc = 0; HmCkpt c; c.next = mi + 1; c.hm = hm; local.push_back(std::move(c)); }
        }
        {
            QMutexLocker ck(&m_ckptMutex);
            if (m_ckptGen.load() != gen) return;
            m_ckpts = std::move(local); m_ckptRes = res;
            if (m_finalFineValid) return;               // déjà calculée par ailleurs
        }
        if (fineRes <= res) return;
        Heightmap fh; fh.res = fineRes; initMatiere(fh, st);
        qint64 tot = 0, fait = 0;
        for (const SimMove &mv : moves) if (mv.kind == SimMove::Cut) tot += qMax(0, int(mv.pts.size()) - 1);
        m_ckptFineProg.store(0);
        for (int mi = 0; mi < moves.size(); ++mi) {
            if (m_ckptGen.load() != gen) { m_ckptFineProg.store(-1); return; }
            const SimMove &mv = moves[mi];
            if (mv.kind != SimMove::Cut) continue;
            const ToolInfo ti = resolveToolInfo(mv.toolT);
            for (int i = 1; i < mv.pts.size(); ++i) fh.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
            fait += qMax(0, int(mv.pts.size()) - 1);
            if (tot > 0) m_ckptFineProg.store(int(fait * 100 / tot));
        }
        m_ckptFineProg.store(-1);
        QMutexLocker ck(&m_ckptMutex);
        if (m_ckptGen.load() == gen && !m_finalFineValid) { m_finalFine = std::move(fh); m_finalFineValid = true; }
    });
}

// ═══════════════════════════════════════════════════════════════
//  Loupe : la zone visible recalculée en grille fine
// ═══════════════════════════════════════════════════════════════
QVector<float> Sim3DWidget::camKey() const
{
    return { m_azimuth, m_elevation, m_dist, m_pivot.x(), m_pivot.y(), m_pivot.z(),
             m_ortho ? 1.f : 0.f, float(width()), float(height()) };
}

void Sim3DWidget::cancelLoupe()
{
    ++m_lpGen;
    if (m_lpFuture.isRunning()) m_lpFuture.waitForFinished();
}

void Sim3DWidget::computeLoupe()
{
    if (m_playing || m_rwMul > 0 || m_sliderDrag || !m_stock.valid || m_moves.isEmpty()) return;
    if (m_lpFuture.isRunning()) { m_lpTimer->start(); return; }   // on réessaiera
    const QVector<float> cam = camKey();
    const int ver = m_matVer.load();
    if (cam == m_lpBuiltCam && ver == m_lpVerBuilt && m_lpValid) return;

    // ── Zone visible : rayons écran → plans du dessus et du fond du brut
    const QMatrix4x4 inv = (m_proj * m_view).inverted();
    const float zT = m_stock.zMax, zB = zBasMatiere();
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    bool any = false;
    for (int sy = 0; sy <= 8; ++sy)
        for (int sx = 0; sx <= 8; ++sx) {
            const float nX = -1.f + 2.f * sx / 8.f, nY = -1.f + 2.f * sy / 8.f;
            QVector4D a = inv * QVector4D(nX, nY, -1.f, 1.f), b = inv * QVector4D(nX, nY, 1.f, 1.f);
            if (qAbs(a.w()) < 1e-9f || qAbs(b.w()) < 1e-9f) continue;
            const QVector3D o = a.toVector3D() / a.w(), d = b.toVector3D() / b.w() - o;
            if (qAbs(d.z()) < 1e-9f) continue;
            for (float zp : { zT, zB }) {
                const float t = (zp - o.z()) / d.z();
                if (t < 0.f || t > 1.f) continue;
                const QVector3D p = o + d * t;
                x0 = qMin(x0, p.x()); x1 = qMax(x1, p.x()); y0 = qMin(y0, p.y()); y1 = qMax(y1, p.y());
                any = true;
            }
        }
    m_lpBuiltCam = cam;
    if (!any) { m_lpVerBuilt = ver; if (m_lpValid) { m_lpValid = false; update(); } return; }
    const float mx = 0.04f * (x1 - x0), my = 0.04f * (y1 - y0);
    x0 = qMax(m_hmap.xMin, x0 - mx); x1 = qMin(m_hmap.xMax, x1 + mx);
    y0 = qMax(m_hmap.yMin, y0 - my); y1 = qMin(m_hmap.yMax, y1 + my);
    // Vue rasante : la zone visible file jusqu'au fond de la pièce. On ne
    // garde que l'entourage du centre de l'écran (le pivot), sur 1,5 fois
    // la largeur visible à cette distance : c'est là que se fait le zoom.
    {
        const float mmPx0 = (m_ortho ? 0.70f : 0.443f) * m_dist / float(qMax(1, height()));
        const float hw = 0.75f * mmPx0 * float(qMax(width(), height()));
        x0 = qMax(x0, m_pivot.x() - hw); x1 = qMin(x1, m_pivot.x() + hw);
        y0 = qMax(y0, m_pivot.y() - hw); y1 = qMin(y1, m_pivot.y() + hw);
    }
    if (x1 - x0 < 0.05f || y1 - y0 < 0.05f) { m_lpVerBuilt = ver; if (m_lpValid) { m_lpValid = false; update(); } return; }

    // ── Finesse visée : ~0,7 pixel par case, sans descendre sous 0,005 mm
    const float globalCell = (m_hmap.xMax - m_hmap.xMin) / float(qMax(2, m_hmapRes) - 1);
    const float mmPerPx = (m_ortho ? 0.70f : 0.443f) * m_dist / float(qMax(1, height()));
    const float target  = qMax(0.001f, 0.7f * mmPerPx);
    const float span    = qMax(x1 - x0, y1 - y0);
    const int   LR      = qBound(256, int(ceilf(span / target)) + 1, 1536);
    const float lCell   = span / float(LR - 1);
    if (lCell > globalCell / 1.4f) {                  // pas assez de gain : pas de loupe
        m_lpVerBuilt = ver; if (m_lpValid) { m_lpValid = false; update(); }
        return;
    }

    // ── Calcul en tâche de fond, uniquement des passes qui touchent la zone
    const int gen = ++m_lpGen;
    const QVector<SimMove> moves = m_moves;
    const int upTo = m_curMove, seg = m_curSeg;
    const bool partial = (m_curSeg > 0 || m_curSegT > 0.f) && m_curMove < m_moves.size();
    const QVector3D tp = m_toolPos;
    const StockData st = m_stock;
    const QRectF reg(QPointF(x0, y0), QPointF(x1, y1));
    m_lpFuture = QtConcurrent::run([this, gen, ver, moves, upTo, seg, partial, tp, st, reg, LR]{
        Heightmap lp; lp.res = LR;
        initMatiereZone(lp, st, float(reg.left()), float(reg.right()), float(reg.top()), float(reg.bottom()));
        const float rx0 = float(reg.left()), rx1 = float(reg.right()), ry0 = float(reg.top()), ry1 = float(reg.bottom());
        auto touches = [&](const QVector3D &a, const QVector3D &b, float r){
            return qMax(a.x(), b.x()) + r >= rx0 && qMin(a.x(), b.x()) - r <= rx1
                && qMax(a.y(), b.y()) + r >= ry0 && qMin(a.y(), b.y()) - r <= ry1; };
        const int lim = qMin(upTo, int(moves.size()));
        int n = 0;
        for (int mi = 0; mi < lim; ++mi) {
            if (m_lpGen.load() != gen) return;
            const SimMove &mv = moves[mi];
            if (mv.kind != SimMove::Cut) continue;
            const ToolInfo ti = resolveToolInfo(mv.toolT);
            const float r = ti.r + 1.f;
            for (int i = 1; i < mv.pts.size(); ++i) {
                if (touches(mv.pts[i-1], mv.pts[i], r)) lp.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
                if ((++n & 31) == 0 && m_lpGen.load() != gen) return;
            }
        }
        if (partial && upTo < moves.size()) {       // morceau du déplacement en cours
            const SimMove &mv = moves[upTo];
            if (mv.kind == SimMove::Cut && mv.pts.size() >= 2) {
                const ToolInfo ti = resolveToolInfo(mv.toolT);
                const int sMax = qMin(seg, int(mv.pts.size()) - 1);
                for (int i = 1; i <= sMax; ++i) lp.cutSegment(mv.pts[i-1], mv.pts[i], ti, mv.toolT);
                if (sMax < mv.pts.size()) lp.cutSegment(mv.pts[sMax], tp, ti, mv.toolT);
            }
        }
        {
            QMutexLocker lk(&m_hmapMutex);
            if (m_lpGen.load() != gen) return;
            m_loupe = std::move(lp);
            m_lpRegion = reg;
            m_lpVerBuilt = ver;
            m_lpValid = true;
            m_lpUploaded = false;
        }
        QMetaObject::invokeMethod(this, "update", Qt::QueuedConnection);
    });
}

// ═══════════════════════════════════════════════════════════════
//  Mesure au survol (comme la simulation TNC 640) : le point de la
//  pièce sous la souris, ses coordonnées pièce et l'outil qui l'a usiné.
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::leaveEvent(QEvent *e)
{
    m_hoverValid = false; updateHoverLabel(); update();
    QOpenGLWidget::leaveEvent(e);
}

void Sim3DWidget::updateHover(const QPoint &sp)
{
    m_hoverValid = false;
    if (m_stock.valid && !m_hmap.data.empty() && m_hmap.res >= 3) {
        const QVector3D p = pickSurface(sp);
        const bool inside = p.x() >= m_stock.xMin - 1e-3f && p.x() <= m_stock.xMax + 1e-3f
                         && p.y() >= m_stock.yMin - 1e-3f && p.y() <= m_stock.yMax + 1e-3f;
        if (inside && !p.isNull()) {
            const Heightmap &h = m_hmap;
            const float fx = (p.x() - h.xMin) / (h.xMax - h.xMin) * (h.res - 1);
            const float fy = (p.y() - h.yMin) / (h.yMax - h.yMin) * (h.res - 1);
            const int i = qBound(1, int(fx + 0.5f), h.res - 2), j = qBound(1, int(fy + 0.5f), h.res - 2);
            const float cw = (h.xMax - h.xMin) / (h.res - 1), ch = (h.yMax - h.yMin) / (h.res - 1);
            // Normale : différences centrées sur 2 cases (paroi verticale = normale horizontale)
            const int k = 2;
            const int i0 = qMax(0, i - k), i1 = qMin(h.res - 1, i + k), j0 = qMax(0, j - k), j1 = qMin(h.res - 1, j + k);
            const float dzdx = (h.safe(i1, j) - h.safe(i0, j)) / ((i1 - i0) * cw);
            const float dzdy = (h.safe(i, j1) - h.safe(i, j0)) / ((j1 - j0) * ch);
            QVector3D n(-dzdx, -dzdy, 1.f);
            if (std::abs(dzdx) > 20.f || std::abs(dzdy) > 20.f) n.setZ(0.f);   // paroi
            m_hoverN  = n.normalized();
            m_hoverPt = p;
            m_hoverT  = h.toolMap.empty() ? 0 : h.toolMap[size_t(i) * h.res + j];
            m_hoverValid = true;
        }
    }
    updateHoverLabel();
    update();
}

void Sim3DWidget::updateHoverLabel()
{
    if (!m_hoverLbl) return;
    if (!m_measureMode || !m_hoverValid) { m_hoverLbl->hide(); return; }
    // Couleur de l'outil : la même palette que la pièce simulée
    // (T1 bleu, T2 vert, T3 orange, T4 violet, T5 cyan, T6 jaune, T7 rose, T8 vert d'eau)
    static const QColor pal[8] = { QColor(89,140,230), QColor(102,199,115), QColor(242,153,64),
                                   QColor(173,115,224), QColor(77,199,209), QColor(235,209,77),
                                   QColor(224,102,115), QColor(128,173,140) };
    const QColor col = (m_hoverT > 0) ? pal[(m_hoverT - 1) % 8].lighter(115) : QColor(170, 176, 190);
    // Bandeau sombre (comme la barre de lecture), bordure et texte à la couleur de l'outil
    m_hoverLbl->setStyleSheet(QString("QLabel{background:rgba(15,15,22,215);border:1px solid %1;border-radius:5px;"
                                      "font-family:'Consolas','Courier New',monospace;font-size:13px;padding:4px 12px;}")
                              .arg(col.name()));
    const QString l1 = QString::asprintf("X~ %+10.3f   Y~ %+10.3f   Z~ %+10.3f MM",
                                         m_hoverPt.x(), m_hoverPt.y(), m_hoverPt.z());
    QString l2;
    if (m_hoverT > 0) {
        const ToolData *td = ToolDatabase::instance().toolByT(m_hoverT);
        l2 = QString("T%1 %2").arg(m_hoverT).arg(td ? td->description.toHtmlEscaped() : QString());
    } else l2 = QStringLiteral("T0  -");                        // brut, pas encore usiné
    m_hoverLbl->setText(QString("<span style='color:%1;white-space:pre;'>%2</span><br>"
                                "<span style='color:%1;font-weight:bold;white-space:pre;'>&#9632; %3</span>")
                        .arg(col.name(), l1, l2.trimmed()));
    m_hoverLbl->adjustSize();
    m_hoverLbl->move(qMax(4, (width() - m_hoverLbl->width()) / 2), 8);
    m_hoverLbl->show();
    m_hoverLbl->raise();
}

void Sim3DWidget::drawHoverProbe()
{
    const QVector3D n = m_hoverN, p = m_hoverPt;
    // Taille fixe à l'écran (~14 pixels de rayon), quelle que soit la distance
    const QVector3D eye = m_view.inverted().map(QVector3D(0, 0, 0));
    const float pxMM = m_ortho ? (0.70f * m_dist / float(qMax(1, height())))
                               : (0.443f * (eye - p).length() / float(qMax(1, height())));
    const float r = 14.f * pxMM;
    // Repère du cercle : posé à plat sur la face (perpendiculaire à la normale)
    const QVector3D ref = (std::abs(n.z()) < 0.9f) ? QVector3D(0, 0, 1) : QVector3D(1, 0, 0);
    const QVector3D u = QVector3D::crossProduct(n, ref).normalized();
    const QVector3D v = QVector3D::crossProduct(n, u).normalized();
    const QVector3D c = p + n * (0.6f * pxMM);           // juste au-dessus de la surface

    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glEnable(GL_LINE_SMOOTH);
    // Cercle en pointillés noir / blanc
    glLineWidth(2.5f);
    const int N = 32;
    glBegin(GL_LINES);
    for (int k = 0; k < N; ++k) {
        const float a0 = 2.f * float(M_PI) * k / N, a1 = 2.f * float(M_PI) * (k + 1) / N;
        if (k % 2) glColor4f(1.f, 1.f, 1.f, 0.95f); else glColor4f(0.05f, 0.05f, 0.08f, 0.95f);
        const QVector3D q0 = c + (u * std::cos(a0) + v * std::sin(a0)) * r;
        const QVector3D q1 = c + (u * std::cos(a1) + v * std::sin(a1)) * r;
        glVertex3f(q0.x(), q0.y(), q0.z()); glVertex3f(q1.x(), q1.y(), q1.z());
    }
    glEnd();
    // Palpeur : bille posée sur la surface + tige suivant la normale
    const QVector3D ball = p + n * (2.5f * pxMM), top = p + n * (18.f * pxMM);
    glLineWidth(3.f); glColor4f(0.82f, 0.86f, 0.95f, 1.f);
    glBegin(GL_LINES); glVertex3f(ball.x(), ball.y(), ball.z()); glVertex3f(top.x(), top.y(), top.z()); glEnd();
    glEnable(GL_POINT_SMOOTH); glPointSize(9.f);
    glBegin(GL_POINTS); glColor4f(0.92f, 0.94f, 1.f, 1.f); glVertex3f(ball.x(), ball.y(), ball.z()); glEnd();
    glPointSize(1.f); glLineWidth(1.f);
    glEnable(GL_DEPTH_TEST);
}

// ═══════════════════════════════════════════════════════════════
//  Machine : table, courses, palpeur d'outil (repère pièce)
//   pièce = machine + décalage de l'outil en broche (MachineGeo::off)
//   Le dessus de la table = dessous du brut (le brut est posé dessus).
// ═══════════════════════════════════════════════════════════════
void Sim3DWidget::majAlertesMachine()
{
    const MachineGeo &g = MachineGeo::i();
    const float zt = m_stock.valid ? zBasMatiere() : 0.f;
    double vMax[3] = {0, 0, 0};
    MachineGeo::vitessesMaxi(vMax);
    const double cleV = vMax[0] * 3.0 + vMax[1] * 7.0 + vMax[2] * 11.0;
    if (m_geoVersion == g.version && m_alertGen == m_movesGen && std::fabs(m_alertZt - zt) < 1e-4f
        && std::fabs(m_alertCleV - cleV) < 1e-6) return;
    m_geoVersion = g.version; m_alertGen = m_movesGen; m_alertZt = zt; m_alertCleV = cleV;
    m_alertPts.clear(); m_alertLignes.clear(); m_alertPalpeur = false; m_alertAvance = false;
    m_lgAvance.clear(); m_lgCourse.clear(); m_lgPalpeur.clear(); m_lgPalpeurT.clear(); m_avFMax = 0.0; m_avLim = 0.0;
    if (m_moves.isEmpty()) return;
    // 28/12/2026 : avance plus grande que la vitesse maxi de la machine (config
    // CNC12). CNC12 la ramènerait à sa vitesse maxi sans rien dire : le programme
    // tourne alors moins vite que prévu. Vitesse maxi des axes qui bougent.
    {
        int nAv = 0;
        const bool po = Unites::pouces();
        for (const SimMove &mv : std::as_const(m_moves)) {
            if (mv.kind == SimMove::Rapid || mv.feed <= 0.f || mv.pts.size() < 2) continue;
            // 01/01/2027 : chaque axe ne parcourt qu'une part du trajet. Une hélice
            // qui descend un peu en Z à F1854 ne demande à Z qu'une petite vitesse :
            // l'ancienne règle (vitesse maxi du plus lent des axes qui bougent)
            // donnait une fausse alerte. Limite = la plus petite, sur chaque
            // segment, de vMax(axe) x longueur / déplacement de l'axe.
            double lim = 0.0;
            int axeLim = -1;                     // axe qui limite (X, Y ou Z)
            for (int k = 1; k < mv.pts.size(); ++k) {
                const QVector3D d = mv.pts[k] - mv.pts[k - 1];
                const double L = d.length();
                if (L < 1e-6) continue;
                for (int a = 0; a < 3; ++a) {
                    const double da = std::fabs(d[a]);
                    if (da < 1e-6 || vMax[a] <= 0.0) continue;
                    const double l = vMax[a] * L / da;
                    if (lim <= 0.0 || l < lim) { lim = l; axeLim = a; }
                }
            }
            if (lim <= 0.0 || mv.feed <= lim * 1.001) continue;
            m_alertAvance = true;
            if (m_lgAvance.size() < 5000) m_lgAvance << mv.lineIdx + 1;
            if (mv.feed > m_avFMax) { m_avFMax = mv.feed; m_avLim = lim; }
            if (++nAv <= 3)
                m_alertLignes << trf(QString::fromUtf8("Ligne %1 : F%2 hors capacité de la machine (axe %4, maxi %3)"))
                                     .arg(mv.lineIdx + 1)
                                     .arg(QString::number(po ? mv.feed / 25.4 : mv.feed, 'f', po ? 1 : 0))
                                     .arg(po ? QString::number(lim / 25.4, 'f', 1) + " in/min"
                                             : QString::number(lim, 'f', 0) + " mm/min")
                                     .arg(QString(QChar("XYZ"[qBound(0, axeLim, 2)])));
        }
        if (nAv > 3) m_alertLignes << trf(QString::fromUtf8("… et %1 autre(s) ligne(s) hors capacité")).arg(nAv - 3);
    }
    // 01/01/2027 : martyr dessiné et l'outil le traverse -> il irait dans la table
    if (m_stock.valid && m_stock.martyr > 0.f) {
        const bool po = Unites::pouces();
        int nM = 0;
        for (const SimMove &mv : std::as_const(m_moves)) {
            float zMinMv = 1e30f; QVector3D pBas;
            for (const QVector3D &p : mv.pts) if (p.z() < zMinMv) { zMinMv = p.z(); pBas = p; }
            if (zMinMv >= zt - 0.001f) continue;
            if (m_alertPts.size() < 200) m_alertPts << pBas;
            if (++nM <= 3)
                m_alertLignes << trf(QString::fromUtf8("Ligne %1 : l'outil traverse le martyr (Z%2, dessous du martyr Z%3)"))
                                     .arg(mv.lineIdx + 1)
                                     .arg(QString::number(po ? zMinMv / 25.4 : zMinMv, 'f', po ? 4 : 3))
                                     .arg(QString::number(po ? zt / 25.4 : zt, 'f', po ? 4 : 3));
        }
        if (nM > 3) m_alertLignes << trf(QString::fromUtf8("… et %1 autre(s) ligne(s) dans la table")).arg(nM - 3);
    }
    if (!g.valide()) return;
    const float ox = g.off.x(), oy = g.off.y();
    const float xMin = float(g.cMin[0]) + ox, xMax = float(g.cMax[0]) + ox;
    const float yMin = float(g.cMin[1]) + oy, yMax = float(g.cMax[1]) + oy;
    const float pcx = float(g.palpX) + ox, pcy = float(g.palpY) + oy;
    const float pr = float(g.palpD) * 0.5f, pTop = zt + float(g.palpH);
    // en haut (G53 Z0, outil courant) : c'est la position de la macro M6 au-dessus du palpeur
    const float zHaut = g.coursesOk ? float(g.cMax[2]) + g.off.z() - 0.5f : 1e9f;
    int nCourse = 0, nPalp = 0;
    for (const SimMove &mv : std::as_const(m_moves)) {
        if (mv.pts.size() < 2) continue;
        const float r = resolveToolInfo(mv.toolT).r;
        bool hors = false, palp = false; QVector3D ph, pp;
        for (int k = 1; k < mv.pts.size() && !(hors && palp); ++k) {
            const QVector3D a = mv.pts[k - 1], b = mv.pts[k];
            const int n = qBound(1, int((b - a).length() / 2.0f) + 1, 400);
            for (int s = 0; s <= n; ++s) {
                const QVector3D q = a + (b - a) * (float(s) / float(n));
                if (!hors && g.coursesOk &&
                    (q.x() < xMin - 0.05f || q.x() > xMax + 0.05f || q.y() < yMin - 0.05f || q.y() > yMax + 0.05f)) {
                    hors = true; ph = q;
                }
                if (!palp && g.palpOk && q.z() < pTop - 0.05f && q.z() < zHaut &&
                    std::hypot(q.x() - pcx, q.y() - pcy) < pr + r) {
                    palp = true; pp = q;
                }
            }
        }
        if (hors) {
            if (m_lgCourse.size() < 5000) m_lgCourse << mv.lineIdx + 1;
            if (m_alertPts.size() < 200) m_alertPts << ph;
            if (++nCourse <= 3) m_alertLignes << trf(QString::fromUtf8("Ligne %1 : hors des courses de la machine")).arg(mv.lineIdx + 1);
        }
        if (palp) {
            m_alertPalpeur = true;
            if (m_lgPalpeur.size() < 5000) { m_lgPalpeur << mv.lineIdx + 1; m_lgPalpeurT << mv.toolT; }
            if (m_alertPts.size() < 200) m_alertPts << pp;
            if (++nPalp <= 3) m_alertLignes << trf(QString::fromUtf8("Ligne %1 : T%2 descend sur le palpeur d'outil")).arg(mv.lineIdx + 1).arg(mv.toolT);
        }
    }
    const int reste = (nCourse - qMin(nCourse, 3)) + (nPalp - qMin(nPalp, 3));
    if (reste > 0) m_alertLignes << trf(QString::fromUtf8("… et %1 autre(s)")).arg(reste);
}

void Sim3DWidget::drawMachine()
{
    majAlertesMachine();
    const MachineGeo &g = MachineGeo::i();
    if (!g.afficher) return;
    // Sans CNC12 / sans prises d'origine : seul l'aperçu de la page Configuration
    // dessine quand même la machine (repère machine = repère pièce, broche au repos)
    const bool horsLigne = !g.valide();
    if (horsLigne && !(m_apercuHorsLigne && MachineModel::i().pret())) return;
    const float ox = horsLigne ? 0.f : g.off.x(), oy = horsLigne ? 0.f : g.off.y(), oz = horsLigne ? 0.f : g.off.z();
    float zt = m_stock.valid ? zBasMatiere() : 0.f;
    // Machine réelle : la table est à sa vraie hauteur (nez de broche à
    // « nezHaut » au-dessus de la table quand Z machine = 0), pas sous le brut
    if (MachineModel::i().pret()) {
        // Table fixe : référence = outil en broche de CNC12 (celui qui a servi
        // à prendre l'origine Z) ; seul l'ensemble broche bouge si l'outil change
        const int tRef = m_liveToolT > 0 ? m_liveToolT : outilAffiche();
        zt = oz + resolveToolInfo(tRef).sortie - MachineModel::i().nezHaut;
        // Le brut est posé sur la table : jamais de table au-dessus du dessous
        // du brut (sortie d'outil inconnue ou approximative dans le tableau)
        if (m_stock.valid) zt = qMin(zt, zBasMatiere());
    }
    glDisable(GL_LIGHTING); glDisable(GL_CULL_FACE); glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE);

    // ── Machine réelle (assemblage Fusion) : bâti, portique, chariot, Z, table M12 ──
    const bool modele = MachineModel::i().pret();
    if (modele) drawModeleMachine(ox, oy, oz, zt);
    // ── Table (le dessus un poil sous le brut : pas de scintillement) ──
    if (!modele) {
        const float x0 = float(g.coinX()) + ox, x1 = x0 + float(g.tableL);
        const float y1 = float(g.coinY()) + oy, y0 = y1 - float(g.tableW);
        const float z1 = zt - 0.05f, z0 = zt - float(qMax(1.0, g.tableEp));
        glBegin(GL_QUADS);
        glColor3f(0.62f, 0.55f, 0.43f);                                  // dessus
        glVertex3f(x0, y0, z1); glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
        glColor3f(0.48f, 0.42f, 0.33f);                                  // chants
        glVertex3f(x0, y0, z0); glVertex3f(x1, y0, z0); glVertex3f(x1, y0, z1); glVertex3f(x0, y0, z1);
        glVertex3f(x0, y1, z0); glVertex3f(x1, y1, z0); glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
        glColor3f(0.42f, 0.37f, 0.29f);
        glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0); glVertex3f(x0, y1, z1); glVertex3f(x0, y0, z1);
        glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0); glVertex3f(x1, y1, z1); glVertex3f(x1, y0, z1);
        glColor3f(0.30f, 0.27f, 0.22f);                                  // dessous
        glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0); glVertex3f(x1, y1, z0); glVertex3f(x1, y0, z0);
        glEnd();
        glColor3f(0.20f, 0.18f, 0.15f); glLineWidth(1.2f);
        glBegin(GL_LINE_LOOP); glVertex3f(x0, y0, z1); glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1); glEnd();
    }

    // ── Courses (boîte en pointillé, position de la pointe de l'outil en broche) ──
    // Sans prises d'origine : courses de machine.json, centrées sur la broche au repos
    const MachineModel &mmc = MachineModel::i();
    const bool coursesCfg = horsLigne && mmc.coursesCfgOk;
    if ((g.coursesOk && !horsLigne) || coursesCfg) {
        const QVector3D cc = mmc.coursesCfg, tp = m_toolPos;
        const float a[3] = { coursesCfg ? tp.x() - cc.x() * 0.5f : float(g.cMin[0]) + ox,
                             coursesCfg ? tp.y() - cc.y() * 0.5f : float(g.cMin[1]) + oy,
                             coursesCfg ? tp.z() - cc.z()        : float(g.cMin[2]) + oz };
        const float b[3] = { coursesCfg ? tp.x() + cc.x() * 0.5f : float(g.cMax[0]) + ox,
                             coursesCfg ? tp.y() + cc.y() * 0.5f : float(g.cMax[1]) + oy,
                             coursesCfg ? tp.z()                 : float(g.cMax[2]) + oz };
        glEnable(GL_LINE_STIPPLE); glLineStipple(3, 0xAAAA);
        glColor3f(0.55f, 0.75f, 0.95f); glLineWidth(1.0f);
        glBegin(GL_LINES);
        for (int j = 0; j < 2; ++j) for (int k = 0; k < 2; ++k) {
            const float X = j ? b[0] : a[0], Y = j ? b[1] : a[1], Yk = k ? b[1] : a[1], Z = k ? b[2] : a[2];
            glVertex3f(a[0], Y, Z);  glVertex3f(b[0], Y, Z);      // arêtes en X
            glVertex3f(X, a[1], Z);  glVertex3f(X, b[1], Z);      // arêtes en Y
            glVertex3f(X, Yk, a[2]); glVertex3f(X, Yk, b[2]);     // arêtes en Z
        }
        glEnd();
        glDisable(GL_LINE_STIPPLE);
    }

    // ── Palpeur d'outil (cylindre ; rouge si un outil descend dessus) ──
    if (g.palpOk) {
        const float cx = float(g.palpX) + ox, cy = float(g.palpY) + oy;
        const float r = float(g.palpD) * 0.5f, h0 = zt, h1 = zt + float(g.palpH);
        const int N = 32;
        if (m_alertPalpeur) glColor3f(0.90f, 0.20f, 0.18f); else glColor3f(0.85f, 0.45f, 0.20f);
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= N; ++i) {
            const float t = float(i) * 2.f * float(M_PI) / N;
            const float sh = 0.75f + 0.25f * std::cos(t - 0.8f);
            if (m_alertPalpeur) glColor3f(0.90f * sh, 0.20f * sh, 0.18f * sh); else glColor3f(0.85f * sh, 0.45f * sh, 0.20f * sh);
            glVertex3f(cx + r * std::cos(t), cy + r * std::sin(t), h0);
            glVertex3f(cx + r * std::cos(t), cy + r * std::sin(t), h1);
        }
        glEnd();
        glColor3f(m_alertPalpeur ? 1.0f : 0.95f, m_alertPalpeur ? 0.45f : 0.65f, 0.40f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(cx, cy, h1);
        for (int i = 0; i <= N; ++i) {
            const float t = float(i) * 2.f * float(M_PI) / N;
            glVertex3f(cx + r * std::cos(t), cy + r * std::sin(t), h1);
        }
        glEnd();
    }

    // ── Points en alerte ──
    if (!m_alertPts.isEmpty()) {
        glDisable(GL_DEPTH_TEST);
        glPointSize(9.f); glColor3f(1.0f, 0.15f, 0.15f);
        glBegin(GL_POINTS);
        for (const QVector3D &p : std::as_const(m_alertPts)) glVertex3f(p.x(), p.y(), p.z());
        glEnd();
        glPointSize(1.f);
        glEnable(GL_DEPTH_TEST);
    }
    glLineWidth(1.f);
    glEnable(GL_LIGHTING);
}

// Longueur de l'outil en broche (pour placer le nez de broche au-dessus)
// Outil affiché : en direct (Manuel/Exécution) l'outil en broche de CNC12,
// en simulation celui du programme au déplacement courant. Le même sert à
// dessiner la fraise ET à placer le nez de broche (sinon la broche flotte).
int Sim3DWidget::outilAffiche() const
{
    const bool direct = m_liveClock.isValid();
    if (m_moves.isEmpty()) return m_liveToolT;
    if (direct && m_liveToolT > 0) return m_liveToolT;
    int mi = qMin(m_curMove, int(m_moves.size()) - 1);
    while (mi > 0 && m_moves[mi].toolT <= 0) --mi;
    if (m_moves[mi].toolT > 0) return m_moves[mi].toolT;
    for (int k = mi; k < m_moves.size(); ++k)            // début : premier outil appelé
        if (m_moves[k].toolT > 0) return m_moves[k].toolT;
    return 0;
}

float Sim3DWidget::longueurOutilCourant() const
{
    return resolveToolInfo(outilAffiche()).sortie;
}

// Machine de Jb : pièces exportées de Fusion (machine/*.ezm). Le portique suit
// Y machine, le chariot X, l'ensemble broche Z ; le nez de broche tombe pile
// au-dessus de la fraise. La table est placée d'après le palpeur (G30 P3).
QVector2D Sim3DWidget::decalageFraiseuse() const
{
    MachineModel &mm = MachineModel::i();
    const MachineGeo &g = MachineGeo::i();
    if (!g.afficher || !mm.pret() || !mm.colonne) return {};
    const bool horsLigne = !g.valide();
    if (horsLigne && !m_apercuHorsLigne) return {};
    const float ox = horsLigne ? 0.f : g.off.x(), oy = horsLigne ? 0.f : g.off.y(), oz = horsLigne ? 0.f : g.off.z();
    QVector2D tc;
    if (!g.valide())                      tc = QVector2D(0.f, 0.f);
    else if (g.palpOk && mm.palpeurConnu) tc = QVector2D(float(g.palpX) - mm.palpeurStep.x(), float(g.palpY) - mm.palpeurStep.y());
    else if (mm.centreConnu)              tc = mm.centreMachine;
    else tc = QVector2D(float(g.coinX() + g.tableL * 0.5), float(g.coinY() - g.tableW * 0.5));
    const QVector3D mach = m_toolPos - QVector3D(ox, oy, oz);
    return QVector2D(mach.x() - (mm.nez.x() + tc.x()), mach.y() - (mm.nez.y() + tc.y()));
}

void Sim3DWidget::drawModeleMachine(float ox, float oy, float oz, float zt)
{
    MachineModel &mm = MachineModel::i();
    const MachineGeo &g = MachineGeo::i();
    // Envoi des maillages à la carte graphique (une fois par vue)
    if (m_mmVersion != mm.version) {
        for (int k = 0; k < MachineModel::NbPieces; ++k) {
            const MachineModel::Maillage &m = mm.pieces[k];
            if (m.i.isEmpty()) { m_mmN[k] = 0; continue; }
            if (!m_mmVbo[k]) { glGenBuffers(1, &m_mmVbo[k]); glGenBuffers(1, &m_mmIbo[k]); }
            glBindBuffer(GL_ARRAY_BUFFER, m_mmVbo[k]);
            glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(float), m.v.constData(), GL_STATIC_DRAW);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_mmIbo[k]);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * sizeof(quint32), m.i.constData(), GL_STATIC_DRAW);
            m_mmN[k] = m.i.size();
            m_mmPas[k] = m.pas;
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        m_mmVersion = mm.version;
    }
    // Centre de la table (repère machine) : d'après le palpeur s'il est connu
    QVector2D tc;
    // Priorité : palpeur d'outil (G30 P3) + sa position sur la table, puis
    // centre de table relevé (Configuration > Machine > Calage), puis coin des courses.
    // Sans prises d'origine (aperçu sans CNC12) : rien de la machine réelle,
    // broche au repos au centre de la table.
    if (!g.valide())                 tc = QVector2D(0.f, 0.f);
    else if (g.palpOk && mm.palpeurConnu) tc = QVector2D(float(g.palpX) - mm.palpeurStep.x(), float(g.palpY) - mm.palpeurStep.y());
    else if (mm.centreConnu)         tc = mm.centreMachine;
    else tc = QVector2D(float(g.coinX() + g.tableL * 0.5), float(g.coinY() - g.tableW * 0.5));
    const QVector3D T(tc.x() + ox, tc.y() + oy, zt);                 // centre du dessus de table (repère pièce)
    const QVector3D mach = m_toolPos - QVector3D(ox, oy, oz);         // position machine de l'outil
    const float Xs = mm.nez.x() + tc.x(), Ys = mm.nez.y() + tc.y();   // position machine du modèle Fusion
    const float dz = (m_toolPos.z() + longueurOutilCourant()) - (mm.nez.z() + zt);
    const QVector3D dep[MachineModel::NbPieces] = {
        {0, 0, 0},                                        // bâti
        mm.colonne ? QVector3D(mach.x() - Xs, 0, 0)       // fraiseuse : selle en X
                   : QVector3D(0, mach.y() - Ys, 0),     // portique : Y
        {mach.x() - Xs, mach.y() - Ys, 0},                // chariot : X (+ Y)
        {mach.x() - Xs, mach.y() - Ys, dz},               // broche : Z
        {0, 0, 0}, {0, 0, 0.02f}, {0, 0, 0.02f} };        // table, taraudages, chanfreins
    const float coul[MachineModel::NbPieces][3] = {
        {0.40f, 0.43f, 0.47f}, {0.64f, 0.68f, 0.73f}, {0.55f, 0.59f, 0.64f},
        {0.30f, 0.32f, 0.35f}, {0.56f, 0.58f, 0.62f}, {0.10f, 0.10f, 0.11f},     // table acier
        {0.78f, 0.80f, 0.83f} };
    glEnable(GL_LIGHTING); glEnable(GL_COLOR_MATERIAL); glEnable(GL_NORMALIZE);
    glEnable(GL_DEPTH_TEST);
    glEnableClientState(GL_VERTEX_ARRAY); glEnableClientState(GL_NORMAL_ARRAY);
    for (int k = 0; k < MachineModel::NbPieces; ++k) {
        if (m_mmN[k] <= 0) continue;
        glColor3f(coul[k][0], coul[k][1], coul[k][2]);
        glPushMatrix();
        glTranslatef(T.x() + dep[k].x(), T.y() + dep[k].y(), T.z() + dep[k].z());
        glBindBuffer(GL_ARRAY_BUFFER, m_mmVbo[k]);
        const int st = m_mmPas[k] * 4;
        glVertexPointer(3, GL_FLOAT, st, reinterpret_cast<void*>(0));
        glNormalPointer(GL_FLOAT, st, reinterpret_cast<void*>(12));
        if (m_mmPas[k] >= 9) {                       // couleur de chaque pièce (rails, vis, patins…)
            glEnableClientState(GL_COLOR_ARRAY);
            glColorPointer(3, GL_FLOAT, st, reinterpret_cast<void*>(24));
        } else glDisableClientState(GL_COLOR_ARRAY);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_mmIbo[k]);
        glDrawElements(GL_TRIANGLES, m_mmN[k], GL_UNSIGNED_INT, nullptr);
        glPopMatrix();
    }
    glBindBuffer(GL_ARRAY_BUFFER, 0); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glDisableClientState(GL_VERTEX_ARRAY); glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glDisable(GL_NORMALIZE);
    glDisable(GL_LIGHTING);
}

void Sim3DWidget::drawAlertesTexte()
{
    m_alertRect = QRect();
    if (m_alertLignes.isEmpty() || (!MachineGeo::i().afficher && !m_alertAvance)) return;
    QPainter p(this);
    const QString invite = trf(QString::fromUtf8("▶ Toucher ici : compte rendu et solutions"));
    QFont f = p.font(); f.setPointSizeF(10.5); f.setBold(true); p.setFont(f);
    const QFontMetrics fm(f);
    int w = 0;
    for (const QString &s : std::as_const(m_alertLignes)) w = qMax(w, fm.horizontalAdvance(s));
    w = qMax(w, fm.horizontalAdvance(invite));
    const int h = fm.height() * int(m_alertLignes.size() + 2) + 12;
    const QRect r(10, 10, w + 24, h);
    m_alertRect = r;
    p.fillRect(r, QColor(120, 10, 10, 215));
    p.setPen(QColor(255, 230, 120));
    int y = r.top() + 6 + fm.ascent();
    p.drawText(r.left() + 12, y, TRF("⚠ ALERTE MACHINE"));
    p.setPen(Qt::white);
    for (const QString &s : std::as_const(m_alertLignes)) { y += fm.height(); p.drawText(r.left() + 12, y, s); }
    p.setPen(QColor(255, 230, 120));
    y += fm.height(); p.drawText(r.left() + 12, y, invite);
    p.end();
}

// Compte rendu des alertes (30/12/2026, Jb) : pour chaque type d'alerte, ce qui
// se passe, la conséquence, la solution et les lignes concernées.
void Sim3DWidget::montrerCompteRenduAlertes()
{
    majAlertesMachine();
    const bool po = Unites::pouces();
    auto lignes = [](const QList<int> &l) {
        QStringList t;
        for (int k = 0; k < l.size() && k < 60; ++k) t << QString::number(l[k]);
        QString s = t.join(", ");
        if (l.size() > 60) s += QString::fromUtf8(" …");
        return s;
    };
    auto vit = [po](double v) {
        return po ? QString::number(v / 25.4, 'f', 1) + " in/min" : QString::number(v, 'f', 0) + " mm/min";
    };
    auto section = [&](const QString &titre, const QString &couleur, int n, const QString &quoi,
                       const QString &consequence, const QString &solution, const QString &lg) {
        return QString("<h3 style='color:%1;margin-bottom:2px;'>%2 &nbsp;<span style='color:#555;font-weight:normal;'>(%3)</span></h3>"
                       "<p style='margin:2px 0;'><b>%4</b> %5</p>"
                       "<p style='margin:2px 0;'><b>%6</b> %7</p>"
                       "<p style='margin:2px 0;'><b>%8</b> %9</p>"
                       "<p style='margin:2px 0 10px 0;color:#444;'><b>%10</b> %11</p>")
            .arg(couleur, titre.toHtmlEscaped(), trf(QString::fromUtf8("%1 ligne(s)")).arg(n),
                 trf(QString::fromUtf8("Ce qui se passe :")), quoi.toHtmlEscaped(),
                 trf(QString::fromUtf8("Conséquence :")), consequence.toHtmlEscaped(),
                 trf(QString::fromUtf8("Solution :")), solution.toHtmlEscaped(),
                 trf(QString::fromUtf8("Lignes du G-code :")), lg);
    };
    QString html;
    // Le plus grave d'abord
    if (!m_lgCourse.isEmpty())
        html += section(trf(QString::fromUtf8("Hors des courses de la machine")), "#B00000", m_lgCourse.size(),
            trf(QString::fromUtf8("L'outil doit aller plus loin que les fins de course de la machine, avec l'origine pièce actuelle.")),
            trf(QString::fromUtf8("CNC12 s'arrête en cours d'usinage (fin de course logicielle) : pièce non terminée.")),
            trf(QString::fromUtf8("Déplacez l'origine pièce ou la pièce sur la table, ou réduisez le brut / les déplacements du programme. Vérifiez aussi les courses dans le Wizard de CNC12.")),
            lignes(m_lgCourse));
    if (!m_lgPalpeur.isEmpty()) {
        QStringList outils;
        for (int t : std::as_const(m_lgPalpeurT)) { const QString s = "T" + QString::number(t); if (!outils.contains(s)) outils << s; }
        html += section(trf(QString::fromUtf8("Descend sur le palpeur d'outil")), "#B00000", m_lgPalpeur.size(),
            trf(QString::fromUtf8("L'outil (%1) passe sous le dessus du palpeur d'outil, à sa place sur la table.")).arg(outils.join(", ")),
            trf(QString::fromUtf8("Collision : outil et palpeur abîmés.")),
            trf(QString::fromUtf8("Éloignez la pièce ou l'origine pièce du palpeur, ou réduisez la zone usinée. Vérifiez la position du palpeur dans Réglages machine.")),
            lignes(m_lgPalpeur));
    }
    if (!m_lgAvance.isEmpty())
        html += section(trf(QString::fromUtf8("Hors capacité de la machine")), "#C06000", m_lgAvance.size(),
            trf(QString::fromUtf8("Avance demandée jusqu'à %1, la machine est limitée à %2 sur ces axes (config CNC12).")).arg(vit(m_avFMax), vit(m_avLim)),
            trf(QString::fromUtf8("CNC12 ramène l'avance à %1 sans prévenir : l'usinage est plus lent que prévu et l'avance par dent réelle plus faible (l'outil peut talonner au lieu de couper).")).arg(vit(m_avLim)),
            trf(QString::fromUtf8("Baissez l'avance du bloc, ou baissez la vitesse de broche pour garder la bonne avance par dent (Données de coupe). Ou augmentez la vitesse maxi des axes dans le Wizard si la machine le permet.")),
            lignes(m_lgAvance));
    if (html.isEmpty())
        html = "<p>" + trf(QString::fromUtf8("Aucune alerte : le programme reste dans les capacités de la machine.")).toHtmlEscaped() + "</p>";

    QDialog dlg(this);
    dlg.setWindowTitle(trf(QString::fromUtf8("Compte rendu des alertes machine")));
    dlg.resize(760, 560);
    auto *v = new QVBoxLayout(&dlg);
    auto *tb = new QTextBrowser;
    tb->setHtml("<div style='font-size:15px;'>" + html + "</div>");
    v->addWidget(tb);
    auto *bOk = new QPushButton(trf(QString::fromUtf8("Fermer")));
    bOk->setMinimumHeight(44);
    connect(bOk, &QPushButton::clicked, &dlg, &QDialog::accept);
    v->addWidget(bOk);
    dlg.exec();
}
