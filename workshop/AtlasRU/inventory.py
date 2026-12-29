"""Read-only inventory of ICN headers. Run from any directory."""
from pathlib import Path
import csv, struct, zipfile, re
from collections import defaultdict, Counter
out=Path(__file__).resolve().parent
game=out.parents[1]/'Game'
archive=(game/'DATA/HEROES2.AGG').read_bytes()
count=struct.unpack_from('<H',archive)[0]
assets={}
for i in range(count):
    start=len(archive)-count*15+i*15
    key=archive[start:start+15].split(b'\0')[0].decode('ascii').upper()
    pos,size=struct.unpack_from('<II',archive,6+i*12)
    assert pos+size<=len(archive)-15*count and key not in assets,key
    assets[key]=memoryview(archive)[pos:pos+size]
def write(name,rows):
    temp=out/(name+'.tmp')
    with temp.open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f,delimiter=';').writerows(rows)
    temp.replace(out/name)
def code():
    with zipfile.ZipFile(out.parent/'Source.zip') as z:
        return {p:z.read(p).decode('utf8','replace') for p in z.namelist() if p.endswith(('.cpp','.h'))}
def scan():
    refs=defaultdict(set)
    for path,s in code().items():
        if path.endswith(('/icn.cpp','/icn.h')): continue
        for match in re.finditer(r'\bICN::(\w+)',s):
            refs[match[1]].add(Path(path).name)
    rows=[['ICN','Кадров','Размеры Ш×В (число кадров)','Упоминания в исходниках 1.1.1','Отбор по имени, без проверки текста']]
    frames=[['ICN','Кадр с нуля','X','Y','Ширина','Высота','Флаг','Смещение']]
    for key,b in sorted(assets.items()):
        if not key.endswith('.ICN'):continue
        n,end=struct.unpack_from('<HI',b)
        dims=Counter()
        for i in range(n):
            x,y,w,h,flag,off=struct.unpack_from('<hhHHBI',b,6+i*13)
            assert n*13<=off<=len(b)-6,(key,i)
            dims[w,h]+=1
            frames.append([key,i,x,y,w,h,flag,off])
        rows.append([key,n,', '.join(f'{w}×{h} ({v})' for (w,h),v in dims.items()),', '.join(sorted(refs[key[:-4]])), 'кнопки' if 'BTN' in key else 'шрифт' if 'FONT' in key else 'прочее'])
    write('ICN.csv',rows)
    write('Frames.csv',frames)
    print(count,len(rows)-1,len(frames)-1)
    print(' '.join(r[0][:-4] for r in rows if r[-1]=='кнопки'))
if __name__=='__main__': scan()
