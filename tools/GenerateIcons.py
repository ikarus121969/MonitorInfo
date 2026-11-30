"""Draw original, individual, transparent monitor icons. Requires CairoSVG and Pillow."""
from pathlib import Path
import cairosvg
from PIL import Image, ImageDraw, ImageFont
root=Path(__file__).resolve().parents[1]
output=root/'Skins/RainMonitorInfo/@Resources/Icons'
output.mkdir(parents=True,exist_ok=True)
svgdir=root/'docs/IconSources';svgdir.mkdir(exist_ok=True)
DEFS='''<defs>
<linearGradient id="metal" x2="0.25" y2="1"><stop stop-color="#f3f6fa"/><stop offset=".35" stop-color="#b3bcc7"/><stop offset=".68" stop-color="#7c8794"/><stop offset="1" stop-color="#c6d0d9"/></linearGradient>
<linearGradient id="bezel" x2=".5" y2="1"><stop stop-color="#777f88"/><stop offset=".3" stop-color="#303943"/><stop offset="1" stop-color="#101820"/></linearGradient>
<linearGradient id="screen" x2="1" y2="1"><stop stop-color="#94dfff"/><stop offset=".35" stop-color="#2879b9"/><stop offset=".75" stop-color="#154578"/><stop offset="1" stop-color="#0a244a"/></linearGradient>
<linearGradient id="edge" x2="1" y2="1"><stop stop-color="#394653"/><stop offset="1" stop-color="#0d131b"/></linearGradient>
<radialGradient id="lens"><stop stop-color="#c2efff"/><stop offset=".3" stop-color="#4396d6"/><stop offset=".65" stop-color="#153355"/><stop offset="1" stop-color="#0c1421"/></radialGradient>
</defs>'''
def rect(x,y,w,h,fill,rx=0,stroke='',sw=1):
 return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}"' if stroke else '')+'/>'
def poly(points,fill,stroke='',sw=1):
 return f'<polygon points="{points}" fill="{fill}"'+(f' stroke="{stroke}" stroke-width="{sw}" stroke-linejoin="round"' if stroke else '')+'/>'
def ellipse(x,y,rx,ry,fill,opacity=1):return f'<ellipse cx="{x}" cy="{y}" rx="{rx}" ry="{ry}" fill="{fill}" opacity="{opacity}"/>'
def monitor(r,kind):
 w=min(220,154*r);h=w/r
 if h>160:h=160;w=h*r
 x=(256-w)/2-3;y=100-h/2 if kind!=5 else 106-h/2
 bottom=y+h;cx=128;body=''
 body+=ellipse(129,221,min(w*.32+11,87),9,'#152130',.14)
 if kind not in (6,7,9):
  body+=poly(f'{cx-12},{bottom-4} {cx+12},{bottom-4} {cx+10},201 {cx-10},201','url(#metal)','#55616b')
  body+=poly(f'{cx-12},199 {cx+12},199 {cx+45},213 {cx+42},220 {cx-45},220 {cx-47},214','url(#metal)','#4b5663')
  body+=rect(cx-43,216,85,5,'#46525f',2)
 if kind==7:
  for xx,d in [(x+25,-1),(x+w-25,1)]:body+=poly(f'{xx-7},{bottom-2} {xx+7},{bottom-2} {xx+d*19+5},216 {xx+d*19-9},216','url(#metal)','#46525f')
 if kind==9:
  body+=f'<rect x="{x+15}" y="{y-14}" width="{w-1}" height="{h}" rx="7" fill="none" stroke="#5d9dcc" stroke-width="3" stroke-dasharray="7 5" opacity=".8"/>'
 body+=poly(f'{x+2},{y+2} {x+12},{y-6} {x+w+10},{y-6} {x+w+10},{bottom-7} {x+w},{bottom} {x+w},{y+2}','url(#edge)','#586774',1.2)
 body+=rect(x,y,w,h,'url(#bezel)',6,'#aeb9c4',1.8)
 b=7 if kind!=7 else 5
 body+=rect(x+b,y+b,w-2*b,h-2*b-4,'url(#screen)',2,'#0b1c2b',1.2)
 body+=poly(f'{x+b+1},{y+b+1} {x+w-b-1},{y+b+1} {x+b+1},{y+h*.77}','#e0f6ff') .replace('fill="#e0f6ff"','fill="#e0f6ff" opacity=".12"')
 body+=ellipse(x+w-14,bottom-5,2.1,1.3,'#69cfff')
 if kind==0:
  body+='<path d="M111 81 C111 56 152 54 152 80 C152 93 131 98 131 111" stroke="#f2f7fc" stroke-width="9" fill="none" stroke-linecap="round"/><circle cx="131" cy="126" r="5" fill="#f2f7fc"/>'
 if kind==6:
  body+=poly(f'{x},{bottom-1} {x+w},{bottom-1} {x+w+27},209 {x-27},209','url(#metal)','#54616e',1.2)
  body+=poly(f'{x+5},{bottom+4} {x+w-5},{bottom+4} {x+w+10},197 {x-10},197','#394755')
  for a in range(5):
   yy=bottom+8+a*(185-bottom)/5
   if yy<196:
    for k in range(10):body+=rect(x+9+k*(w-18)/10,yy,(w-18)/10-2,3,'#94a3b0',.7)
  body+=rect(108,199,40,7,'#a2afbb',1,'#667683')+poly(f'{x-27},209 {x+w+27},209 {x+w+21},215 {x-21},215','url(#edge)')
 if kind==9:
  # Overlay a small blue network badge, not a written label.
  body+=ellipse(197,167,22,22,'#1c5e95')+ellipse(197,167,19,19,'#317fb3')
  body+='<path d="M187 171 L197 159 L207 171 M187 171 L207 171" fill="none" stroke="#e9f8ff" stroke-width="2.5"/><g fill="#f1fbff"><circle cx="187" cy="171" r="4"/><circle cx="197" cy="159" r="4"/><circle cx="207" cy="171" r="4"/></g>'
 return body
def projector():
 return ellipse(130,192,103,13,'#152130',.15)+poly('21,96 56,66 218,78 239,108 239,173 210,187 21,170','url(#metal)','#52616f',2)+poly('21,96 196,108 239,90 218,78 56,66','url(#metal)','#8c9ca9',1.4)+rect(21,101,207,75,'url(#bezel)',15,'#a2acb7',1.5)+rect(29,113,80,49,'#212d38',6)+''.join(rect(36+i*8,119,4,36,'#84909b',1) for i in range(9))+ellipse(181,138,34,32,'#8493a3')+ellipse(181,138,29,27,'#111a26')+ellipse(181,138,23,22,'url(#lens)')+ellipse(174,130,8,7,'#daf5ff',.6)+rect(119,109,14,4,'#67c7ff',2)+rect(40,175,29,10,'#4e5e6d',3)+rect(181,177,28,10,'#4e5e6d',3)
ratios={0:1.55,1:1.333,2:1.777,3:2.333,4:3.555,5:.5625,6:1.6,7:1.777,9:1.777}
names=['Unknown Display','Standard Monitor','Widescreen Monitor','Ultrawide Monitor','Super Ultrawide','Portrait Monitor','Internal Display','Television','Projector','Virtual Display']
for i in range(10):
 b=projector() if i==8 else monitor(ratios[i],i)
 svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="256" height="256" viewBox="0 0 256 256">{DEFS}{b}</svg>'
 (svgdir/f'{i}.svg').write_text(svg,encoding='utf-8')
 cairosvg.svg2png(bytestring=svg.encode(),write_to=str(output/f'{i}.png'),output_width=256,output_height=256)
 # Preserve true RGBA and no opaque canvas.
 im=Image.open(output/f'{i}.png').convert('RGBA');im.save(output/f'{i}.png')
canvas=Image.new('RGB',(1250,560),'#edf1f5');d=ImageDraw.Draw(canvas)
try:font=ImageFont.truetype('DejaVuSans.ttf',16)
except OSError:font=ImageFont.load_default()
for i,n in enumerate(names):
 x=(i%5)*250;y=(i//5)*280;im=Image.open(output/f'{i}.png').resize((220,220),Image.Resampling.LANCZOS);canvas.paste(im,(x+15,y+4),im);d.text((x+125,y+242),f'{i} – {n}',font=font,fill='#26313e',anchor='mm')
canvas.save(root/'docs/Overview.png')
print('Created 10 independent RGBA PNG icons and overview.')
