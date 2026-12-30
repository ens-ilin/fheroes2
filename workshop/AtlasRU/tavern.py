"""Check the tavern strings and compute exact odds for a game to seven."""
import csv
from fractions import Fraction
from functools import lru_cache
from pathlib import Path
import sys


@lru_cache(None)
def host(score=0):
    if score >= 5:
        return {score if score <= 7 else 0: Fraction(1)}
    result = {}
    for roll in range(1, 7):
        for end, chance in host(score + roll).items():
            result[end] = result.get(end, 0) + chance / 6
    return result


def odds():
    # A tie (including a double bust) goes back to the same decision tree for free.
    outcomes = host()
    ties = sum(p*p for p in outcomes.values())

    def hold(n):
        score = 0 if n > 7 else n
        return sum(p if h < score else p/2 if h == score else 0 for h, p in outcomes.items())

    best = {n: hold(n) for n in range(7, 14)}
    table = []
    for score in range(6, -1, -1):
        roll = sum(best[score + die] for die in range(1, 7))/6
        stop = hold(score)
        best[score] = max(stop, roll) if score else roll
        if score:
            table.append([score, percent(roll), percent(stop), 'Бросить' if roll > stop else 'Хватит'])
    if best[0] != Fraction(1, 2):
        raise ValueError('Free rematch fixed point failed')
    print('Win/loss per hand', percent((1-ties)/2), 'tie', percent(ties), 'win after ties', percent(best[0]))
    return [['Очки', 'Победа после броска', 'Победа при остановке', 'Выгоднее'], *reversed(table)]


def percent(value):
    return f'{float(value):.2%}'.replace('.', ',')


def main(folder):
    with (folder/'tavern.tsv').open(encoding='utf-8-sig', newline='') as stream:
        rows = list(csv.DictReader(stream, delimiter='\t', quoting=csv.QUOTE_NONE))
    if len(rows) != 44 or len({(r['id'], r['part']) for r in rows if r['part'] != 'clue'}) != 36:
        raise ValueError('Missing tale or clue')
    for row in rows:
        part = row['part']
        if not row['text'] or 'tavern|' in row['text']:
            raise ValueError(row)
        if part in ('a', 'b', 'title'):
            if int(row['width']) > (278 if part == 'title' else 120):
                raise ValueError(row)
        elif int(row['height']) > (102 if part == 'clue' else 136):
            raise ValueError(row)
    table = odds()
    out = Path(__file__).with_name('Tavern.csv')
    with out.with_suffix('.tmp').open('w', encoding='utf-8-sig', newline='') as stream:
        csv.writer(stream, delimiter=';').writerows(table)
    out.with_suffix('.tmp').replace(out)
    print('Six tales, twelve endings, eight clues verified')


if __name__ == '__main__':
    main(Path(sys.argv[1]))
