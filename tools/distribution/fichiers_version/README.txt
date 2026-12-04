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
It copies C:\cncm\CentroidAPI.dll next to EazyNC.exe before starting, so
EazyNC always talks to the API of the CNC12 installed on this PC (a
CentroidAPI.dll from another CNC12 version shifts the return codes).

Language
--------
English by default when Windows is not in French.
Settings -> Language to change it (restart EazyNC afterwards).
All the texts are in lang\eazync.msg: one entry per text, one line per
language (fr:, en:). Another language only needs its own lines.

Files
-----
- Programs (.enc) and G-code (.nc) go to C:\cncm\ncfiles
- tools.json : the tool table (sample from Jb's machine)
- machines\  : 3D machine models (Settings -> Machine)

Please note
-----------
This is a work-in-progress test version. Nothing in it should be run on
a machine without checking the G-code in the simulation first.
