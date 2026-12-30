"""Verify the engine's Russian offers and group the nine rates by direction."""
import csv
import sys
from pathlib import Path


def main(folder):
    with (folder/'market.tsv').open(encoding='utf-8-sig', newline='') as f:
        rows = list(csv.DictReader(f, delimiter='\t', quoting=csv.QUOTE_NONE))
    directions = {(i, j): {} for i in range(7) for j in range(7) if i != j}
    labels = ['Древесина', 'Ртуть', 'Руда', 'Сера', 'Кристаллы', 'Самоцветы', 'Золото']
    genitives = ['древесины', 'ртути', 'руды', 'серы', 'кристаллов', 'самоцветов', 'золота']
    for r in rows:
        n, i, j, pay, receive = (int(r[k]) for k in ('markets', 'fromId', 'toId', 'pay', 'receive'))
        rates = directions[i, j]
        if n in rates or not 1 <= n <= 9 or min(pay, receive) != 1 or (j != 6 and receive != 1) or (j == 6 and pay != 1):
            raise ValueError(r)
        if r['from'] != labels[i] or r['to'] != labels[j] or r['ratio'] != f'{pay}:{receive}':
            raise ValueError(r)
        if r['offer'] != f'За {pay} ед. {genitives[i]} дам {receive} ед. {genitives[j]}.':
            raise ValueError(r)
        if int(r['width']) > 34 or int(r['rows']) > 2:
            raise ValueError('Check text bounds: '+str(r))
        rates[n] = (pay, receive)
    table = [['Отдаёте', 'Получаете', '1 рынок', '2 рынка', '3 или пост', '4 рынка', '5 рынков',
              '6 рынков', '7 рынков', '8 рынков', '9 и более']]
    for (i, j), rates in directions.items():
        values = [rates[n] for n in range(1, 10)]
        if any(a*d < b*c for (a, b), (c, d) in zip(values, values[1:])):
            raise ValueError('Unexpected fall in value: '+str((i, j)))
        table.append([labels[i], labels[j], *(f'{a}:{b}' for a, b in values)])
    out = Path(__file__).with_name('Market.csv')
    with out.with_suffix('.tmp').open('w', encoding='utf-8-sig', newline='') as f:
        csv.writer(f, delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print(len(directions), 'directions,', len(rows), 'verified quotes')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
