# Gera todos os SVGs de art-assets/06-elementos-vetor a partir das mesmas medidas e cores do código do plugin
# (Source/ChordCodeTheme.h, Source/AMUI.cpp, Source/PluginEditor.cpp). Texto sai em curvas (Inter via fontTools),
# então os SVGs abrem iguais em qualquer programa, sem precisar da fonte instalada.
#
# Rodar na raiz do repo:  pip install fonttools  &&  python3 art-assets/07-codigo/ferramentas/gerar-vetores.py
import json, math, os, re

ROOT = os.path.join(os.path.dirname(__file__), '..', '..')
OUT = os.path.join(ROOT, '06-elementos-vetor')
FONTS = os.path.join(ROOT, '04-tipografia', 'Inter')
TOKENS = json.load(open(os.path.join(ROOT, '03-cores', 'tokens.json'), encoding='utf-8'))
C = {k: v['hex'] for k, v in TOKENS['cores'].items()}

from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen

_fonts = {}
def face(weight):
    if weight not in _fonts:
        f = TTFont(os.path.join(FONTS, f'Inter-{weight}.otf'))
        _fonts[weight] = (f.getGlyphSet(), f.getBestCmap(), f['head'].unitsPerEm)
    return _fonts[weight]

def text_width(s, size, weight='SemiBold', kerning=0.0):
    gs, cmap, upm = face(weight)
    return sum(gs[cmap.get(ord(ch), cmap[ord('?')])].width * size / upm + kerning * size for ch in s)

def text(s, size, x, baseline, fill, weight='SemiBold', kerning=0.0, anchor='start', opacity=1.0, max_width=None):
    """Text as paths. anchor: start | middle | end. kerning = JUCE extraKerningFactor (fraction of the size).
    max_width: squeezes the text horizontally to fit, like JUCE drawFittedText."""
    gs, cmap, upm = face(weight)
    w = text_width(s, size, weight, kerning)
    if max_width and w > max_width:
        sq = max_width / w
        inner = text(s, size, 0, 0, fill, weight, kerning, 'start', opacity)
        if anchor == 'middle': x -= max_width / 2
        elif anchor == 'end': x -= max_width
        return f'<g transform="translate({x:.2f},{baseline:.2f}) scale({sq:.4f},1)">{inner}</g>'
    if anchor == 'middle': x -= w / 2
    elif anchor == 'end': x -= w
    sc = size / upm; out = []
    for ch in s:
        g = cmap.get(ord(ch), cmap[ord('?')])
        pen = SVGPathPen(gs); gs[g].draw(pen); d = pen.getCommands()
        if d: out.append(f'<path transform="translate({x:.2f},{baseline:.2f}) scale({sc:.5f},{-sc:.5f})" d="{d}"/>')
        x += gs[g].width * sc + kerning * size
    op = f' opacity="{opacity}"' if opacity < 1 else ''
    return f'<g fill="{fill}"{op}>' + ''.join(out) + '</g>'

def mid_baseline(top, height, size):
    """Baseline that centres Inter caps/x-height in a box (what JUCE centred text does)."""
    return top + height / 2 + size * 0.36

def svg(w, h, body, defs=''):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{w:g}" height="{h:g}" viewBox="0 0 {w:g} {h:g}">'
            + (f'<defs>{defs}</defs>' if defs else '') + body + '</svg>\n')

def save(rel, content):
    path = os.path.join(OUT, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8').write(content)

def rgba(hexc, a):
    return f'{hexc}" fill-opacity="{a}' if a < 1 else hexc

# ---------------------------------------------------------------- icons (AMUI, Lucide style, 24 grid, 1.75 stroke)
src = open(os.path.join(ROOT, '..', 'Source', 'AMUI.cpp'), encoding='utf-8').read()
ICONS = dict(re.findall(r'case Icon::(\w+): return R"\((.*?)\)";', src))
ICON_PT = {'play': 'play', 'stop': 'stop', 'variation': 'variacao', 'dice': 'aleatorio', 'newMelody': 'nova-melodia',
           'sparkle': 'gerar-brilho', 'history': 'historico', 'midi': 'arquivo-midi', 'wav': 'arquivo-wav', 'save': 'salvar',
           'gear': 'configuracoes', 'lock': 'cadeado-fechado', 'unlock': 'cadeado-aberto', 'record': 'gravar', 'key': 'chave-licenca',
           'mail': 'email', 'drum': 'batida', 'piano': 'teclado-midi', 'chevron': 'seta-baixo', 'left': 'seta-esquerda',
           'right': 'seta-direita', 'plus': 'mais', 'close': 'fechar', 'note': 'nota', 'bars': 'barras', 'check': 'ok', 'sub': 'sub-grave'}

def icon_group(name, x, y, size, colour):
    body = ICONS[name].replace('#ffffff', colour)
    s = size / 24
    return (f'<g transform="translate({x:.2f},{y:.2f}) scale({s:.4f})" fill="none" stroke="{colour}" stroke-width="1.75" '
            f'stroke-linecap="round" stroke-linejoin="round">{body}</g>')

for key, pt in ICON_PT.items():
    for folder, col in (('branco', C['textPrimary']), ('laranja', C['orangeBrand']), ('cinza', C['textSecondary'])):
        save(f'icones/{folder}/{pt}.svg', svg(24, 24, icon_group(key, 0, 0, 24, col)))

# ---------------------------------------------------------------- logo mark (4 bars) used in the header
def mark(x, y, s):
    u = s / 38
    bars = [(8, 14, 10), (14.5, 9, 20), (21, 12, 14), (27.5, 7, 24)]
    out = f'<rect x="{x}" y="{y}" width="{s}" height="{s}" rx="{8 * s / 30:.2f}" fill="url(#accent)"/>'
    out += ''.join(f'<rect x="{x + bx * u:.2f}" y="{y + by * u:.2f}" width="{3.5 * u:.2f}" height="{bh * u:.2f}" rx="{1.75 * u:.2f}" fill="#160904"/>' for bx, by, bh in bars)
    return out

ACCENT = ('<linearGradient id="accent" x1="0" y1="1" x2="1" y2="0">'
          f'<stop offset="0" stop-color="{C["orange"]}"/><stop offset="0.85" stop-color="#FF9D3B"/>'
          f'<stop offset="1" stop-color="{C["orangeLight"]}"/></linearGradient>')

# ---------------------------------------------------------------- buttons
FIELD, FIELD_LINE, FIELD_HOVER, FIELD_HOVER_LINE = '#141820', '#232834', '#181D26', '#2C3240'
INK = C['ink']

def gerar(state='normal', w=324, h=92):
    body = f'<rect width="{w}" height="{h}" rx="12" fill="url(#accent)"/>'
    if state == 'hover': body += f'<rect width="{w}" height="{h}" rx="12" fill="#ffffff" fill-opacity="0.08"/>'
    if state == 'pressionado': body += f'<rect width="{w}" height="{h}" rx="12" fill="#000000" fill-opacity="0.10"/>'
    t = 'GERAR'; f = 22; k = 0.08
    tw = text_width(t, f, 'SemiBold', k) + 30
    x0 = (w - tw) / 2
    body += icon_group('sparkle', x0 + 1, h / 2 - 10, 20, '#FFF4EA')
    body += text(t, f, x0 + 30, mid_baseline(0, h, f), '#FFF4EA', 'SemiBold', k)
    return svg(w, h, body, ACCENT)

for st in ('normal', 'hover', 'pressionado'):
    save(f'botoes/botao-gerar-{st}.svg', gerar(st))
save('botoes/botao-gerar-largo-1000x200.svg', gerar('normal', 1000, 200).replace('rx="12"', 'rx="26"'))

def ghost(label, icon, on=False, hover=False, w=157, h=44):
    fill = '#22170F' if on else (FIELD_HOVER if hover else FIELD)
    line = C['orangeBrand'] if on else (FIELD_HOVER_LINE if hover else FIELD_LINE)
    lop = ' stroke-opacity="0.8"' if on else ''
    col = C['orangeBrand'] if on else INK
    body = f'<rect x="0.5" y="0.5" width="{w - 1}" height="{h - 1}" rx="10" fill="{fill}" stroke="{line}"{lop}/>'
    if not label:
        body += icon_group(icon, w / 2 - 9, h / 2 - 9, 18, col)
        return svg(w, h, body)
    tw = text_width(label, 15, 'SemiBold', 0.04) + 28
    x0 = (w - tw) / 2
    body += icon_group(icon, x0, h / 2 - 9, 18, col)
    body += text(label, 15, x0 + 28, mid_baseline(0, h, 15), col, 'SemiBold', 0.04)
    return svg(w, h, body)

for lab, ic, nm in (('VARIAÇÃO', 'variation', 'variacao'), ('ALEATÓRIO', 'dice', 'aleatorio')):
    save(f'botoes/botao-{nm}.svg', ghost(lab, ic))
    save(f'botoes/botao-{nm}-hover.svg', ghost(lab, ic, hover=True))
for ic, nm in (('drum', 'batida'), ('piano', 'teclado-midi'), ('history', 'historico'), ('gear', 'configuracoes'),
               ('stop', 'stop'), ('wav', 'ouvir-previa')):
    save(f'botoes/icone-{nm}.svg', ghost('', ic, w=40, h=40))
    save(f'botoes/icone-{nm}-ligado.svg', ghost('', ic, on=True, w=40, h=40))

def play(playing=False, hover=False, s=64):
    body = f'<circle cx="{s/2}" cy="{s/2}" r="{s/2}" fill="#ffffff" fill-opacity="{0.10 if hover else 0.06}"/>'
    body += f'<circle cx="{s/2}" cy="{s/2}" r="{s/2 - 6}" fill="{"#FFFFFF" if playing else "#EEF1F6"}"/>'
    body += icon_group('stop' if playing else 'play', s / 2 - 11, s / 2 - 11, 22, C['background'])
    return svg(s, s, body)
save('botoes/play-parado.svg', play())
save('botoes/play-hover.svg', play(hover=True))
save('botoes/play-tocando.svg', play(True))

def tile(label, hover=False, w=157, h=44):
    line = '#4A5262' if hover else '#2A303C'
    body = (f'<rect x="1" y="1" width="{w-2}" height="{h-2}" rx="10" fill="{"#161A22" if hover else "#0F1217"}" '
            f'stroke="{line}" stroke-dasharray="5 4"/>')
    tw = text_width(label, 15, 'SemiBold', 0.04) + 26
    x0 = (w - tw) / 2; gy = h / 2 - 9
    for yy in range(3):
        for xx in range(2):
            body += f'<circle cx="{x0 + 2.2 + 5 * xx:.2f}" cy="{gy + 4.2 + 5 * yy:.2f}" r="1.2" fill="{C["textSecondary"]}"/>'
    body += text(label, 15, x0 + 20, mid_baseline(0, h, 15), INK, 'SemiBold', 0.04)
    return svg(w, h, body)
for lab in ('MIDI', 'WAV'):
    save(f'botoes/arrastar-{lab.lower()}.svg', tile(lab))
    save(f'botoes/arrastar-{lab.lower()}-hover.svg', tile(lab, True))

# ---------------------------------------------------------------- header: chips, pills, tabs
def chip(label, value, locked=False, hover=False, lockable=True, w=136, h=40):
    body = (f'<rect x="0.5" y="0.5" width="{w-1}" height="{h-1}" rx="10" fill="{FIELD_HOVER if hover else FIELD}" '
            f'stroke="{C["orangeBrand"] if locked else (FIELD_HOVER_LINE if hover else FIELD_LINE)}"'
            + (' stroke-opacity="0.45"' if locked else '') + '/>')
    body += text(label, 10.5, 14, mid_baseline(5, 14, 10.5), C['textQuiet'], 'SemiBold', 0.08)
    body += text(value, 15, 14, mid_baseline(18, 18, 15), C['textPrimary'], 'SemiBold', max_width=w - 52)
    ix, iy = w - 19 - 7, h / 2 - 7
    if lockable and (locked or hover):
        body += icon_group('lock' if locked else 'unlock', ix, iy, 14, C['orangeBrand'] if locked else C['textQuiet'])
    else:
        body += icon_group('chevron', ix, iy, 14, C['textQuiet'])
    return svg(w, h, body)

for lab, val, nm in (('TOM', 'F', 'tom'), ('ESCALA', 'Menor natural', 'escala'), ('ESTILO', 'R&B', 'estilo'), ('VIBE', 'Romântico', 'vibe')):
    save(f'cabecalho/chip-{nm}.svg', chip(lab, val))
    save(f'cabecalho/chip-{nm}-hover.svg', chip(lab, val, hover=True))
    save(f'cabecalho/chip-{nm}-travado.svg', chip(lab, val, locked=True))

def pill(label, w, on=False, dot=False, live=False):
    body = f'<rect x="0.5" y="0.5" width="{w-1}" height="39" rx="10" fill="{"#1D140D" if on else "none"}" stroke="{C["orangeBrand"] if on else "#1F242E"}"' + (' stroke-opacity="0.55"' if on else '') + '/>'
    x = 14.5
    if dot:
        col = C['success'] if live else C['textQuiet']
        if live: body += f'<circle cx="{x+4}" cy="20" r="8" fill="{col}" fill-opacity="0.25"/>'
        body += f'<circle cx="{x+4}" cy="20" r="4" fill="{col}"/>'
        x += 16
    else:
        body += icon_group('right', x + 0.5, 12.5, 15, C['orangeBrand'] if on else C['textQuiet'])
        x += 24
    body += text(label, 13, x, mid_baseline(0, 40, 13), INK if (on or dot) else C['textSecondary'], 'SemiBold')
    return svg(w, 40, body)
save('cabecalho/pill-sync-120bpm.svg', pill('SYNC · 120 BPM', 152, dot=True, live=True))
save('cabecalho/pill-sync-sem-sinal.svg', pill('SYNC · 120 BPM', 152, dot=True, live=False))
save('cabecalho/pill-midi-out-ligado.svg', pill('MIDI OUT', 122, on=True))
save('cabecalho/pill-midi-out-desligado.svg', pill('MIDI OUT', 122))
save('cabecalho/pill-link-desligado.svg', pill('LINK', 92))
save('cabecalho/pill-link-canal-1.svg', pill('LINK · 1', 92, on=True))

def segmented(items, sel, w, h=38, hovered=-1):
    body = f'<rect x="0.5" y="0.5" width="{w-1}" height="{h-1}" rx="10" fill="#0D1015" stroke="{FIELD_LINE}"/>'
    cw = (w - 8) / len(items)
    for i, it in enumerate(items):
        x = 4 + cw * i
        if i == sel: body += f'<rect x="{x+1:.2f}" y="4" width="{cw-2:.2f}" height="{h-8}" rx="7" fill="#222834"/>'
        elif i == hovered: body += f'<rect x="{x+1:.2f}" y="4" width="{cw-2:.2f}" height="{h-8}" rx="7" fill="#161A22"/>'
        body += text(it, 14, x + cw / 2, mid_baseline(0, h, 14), C['textPrimary'] if i == sel else C['textSecondary'], 'SemiBold', anchor='middle')
    return svg(w, h, body)
save('cabecalho/abas-acordes.svg', segmented(['ACORDES', 'FX'], 0, 176, 40))
save('cabecalho/abas-fx.svg', segmented(['ACORDES', 'FX'], 1, 176, 40))
for i, b in enumerate(['2', '4', '8']):
    save(f'editor/compassos-{b}.svg', segmented(['2', '4', '8'], i, 150))
for i, l in enumerate(['Tudo', 'Acordes', 'Baixo', 'Separado']):
    save(f'editor/camada-{l.lower()}.svg', segmented(['Tudo', 'Acordes', 'Baixo', 'Separado'], i, 350))
for i, l in enumerate(['Fechado', 'Aberto', 'Drop 2', 'Spread']):
    save(f'inspetor/forma-{l.lower().replace(" ", "")}.svg', segmented(['Fechado', 'Aberto', 'Drop 2', 'Spread'], i, 308, 40))
for i, l in enumerate(['Raiz', '1ª', '2ª']):
    save(f'inspetor/inversao-{["raiz","1","2"][i]}.svg', segmented(['Raiz', '1ª', '2ª'], i, 146))
for i, l in enumerate(['−1', '0', '+1']):
    save(f'inspetor/oitava-{["menos1","0","mais1"][i]}.svg', segmented(['−1', '0', '+1'], i, 146))

save('cabecalho/logo-cabecalho.svg', svg(200, 40, mark(0, 5, 30) +
     text('CHORD', 22, 42, mid_baseline(0, 40, 22), C['textPrimary'], 'Bold') +
     text('CODE', 22, 42 + text_width('CHORD', 22, 'Bold') + 7, mid_baseline(0, 40, 22), C['orangeBrand'], 'Bold'), ACCENT))

# ---------------------------------------------------------------- stepped knobs (every level of every knob)
def pt(cx, cy, r, a):  # JUCE angle: 0 = top, clockwise
    return cx + r * math.sin(a), cy - r * math.cos(a)

def arc(cx, cy, r, a0, a1):
    x0, y0 = pt(cx, cy, r, a0); x1, y1 = pt(cx, cy, r, a1)
    large = 1 if (a1 - a0) > math.pi else 0
    return f'M{x0:.2f},{y0:.2f} A{r},{r} 0 {large} 1 {x1:.2f},{y1:.2f}'

def knob(title, mn, mx, levels, value, w=235, h=208, hover=False):
    cx, cy, r = w / 2, 84, 50
    n = len(levels); start, span = -math.pi * 0.75, math.pi * 1.5
    gap = math.radians(10 if n > 4 else 12); seg = span / n
    body = ''
    for i in range(n):
        a0 = start + seg * i + gap / 2; a1 = start + seg * (i + 1) - gap / 2
        body += f'<path d="{arc(cx, cy, r, a0, a1)}" fill="none" stroke="{C["orangeBrand"] if i <= value else "#232833"}" stroke-width="7"/>'
        dx, dy = pt(cx, cy, r + 13, (a0 + a1) / 2)
        body += f'<circle cx="{dx:.2f}" cy="{dy:.2f}" r="2.25" fill="{C["orangeBrand"] if i == value else "#3A404C"}"/>'
    defs = '<linearGradient id="kb" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#222731"/><stop offset="1" stop-color="#0E1116"/></linearGradient>'
    body += f'<circle cx="{cx}" cy="{cy}" r="34" fill="url(#kb)" stroke="{"#3A4150" if hover else "#272C37"}"/>'
    p = start + seg * (value + 0.5)
    x0, y0 = pt(cx, cy, 14, p); x1, y1 = pt(cx, cy, 26, p)
    body += f'<line x1="{x0:.2f}" y1="{y0:.2f}" x2="{x1:.2f}" y2="{y1:.2f}" stroke="#ffffff" stroke-width="3.5"/>'
    body += text(mn, 10.5, cx - 10, mid_baseline(138, 14, 10.5), C['textQuiet'], 'SemiBold', 0.08, 'end')
    body += text(mx, 10.5, cx + 10, mid_baseline(138, 14, 10.5), C['textQuiet'], 'SemiBold', 0.08)
    body += text(title, 13, cx, mid_baseline(160, 18, 13), INK, 'SemiBold', 0.08, 'middle')
    body += text(levels[value], 16, cx, mid_baseline(180, 22, 16), C['orangeBrand'], 'SemiBold', anchor='middle')
    return svg(w, h, body, defs)

KNOBS = [('movimento', 'MOVIMENTO', 'PARADO', 'MÁXIMO', ['Parado', 'Leve', 'Normal', 'Muito', 'Máximo']),
         ('complexidade', 'COMPLEXIDADE', 'AUTO', 'JAZZ', ['Auto', 'Simples', 'Colorido', 'Rico', 'Sofisticado']),
         ('tensao', 'TENSÃO', 'AUTO', 'ALTA', ['Auto', 'Nenhuma', 'Leve', 'Média', 'Alta']),
         ('riqueza', 'RIQUEZA', 'ENXUTO', 'ENORME', ['Enxuto', 'Normal', 'Cheio', 'Enorme']),
         ('humanizar', 'HUMANIZAR', 'OFF', 'AO VIVO', ['Off', 'Leve', 'Médio', 'Solto'])]
for nm, title, mn, mx, levels in KNOBS:
    for v, lv in enumerate(levels):
        slug = lv.lower().replace('á', 'a').replace('é', 'e').replace('í', 'i')
        save(f'knobs/{nm}/{nm}-{v+1}-{slug}.svg', knob(title, mn, mx, levels, v))

# ---------------------------------------------------------------- chord blocks, notes, roll
FUNC = {'TÔNICA': C['tonic'], 'SUBDOMINANTE': C['subdominant'], 'DOMINANTE': C['dominant']}

def block(name, roman, colour, w, sel=False, locked=False, hover=False, x=0.0, y=0.0, standalone=True, transition=False):
    h = 56; rid = f'clip{abs(hash((name, x, y, w))) % 10**8}'
    defs = f'<clipPath id="{rid}"><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10"/></clipPath>'
    body = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{"#191E27" if hover and not sel else "#151922"}"/>'
    if sel: body += f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="10" fill="{colour}" fill-opacity="0.16"/>'
    body += (f'<rect x="{x+0.5}" y="{y+0.5}" width="{w-1}" height="{h-1}" rx="10" fill="none" '
             f'stroke="{colour if sel else "#232834"}" stroke-width="{1.5 if sel else 1}"/>')
    body += f'<rect x="{x}" y="{y}" width="3" height="{h}" fill="{colour}" clip-path="url(#{rid})"/>'
    size = 14 if w < 64 else 18
    tw_max = w - 22 - (62 if sel and w > 110 else 0)
    body += text(name, size, x + 12, mid_baseline(y + 6, 24, size), C['textPrimary'], 'SemiBold', opacity=0.82 if transition and not sel else 1, max_width=max(10, tw_max))
    body += text(roman, 12, x + 12, mid_baseline(y + 30, 16, 12), colour, 'SemiBold')
    if sel and w > 110:
        for ax, ic in ((w - 64, 'variation'), (w - 34, 'lock' if locked else 'unlock')):
            body += f'<rect x="{x+ax}" y="{y+10}" width="26" height="26" rx="7" fill="{colour}" fill-opacity="0.22"/>'
            body += icon_group(ic, x + ax + 6, y + 16, 14, colour)
    elif locked:
        body += icon_group('lock', x + w - 20, y + 8, 12, colour)
    return (svg(w, h, body, defs) if standalone else (defs, body))

for fn, col in FUNC.items():
    slug = {'TÔNICA': 'tonica', 'SUBDOMINANTE': 'subdominante', 'DOMINANTE': 'dominante'}[fn]
    ex = {'TÔNICA': ('Cmaj7', 'I'), 'SUBDOMINANTE': ('Fmaj9', 'IV'), 'DOMINANTE': ('G7', 'V')}[fn]
    save(f'acordes/bloco-{slug}.svg', block(*ex, col, 270))
    save(f'acordes/bloco-{slug}-selecionado.svg', block(*ex, col, 270, sel=True))
    save(f'acordes/bloco-{slug}-travado.svg', block(*ex, col, 270, locked=True))
    save(f'acordes/bloco-{slug}-selecionado-travado.svg', block(*ex, col, 270, sel=True, locked=True))
    save(f'acordes/bloco-{slug}-estreito.svg', block(ex[0], ex[1], col, 90))
    # piano-roll note
    save(f'acordes/nota-{slug}.svg', svg(200, 14, f'<rect x="0" y="1" width="200" height="12" rx="3" fill="{col}" fill-opacity="0.68"/>'))
    save(f'acordes/nota-{slug}-selecionada.svg', svg(204, 18, f'<rect x="0" y="0" width="204" height="18" rx="4" fill="{col}" fill-opacity="0.25"/><rect x="2" y="3" width="200" height="12" rx="3" fill="{col}"/>'))
    save(f'acordes/selo-funcao-{slug}.svg', (lambda t: svg(text_width(t, 14) + 24, 30,
         f'<rect width="{text_width(t, 14) + 24:.2f}" height="30" rx="8" fill="{col}" fill-opacity="0.15"/>' +
         text(t, 14, (text_width(t, 14) + 24) / 2, mid_baseline(0, 30, 14), col, anchor='middle')))(f'{ex[1]} · {fn.capitalize()}'))

def is_black(n): return n % 12 in (1, 3, 6, 8, 10)

def roll(prog, W=1124, H=430, selected=0, playhead=None, lock=(), name_suffix=''):
    """Chord lane + piano roll exactly as RollView::paint draws it."""
    keysW, laneTop, laneH, rollTop = 54, 26, 60, 94
    bars = prog['compassos']; L = bars * 4
    notes = [n for c in prog['acordes'] for n in c['notas']]
    lo, hi = max(12, min(notes) - 4), min(115, max(notes) + 4)
    while hi - lo < 36:
        if hi < 115: hi += 1
        if hi - lo < 36 and lo > 12: lo -= 1
    rowH = (H - rollTop) / (hi - lo + 1)
    xOf = lambda b: keysW + b / L * (W - keysW)
    yOf = lambda n: rollTop + (hi - n) * rowH
    defs, body = '', f'<rect width="{W}" height="{H}" fill="{C["panel"]}"/>'
    for n in range(lo, hi + 1):
        y = yOf(n)
        body += f'<rect x="{keysW}" y="{y:.2f}" width="{W-keysW}" height="{rowH:.2f}" fill="{"#0C0F14" if is_black(n) else "#11141B"}"/>'
        if n % 12 == 0: body += f'<rect x="{keysW}" y="{y+rowH-1:.2f}" width="{W-keysW}" height="1" fill="#20242D"/>'
    body += f'<rect x="0" y="{rollTop}" width="{keysW-6}" height="{H-rollTop}" rx="3" fill="#C9CDD6"/>'
    for n in range(lo, hi + 1):
        y = yOf(n)
        if is_black(n): body += f'<rect x="0" y="{y+1:.2f}" width="28" height="{rowH-2:.2f}" rx="2" fill="#1A1D24"/>'
        if n % 12 in (0, 5): body += f'<rect x="0" y="{y+rowH-1:.2f}" width="{keysW-6}" height="1" fill="#8D929C"/>'
        if n % 12 == 0: body += text(f'C{n//12-1}', 9.5, keysW - 8, mid_baseline(y, rowH, 9.5), '#4A505C', anchor='end')
    for b in range(L + 1):
        x = xOf(b); bar = b % 4 == 0
        body += f'<rect x="{x:.2f}" y="{rollTop}" width="1" height="{H-rollTop}" fill="#ffffff" fill-opacity="{0.08 if bar else 0.03}"/>'
        body += f'<rect x="{x:.2f}" y="{0 if bar else 14}" width="1" height="{24 if bar else 10}" fill="{"#2E3440" if bar else "#262B36"}"/>'
        if bar and b < L: body += text(str(b // 4 + 1), 12, x + 6, mid_baseline(0, 16, 12), C['textSecondary'])
    for i, c in enumerate(prog['acordes']):
        col = FUNC[c['funcao']]; sel = i == selected
        x0 = xOf(c['inicio']) + 2; x1 = xOf(c['inicio'] + c['duracao']) - 3
        for n in c['notas']:
            if not lo <= n <= hi: continue
            y = yOf(n) + 1
            if sel: body += f'<rect x="{x0-2:.2f}" y="{y-2:.2f}" width="{max(3,x1-x0)+4:.2f}" height="{max(3,rowH-2)+4:.2f}" rx="4" fill="{col}" fill-opacity="0.25"/>'
            body += f'<rect x="{x0:.2f}" y="{y:.2f}" width="{max(3,x1-x0):.2f}" height="{max(3,rowH-2):.2f}" rx="3" fill="{col}" fill-opacity="{1 if sel else 0.68}"/>'
    for i, c in enumerate(prog['acordes']):
        bx0 = xOf(c['inicio']); bx1 = xOf(c['inicio'] + c['duracao'])
        d, b = block(c['nome'], c['grau'], FUNC[c['funcao']], max(6, bx1 - bx0 - 4), sel=i == selected, locked=i in lock,
                     x=round(bx0 + 2, 2), y=laneTop + 2, standalone=False, transition=c['transicao'])
        defs += d; body += b
    if playhead is not None:
        x = xOf(playhead)
        body += f'<rect x="{x-1:.2f}" y="8" width="2" height="{H-8}" fill="#ffffff" fill-opacity="0.88"/>'
        body += f'<path d="M{x-7:.2f},0 L{x+7:.2f},0 L{x:.2f},9 Z" fill="#ffffff" fill-opacity="0.88"/>'
    return svg(W, H, body, defs)

def overview(prog, W=560, H=40, playhead=None, selected=0):
    L = prog['compassos'] * 4; w = W - 8
    body = f'<rect x="0.5" y="0.5" width="{W-1}" height="{H-1}" rx="10" fill="#0B0D12" stroke="#1F242E"/>'
    for i, c in enumerate(prog['acordes']):
        x0 = 4 + c['inicio'] / L * w; x1 = 4 + (c['inicio'] + c['duracao']) / L * w
        past = playhead is not None and c['inicio'] + c['duracao'] <= playhead
        now = playhead is not None and c['inicio'] <= playhead < c['inicio'] + c['duracao']
        a = 0.9 if now else (0.5 if past else (0.45 if i == selected else 0.22))
        body += f'<rect x="{x0+1.5:.2f}" y="6" width="{max(2,x1-x0-3):.2f}" height="{H-12}" rx="6" fill="{FUNC[c["funcao"]]}" fill-opacity="{a}"/>'
    for b in range(4, L, 4):
        body += f'<rect x="{4 + b / L * w:.2f}" y="0" width="1" height="{H}" fill="#2A2F3A"/>'
    if playhead is not None:
        x = 4 + playhead / L * w
        body += f'<rect x="{x-1:.2f}" y="2" width="2" height="{H-4}" rx="1" fill="#ffffff"/>'
    return svg(W, H, body)

progs = json.load(open(os.path.join(ROOT, '07-codigo', 'dados', 'progressoes-exemplo.json'), encoding='utf-8'))['progressoes']
for p in progs:
    save(f'editor/piano-roll-{p["id"]}.svg', roll(p))
    save(f'editor/faixa-resumo-{p["id"]}.svg', overview(p))
rnb = next(p for p in progs if p['id'].startswith('rnb'))
save('editor/piano-roll-rnb-tocando.svg', roll(rnb, playhead=9.3, selected=4))
save('editor/piano-roll-rnb-travado.svg', roll(rnb, selected=0, lock=(0, 3)))
save('editor/faixa-resumo-rnb-tocando.svg', overview(rnb, playhead=9.3, selected=4))
save('editor/cursor-play.svg', svg(14, 300, '<rect x="6" y="8" width="2" height="292" fill="#ffffff" fill-opacity="0.88"/><path d="M0,0 L14,0 L7,9 Z" fill="#ffffff" fill-opacity="0.88"/>'))

def keyboard(octaves=3, wkW=22, wkH=120):
    whites = [0, 2, 4, 5, 7, 9, 11]; W = wkW * 7 * octaves
    body = ''
    for o in range(octaves):
        for i, _ in enumerate(whites):
            body += f'<rect x="{(o*7+i)*wkW+0.5}" y="0.5" width="{wkW-1}" height="{wkH-1}" rx="3" fill="#C9CDD6" stroke="#8D929C"/>'
        for pos in (0.65, 1.75, 3.6, 4.7, 5.8):
            body += f'<rect x="{(o*7+pos)*wkW:.2f}" y="0" width="{wkW*0.62:.2f}" height="{wkH*0.62:.2f}" rx="2" fill="#1A1D24"/>'
    return svg(W, wkH, body)
save('editor/teclado-piano-3-oitavas.svg', keyboard())

def help_strip(msg, W=1552, H=30):
    body = f'<rect x="0.5" y="0.5" width="{W-1}" height="{H-1}" rx="9" fill="#0D1015" stroke="#1A1E26"/>'
    body += f'<circle cx="19" cy="{H/2}" r="9" fill="{C["orangeBrand"]}" fill-opacity="0.18"/>'
    body += text('?', 12.5, 19, mid_baseline(0, H, 12.5), C['orangeBrand'], anchor='middle')
    body += text(msg, 14, 38, mid_baseline(0, H, 14), C['textSecondary'], 'Regular')
    return svg(W, H, body)
save('editor/faixa-de-ajuda.svg', help_strip('GERAR: cria um loop novo com tudo o que está escolhido. Mexer nos knobs nunca troca os seus acordes, só o GERAR.'))

def note_chips(names, colour, W=308):
    cw = (W - 6 * (len(names) - 1)) / len(names); body = ''
    for i, n in enumerate(names):
        x = (cw + 6) * i
        body += f'<rect x="{x+0.5:.2f}" y="0.5" width="{cw-1:.2f}" height="31" rx="8" fill="{FIELD}" stroke="{FIELD_LINE}"/>'
        body += text(n, 14, x + cw / 2, mid_baseline(0, 32, 14), colour, anchor='middle')
    return svg(W, 32, body)
save('inspetor/notas-do-acorde-fm9.svg', note_chips(['F', 'G#', 'C', 'D#', 'G'], C['tonic']))

# panel
def panel(w, h): return svg(w, h, f'<rect x="0.5" y="0.5" width="{w-1}" height="{h-1}" rx="16" fill="{C["panel"]}" stroke="#1C2029"/>')
for nm, (w, h) in {'editor-1176x600': (1176, 600), 'inspetor-360x600': (360, 600), 'knobs-1176x236': (1176, 236), 'acoes-360x236': (360, 236)}.items():
    save(f'paineis/painel-{nm}.svg', panel(w, h))
print('ok', sum(len(f) for _, _, f in os.walk(OUT)), 'arquivos')
