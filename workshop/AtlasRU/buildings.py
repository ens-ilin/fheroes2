"""Export the castle inspection from a local workshop build for the Russian atlas."""
import csv
import gettext
import re
import sys
from pathlib import Path


def main(folder):
    with (folder/'files/lang/ru.mo').open('rb') as f:
        translate=gettext.GNUTranslations(f).gettext
    classes={1:'Knight',2:'Barbarian',4:'Sorceress',8:'Warlock',16:'Wizard',32:'Necromancer'}
    if translate('faction|Knights')!='faction|Knights':
        classes[1]='faction|Knights'
    with (folder/'buildings.tsv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f,delimiter='\t',quoting=csv.QUOTE_NONE))
    if len(rows)!=171 or len({(r['race'],r['building']) for r in rows})!=171 or {int(r['race']) for r in rows}!=set(classes):
        raise ValueError('Expected every building once per eligible faction in fheroes2 1.1.1')
    table=[['Фракция','Постройка','Описание','Название, пкс','Поле, пкс']]
    for r in sorted(rows,key=lambda x:(int(x['race']),int(x['building']))):
        title,body=r['name'],r['description']
        if not all(re.search('[А-Яа-яЁё]',v) and '%{' not in v for v in (title,body)):
            raise ValueError(r)
        if int(r['nameWidth'])>int(r['labelWidth']):
            raise ValueError('Label exceeds its frame: '+title)
        table.append([translate(classes[int(r['race'])]),title,body[len(title)+1:] if body.startswith(title+' Для найма ') else body,
                      r['nameWidth'],r['labelWidth']])
    out=Path(__file__).with_name('Buildings.csv')
    with out.with_suffix('.tmp').open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f,delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print(len(rows),'faction and building pairs,',len({r['name'] for r in rows}),'distinct labels')


if __name__=='__main__':
    main(Path(sys.argv[1]))
