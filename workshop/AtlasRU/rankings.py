"""Validate Russian rankings and publish the fourteen rules, in their on-screen order."""
import csv
import sys
from pathlib import Path


def main(folder):
    with (folder/'rankings.tsv').open(encoding='utf-8-sig', newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t', quoting=csv.QUOTE_NONE))
    levels = [1, 1, 1, 2, 2, 3, 3, 4, 4, 5, 1, 2, 3, 4]
    if [int(r['guilds']) for r in rows] != levels or len({r['label'] for r in rows}) != len(levels):
        raise ValueError('Check ranking order and thresholds')
    table = [['Показатель', 'Нужно гильдий', 'Порядок', 'Что показывает игра']]
    for i, row in enumerate(rows):
        if row['section'] != ('rank' if i < 10 else 'player'):
            raise ValueError(row)
        if not 0 < int(row['width']) <= 204 or not 0 < int(row['rows']) <= 14:
            raise ValueError('Check text bounds: '+str(row))
        if not row['label'].endswith(':') or not row['help'] or 'ranking|' in row['help']:
            raise ValueError(row)
        table.append([row['label'][:-1], row['guilds'], 'По местам' if i < 10 else 'По цветам', row['help']])
    pages = [(folder/f'ranking-{n}.bmp').read_bytes() for n in range(1, 7)]
    if len(set(pages[:5])) != 5 or pages[4] != pages[5]:
        raise ValueError('Check disclosure of each guild level and the oracle')
    out = Path(__file__).with_name('Rankings.csv')
    with out.with_suffix('.tmp').open('w', encoding='utf-8-sig', newline='') as stream:
        csv.writer(stream, delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print(len(rows), 'rows, visible at each level:', [sum(n <= i for n in levels) for i in range(1, 6)])


if __name__ == '__main__':
    main(Path(sys.argv[1]))
