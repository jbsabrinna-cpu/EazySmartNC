EazyNC — test version
=====================

EazyNC is a conversational CAM / operator front-end for Centroid CNC12
(Acorn), written in Qt 6 / C++ by Jb, a CNC machinist (Heidenhain TNC 620 /
640 user at work). Programs are built from blocks ("Units"), like on a
Heidenhain control: blank (BLK FORM), pockets, slots, face milling, drilling,
hole milling, contours (DXF or drawn), and 3D machining from a STEP model.
EazyNC writes the G-code, loads it into CNC12 and drives it through the
Centroid API (CentroidWrapper, a small C++/CLI bridge).

Requirements
------------
- Windows 10 / 11, 64-bit, OpenGL graphics
- CNC12 installed in C:\cncm (EazyNC starts it and connects through the API)
- .NET Framework 4.8 (already part of Windows 10 / 11)

Start
-----
Unzip anywhere, then run "Start EazyNC.bat".
The first time, Windows SmartScreen may say "Windows protected your PC":
click "More info", then "Run anyway" (EazyNC is not signed by a publisher).
Without CNC12 on the PC: programs go to Documents\EazyNC and EazyNC starts
with an example tool table (tools-exemple.json) that you can edit.
It copies C:\cncm\CentroidAPI.dll next to EazyNC.exe before starting, so
EazyNC always talks to the API of the CNC12 installed on this PC (a
CentroidAPI.dll from another CNC12 version shifts the return codes).

Guides (PDF, next to EazyNC.exe)
--------------------------------
- EazySmartNC-Guide-Pages-VCP-Configuration-EN.pdf (English) /
  EazySmartNC-Guide-Pages-VCP-Configuration.pdf (French): the Configuration
  page, page layout, the VCP workshop (thumbnails, new / duplicate / rename /
  delete, the original CNC12 VCP), button groups, inch mode, the EazySmartNC
  PLC and the MDI page.
- Units: Settings -> Units. "Automatic" follows CNC12; in inches the blocks
  are entered in inches and the G-code comes out with G20.

Language
--------
English by default when Windows is not in French.
Settings -> Language to change it (restart EazyNC afterwards).
For one session only: set EAZYNC_LANG=en (or fr) before starting EazyNC.
All the texts are in lang\eazync.msg: one entry per text, one line per
language (fr:, en:). Another language only needs its own lines.

Manual mode: datums and basic rotation (like the TNC preset table)
-----------------------------------------------------------------
- "Preset management" softkey: the 18 CNC12 work offsets (G54-G59, E7-E18)
  with name, lock, activate, save current position, correct, copy to.
  Values are written to CNC12 through system variables (#2500+n X,
  #2600+n Y, #2700+n Z, #2400+n CSR) with a small G65 macro, the same way
  Centroid's own macros do; CNC12 must be on its main screen.
- Manual probing -> "Basic rotation (ROT)": two points on one side of the
  part, the angle goes to the CSR of the chosen work offset.
- "3D ROT" softkey: program run / manual operation active or inactive.
  With manual operation active, EazyNC's X/Y jog buttons move along the
  rotated part axes (MDI moves, checked against the travel limits).
  The handwheel stays in machine axes.

Files
-----
- Programs (.enc) and G-code (.nc) go to C:\cncm\ncfiles
- tools.json : the tool table (sample from Jb's machine)
- machines\  : 3D machine models (Settings -> Machine)

Please note
-----------
This is a work-in-progress test version. Nothing in it should be run on
a machine without checking the G-code in the simulation first.
