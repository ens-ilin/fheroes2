"""Index local contact sheets and link individual thumbnails to the visual transcriptions."""
import csv
import json
import struct
from collections import Counter
from inventory import out, write

folder = out / 'Audit'
data = json.loads((folder / 'sheets.json').read_text('utf8'))
sheets = data['sheets']
records = data['records']
labels = {}


def rows(name):
    with (out / name).open(encoding='utf-8-sig', newline='') as f:
        return list(csv.reader(f, delimiter=';'))[1:]


def mark(name, index, category, text, note=''):
    key = name, index
    assert key not in labels, key
    labels[key] = [category, text, note]


for name, span, text, size, group, kind, status in rows('Baked.csv'):
    bounds = list(map(int, span.split('–')))
    for index in range(bounds[0], bounds[-1] + 1):
        category = 'Надписи'
        if kind in ('компас', 'буква', 'буква ресурса'):
            category = 'Обозначения'
        elif group == 'Метки карты и редактора':
            category = 'Метки карты'
        mark(name, index, category, text, f'{group} · {kind} · {status}')

for index in range(96):
    for font in ['FONT.ICN', 'SMALFONT.ICN']:
        mark(font, index, 'Шрифты', 'Знак шрифта')
for index in range(7):
    mark('REQUESTS.ICN', 19 + index, 'Обозначения', str(index), 'Число игроков')
for index, text in enumerate(['8', '16'], 10):
    mark('SPANEL.ICN', index, 'Обозначения', text, 'Динамики')
for i, text in enumerate(['2', '3', '4+']):
    for index in [*range(10 + 6*i, 16 + 6*i), 29 + i]:
        mark('ADVMCO.ICN', index, 'Обозначения', text, 'Курсор')
        mark(f'ADVMBW{index+1:02}.BMP', 0, 'Обозначения', text, 'Маска курсора')
for name, index in [('EDITBTNS.ICN', 4), ('EDITBTNS.ICN', 5), ('CMSECO.ICN', 5),
                    ('CMSEBW06.BMP', 0), ('CMSEBW21.BMP', 0), ('CMSEBW28.BMP', 0)]:
    mark(name, index, 'Обозначения', '?')
mark('hotkeys_icon.image', 0, 'Обозначения', 'W A S D', 'Обозначения клавиш сохраняем')
for name, indices in [('CSPANEL.ICN', [3, 4, 5]), ('ARTIFACT.ICN', [30, 70]), ('ARTFX.ICN', [29, 69]),
                      ('COBJ0001.ICN', [0])]:
    for index in indices:
        mark(name, index, 'Декор', 'Штрихи на рисунке', 'Текст уверенно не читается')

for page, (file, group, width, height) in enumerate(sheets, 1):
    with (folder / file).open('rb') as f:
        assert struct.unpack('>II', f.read(24)[16:]) == (width, height), file
    pixels = bytearray(width * height)
    for n, name, i, x, y, w, h, *_ in records:
        if n != page:
            continue
        assert 0 <= x < x+w <= width and 0 <= y < y+h <= height, (name, i)
        for line in range(y, y+h):
            start = line*width + x
            assert not any(pixels[start:start+w]), (name, i)
            pixels[start:start+w] = b'1' * w

frames = {(name, int(i)): (int(w), int(h)) for name, i, x, y, w, h, *_ in rows('Frames.csv')}
table = [['Лист', 'Файл', 'Кадр с нуля', 'X', 'Y', 'Ширина на листе', 'Высота на листе',
          'Ширина', 'Высота', 'Группа', 'Надпись или знак', 'Примечание']]
seen = set()
for row in records:
    page, name, i, x, y, w, h, ow, oh = row
    key = name, i
    assert key not in seen and 1 <= page <= len(sheets), row
    seen.add(key)
    if name.endswith('.ICN'):
        assert frames.pop(key) == (ow, oh), key
    detail = labels.pop(key, ['Без пометки', '', ''])
    table.append(row + detail)
    if detail[1]:
        row.extend(detail)
assert not frames and not labels, (len(frames), labels)
print(Counter(r[9] for r in table[1:]))
print(Counter(r[1].split('.')[-1] for r in records))
write('Осмотр.csv', table)
template = (out / 'inspection.html').read_text('utf8')
payload = json.dumps(data, ensure_ascii=False, separators=(',', ':')).replace('<', r'\u003c')
temp = out / 'inspection.tmp'
temp.write_text(template.replace('/*DATA*/', payload), 'utf8')
temp.replace(out / 'Осмотр.html')
