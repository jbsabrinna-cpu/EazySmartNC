exec(open('gen.py').read().split('I={}')[0])
I={}
forme='M30,64 L30,36 Q30,28 38,28 L60,28 L68,40 L90,40 L90,64 Z'
I['trace_contour'] = f'<rect x="8" y="8" width="104" height="74" rx="3" fill="#eef0f2" stroke="{T}" stroke-width="2.5"/>' \
  + f'<path d="{forme}" fill="none" stroke="{V}" stroke-width="7"/>' \
  + f'<path d="{forme}" fill="{P}" stroke="{T}" stroke-width="2.5"/>' \
  + chemin('M23,70 L23,36 Q23,21 38,21 L56,21 L64,33 L97,33 L97,71 L44,71') + outil(23,70)
import os
for k,v in I.items(): open(f'svg/{k}.svg','w').write(svg(v))
