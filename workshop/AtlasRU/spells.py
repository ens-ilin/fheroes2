"""Build the five-circle spell index from the engine's Russian reports."""
import csv
import re
import sys
from collections import Counter
from pathlib import Path


def main(folder):
    with (folder/'spells.tsv').open(encoding='utf-8-sig', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    if sorted(int(r['id']) for r in rows) != list(range(1, 66)):
        raise ValueError('Expected 65 spell book entries in fheroes2 1.1.1')
    if Counter(int(r['level']) for r in rows) != {1: 12, 2: 11, 3: 16, 4: 16, 5: 10}:
        raise ValueError('Unexpected spell levels')
    with (folder/'skills.tsv').open(encoding='utf-8-sig', newline='') as f:
        wisdom = {int(r['level']) + 2: r['title'] for r in csv.DictReader(f, delimiter='\t') if r['id'] == '8'}
    wisdom.update({1: 'Не требуется', 2: 'Не требуется'})
    table = [['Заклинание', 'Круг', 'Применение', 'Очки магии', 'Минимум для изучения', 'Действие']]
    for r in sorted(rows, key=lambda row: (int(row['level']), row['name'])):
        for field in ('name', 'description'):
            if not re.search('[А-Яа-яЁё]', r[field]) or '%{' in r[field]:
                raise ValueError(r)
        if r['guildRows'] not in ('1', '2') or r['bookRows'] != '2' or int(r['cost']) < 1:
            raise ValueError(r)
        where = {'1': 'Бой', '0': 'Карта приключений'}[r['combat']]
        table.append([r['name'], r['level'], where, r['cost'], wisdom[int(r['level'])], r['description']])
    out = Path(__file__).with_name('Spells.csv')
    with out.with_suffix('.tmp').open('w', encoding='utf-8-sig', newline='') as f:
        csv.writer(f, delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print(len(rows), 'spells in five circles')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
