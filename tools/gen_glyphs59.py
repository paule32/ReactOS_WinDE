"""Regenerate the optional Rede Latin 59 VGA glyphs using a licensed font.
Normal builds use the checked-in C tables; Pillow is not needed.
See docs/licenses/rede-latin59.txt for the source font license.
"""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--font',required=True,type=Path,help='Path to DejaVu Sans Mono TTF')
args=parser.parse_args()
root=Path(__file__).resolve().parents[1]
# Preserve ASCII, every CP437 glyph used by the desktop and all mapped Latin/ANSI glyphs.
reserved=set(range(32,127))|{0,24,25,26,27,176,179,191,192,196,217,218,219,220,223,255}
points=set(range(32,127))|set(range(161,256))-{173}
ansi=[]
for b in range(128,160):
 try: c=ord(bytes([b]).decode('cp1252'))
 except UnicodeDecodeError:c=b
 ansi.append(c)
 if c>=160:points.add(c)
known={}; missing=[]
for c in sorted(points):
 try: known[c]=chr(c).encode('cp437')[0]
 except UnicodeEncodeError:missing.append(c)
reserved.update(known.values())
# Leave spare slots for future UI glyphs. Prefer unused non-ASCII slots.
free=sorted(set(range(1,256))-reserved,key=lambda x:(176<=x<=223,192<=x<=223,x))
assert len(free)>=len(missing)
custom=dict(zip(missing,free));
for c,slot in list(custom.items()):
 if 192<=slot<=223:
  custom[c],custom[0x2018]=custom[0x2018],slot
mapped={**known,**{c:256|b for c,b in custom.items()}}
p=root/'src/userland/tvision/glyphmap59.h'
latin=[mapped.get(c,0) for c in range(160,256)]
p.write_text('/* Fix 59: CP437-compatible subset plus private VGA glyph slots. */\nstatic const unsigned short latin59[96]={\n'+''.join(' '+','.join('0x%03x'%v for v in latin[i:i+12])+',\n' for i in range(0,96,12))+'};\nstatic const unsigned short ansi59[32]={\n '+','.join('0x%x'%v for v in ansi)+'\n};\nstatic const struct {unsigned short cp,glyph;} extra59[]={\n'+''.join(' {0x%x,0x%x},\n'%(c,mapped[c]) for c in sorted(points) if c>255)+'};\n')
font=ImageFont.truetype(str(args.font),13)
rows=[]
for c,slot in sorted(custom.items()):
 im=Image.new('L',(8,16));d=ImageDraw.Draw(im);d.text((0,0),chr(c),font=font,fill=255,stroke_width=0)
 bitmap=[sum((1<<(7-x)) for x in range(8) if im.getpixel((x,y))>=100) for y in range(16)]
 assert any(bitmap),(hex(c),slot)
 rows.append(' {0x%02x,{%s}}, /* U+%04X */\n'%(slot,','.join('0x%02x'%v for v in bitmap),c))
(root/'src/kernel/userland/boot/glyphbits59.h').write_text('/* Rede Latin 59: 8x16 glyph bitmaps derived from DejaVu Sans Mono.\n * License: docs/licenses/rede-latin59.txt. Not a TrueType font file. */\nstatic const struct {unsigned char slot,bits[16];} glyphbits59[]={\n'+''.join(rows)+'};\n')
print('custom glyphs',len(custom),'slots',list(custom.values()))
