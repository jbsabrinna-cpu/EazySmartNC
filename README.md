<p align="center"><img src="icons/logo/eazysmartnc-logo-clair.png" alt="EazySmartNC" width="520"></p>

# EazySmartNC

[![Downloads](https://img.shields.io/github/downloads/jbsabrinna-cpu/EazySmartNC/total?label=Downloads&color=4caf50)](https://github.com/jbsabrinna-cpu/EazySmartNC/releases)

🇫🇷 [Version française](README.fr.md)

**Conversational CAM for Centroid CNC12, in the spirit of Heidenhain SmartNC.**

EazySmartNC (application *EazyNC*) lets you program a CNC mill **without writing G-code**: you fill in blocks (stock, pockets, drilling, profiles…), the software computes the toolpaths, simulates them in 3D and generates a `.nc` program ready for **Centroid CNC12** (Acorn, AcornSix, Oak…).

Written in C++ / Qt 6 by a machinist, for machinists.

> **English version available:** the whole interface, the G-code comments and the animated help exist in English. Choose the language in **Configuration > Language**.

> [!WARNING]
> **Testing stage.** EazySmartNC is still under development and testing. Always check the program in simulation before machining, and run the first pass with care (reduced feed, safe Z).
>
> **Developer's test setup:** Intel Core i3-12100F, 16 GB RAM, NVIDIA RTX 3060 graphics card, Windows 11, Centroid CNC12 Acorn Mill v5.42.10 with an Acorn board.
>
> Not yet tried on lower-end PCs: with integrated graphics (Intel, AMD) or little memory, 3D simulation and 3D toolpath computation may be slow. An up-to-date graphics driver (OpenGL) is required.
>
> **Link with CNC12 (Centroid API):** EazyNC starts CNC12, reads the machine state live and loads the program into CNC12. The API wrapper is now at version 2 (see [CNC12 link](#cnc12-link-centroidwrapper-v2)). A first pine stand has been machined with an EazyNC program; the link is still being tested.

![Stepped pocket with islands, 3D simulation](docs/images/simulation-poche-etagee.gif)

### Download and run

Test version for Windows 10 / 11 (64-bit) in the [Releases](https://github.com/jbsabrinna-cpu/EazySmartNC/releases): unzip, then run `Start EazyNC.bat`. Nothing to install.

- **SmartScreen:** the first time, Windows may show "Windows protected your PC" (EazyNC is not signed by a publisher). Click **More info**, then **Run anyway**.
- **Without CNC12:** EazyNC is used to program, simulate and write the `.nc`. Programs go to `Documents\EazyNC`, and an example tool table (8 tools) is offered on first start.
- **Tested without CNC12** on a PC with AMD graphics: start-up, tool creation, pocket, profile from a DXF, DXF → `.cnt` / `.pnt`, STEP opening and OpenGL simulation.

---

## What's new (1 January 2027)

- **Small circular pockets**: the end-of-pass retract no longer goes past the center (it cut the opposite wall: oval pocket). Rectangular pocket too.
- **Mouse wheel**: scrolling a page no longer changes a list or a spin box.
- **Circular pocket**: reference point 1-9, angular position and entry/exit radius removed (center only).
- **New version**: startup notice when a newer version is on GitHub (Settings → Display). By e-mail: Watch → Custom → Releases.
- **Old PLC**: warning if the full PLC is older than 30/12/2026.
- **Startup: be patient**: when EazySmartNC starts CNC12, it now waits until CNC12 has fully started before connecting (it could hang before). Connecting, then the homing request, may take a while: wait, don't restart.
- **Spoilboard** (Settings → Programs and BLK FORM): shown in the simulation with its thickness and position (whole CNC12 work area, or a corner from machine home + signed sizes). Depth limiting is optional and **unchecked by default**: the depth you type goes into the G-code as is.
- **Simulation**: a cut through the part goes through on screen too; no more material hanging below the part; machining time (elapsed / total) in the playback bar; speed in equal steps.
- **Keyboard like on the control**: up / down = previous / next field, left / right = tabs and leave / enter a block; arrows in tables and in the file manager.
- **Also**: Tool tab of Hole milling / Thread shows T and S; program name on the Program page; readable font when the Heidenhain font is missing.
- **Tool table**: now in `Documents\EazyNC\tools.json`, shared by all versions (start the new version once before deleting the old one).

## What's new (30 December 2026)

### Jog: everyone keeps their own settings
- **Incremental jog and handwheel step** = the x1 from the CNC12 Wizard (parameter 40), times 1, 10 or 100. EazySmartNC reads it: with x1 at **0.001 mm**, the PLC jog was 10 times too slow, this is fixed.
- **Continuous jog speeds** (key held) set for x1, x10 and x100 in **Configuration → CNC12 link → Continuous jog**. At first, the CNC12 config values; capped at 98 % of the max rate. A fast-turned handwheel does not go beyond the x100 speed either. **Reinstall the EazySmartNC PLC** (Configuration) to use it.

### 3D ROT: angle only
- Rotated jog and handwheel are **removed**: with a dial indicator, the tool drifted sideways during the move (up to 1.4 mm at x100), too dangerous along a wall. Jog and handwheel **always stay in machine axes**.
- The 3D ROT window now only sets the datum angle: it applies to programs (angle 0 = no rotation).

### Cutting data
- **Cutting data** softkey in a block's Summary: Vc and fz suggested from the **workpiece material** (steels, stainless, cast iron, aluminium, brass, wood, plastics, composites…), the **tool material** (tool table, inserts) and the **operation**. Your proven values are saved and suggested again.
- The block keeps **Vc and fz (or fu)**; a line shows the resulting S and F, **in red** if the machine cannot follow.

### Machine alerts: report and solutions
- A click on the red box in the 3D view, or the **MACHINE ALERTS** softkey, opens a report: what happens, the consequence, the solution and the G-code lines (outside travel, tool setter, **beyond machine capacity**).

### Also
- **Start-up**: fixed a freeze when EazySmartNC starts CNC12 itself (CNC12 Router, 6 axes), and only one EazySmartNC window even on a double-click.
- **Homing**: blinking RESET and HOME buttons in the homing frame.
- Logo in the top bar, tool name on the Manual and MDI pages, numbered blocks on the Execution page.

## What's new (29 December 2026)

### Stop and restart with CNC12's own Resume
- **Stop** (softkey or panel Stop while running) pauses the program: feed hold, spindle stopped. Three softkeys at the bottom, like on a TNC: **CONTINUE MACHINING** (spindle back up to speed, then the program goes on exactly where it was), **MANUAL RETRACT** and **INTERNAL STOP** (cancels the program).
- **MANUAL RETRACT** does a CNC12 **TOOL CHECK**: Z goes straight up to machine home, jog and handwheel are free. Bring the tool towards you to change an insert, clean, inspect. A red banner reminds you that Z lifts straight up (T-slot, groove, thread).
- **RESTART THE CYCLE** (or Cycle Start), twice: 1/2 CNC12 finds the line, 2/2 it returns to the start of the line (X and Y together, then Z), restarts the spindle and carries on. A frame shows the line and the return point with the distance to go, until the point is reached.
- A TOOL CHECK pressed outside EazySmartNC (CNC12 VCP, Ctrl+T, handwheel) is recognised too.

### Also
- **Two PLCs**: the first start installs the **safety PLC** (protected Cycle Start, handwheel Stop, MDI spindle). The **complete PLC** (PLC jog, handwheel following a 3D ROT) is installed from Configuration → CNC12 link → *Functions and installation…*. A machine report is asked first and kept in `Sauvegarde machine`.
- **Execution page**: active length offset (H25 · L …), 3D ROT icon and active datum at the top, CNC12 messages large and bold in the CNC12 colours (Color Picker theme).
- **CNC12 question (M200 / M224)**: the CNC12 VCP Cycle Start and EazySmartNC's Start now validate it.
- **Startup**: the start-up questions always come to the front (they could hide behind CNC12 or Qt Creator).
- **Complete guide** (FR + EN, about 60 pages) in the zip: `EazySmartNC-Guide-complet-FR.pdf`, `EazySmartNC-Complete-guide-EN.pdf`.

## What's new (28 December 2026)

### CNC12 Router

EazySmartNC now also works with **CNC12 Router** (`C:\cncr`, `cncr.exe`). It finds the running CNC12 by itself, otherwise `C:\cncm`, `C:\cncr` or `C:\cnct`. If both are installed, pick the folder in Configuration → **CNC12 link** → *CNC12 folder* (**Browse…** or **Automatic**); the choice takes effect at the next start. The EazySmartNC PLC is still for the Acorn mill only: on a Router, CNC12 keeps its original PLC.

### M6 tool change with a tool touch-off probe

Configuration → **Programs**: for machines with a fixed tool touch-off probe and no tool changer. Set the tool change position (X, Y, Z) and the probe position (X, Y, start Z), by typing or with the "current position" cross. **Install the M6 macro** writes `mfunc6.mac` in the CNC12 folder (the old one is kept); **Restore the original macro** goes back. Macro messages in English or French. The probe input and probing speeds stay set in the Wizard.

### Also

- **Feed alert**: in the 3D view, "⚠ MACHINE ALERT" flags each line whose F is higher than the max rate of the moving axes (read from the CNC12 config).
- **3D ROT**: at the top of the Manual mode DRO, an icon shows whether the origin is straight, rotated, or rotated with jog and handwheel following the part, with the angle in orange.
- **MDI**: CNC12 messages (history and last message) as in Manual mode.
- **Startup**: the close cross of the "CNC12 is not running" window now quits EazySmartNC (**Quit** button) instead of starting CNC12.
- **Tenon and pockets**: the position number (reference point) now updates the drawing, the Summary and the G-code.

## What's new (27 December 2026)

### Configurable pages and a VCP workshop

Settings → **Layout**: every piece of the Manual, Execution and MDI pages can be moved, resized and recoloured, on the real page. Single buttons (Cycle Start, Stop…) can be placed anywhere. Each page always keeps a Stop and a Feed hold.

The **VCP workshop** keeps a library of your own VCPs as thumbnails: one click opens it large, with **New** (from the CNC12 VCP or empty), **Duplicate**, **Rename** and **Delete**. The original CNC12 VCP is always there, read-only. Several VCPs can sit on one page; the same VCP on several pages is edited once. A frame on a page acts as a button group.

![VCP workshop](docs/images/atelier-vcp.jpg)

### Inch mode

Settings → **Units**: *Automatic* follows CNC12. In inches, blocks, BLK FORM, tool table, contours, point files, DXF and 3D are entered in inches and the G-code comes out in G20; programs stay stored in mm.

![Tenon block in inches](docs/images/pouces-tenon.jpg)

### EazySmartNC PLC with checkboxes

On first launch EazySmartNC offers to install its PLC, with one checkbox per function (PLC jog and 3D ROT, protected cycle start, handwheel Stop pauses, spindle kept on after an MDI line). Your wiring is kept and the original PLC is backed up. Also: twice larger MDI text, resume after an internal Stop on a compensated (G41) hole milling, and the guide *Pages, VCP and Configuration* (PDF, English and French) in the zip.

## What's new (December 2026)

### Jog through the PLC: three feeds and a rotated handwheel (Acorn mill)

> The rotated jog and handwheel described below were **removed on 30 December 2026** (see above): jog and handwheel now stay in machine axes.

With the **EazyNC PLC** (folder [`plc/`](plc/), also in the release zip), every jog goes through the Acorn PLC: VCP keys, keyboard, wireless handwheel (WMPG-4) and EazyNC buttons.

- **Three feeds**, like on a TNC handwheel: taken from **your machine's CNC12 configuration**: **x1** = slow jog, **x10** = 25 % of fast jog, **x100** = fast jog (capped at the max rate); Z uses its own settings. In INC mode and on the handwheel: steps of 0.01 / 0.1 / 1 mm. The x1/x10/x100 keys no longer force INC mode.
- **Tortoise / hare square** in the middle of the jog cross: tortoise lit for x1 and x10, hare lit for x100. Split **INC | CONT** button: the active half is lit.
- **3D ROT**: when a part rotation is active (ROT probing), jog **and handwheel** move along the part's axes. Z is driven the same way. Measured path deviation during a 45° move: 0.001 to 0.007 mm, 0.000 at rest (see the note on axis settings below).
- **Travel limits in rotated mode**: near a limit the move slows to 250 mm/min, then X and Y stop together 0.6 mm before it.
- **Any action on the handwheel turns MPG mode on**, so the screen always shows that the handwheel is live.

<p align="center">
<img src="docs/images/pupitre-trois-avances.jpg" alt="Jog panel: three feeds, tortoise / hare square, INC | CONT" width="45%">
<img src="docs/images/3drot-reglage.jpg" alt="3D ROT settings" width="50%">
</p>

> [!IMPORTANT]
> The EazyNC PLC is **only for an Acorn mill with CNC12 v5.42.10 and the stock PLC**. Read [`plc/LISEZMOI_PLC.txt`](plc/LISEZMOI_PLC.txt) (French / English) first: the installer backs up your PLC, compiles the new one and replaces it only if the compilation succeeds; a script puts the original back. Enable it in EazyNC with **Configuration > CNC12 link > Automatic**.
>
> Give X and Y **the same max rate and the same accel time** in the CNC12 wizard. Each axis follows its own handwheel channel: with X at 3200 and Y at 3500 mm/min, a 45° move left the line by 0.17 mm during the move; with equal settings, 0.01 mm.
>
> Thanks to Andrew Peters (Centroid) for pointing to the PLC-driven handwheel method.

### TNC-style MDI

The MDI page works like the TNC's `$MDI`, in G-code:

- several lines, kept from one session to the next (`mdi.nc`), to correct and run again; colour-coded G-code and line numbers;
- **guided input softkeys** (G0, G1, G2/G3, S/M, T M6, G54…): the line is built field by field in the dialog line, as on the TNC (X first, X/Y/Z softkeys to change axis, → next, *Skip* = NO ENT, *END*);
- **Run line** sends the line under the cursor and moves to the next one; executed lines are marked green in the margin, refused ones red.

<p align="center">
<img src="docs/images/mdi-saisie-guidee.jpg" alt="MDI: guided G1 input" width="100%">
</p>

CNC12 messages are shown in EazyNC, including the "press F1" warning after a PLC change; quitting EazyNC also closes CNC12 (refused while a program is running).

### English version

EazyNC now runs in **English**: menus, softkeys, input fields, messages, G-code comments and the 39 animated help GIFs (redone in English). Choose the language in **Configuration > Language**. A ready-to-run test version (Release build with a launcher and a README) is being tried by English-speaking users.

### Work offsets and TNC-style probing

- **Work offset table** (G54…): written directly into CNC12 through its system variables.
- **All probing in softkeys with icons**, as on a TNC: choose the function, then the direction (X+, X−, Y+, Y−, Z−, Z+), touch the part and press the **Memorize** cross. The tool or probe radius is taken into account.
  - **ROT**: part rotation from two points on an edge.
  - **Corner ROT**: two points on each side; writes the rotation and the X/Y origin on the corner, and shows the measured squareness of the corner.
  - **Corner without ROT**: two points on each side, even when the sides are not square (two slopes, broken corner); writes only X/Y at the intersection, the rotation is left untouched.
  - **Face** (X, Y, Z− and Z+, with a gauge block), **Middle X**, **Middle Y**, **Center** (pocket, bore or boss).
- **Write to the active offset** or **Write to** another offset of the table (G55, G56…), for every function, including direct entry by clicking X / Y / Z on the DRO. A locked offset is never changed.
- **3D ROT**, TNC-style: once the rotation is probed, the on-screen jog moves along the part's axes (step or continuous jog, with travel limits).

<p align="center">
<img src="docs/images/palpage-fonctions.jpg" alt="Probing functions in the softkeys" width="100%"><br>
<img src="docs/images/palpage-coin-rot.jpg" alt="Corner ROT" width="100%"><br>
<img src="docs/images/palpage-coin-sans-rot.jpg" alt="Corner without ROT: intersection of two slopes" width="100%"><br>
<img src="docs/images/palpage-face-z.jpg" alt="Face in Z+ with a gauge block" width="100%"><br>
<img src="docs/images/origine-ecrire-dans.jpg" alt="Write to the active offset / Write to" width="100%">
</p>

<sub>Screenshots in French; the interface is also available in English.</sub>

### Clearance height at machine Z top

Next to the **I** of the clearance height, an **M** button: clearance moves go to **`G53 G0 Z0`**, the top of the Z travel, whatever the work offset. Handy when the Z travel is short. Set it in the BLK FORM (inherited by every block) or block by block.

<p align="center">
<img src="docs/images/saut-bride-z-machine.jpg" alt="M button of the clearance height in the BLK FORM" width="48%">
<img src="docs/images/gcode-g53-z0.jpg" alt="G53 G0 Z0 in the G-code" width="48%">
</p>

### Insert an .nc program: remaining material recomputed

New **Insert .nc** cycle: a program made with other software (Fusion 360, another CAM, hand-written…) goes between two EazySmartNC blocks. It is not a plain copy-paste: EazySmartNC **reads back the whole toolpath** of the inserted program, with the tool shapes, and **recomputes the removed material**. The following blocks (3D finishing, rest machining, pockets) start from the material that is really left, whether the part comes from a **STEP** or an **STL**. Everything shows in the same simulation.

- G1 → G0 option for Fusion Personal programs (rapids written as feeds).
- Final XY return removed and a safe link (machine Z up, then XY) when the next block keeps the same tool.
- Same principle in the BLK FORM (**Usinage déjà fait avant**, machining already done — not translated yet) for a program run separately on the machine.

<p align="center">
<img src="docs/images/insertion-nc.jpg" alt="Insert .nc block" width="56%">
<img src="docs/images/insertion-matiere-restante.jpg" alt="Roughing from other software (orange) then EazySmartNC finishing on the remaining material (blue)" width="100%">
</p>

### STL files like STEP files

EazySmartNC now reads **STL** files (meshes: reliefs, sculpted parts, exports from Fusion or a modelling program) with the same functions as STEP files:

- **setup**: axis directions, origin, stock, then a frozen origin;
- **selection of the area** to machine right in the 3D view: click an **edge** (the whole loop is taken) or **faces**; flat faces are recognised, even tilted ones;
- **profiles taken from the model** for the Profile and Trimming blocks.

<p align="center">
<img src="docs/images/stl-mise-en-place.jpg" alt="STL setup" width="100%"><br>
<img src="docs/images/stl-selection-zone.jpg" alt="Selecting a loop and a face on an STL" width="100%">
</p>

### Real tool shape from an STL

In the **tool table**, the **Forme depuis STL…** button (shape from STL — not translated yet) reads the real shape of a tool drawn in Fusion (body exported as STL): tip, tapered neck, shank. This shape is used by the simulation and the 3D computation (remaining material, rubbing neck) instead of the standard shape of the tool type.

<p align="center"><img src="docs/images/outil-forme-stl.jpg" alt="Tool table: shape of a tapered-neck micro end mill read from an STL" width="100%"></p>

<sub>Screenshots in French; the interface is also available in English.</sub>

### Profiles from the 3D model

- **From the 3D model** button in the Profile and Trimming blocks: the profile is taken at the top height (after facing), and the area can be limited to one shape (e.g. a boss).
- New **Corners + profile** finishing strategy.
- The **profile pocket** now takes into account what has already been machined in Z (facing, profiling, other pockets): no more cutting air.

### 3D finishing: spiral

New 3-axis spiral finishing computed on the drawing: exact contour, concentric passes and filling of the corners, with the computation that can be cancelled.

---

## What's new (November 2026)

### Manual mode

Large part DROs (click an axis to set the origin; the button turns orange), compact distance-to-go and machine position, and a live 3D view of the machine right below. The DROs are smooth: 40 readings per second instead of 2 mm jumps. **M**, **S** and **F** softkeys to type a command (hidden MDI, as on a TNC), manual probing and tool table. New green, grey and blue-grey theme with a **light / dark mode** button.

![Manual mode page](docs/images/mode-manuel.jpg)

### Run page with live 3D view

The program as EazyNC blocks or as G-code, next to a 3D view that follows the real machine: the tool moves with the axes, even when jogging with the handwheel (MPG). "Part origin" and "Machine origin" markers.

![Run page, live 3D view](docs/images/execution-3d-direct.jpg)

### The real machine in the simulation

The developer's machine comes from its Fusion 360 assembly: frame, gantry moving in Y, carriage moving in X along the beam, spindle assembly moving in Z, and a 1000 × 1200 mm steel table with M12 tapped holes on a 100 mm grid. Everything moves with the simulation or with the real machine. The tool is drawn from the tool table: cutting part (useful length), shank up to the spindle nose (stick-out), then the collet nut. When the tool changes, only the spindle assembly moves up or down.

Other simulation improvements: stepless speed control (− / + buttons), sharp black edges on machined walls, back-and-forth finishing (profile cycle).

![Simulation with the machine model](docs/images/simulation-machine.jpg)

### Configuration: several machines

A **Configuration** button at the top of the pages, with one section per setting: Machine, Language, Display, CNC12 link, Units, Folders. In **Machine**, each machine is a folder in `machines/`: create a new one, duplicate, rename and pick the active machine. A machine is set up in 5 tabs (Type, Travel read from CNC12, Table, Spindle, Calibration). Without a CAD file, EazyNC draws it in blocks from these settings: moving gantry, moving table or fixed-head mill, tapped steel table, T-slot table or spoil board. Calibration is done by bringing the spindle above the table centre ("Table centre = current spindle" softkey). The developer's machine is provided in `machines/Machine-Jb` (imported from Fusion 360) and an example router in `machines/Exemple-routeur` (see `machines/LISEZMOI.md`).

![Configuration: Machine section](docs/images/configuration-machine.jpg)

### CNC12 link: CentroidWrapper v2

`CentroidWrapper` is the small C DLL bridging EazyNC (Qt / C++) and the .NET Centroid API DLL. Version 2 adds:

- **Connection**: `CNC_IsConnected` (pipe broken or not), `CNC_GetCNC12BuildRevision` and `CNC_GetAPIBuildRevision` (versions shown at startup), and `CNC_Connect` now closes the previous connection cleanly.
- **Event queue**: every CNC12 message is marked "handled" as soon as it arrives, which removes the stack of unhandled messages that used to overflow around 1,000 messages. Events (message, running job, job concluded, CNC12 shutdown, pending M0 / M1 / M2xx…) go into a queue read by EazyNC: `CNC_PopEvent`, `CNC_PendingEvents`, `CNC_ClearEvents`, `CNC_GetLastDroEvent`.
- **Answering M0, M1, M200, M201, M222, M224, M225**: `CNC_InboundComm_RespondToM2XX` (continue or cancel, with a value for M222 / M224).
- **Whole tool table in one call**: `CNC_Tool_GetLibrary` reads every tool (number, H, D, height, diameter, spindle, coolant, name); `CNC_Tool_SetDescriptionInfo` writes the tool name. CNC12 stays the master of measured H heights, EazyNC of the name and diameter.
- **Burst mode**: `CNC_SetBurstMode` skips the save after each command, for example when writing the whole tool table.

On the EazyNC side: CNC12 is started automatically and EazyNC stays in front; part, machine and distance-to-go positions are read every 25 ms, and the slow message read (≈ 300 ms per call) has been taken out of the display loop and replaced by events.

---

## Overview

### Contour pocket with islands

One line per contour: **Pocket** or **Island**, with start Z and depth. The order of the list matters, like layers. The cycle splits the height into bands at every level (pocket floors, island tops) and computes the area to clear at each pass.

![Entering a contour pocket](docs/images/saisie-poche-contour.gif)

### DXF converter

Pick a contour with one click (automatic chaining, cutting direction, TNC-style element checkboxes) and select drilling positions with a window, with a diameter filter.

![DXF converter](docs/images/convertisseur-dxf.gif)

### Animated 3D help

Each input field shows a short 3D animation in the HELP panel: plunge modes, depth per pass, approach and clearance planes, stepover, side and floor stock, climb / conventional, entry radius, hole milling… Round pockets get round animations. The animations are rendered by a small Python tool included in `tools/anim3d`.

![Animated help: helical plunge](docs/images/aide-plongee-helice.gif)

### 3D machining from a STEP file

Set up the part Fusion-style, in three steps: pick the machine axes by clicking faces of the part box (the third axis is deduced, the origin never moves), choose the origin on the stock box, on the part box (3×3 pad + top / middle / bottom) or on any point of the part, then define the stock around the part or with fixed dimensions. "Compute and lock" fills the BLK FORM.

![STEP setup: machine axes](docs/images/mise-en-place-axes.png)

![STEP setup: origin on the part box](docs/images/mise-en-place-origine.png)

The 3D Machining block then roughs layer by layer (one contour per layer, from the stock) and finishes layer by layer with the ball-nose cutter, using the locked origin and stock of the BLK FORM.

![3D Machining block](docs/images/bloc-usinage3d.png)

### 3D simulation

Real-time stock removal, one color per tool, line-by-line G-code playback.

![Telecaster body simulation](docs/images/simulation-telecaster.png)

---

## Features

**Block programming**
- Stock definition (BLK FORM) with parameters inherited by every block: approach Z, clamp clearance, linking Z, work offset.
- Select, copy, cut and insert several blocks.
- Files: `.enc` (program), `.cnt` (contours) and `.pnt` (point patterns).

**Cycles**
- Rectangular and circular pockets.
- **Contour pocket** with islands, stepped pockets, islands below the top surface, and a start Z per contour.
- Profile milling: outside with adaptive roughing from the stock, or R0 / RL / RR. Perpendicular, arc or tangent-line lead-in and lead-out.
- Helical hole milling (boring).
- Drilling and peck drilling, spot drilling, reaming.
- Tapping: coming later.
- Straight, helical or ramp plunge, with its own ramp feed.
- Separate roughing and finishing: side and floor stock, floor and wall finishing.
- Climb or conventional milling.
- Cutter compensation computed by EazyNC (Clipper2): the G-code stays in G40.

**Tools and import**
- Tool table: radius, number of flutes, ramp angle. Feeds in mm/min, mm/rev or mm/tooth, and cutting speed.
- DXF converter: contours, positions, origin, mm/inch, chaining tolerance.
- Optional STEP/IGES import via OpenCASCADE.

**Simulation and machine**
- 3D simulation (OpenGL) with a per-tool legend.
- 3D model of the real machine in simulation, Run and Manual pages.
- Manual, Run and MDI pages connected to CNC12 through the Centroid API (optional): live DROs, tool following the machine, CNC12 messages, synchronized tool table.
- Light / dark theme.

---

## Building

**Tested environment**: Windows 11, **Qt 6.8 (MSVC 2022, 64-bit)**, Qt Creator, on an Intel Core i3-12100F, 16 GB RAM, NVIDIA RTX 3060, with Centroid CNC12 Acorn Mill v5.42.10.

1. Clone the repository and open `EazyNC.pro` in Qt Creator.
2. **TNC icons**: they are not included (see below). Create placeholder icons so the project compiles:
   ```
   pip install pillow
   python tools/generer_icones_provisoires.py
   ```
3. Build and run (kit *Desktop Qt 6.8 MSVC2022 64bit*).
4. Copy `eazync.msg` into a `lang/` folder next to the executable: it holds the interface texts.

**qmake options** (*Projects > Build > qmake > Additional arguments*)
- `CONFIG+=WITH_OCC`: STEP/IGES import. Requires OpenCASCADE via vcpkg; adjust `VCPKG_ROOT` in `EazyNC.pro`.
- `DEFINES+=WITH_CENTROID_API`: real-time link with CNC12. Requires the `CentroidWrapper` (sources in `CentroidWrapper/`) and the Centroid API DLL, which comes with the CNC12 installation.

Without these options, EazyNC runs standalone: programming, simulation and `.nc` generation.

---

## Resources not included

The repository is public. These items belong to Heidenhain and are **not** published:

| Item | Effect | What to do |
|---|---|---|
| Font `TNC640Global.ttf` | The interface uses a fallback font | Nothing required. If you have the font, put it at the project root. |
| Icons `icons/unit/` (94 files, TNC style) | `icons.qrc` does not compile without them | Run `tools/generer_icones_provisoires.py`, or supply your own icons (list in `docs/icones-tnc-a-fournir.txt`). |

---

## Code layout

```
EazyNC.pro                 Qt project
mainwindow.*               main window, softkeys, navigation
programmepage.*            block list, G-code generation
uniteditor.* / UnitEditor.ui   block input pages
cycles/                    cycle generators (one file per cycle)
gcodeengine.*              program header and footer, data structures
clipper2/ clipper2utils.*  offsets and boolean operations (Clipper2)
cadviewwidget.* cadimporter.*   DXF / STEP converter
sim3dwidget.* simulationpage.h  3D simulation
configpage.*                Configuration page (machines, language, display…)
machinemodel.h machinegeo.h  machine models and dimensions (machines/ folder)
zoneimd.*                  manual M / S / F commands and origin setting
theme.h                    light / dark theme
tooldatabase.* tooltabledialog.*  tool table
modules/ CentroidWrapper/  link with CNC12 (optional)
icons/                     icons and help images
docs/images/               screenshots for this README
```

---

## Roadmap

- [ ] Pre-drilling cycle (pilot holes for straight plunge)
- [x] Climb / conventional in the profile cycle
- [x] Animated 3D help for the input fields
- [ ] STEP 3D view: origin from faces and edges, spline recognition
- [ ] Inch mode (G20)
- [x] English interface (interface, G-code and animated help)
- [ ] Reorganize the code into `src/`, `ui/`, `resources/`

---

## Contributing

Feedback from machinists and developers is welcome: open an *Issue* for a bug or a cycle idea, or a *Pull Request*.

Developer: **JB**, CNC machinist (Heidenhain TNC 530 / 620 / 640).

## License

EazySmartNC is free software, released under the **GNU General Public License v3.0** (see [LICENSE](LICENSE)).
You may use, copy, modify and redistribute it, including modified versions, as long as you keep the author credit and the copyright notices, and publish the source code of your version under the same GPL v3 license.

Copyright © 2026 JB — EazySmartNC.

Third-party components keep their own licenses: Qt (LGPL v3), Clipper2 (Boost), Open CASCADE (LGPL v2.1 with exception). The Centroid CNC12 API DLLs are not part of this project and are not distributed with it.
