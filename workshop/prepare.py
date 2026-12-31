"""Rebuild the local translation and C++ scenario from UTF-8. Python 3.10+."""
from pathlib import Path
import gettext, io, json, struct, re, shutil

here = Path(__file__).resolve().parent
game = here.parent/'Game'
base = here/'ru.base.mo'
out = game/'files/lang/ru.mo'
if not base.exists():
    raise FileNotFoundError(base)
b = base.read_bytes()
u = lambda pos: struct.unpack_from('<I', b, pos)[0]
assert u(0)==0x950412de and u(4)==0
n=u(8)
def part(a,i):
    size, offset = struct.unpack_from('<II',b,u(a)+8*i)
    return b[offset:offset+size]
pairs={part(12,i):part(16,i) for i in range(n)}
assert len(pairs)==n
model=json.loads((here/'scenario.json').read_text('utf8'))
def marks(x):
    return sorted(re.findall(rb'%\{[^}]+\}|%[sdifu]',x))
# The base translation can omit variables, e.g. the building name. Match the engine's English template.
for k,v in model['text'].items():
    key=k.encode('ascii')
    new=v.encode('cp1251')
    assert new and b'\0' not in new and b'\0' not in pairs[key] and marks(new)==marks(key),k
    pairs[key]=new
# GNU MO stores both English forms in one key, with the three Russian forms in one value.
plurals=model.get('pluralText',{})
plural_keys={k.split(b'\0',1)[0].decode('ascii'):k for k in pairs if b'\0' in k}
for singular,forms in plurals.items():
    key=plural_keys[singular]
    previous=pairs[key].split(b'\0')
    assert isinstance(forms,list) and len(forms)==len(previous)==3,singular
    encoded=[form.encode('cp1251') for form in forms]
    for old,new in zip(previous,encoded):
        assert new and b'\0' not in new and marks(new)==marks(old),singular
    pairs[key]=b'\0'.join(encoded)
# Context-specific entries with no plural counterpart in the base catalog.
new_plurals=model.get('newPluralText',{})
for singular,entry in new_plurals.items():
    first,other=singular.encode('ascii'),entry['plural'].encode('ascii')
    forms=[v.encode('cp1251') for v in entry['forms']]
    assert first not in pairs and singular not in plural_keys and len(forms)==3,singular
    assert all(v and b'\0' not in v and marks(v)==marks(first) for v in [first,other,*forms]),singular
    key=first+b'\0'+other
    plural_keys[singular]=key
    pairs[key]=b'\0'.join(forms)
    plurals[singular]=entry['forms']
extra=model.get('newText',{})
for k,v in extra.items():
    key=k.encode('ascii')
    new=v.encode('cp1251')
    assert key and key not in pairs and k not in plural_keys and new and b'\0' not in key+new and marks(key)==marks(new),k
    pairs[key]=new
if extra or new_plurals:
    pairs=dict(sorted(pairs.items()))
n=len(pairs)
head=struct.pack('<7I',0x950412de,0,n,28,28+8*n,0,0)
tables=bytearray()
data=bytearray()
for seq in (pairs.keys(),pairs.values()):
    for val in seq:
        tables+=struct.pack('<II',len(val),28+16*n+len(data))
        data+=val+b'\0'
raw=head+tables+data
local=gettext.GNUTranslations(io.BytesIO(raw))
assert all(local.gettext(k)==v for k,v in model['text'].items())
for singular,forms in plurals.items():
    plural=plural_keys[singular].split(b'\0')[1].decode('ascii')
    for count,index in [(1,0),(2,1),(5,2),(11,2),(21,0),(24,1)]:
        assert local.ngettext(singular,plural,count)==forms[index],(singular,count)
assert all(local.gettext(k)==v for k,v in extra.items())
assert len(local._catalog)==len(gettext.GNUTranslations(io.BytesIO(b))._catalog)+len(extra)+3*len(new_plurals)
def c(s):
    return '"'+''.join('\\%03o'%v for v in s.encode('cp1251'))+'"'
def integer(x,low,high):
    if type(x)!=int or not low<=x<=high: raise ValueError(x)
    return x
assert model['size']==36 and len(model['towns'])==2
lines=['map.name = '+c(model['name'])+';', 'map.description = '+c(model['description'])+';']
lines.append('const std::string expectedRace = '+c(model['text']['Knight'])+';')
used=set()
def tile(x,y):
    i=36*integer(y,2,33)+integer(x,2,33)
    if i in used: raise ValueError((x,y))
    used.add(i)
    return i
for color,(x,y,race,town,hero) in enumerate(model['towns']):
    integer(x,6,30)
    integer(y,4,30)
    lines.append(f'town({tile(x,y)}, {color}, {integer(race,0,5)}, {c(town)}, {c(hero)});')
    tile(x,y+1)
for x,y in model['groves']:
    lines.append(f'put({tile(x,y)}, G::LANDSCAPE_TREES, 0);')
for x,y,i in model['supplies']:
    lines.append(f'put({tile(x,y)}, G::ADVENTURE_TREASURES, {integer(i,0,6)});')
lines += ['event.message = '+c(model['event'])+';', 'event.firstOccurrenceDay = %d;'%integer(model['day'],1,365),
          'event.resources.gold = %d;'%integer(model['gold'],0,999999)]
(here/'scenario.inc').write_text('\n'.join(lines)+'\n',encoding='ascii')
out.with_suffix('.mo.tmp').write_bytes(raw)
out.with_suffix('.mo.tmp').replace(out)
print('MO OK',n,'records,',len(local._catalog),'forms,',len(model['text'])+sum(map(len,plurals.values())),'edits. Scenario ready.')
