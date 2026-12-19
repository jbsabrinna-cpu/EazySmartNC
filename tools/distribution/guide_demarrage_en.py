from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer,
                                Image, Table, TableStyle, PageBreak, KeepTogether)
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from PIL import Image as PImage

D = "/usr/share/fonts/truetype/dejavu/"
pdfmetrics.registerFont(TTFont("S", D + "DejaVuSans.ttf"))
pdfmetrics.registerFont(TTFont("SB", D + "DejaVuSans-Bold.ttf"))
pdfmetrics.registerFont(TTFont("SI", D + "DejaVuSans-Oblique.ttf"))
pdfmetrics.registerFontFamily("S", normal="S", bold="SB", italic="SI", boldItalic="SB")

IMG = "/home/claude/eazysmartnc/docs/images/"
VERT = colors.HexColor("#2f6b4f")
GRIS = colors.HexColor("#4a5058")
ROUGE = colors.HexColor("#b3261e")

st = {
    "h1": ParagraphStyle("h1", fontName="SB", fontSize=17, leading=21, textColor=VERT, spaceBefore=4, spaceAfter=8),
    "h2": ParagraphStyle("h2", fontName="SB", fontSize=12.5, leading=16, textColor=GRIS, spaceBefore=10, spaceAfter=4),
    "p": ParagraphStyle("p", fontName="S", fontSize=10, leading=14.2, spaceAfter=5),
    "li": ParagraphStyle("li", fontName="S", fontSize=10, leading=14, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cap": ParagraphStyle("cap", fontName="SI", fontSize=8.5, leading=11, textColor=GRIS, alignment=1, spaceAfter=8),
    "box": ParagraphStyle("box", fontName="S", fontSize=10, leading=14),
    "boxt": ParagraphStyle("boxt", fontName="SB", fontSize=11, leading=15, spaceAfter=3),
}
W = A4[0] - 40 * mm


def P(t, s="p"): return Paragraph(t, st[s])
def L(items): return [Paragraph(i, st["li"], bulletText="•") for i in items]
def N(items, d=1): return [Paragraph(i, st["li"], bulletText=f"{k}.") for k, i in enumerate(items, d)]


def img(name, legende, largeur=W):
    w, h = PImage.open(IMG + name).size
    hh = largeur * h / w
    return KeepTogether([Spacer(1, 3), Image(IMG + name, largeur, hh), P(legende, "cap")])


def encadre(titre, contenu, couleur, fond):
    cells = [[P(titre, "boxt")]] + [[c] for c in contenu]
    t = Table(cells, colWidths=[W - 2])
    t.setStyle(TableStyle([
        ("BOX", (0, 0), (-1, -1), 1.4, couleur),
        ("BACKGROUND", (0, 0), (-1, -1), fond),
        ("LEFTPADDING", (0, 0), (-1, -1), 9), ("RIGHTPADDING", (0, 0), (-1, -1), 9),
        ("TOPPADDING", (0, 0), (-1, -1), 2), ("BOTTOMPADDING", (0, 0), (-1, -1), 2),
        ("TOPPADDING", (0, 0), (-1, 0), 7), ("BOTTOMPADDING", (0, -1), (-1, -1), 8),
    ]))
    return t


def pied(c, doc):
    c.saveState()
    c.setFont("S", 8); c.setFillColor(GRIS)
    if doc.page > 1:
        c.drawString(20 * mm, 12 * mm, "EazyNC — getting started (test version, December 2026)")
        c.drawRightString(A4[0] - 20 * mm, 12 * mm, str(doc.page))
        c.setStrokeColor(VERT); c.setLineWidth(0.6)
        c.line(20 * mm, A4[1] - 14 * mm, A4[0] - 20 * mm, A4[1] - 14 * mm)
    c.restoreState()


doc = BaseDocTemplate("/home/claude/guide/EazyNC-Getting-started.pdf", pagesize=A4,
                      leftMargin=20 * mm, rightMargin=20 * mm, topMargin=19 * mm, bottomMargin=19 * mm,
                      title="EazyNC — Getting started", author="Jb")
doc.addPageTemplates([PageTemplate(frames=[Frame(20 * mm, 19 * mm, W, A4[1] - 38 * mm, id="f")], onPage=pied)])

s = []
# ── Couverture ────────────────────────────────────────────────
s += [Spacer(1, 30 * mm),
      Paragraph("EazyNC", ParagraphStyle("t", fontName="SB", fontSize=40, leading=46, textColor=VERT)),
      Paragraph("Getting started", ParagraphStyle("t2", fontName="S", fontSize=20, leading=26, textColor=GRIS)),
      Spacer(1, 6),
      P("Conversational CAM for Centroid CNC12, in the spirit of Heidenhain SmartNC. "
        "Test version — December 2026. Screenshots show the French interface; the English one has the same layout."),
      Spacer(1, 8),
      img("simulation-machine.jpg", "Simulating an EazyNC program with the 3D model of the machine"),
      Spacer(1, 6),
      encadre("First of all", [
          P("This is a <b>test version</b>. Always check the program in the simulation before machining, "
            "and run the first pass carefully: reduced feed, safe Z, hand near the emergency stop.", "box"),
          P("When EazyNC is linked to CNC12, it <b>can change the CNC12 tool table</b>: "
            "read the page \"Tools and CNC12\" before connecting it to your machine.", "box"),
      ], ROUGE, colors.HexColor("#fdf1f0")),
      PageBreak()]

# ── 1. Install ───────────────────────────────────────────────
s += [P("1. Install and start", "h1"),
      P("Nothing to install: everything is in the zip folder (Qt, Visual C++ runtime, OpenCASCADE for STEP files)."),
      *N(["Unzip it anywhere (on the desktop, for example).",
          "Run <b>Start EazyNC.bat</b> (not EazyNC.exe directly: the launcher prepares the link with CNC12).",
          "The first time, Windows may show \"Windows protected your PC\": "
          "click <b>More info</b>, then <b>Run anyway</b>."]),
      P("Requirements", "h2"),
      *L(["Windows 10 or 11, 64-bit.",
          "An up-to-date graphics driver (OpenGL) for the 3D simulation. On small PCs with integrated graphics, "
          "the simulation and 3D computations may be slow: that is exactly what I want to find out.",
          "<b>CNC12 is not required.</b> Without CNC12, EazyNC is used to program, simulate and generate the G-code "
          "(.nc file) that you then load into CNC12 on the machine.",
          "With CNC12 installed in C:\\cncm, EazyNC starts it automatically and connects to it "
          "(live positions, program loading, tool table)."]),
      P("Language", "h2"),
      P("EazyNC starts in French if Windows is in French, otherwise in English. "
        "To change it: <b>Settings &gt; Language</b>, then restart EazyNC."),
      P("Where the files go", "h2"),
      *L(["EazyNC programs (<b>.enc</b>) and G-code (<b>.nc</b>, saved next to the .enc): "
          "C:\\cncm\\ncfiles by default, or Documents\\EazyNC when CNC12 is not installed.",
          "EazyNC's tool table: the <b>tools.json</b> file, next to EazyNC.exe. On a PC without CNC12 it starts from an example table (8 tools: end mills, drills, tap, ball, bull-nose) to edit.",
          "Machine models for the 3D view: the <b>machines</b> folder (Settings &gt; Machine)."]),
      img("configuration-machine.jpg", "Settings: one section per topic (Machine, Language, Display, CNC12 link, Units, Folders)", W * 0.85),
      PageBreak()]

# ── 2. Tools and CNC12 ───────────────────────────────────────
s += [P("2. Tools and CNC12 — read before connecting", "h1"),
      P("EazyNC needs to know your tools (diameter, number of teeth, type…) to compute the toolpaths. "
        "When it is linked to CNC12, it <b>shares the tool table with CNC12</b>. "
        "Here is exactly what it reads and what it writes."),
      encadre("⚠  EazyNC can change the CNC12 tool table", [
          P("<b>At startup</b>, EazyNC reads the whole CNC12 table. If a tool has a name but its height number H "
            "or diameter number D is zero, EazyNC automatically sets it to the tool number (H = D = T) "
            "and saves the CNC12 table.", "box"),
          P("<b>When you save a tool</b> in EazyNC's tool table, its <b>name</b> (20 characters max) "
            "and its <b>diameter</b> are copied into CNC12, replacing what was there.", "box"),
          P("<b>The \"Send all to CNC12\" button</b> copies the name and diameter of <b>every</b> EazyNC tool "
            "into CNC12 (EazyNC asks for confirmation first).", "box"),
          P("<b>The tool height H is never written</b>: it stays the one measured by CNC12 (M6 macro / tool setter).", "box"),
      ], ROUGE, colors.HexColor("#fdf1f0")),
      Spacer(1, 8),
      P("Before the first start with CNC12", "h2"),
      *N(["<b>Make a backup copy of the whole C:\\cncm folder</b> (copy and paste it to a USB stick or another drive). "
          "If anything goes wrong, you get your tool table and configuration back exactly as they were.",
          "Start EazyNC, open the tool table and check that your CNC12 tools are there with the right names and diameters.",
          "If a diameter is wrong in EazyNC, fix it <b>before</b> saving or using \"Send all to CNC12\"."]),
      P("Without CNC12", "h2"),
      P("EazyNC's tool table is simply saved in <b>tools.json</b>; nothing is sent anywhere. "
        "Just use the same tool numbers as on your machine, since the program will call T1, T2…"),
      PageBreak()]

# ── 3. Create tools ──────────────────────────────────────────
s += [P("3. Creating your tools", "h1"),
      P("<b>Create your tools before programming</b>: every operation (pocket, drilling, profile…) "
        "needs a tool, and EazyNC computes the toolpaths from its diameter."),
      P("Opening the table", "h2"),
      P("<b>Tool table</b> softkey: it is available in Program, Manual operation and Program run. "
        "On the left, the tool list (\"Tool magazine\"); on the right, the sheet of the selected tool."),
      P("Adding or changing a tool", "h2"),
      *N(["Click <b>Edit</b> to unlock the table.",
          "Add a tool, or select the one to change.",
          "Fill in the sheet (details below), then <b>Confirm</b>. The tool is saved in tools.json "
          "and, if CNC12 is connected, its name and diameter are sent to CNC12 (see previous page).",
          "Click <b>Lock</b> when you are done."]),
      P("The important fields", "h2"),
      Table([
          [P("<b>Field</b>"), P("<b>What it is for</b>")],
          [P("No. (T)"), P("Tool number, the same as in CNC12 and on the machine.")],
          [P("Tool name"), P("Free text (20 characters in CNC12). E.g. \"EM D8 3FL CARBIDE\".")],
          [P("Type"), P("2- or 4-flute end mill, drill, bull nose, ball nose, tapered, reamer… Used by the simulation and the 3D cycles.")],
          [P("Radius (R)"), P("<b>The most important one</b>: every toolpath depends on it. The diameter is computed (Ø = 2 × R).")],
          [P("Usable length, cutting length"), P("To check that the tool is long enough for the requested depth, and for the 3D drawing.")],
          [P("Corner radius (R2)"), P("Bull-nose end mills.")],
          [P("Point angle"), P("Drills and tapered cutters (depth of the point).")],
          [P("Ramp angle"), P("Ramp or helical entry angle for this tool.")],
          [P("Number of teeth (Z)"), P("To compute the feed from the feed per tooth.")],
          [P("Overall length (L)"), P("Read from CNC12 (measured height H): it is not entered in EazyNC.")],
          [P("DL / DR"), P("Wear offsets (length / radius).")],
      ], colWidths=[42 * mm, W - 42 * mm], style=TableStyle([
          ("GRID", (0, 0), (-1, -1), 0.4, colors.HexColor("#c2c6cc")),
          ("BACKGROUND", (0, 0), (-1, 0), colors.HexColor("#e4efe9")),
          ("VALIGN", (0, 0), (-1, -1), "TOP"),
          ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 1)])),
      Spacer(1, 6),
      P("Each field shows a visual help when you click in it. Feeds and spindle speed are not in the table: "
        "they are given in each operation (in mm/min, mm/rev, mm/tooth or from the cutting speed Vc)."),
      PageBreak()]

# ── 4. Programming ───────────────────────────────────────────
s += [P("4. Programming", "h1"),
      P("No G-code typing: an EazyNC program is a <b>list of blocks</b>, like SmartNC Units on a TNC. "
        "Each block is one operation, filled in field by field. EazyNC computes the toolpaths."),
      P("How it works", "h2"),
      *N(["<b>The first block is always the blank (BLK FORM)</b>: stock dimensions, work offset used "
          "(G54…), and the settings shared by the whole program (approach Z, clamp clearance, linking Z). "
          "The following blocks inherit them.",
          "Add the operations with the <b>softkeys</b>, grouped by family:"]),
      *[Paragraph(t, ParagraphStyle("l2", parent=st["li"], leftIndent=30, bulletIndent=18), bulletText="–") for t in [
          "<b>Pocket / Stud</b>: rectangular pocket, circular pocket, hole milling (helical), face milling, slot;",
          "<b>Drilling</b>: drilling, peck drilling, spot drilling, reaming;",
          "<b>Contour</b>: profile milling, contour pocket with islands (contours drawn or imported from a DXF);",
          "<b>3D machining</b>: from a STEP file (roughing, profile, finishing)."]],
      *N(["For each block, fill in the fields. In the <b>HELP</b> panel, a short 3D animation shows "
          "what the selected field means (plunge mode, depth per pass, stock allowances, climb / conventional…).",
          "<b>Choose the tool</b> in the block: the table opens, double-click the tool (or \"Use this tool\"). "
          "To change a tool, use the Tool table softkey.",
          "Save the program (.enc)."], 3)]
s += [img("saisie-poche-contour.png", "Entering a contour pocket: one line per contour (pocket or island), with start Z and depth", W * 0.6),
      P("Good to know", "h2"),
      *L(["Several blocks can be selected, copied, cut and inserted elsewhere.",
          "The <b>DXF converter</b> picks a contour in one click (automatic chaining) "
          "and selects drilling positions with a window and a diameter filter.",
          "Cutter compensation is computed by EazyNC: the G-code stays in G40."]),
      PageBreak()]

# ── 5. Simulate, generate, machine ───────────────────────────
s += [P("5. Simulate, generate, machine", "h1"),
      P("Simulate", "h2"),
      P("The <b>simulation</b> removes material in real time, with one colour per tool, and can replay the G-code line by line. "
        "Speed is adjusted with the − / + buttons. <b>Always watch the simulation before machining.</b>"),
      img("simulation-telecaster.png", "Simulation: material removal, one colour per tool", W * 0.68),
      P("Generate the G-code", "h2"),
      P("<b>Generate G-code</b> softkey: EazyNC writes the .nc file for CNC12, next to the .enc. "
        "If the program has changed since, EazyNC says so and offers to regenerate it."),
      P("Machine", "h2"),
      *L(["<b>Without the link</b>: copy the .nc to the machine PC and load it into CNC12 as usual.",
          "<b>With CNC12 linked</b>: the <b>Program run</b> page loads the program into CNC12 and shows a 3D view that follows "
          "the real machine. The start is done with the machine's <b>Cycle Start</b>.",
          "<b>Manual operation</b> shows the positions, sets work offsets, runs M, S, F commands "
          "and probes (part rotation, corner)."]),
      img("execution-3d-direct.jpg", "Program run page: the program and the 3D view following the machine", W * 0.68),
      PageBreak()]

# ── 6. Feedback ──────────────────────────────────────────────
s += [P("6. Your feedback", "h1"),
      P("Everything helps: what works, what crashes, what is awkward or unclear."),
      P("What I would most like to know", "h2"),
      *L(["Does EazyNC start on your PC? Which processor, memory and graphics card?",
          "Is the 3D simulation smooth? How long do computations take (contour pocket, 3D machining)?",
          "With CNC12: CNC12 version, board (Acorn, AcornSix, Oak…), does the link work?",
          "Are the fields and the help clear to you?"]),
      P("If something goes wrong", "h2"),
      *L(["The <b>crash_log.txt</b> file, in the EazyNC folder, tells what happened. "
          "Send it to me with a description of what you were doing.",
          "If the link with CNC12 is the problem, also attach <b>journal_cnc12.txt</b>.",
          "A screenshot always helps."]),
      Spacer(1, 10),
      encadre("Safety reminder", [
          P("EazyNC is being tested. Check the G-code in the simulation, run the first pass at reduced feed "
            "and above the part, keep your hand near the emergency stop. "
            "Back up C:\\cncm before linking EazyNC to CNC12.", "box")
      ], VERT, colors.HexColor("#eef6f1")),
      Spacer(1, 14),
      P("Thanks for testing! — Jb, CNC machinist (Heidenhain TNC 530 / 620 / 640)")]

doc.build(s)
print("ok")
