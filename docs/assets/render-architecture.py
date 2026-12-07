# SPDX-License-Identifier: LGPL-3.0-or-later
"""Render the dated architecture snapshot as editable SVG plus a PNG preview."""
from pathlib import Path
from html import escape
from PIL import Image,ImageDraw,ImageFont
ROOT=Path(__file__).parent
W,H=1440,1060
image=Image.new('RGB',(W,H),'#f4f7fb'); draw=ImageDraw.Draw(image)
regular='C:/Windows/Fonts/segoeui.ttf'; bold='C:/Windows/Fonts/segoeuib.ttf'
svg=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><rect width="100%" height="100%" fill="#f4f7fb"/><defs><marker id="arrow" markerWidth="10" markerHeight="8" refX="9" refY="4" orient="auto"><path d="M0 0 L10 4 L0 8 Z" fill="#64748b"/></marker></defs>']

def text(x,y,value,size=22,color='#1f2937',heavy=False):
    font=ImageFont.truetype(bold if heavy else regular,size); draw.text((x,y),value,font=font,fill=color)
    svg.append(f'<text x="{x}" y="{y+size}" font-family="Segoe UI,Arial,sans-serif" font-size="{size}" font-weight="{700 if heavy else 400}" fill="{color}">{escape(value)}</text>')

def box(x,y,w,h,title,lines,color='#ffffff',stroke='#cbd5e1',dashed=False):
    draw.rounded_rectangle((x,y,x+w,y+h),radius=12,fill=color,outline=stroke,width=2)
    svg.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="12" fill="{color}" stroke="{stroke}" stroke-width="2"'+(' stroke-dasharray="8 5"' if dashed else '')+'/>')
    text(x+20,y+14,title,23,heavy=True)
    for i,line in enumerate(lines): text(x+20,y+52+i*29,line,20)

def arrow(points,label=None,lx=0,ly=0):
    draw.line(points,fill='#64748b',width=3); (x0,y0),(x1,y1)=points[-2:]
    if y1>y0: tri=[(x1,y1),(x1-7,y1-11),(x1+7,y1-11)]
    elif x1>x0: tri=[(x1,y1),(x1-11,y1-7),(x1-11,y1+7)]
    elif y1<y0: tri=[(x1,y1),(x1-7,y1+11),(x1+7,y1+11)]
    else: tri=[(x1,y1),(x1+11,y1-7),(x1+11,y1+7)]
    draw.polygon(tri,fill='#64748b')
    svg.append('<polyline points="'+' '.join(f'{x},{y}' for x,y in points)+'" fill="none" stroke="#64748b" stroke-width="3" marker-end="url(#arrow)"/>')
    if label: text(lx,ly,label,17,color='#475569')

text(36,24,'Typelior architecture | 7 December 2026',34,heavy=True)
text(36,75,'One document authority. One layout geometry. Reusable native UI.',23,color='#475569')
box(36,130,865,145,'Typelior application',['Ribbon / dialogs / commands / translation / themes','Font discovery, window policy and application lifecycle'],'#eaf2ff','#93b4e8')
box(935,130,469,145,'Host recovery',['Versioned checkpoint codec (v21)','SQLite worker + retained history'],'#eef8f3','#9bcdb1')
box(36,327,655,148,'fltk-writer 0.1.14',['Native keyboard/mouse, local selection, scroll / zoom','Visible raster tiles and caret / selection overlays'],'#e8f4fd','#8dbbda')
box(725,327,679,148,'Reusable FLTK components',['FLTK + ribbon / dock / cell / CSS / toolbar','Font chooser / color chooser / generic utilities'])
arrow([(330,275),(330,327)],'UI composition',345,286)
arrow([(1065,327),(1065,300),(665,300),(665,275)])
arrow([(363,475),(363,545)],'validated edits / snapshots',378,492)
box(36,545,1368,279,'Turjan++ document engine 0.19.1',[],'#ffffff','#8fa8bc')
box(58,602,425,191,'Core / document model',['UTF-8 + stable IDs + stories / cells','Styles / edits / ranges / Undo / Redo','Immutable revision snapshots'],'#eaf6ee','#9bcdb1')
box(517,602,425,191,'Shaping + layout',['Explicit font resources / glyphs','Lines / pages / table fragments','Worker: cancel and coalesce'],'#fff7e6','#dac180')
box(976,602,406,191,'Common renderer',['Cairo / FreeType','Screen tiles + searchable PDF','Consumes shared line/cell geometry'],'#eff0ff','#b0ade0')
arrow([(483,690),(517,690)]); arrow([(942,690),(976,690)])
arrow([(460,793),(460,844),(1422,844),(1422,205),(1404,205)],'checkpoint snapshot',1196,284)
box(36,898,655,123,'Planned integrations through core commands',['Scheme / AI / rich review / general DOCX codec','No Rust document engine or Scheme runtime linked'],'#f1f3f5','#bbc1c9',True)
box(725,898,679,123,'Independent reference equipment',['Word: synthetic read-only DOCX -> PDF observations','Optional test tool; never a runtime dependency'],'#f1f3f5','#bbc1c9',True)
text(36,1030,'Gray boxes distinguish future integrations and optional reference equipment from the implemented runtime.',19,color='#475569')
svg.append('</svg>')
(ROOT/'architecture-2026-12-07.svg').write_text('\n'.join(svg)+'\n',encoding='utf-8'); image.save(ROOT/'architecture-2026-12-07.png')
