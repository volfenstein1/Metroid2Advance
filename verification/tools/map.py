#!/usr/bin/env python3
"""Render World map screens with the graphics and metatiles from a RAM dump."""
import argparse
from pathlib import Path
from PIL import Image, ImageDraw
p=argparse.ArgumentParser();p.add_argument('dump',type=Path);p.add_argument('bank',type=lambda x:int(x,16));p.add_argument('x',type=int);p.add_argument('y',type=int);p.add_argument('width',type=int);p.add_argument('height',type=int);p.add_argument('output',type=Path);p.add_argument('--scale',type=float,default=1);a=p.parse_args()
b=a.dump.read_bytes();r=Path('roms/Metroid II - Return of Samus (World).gb').read_bytes();bank=r[a.bank*16384:(a.bank+1)*16384];im=Image.new('RGB',(a.width*256,a.height*256));pal=[255,173,85,0]
for sy in range(a.y,a.y+a.height):
 for sx in range(a.x,a.x+a.width):
  scr=(sy%16)*16+sx%16;ptr=int.from_bytes(bank[2*scr:2*scr+2],'little')&16383
  for my in range(16):
   for mx in range(16):
    m=bank[ptr+my*16+mx]
    for t in range(4):
     tile=b[0x5a00+4*m+t];tile+=256 if tile<128 else 0
     for y in range(8):
      lo,hi=b[tile*16+y*2:tile*16+y*2+2]
      for x in range(8):
       v=((lo>>(7-x))&1)|(((hi>>(7-x))&1)<<1);s=pal[(b[0x7f47]>>(2*v))&3]
       im.putpixel(((sx-a.x)*256+mx*16+t%2*8+x,(sy-a.y)*256+my*16+t//2*8+y),(s,s,s))
d=ImageDraw.Draw(im)
for sy in range(a.height):
 for sx in range(a.width):d.rectangle((sx*256,sy*256,sx*256+255,sy*256+255),outline='#a06060');d.text((sx*256+4,sy*256+4),f'{a.bank:X}{(a.y+sy)%16:X}{(a.x+sx)%16:X}',fill='red',stroke_width=1,stroke_fill='white')
# Collision callers add OAM offsets, then getTilemapAddress subtracts them.
# Stored world coordinates therefore use the pose offsets without OAM offsets.
pose=b[0x5020];center_y=22 if pose in (5,6,8,11,12,13,14,16,18) else 10
x=(int.from_bytes(b[0x7fc2:0x7fc4],'little')&4095)+8-a.x*256;y=(int.from_bytes(b[0x7fc0:0x7fc2],'little')&4095)+center_y-a.y*256
d.ellipse((x-5,y-5,x+5,y+5),outline='red',width=2)
if a.scale!=1:im=im.resize((int(im.width*a.scale),int(im.height*a.scale)))
im.save(a.output)
