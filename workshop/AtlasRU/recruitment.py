"""Create the Russian recruitment index from the isolated engine test."""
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
    resources={'wood':'дерево','mercury':'ртуть','ore':'руда','sulfur':'сера','crystal':'кристаллы','gems':'самоцветы'}
    with (folder/'recruitment.tsv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f,delimiter='\t',quoting=csv.QUOTE_NONE))
    if [int(r['id']) for r in rows]!=list(range(1,67)):
        raise ValueError('Expected the 66 playable creatures in fheroes2 1.1.1')
    table=[['Фракция','Отряд','Уровень','Золото','Доп. ресурс','Прирост','С колодцем','С обеими постройками','Название недели']]
    for r in rows:
        race=int(r['race'])
        if (race in classes)!=(int(r['id'])<=57) or (race==0 and r['week']):
            raise ValueError(r)
        for key in (('name','plural','week') if race else ('name','plural')):
            if not re.search('[А-Яа-яЁё]',r[key]) or '%{' in r[key]:
                raise ValueError(r)
        if int(r['titleWidth'])>289 or int(r['growthWidth'])>84:
            raise ValueError('Check label widths: '+r['plural'])
        extra=', '.join(f'{v} × {r[k]}' for k,v in resources.items() if int(r[k]))
        faction=translate(classes[race]) if race else 'Нейтральные'
        table.append([faction,r['plural'],r['tier'],r['gold'],extra or '—',r['base'] if race else '—',
                      r['well'] if race else '—',r['both'] if int(r['both']) else '—',
                      'Неделя '+r['week'] if race else '—'])
    out=Path(__file__).with_name('Recruitment.csv')
    with out.with_suffix('.tmp').open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f,delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print(len(rows),'creatures,',sum(bool(r['week']) for r in rows),'calendar names')


if __name__=='__main__':
    main(Path(sys.argv[1]))
