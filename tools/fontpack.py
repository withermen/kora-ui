"""Compile a TTF or OpenType/CFF subset to a self-contained Roca module."""
import argparse,struct
from pathlib import Path
from PIL import ImageFont
from fontTools.ttLib import TTFont

parser=argparse.ArgumentParser()
parser.add_argument('font')
parser.add_argument('out',type=Path)
parser.add_argument('--chars',default=''.join(chr(i) for i in range(32,127))+'çÇüÜöÖıİşŞğĞ')
parser.add_argument('--name',default='custom')
parser.add_argument('--size',type=int,default=56)
args=parser.parse_args()
if not args.name.isascii() or not args.name.isidentifier() or not 8<=args.size<=128:
    parser.error('invalid identifier or size')
cmap=TTFont(args.font).getBestCmap()
font=ImageFont.truetype(args.font,args.size)
entries=[]
masks=bytearray()
for cp in sorted(set(map(ord,args.chars)) & cmap.keys()):
    ch=chr(cp)
    box=font.getbbox(ch,anchor='ls')
    mask=font.getmask(ch,mode='L')
    entries.append(struct.pack('<IIHHhhH',cp,len(masks),*mask.size,*box[:2],round(font.getlength(ch)*16)))
    masks.extend(bytes(mask))
if not entries: parser.error('empty subset')
data=struct.pack('<HH',len(entries),args.size)+b''.join(entries)+masks
# Two printable nibbles per byte. No escapes or embedded NULs.
hexdata=''.join(chr(65+(b>>4))+chr(65+(b&15)) for b in data)
args.out.write_text(f'pub fn {args.name}() -> *u8 {{ return "{hexdata}" }}\n')
