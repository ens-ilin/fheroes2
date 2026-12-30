"""Build the offline skill comparison page from the local workshop test."""
import base64
import csv
from html import escape
from pathlib import Path
import struct
import sys


def render(folder):
    with (folder/'skills.tsv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f,delimiter='\t',quoting=csv.QUOTE_NONE))
    expected=[(i,j) for i in range(1,15) for j in range(1,4)]
    if [(int(r['id']),int(r['level'])) for r in rows]!=expected:
        raise ValueError('Expected all 14 secondary skills and all three levels in order')
    raw=(folder/'skills.bmp').read_bytes()
    w,h=struct.unpack_from('<ii',raw,18)
    if raw[:2]!=b'BM' or w%3 or h%14 or w<=0 or h<=0:
        raise ValueError('Invalid card sheet')
    dx,dy=w//3,h//14
    page='''<!doctype html><html lang="ru"><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Навыки героев · Heroes II</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#141817;color:#ede8d8;font:16px/1.5 "Segoe UI",sans-serif}
main{width:min(1190px,93%);margin:38px auto 70px}
h1,h2{font:normal 40px/1.2 Georgia,serif;margin:12px 0}h2{font-size:28px;color:#edc578}
small{letter-spacing:.12em;color:#d4bd87}p{margin:7px 0 15px}
nav{display:flex;flex-wrap:wrap;gap:7px 18px;margin:20px 0 34px}
a{color:#abd9ca;text-underline-offset:4px}section{border-top:1px solid #62573b;padding:12px 0 30px}
.grid{display:grid;grid-template-columns:repeat(3,1fr);gap:14px}
article{background:#202824;border:1px solid #36443b;padding:16px;border-radius:6px}
b{display:block;color:#ffdfa3;font-weight:600;margin:12px 0 8px}
.card{image-rendering:pixelated;background-repeat:no-repeat;'''
    page+=f"width:{dx*2}px;height:{dy*2}px;background-size:{w*2}px {h*2}px;background-image:url(data:image/bmp;base64,{base64.b64encode(raw).decode('ascii')})"
    page+='''}@media(max-width:770px){.grid{grid-template-columns:1fr}h1{font-size:32px}}
</style><main id="top"><small>HEROES II　/　МАСТЕРСКАЯ</small><h1>Вторичные навыки героев</h1>
<p>Все 14 навыков на трёх уровнях. Карточки и значения взяты из тестовой партии без дополнительных бонусов к некромантии.</p><nav>'''
    page+=''.join(f'<a href="#s{r["id"]}">{escape(r["name"])}</a>' for r in rows[::3])+'</nav>'
    for i,r in enumerate(rows):
        if '%{' in r['description'] or not r['description'] or max(int(r['nameWidth']),int(r['levelWidth']))>int(r['iconWidth']):
            raise ValueError(r)
        if i%3==0:
            page+=f'<section id="s{r["id"]}"><h2>{escape(r["name"])}</h2><div class="grid">'
        page+=f'<article><div class="card" aria-hidden="true" style="background-position:{-2*dx*(i%3)}px {-2*dy*(i//3)}px"></div>'
        page+=f'<b>{escape(r["title"])}</b>{escape(r["description"])}</article>'
        if i%3==2:
            page+='</div></section>'
    page+='<a href="#top">Вернуться к списку навыков ↑</a></main></html>'
    return page


if __name__=='__main__':
    target=Path(__file__).with_name('Навыки.html')
    target.write_text(render(Path(sys.argv[1])),encoding='utf8')
    print('14 skills, 42 cards:',target)
