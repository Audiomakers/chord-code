from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.boundsPen import BoundsPen
import os
OUT='Chord Code 2.0 - Kit Visual/01 Logo'; os.makedirs(OUT+'/svg',exist_ok=True)
f=TTFont('/usr/share/fonts/opentype/inter/Inter-Bold.otf'); gs=f.getGlyphSet(); cmap=f.getBestCmap(); upm=f['head'].unitsPerEm
def text_path(s, size, x0, baseline, tracking=0.0):
    scale=size/upm; x=x0; paths=[]
    for ch in s:
        g=cmap[ord(ch)]; pen=SVGPathPen(gs); gs[g].draw(pen)
        d=pen.getCommands()
        if d: paths.append(f'<path transform="translate({x:.2f},{baseline:.2f}) scale({scale:.5f},{-scale:.5f})" d="{d}"/>')
        x+=gs[g].width*scale+tracking*size
    return ''.join(paths), x
ICON='''<defs><linearGradient id="a" x1="0" y1="1" x2="1" y2="0"><stop offset="0" stop-color="#ff5a0a"/><stop offset="0.85" stop-color="#ff9f3c"/><stop offset="1" stop-color="#ff8c3a"/></linearGradient></defs>'''
def icon(x,y,s,mono=None):
    u=s/38; fill = mono or 'url(#a)'; bar = '#160904' if not mono else ('#0b0d11' if mono=='#ffffff' else '#ffffff')
    bars=[(8,14,10),(14.5,9,20),(21,12,14),(27.5,7,24)]
    r=f'<rect x="{x}" y="{y}" width="{s}" height="{s}" rx="{10*u:.2f}" fill="{fill}"/>'
    r+=''.join(f'<rect x="{x+bx*u:.2f}" y="{y+by*u:.2f}" width="{3.5*u:.2f}" height="{bh*u:.2f}" rx="{1.75*u:.2f}" fill="{bar}"/>' for bx,by,bh in bars)
    return r
def horizontal(name, chord, code, bg=None, mono=None):
    s=120; size=78
    p1,x1=text_path('CHORD',size,s+34,s/2+size*0.36,0.0)
    p2,x2=text_path('CODE',size,x1+size*0.24,s/2+size*0.36,0.0)
    w=x2+4; h=s
    body=(f'<rect width="{w}" height="{h}" fill="{bg}"/>' if bg else '')+icon(0,0,s,mono)+f'<g fill="{chord}">{p1}</g><g fill="{code}">{p2}</g>'
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.1f} {h}" width="{w:.0f}" height="{h}">{ICON}{body}</svg>'
    open(f'{OUT}/svg/{name}.svg','w').write(svg); return svg
def vertical(name, chord, code, mono=None):
    s=200; size=86
    p1,x1=text_path('CHORD',size,0,0); p2,x2=text_path('CODE',size,x1+size*0.24,0)
    tw=x2; w=max(tw,s)+0; ox=(w-tw)/2
    p1,x1=text_path('CHORD',size,ox,s+60+size*0.72); p2,x2=text_path('CODE',size,x1+size*0.24,s+60+size*0.72)
    h=s+60+size*0.95
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w:.1f} {h:.1f}" width="{w:.0f}" height="{h:.0f}">{ICON}{icon((w-s)/2,0,s,mono)}<g fill="{chord}">{p1}</g><g fill="{code}">{p2}</g></svg>'
    open(f'{OUT}/svg/{name}.svg','w').write(svg)
horizontal('logo-horizontal-fundo-escuro','#f2f4f8','#ff7a12')
horizontal('logo-horizontal-fundo-claro','#0b0d11','#ff5a0a')
horizontal('logo-horizontal-branco','#ffffff','#ffffff',mono='#ffffff')
horizontal('logo-horizontal-preto','#0b0d11','#0b0d11',mono='#0b0d11')
vertical('logo-vertical-fundo-escuro','#f2f4f8','#ff7a12')
vertical('logo-vertical-fundo-claro','#0b0d11','#ff5a0a')
open(f'{OUT}/svg/icone.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 38 38" width="1024" height="1024">{ICON}{icon(0,0,38)}</svg>')
open(f'{OUT}/svg/icone-branco.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 38 38" width="1024" height="1024">{icon(0,0,38,"#ffffff")}</svg>')
wp1,wx=text_path('CHORD',78,0,78*0.75); wp2,wx2=text_path('CODE',78,wx+78*0.24,78*0.75)
open(f'{OUT}/svg/wordmark-fundo-escuro.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {wx2:.1f} 78" width="{wx2:.0f}" height="78"><g fill="#f2f4f8">{wp1}</g><g fill="#ff7a12">{wp2}</g></svg>')
print('ok')
