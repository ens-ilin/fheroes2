"""Index local button strings, source sites and Russian equivalents."""
from inventory import *
import gettext, ast
with (game/'files/lang/ru.mo').open('rb') as f: mo=gettext.GNUTranslations(f)
files=code()
def source(name):return next(v for k,v in files.items() if k.endswith('/'+name+'.cpp'))
def plain(s):return s.replace('\n',' / ')
def ru(k):return plain(mo._catalog.get(k,'—'))
s=source('agg_image')
labels=[['Кнопка или группа ICN','Ключ EN','Словарь RU','Поле текста','Покой x,y','Нажатие x,y','agg_image.cpp','Прямые ссылки в коде']]
cases=list(re.finditer(r'case ICN::(\w+)\s*:',s))
refs=defaultdict(set)
for p,v in files.items():
    if p.endswith(('/icn.cpp','/icn.h','/agg_image.cpp')):continue
    for m in re.finditer(r'\bICN::(\w+)',v):refs[m[1]].add(Path(p).name)
for m in re.finditer(r'gettext_noop\(\s*(".*?")\s*\)',s):
    k=ast.literal_eval(m[1])
    i=max(i for i,c in enumerate(cases) if c.start()<m.start())
    j=i
    while j and not s[cases[j-1].end():cases[j].start()].strip(): j-=1
    ids=[c[1] for c in cases[j:i+1]]
    tail=s[m.end():s.index(';',m.end())]
    coords=re.findall(r'\{\s*(-?\d+),\s*(-?\d+)\s*\}',tail)
    a,b,d=('—','—','по коду')
    if len(coords)==3 and 'renderTextOnButton' in s[s.rfind('\n',0,m.start()):m.start()]:
        a,b,d=','.join(coords[0]),','.join(coords[1]),'×'.join(coords[2])
    labels.append([' / '.join(ids),plain(k),ru(k),d,a,b,s.count('\n',0,m.start())+1,', '.join(sorted(set().union(*(refs[t] for t in ids))))])
assert len(labels)-1==s.count('gettext_noop(')-s.count('gettext_noop( text )')
write('Buttons.csv',labels)
dialogs=[['Источник','Строка','Заголовок EN','Заголовок RU','Текст EN','Текст RU']]
for file in ['game_newgame','game_loadgame','game_mainmenu','dialog_game_settings','dialog_graphics_settings','dialog_audio','player_info',
             'interface_buttons','dialog_system_options','dialog_interface_settings','dialog_adventure','kingdom_overview','heroes_dialog','castle_dialog','castle_town','dialog_recruit',
             'battle_dialogs']:
    v=source(file)
    literal=r'((?:"(?:\\.|[^"\\])*"\s*)+)'
    pattern=r'showStandardTextMessage\(\s*_\(\s*'+literal+r'\),\s*_\(\s*'+literal+r'\)'
    for m in re.finditer(pattern,v):
        if len(m[1])>120 or ');' in m[2]:continue
        h,t=[ast.literal_eval(' '.join(re.findall(r'"(?:\\.|[^"\\])*"',x))) for x in m.groups()]
        if (file=='battle_dialogs' and h=='Okay' and t=='Exit this menu.' and 'result|Next' in mo._catalog
                and v.index('bool Battle::Arena::DialogBattleSummary') < m.start() < v.index('int Battle::Arena::DialogBattleHero')):
            t='result|Next'
        dialogs.append([file+'.cpp',v.count('\n',0,m.start())+1,plain(h),ru(h),plain(t),ru(t)])
# Player handicap explanations use Text objects, with adjacent literals for the setup help.
v=source('player_info')
for h in ('Handicap','No Handicap','Mild Handicap','Severe Handicap'):
    start=v.index('"'+h+'"')
    message=re.search(r'_\(\s*'+literal+r'\)',v[start:])
    t=ast.literal_eval(' '.join(re.findall(r'"(?:\\.|[^"\\])*"',message[1])))
    dialogs.append(['player_info.cpp',v.count('\n',0,start)+1,h,ru(h),t,ru(t)])
# The well uses Text objects for both popup strings.
v=source('castle_well')
for h,t in [('Exit','Exit this menu.'),('Max','Hire all creatures in the town.')]:
    line=v.count('\n',0,v.index('"'+t+'"'))+1
    dialogs.append(['castle_well.cpp',line,h,ru(h),t,ru(t)])
# The market, guild and spell book assemble dialogs from separate keys.
for file,items in {
    'dialog_thievesguild': [('Exit','Exit this menu.')],
    'player_info': [('', '%{color} player')],
    'game_scenarioinfo': [('Okay','Click to accept these settings and start a new game.')],
    'battle_arena': [('Cast Spell','You have already cast a spell this round.'),
                     ('Cast Spell','The Sphere of Negation artifact is in effect for this battle, disabling all combat spells.')],
    'battle_interface': [('Retreat','Are you sure you want to retreat?'),('Retreat','Retreat disabled'),
                         ('Surrender','Surrender disabled'),('Cast Spell','No spells to cast.'),
                         ('Auto Combat','Allows the computer to fight out the battle for you.'),
                         ('System Options','Allows you to customize the combat screen.'),
                         ('Skip','Skips the current creature. The current creature ends its turn and does not get to go again until the next round.'),
                         ('Message Bar',"Shows the results of individual monster's actions."),
                         ('','Are you sure you want to enable auto combat?'),
                         ('','Are you sure you want to interrupt the auto combat?'),
                         ('','Are you sure you want to finish the battle in auto mode?')],
    'battle_only': [('Start','Start the battle.'),('Reset','Reset to default settings.'),
                    ('Error','Please select another hero.')],
    'dialog_buyboat': [('Build a new ship:', 'Resource cost:')],
    'editor_interface_panel': [('', 'Traversable only by boat.')],
    'heroes_base': [('',k) for k in (
        'This spell cannot be cast on a boat.',
        'This spell can only be cast near an ocean.',
        'There are no boats available and no ocean adjacent to the hero where this spell will work.',
        'There are no boats available for this spell.',
        'There is no ocean adjacent to the hero where this spell will work.')],
    'campaign_data': [('Stranded', 'Capture the town on the island off the southeast shore in order to construct a boat '
                       'and travel back towards the mainland. Do not lose the hero Gallavant.')],
    'dialog_marketplace': [('Marketplace',k) for k in (
        'Please inspect our fine wares. If you feel like offering a trade, click on the items you wish to trade with and for.',
        'I can offer you %{count} for 1 unit of %{resfrom}.',
        'I can offer you 1 unit of %{resto} for %{count} units of %{resfrom}.',
        'You have received quite a bargain. I expect to make no profit on the deal. Can I interest you in any of my other wares?')],
    'dialog_giftresources': [('',k) for k in ('First select recipients!', 'You cannot select %{resource}!',
                                             'Select count %{resource}:', 'Gift from %{name}')],
    'castle_mageguild': [('Exit','Exit this menu.'),('', 'The above spells are available here.'),
                         ('', 'The spells the hero can learn have been added to their book.')],
    'heroes': [('', 'To cast spells, you must first buy a spell book for %{gold} gold.'),
               ('', 'Do you wish to buy one?'),('', 'Unfortunately, you seem to be a little short of cash at the moment.'),
               ('','You cannot have multiple spell books.')],
    'castle_dialog': [('', 'You must purchase a spell book to use the mage guild, but you currently have no room for a spell book. Try giving one of your artifacts to another hero.')],
    'spell_book': [('',k) for k in ('View Adventure Spells','View Combat Spells','Close Spellbook',
                                   'Your hero has %{sp} spell points remaining out of %{max}.',
                                   'You have no Magic Book, so you cannot cast a spell.','No spell to cast.')]
}.items():
    v=source(file)
    for h,t in items:
        line=v.count('\n',0,v.index('"'+t+'"'))+1
        dialogs.append([file+'.cpp',line,h or '—',ru(h) if h else '—',t,ru(t)])
# Index the actual reward keys, including adjacent C++ string literals in the sailor's reply.
for file,h,prefix in [('heroes_action','Treasure Chest','After scouring the area, you fall upon a hidden'),
                      ('heroes_action','Sea Chest','After spending hours trying to fish the chest out of the sea,'),
                      ('heroes_action','Skeleton',('You come upon the remains','Searching through the tattered clothing')),
                      ('heroes_action','Shipwreck Survivor',"You've pulled a shipwreck survivor"),
                      ('heroes_action','Wagon',('You come across an old wagon','Unfortunately, others have found it first, and the wagon is empty.',
                                                'Searching inside, you find the','Inside, you find some of the wagon')),
                      ('heroes_action','Flotsam','You search through the flotsam,'),
                      ('heroes_action','Gazebo','An old Knight appears on the steps of the gazebo.'),
                      ('experience','Experience','Experience allows your heroes to gain levels,'),
                      ('dialog_chest','Experience','Need: ')]:
    v=source(file)
    hits={}
    for m in re.finditer(r'_\(\s*((?:"(?:\\.|[^"\\])*"\s*)+)\)',v):
        key=ast.literal_eval('('+m[1]+')')
        if key.startswith(prefix):
            # The ordinary gold and empty wagon dialogs follow their full-bag fallbacks.
            hits[key]=v.count('\n',0,m.start())+1
    for key,line in hits.items():
        dialogs.append([file+'.cpp',line,h,ru(h),key,ru(key)])
# Mill and water wheel share their opening line. Read each switch case separately.
v=source('heroes_action')
first=v.index('void ActionToPickupResource(')
last=v.index('void ActionToSkeleton(',first)
for obj,h in [('CAMPFIRE','Campfire'),('WINDMILL','Windmill'),('WATER_WHEEL','Water Wheel'),
              ('LEAN_TO','Lean-To'),('MAGIC_GARDEN','Magic Garden')]:
    camp=obj=='CAMPFIRE'
    start=v.index(('== ' if camp else 'case ')+'MP2::OBJ_'+obj,first,last)
    end=v.index('else {' if camp else 'break;',start,last)
    heading=mo.ngettext(h,h+'s',1) if obj in ('WINDMILL','WATER_WHEEL','MAGIC_GARDEN') else ru(h)
    rows=[]
    for m in re.finditer(r'_\(\s*("(?:\\.|[^"\\])*")\s*\)',v[start:end]):
        key=ast.literal_eval(m[1])
        rows.append(['heroes_action.cpp',v.count('\n',0,start+m.start())+1,h,heading,plain(key),ru(key)])
    assert len(rows)==(1 if camp else 2),obj
    dialogs.extend(rows)
def dialog_keys(file,begin,end):
    source_text=source(file)
    start=source_text.index(begin)
    stop=source_text.index(end,start)
    for m in re.finditer(r'_\(\s*("(?:\\.|[^"\\])*")\s*\)',source_text[start:stop]):
        key=ast.literal_eval(m[1])
        assert key in mo._catalog,key
        yield (source_text.count('\n',0,start+m.start())+1,key)
# Shrine refusals are appended to a circle-specific introduction. Keep the
# leading newline for lookup: the pyramid uses a different Wisdom requirement.
shrines=list(dialog_keys('heroes_action','void ActionToShrine(','void ActionToWitchsHut('))
assert len(shrines)==9
for i in (0,2,4):
    h=shrines[i][1]
    refusals=shrines[6:] if i==4 else shrines[7:]
    for line,key in [shrines[i+1],*refusals]:
        dialogs.append(['heroes_action.cpp',line,h,ru(h),plain(key.lstrip('\n')),ru(key).removeprefix(' / ')])
hut="Witch's Hut"
replies=list(dialog_keys('heroes_action','void ActionToWitchsHut(','void ActionToGoodLuckObject('))
assert len(replies)==4
for line,key in replies:
    dialogs.append(['heroes_action.cpp',line,hut,ru(hut),plain(key.rstrip('\n')),plain(mo.gettext(key).rstrip('\n'))])
for line,key in dialog_keys('dialog_quickinfo','std::string showShrineInfo(','std::string showTreeOfKnowledgeInfo('):
    if key=='already learned':
        for i in (0,2,4):
            h=shrines[i][1]
            dialogs.append(['dialog_quickinfo.cpp',line,h,ru(h),key,ru(key)])
v=source('dialog_quickinfo')
for key in ('already knows this skill','already has max skills'):
    line=v.count('\n',0,v.index('"'+key+'"',v.index('std::string showWitchHutInfo(')))+1
    dialogs.append(['dialog_quickinfo.cpp',line,hut,ru(hut),key,ru(key)])
key='No message provided'
if key in mo._catalog:
    dialogs.append(['heroes_action.cpp','Мастерская','Bottle',ru('Bottle'),key,ru(key)])
# Individual well and spring statuses replace generic visit labels only in Russian.
for h,begin,end,statuses in [
    ('Magic Well','MagicWell','TradingPost',('well|Already drank today','well|Has not drunk today')),
    ('Artesian Spring','ArtesianSpring','Xanadu',('spring|Dry until next week','spring|Not visited by your heroes this week'))
]:
    messages=list(dialog_keys('heroes_action','void ActionTo'+begin+'(','void ActionTo'+end+'('))
    assert len(messages)==3,h
    for line,key in messages:
        dialogs.append(['heroes_action.cpp',line,h,ru(h),plain(key),ru(key)])
    for key in statuses:
        if key in mo._catalog:
            dialogs.append(['dialog_quickinfo.cpp','Мастерская',h,ru(h),key,ru(key)])
# Ransom is assembled from a separate title, price and shortage.
v=source('battle_dialogs')
# Outcome, ransom, casualties and spoils use separate Text objects.
start=v.index('_( "The enemy has surrendered!" )')
end=v.index('int Battle::Arena::DialogBattleHero')
for m in re.finditer(r'_\(\s*"([^"]+)"\s*\)',v[start:end]):
    key=m[1]
    if key in ('Okay','Restart','Exit this menu.','Necromancy!') or key.startswith(('Click to ','Practicing the dark arts')):
        continue
    if key=='None':
        key='result|No losses' if 'result|No losses' in mo._catalog else key
    line=v.count('\n',0,start+m.start())+1
    dialogs.append(['battle_dialogs.cpp',line,'—','—',key,ru(key)])
key='result|%{count} skeleton joins your army.'
if (key,0) in mo._catalog:
    for count in (1,2,5,11,21):
        text=mo.ngettext(key,'result|%{count} skeletons join your army.',count).replace('%{count}',str(count))
        dialogs.append(['battle_dialogs.cpp','Мастерская','Necromancy!',ru('Necromancy!'),key,plain(text)])
offer=next(k for k in mo._catalog if isinstance(k,str) and k.startswith('"I will accept your surrender'))
for h,t in [('%{name} states:',offer),('Captain of %{name} states:',offer),('Surrender','Not enough gold (%{gold})')]:
    line=v.count('\n',0,v.index('"'+(h if t==offer else t)+'"'))+1
    dialogs.append(['battle_dialogs.cpp',line,h,ru(h),t,ru(t)])
for h,t in [('Retreat','combat|Siege'),('Surrender','combat|No commander'),("Captain's Options",'combat|Captain stays')]:
    if t in mo._catalog:
        dialogs.append(['battle_dialogs.cpp','Мастерская',h,ru(h),t,ru(t)])
# These full-bag messages are absent from the upstream 1.1.1 archive.
for prefix,h in [('sea chest|','Sea Chest'),('skeleton|','Skeleton'),('wagon|','Wagon')]:
    for key in mo._catalog:
        if isinstance(key,str) and key.startswith(prefix):
            dialogs.append(['heroes_action.cpp','Мастерская',h,ru(h),key,ru(key)])
# The workshop adds explanations that do not occur in the upstream source archive.
for heading,body in [('Hot Seat','battle|Hot seat'),('battle|No hero','battle|Empty help'),
                     ('','battle|Portrait help'),('battle|Player','battle|Player help'),
                     ('battle|AI','battle|AI help'),('battle|Exit','battle|Back')]:
    if body in mo._catalog:
        file='game_newgame.cpp' if heading=='Hot Seat' else 'battle_only.cpp'
        dialogs.append([file,'Мастерская',heading or '—',ru(heading) if heading else 'Имя героя',body,ru(body)])
for key in sorted(k for k in mo._catalog if isinstance(k,str) and k.startswith('shipyard|') and k!='shipyard|Order'):
    heading={'shipyard|Back':'CANCEL','shipyard|Cost help':'Resource cost:'}.get(key,'shipyard|Order')
    dialogs.append(['dialog_buyboat.cpp','Мастерская',heading,ru(heading),key,ru(key)])
# Garrison descriptions are stored in local variables before the popup call.
v=source('castle_town')
for mode in ('Spread','Grouped'):
    h=mode+' Formation'
    key='description'+mode+'ArmyFormat'
    t=ast.literal_eval(re.search(key+r'\(\s*_\(\s*(".*?")\s*\)',v)[1])
    line=v.count('\n',0,v.index('"'+h+'"'))+1
    dialogs.append(['castle_town.cpp',line,h,ru(h),t,ru(t)])
# The language and resolution selectors build the heading and message separately.
for file in ['dialog_language_selection','dialog_resolution']:
    v=source(file)
    pattern=r'\bText header\(\s*_\(\s*("[^"]+")\s*\),[^;]+;\s*fheroes2::Text body\(\s*_\(\s*("[^"]+")\s*\)'
    for m in re.finditer(pattern,v):
        h,t=map(ast.literal_eval,m.groups())
        dialogs.append([file+'.cpp',v.count('\n',0,m.start())+1,plain(h),ru(h),plain(t),ru(t)])
# In 1.1.1 the lighthouse caption is a counted object name. The mod uses a standalone heading.
v=source('ui_kingdom')
for h,t in [('Kingdom Income','Kingdom Income per day.'),
            ('Lighthouses','For every lighthouse controlled, your ships will move further each day.')]:
    line=v.count('\n',0,v.index('"'+t+'"'))+1
    original=mo.ngettext('Lighthouse',h,2) if h=='Lighthouses' else ru(h)
    dialogs.append(['ui_kingdom.cpp',line,h,original,t,ru(t)])
overrides={'Load Game':'Загрузить игру'}
for n,row in enumerate(dialogs):
    heading=row[3]
    if row[0]=='game_mainmenu.cpp':
        heading=overrides.get(row[2],heading)
    elif row[0]=='battle_dialogs.cpp' and row[4]=='Return to the battle.' and 'combat|Back' in mo._catalog:
        heading=ru('combat|Back')
    elif row[0]=='battle_interface.cpp' and row[2]=='System Options' and 'combat|Settings' in mo._catalog:
        heading=ru('combat|Settings')
    elif row[0]=='battle_only.cpp' and row[2] in ('Reset','Error'):
        key='battle|Reset' if row[2]=='Reset' else 'battle|Duplicate'
        if key in mo._catalog:
            heading=ru(key)
    elif row[0]=='ui_kingdom.cpp' and row[2]=='Lighthouses':
        heading=ru('kingdom|Lighthouses')
    row.insert(4,heading if n else 'Заголовок в мастерской')
write('Tips.csv',dialogs)
print(len(labels)-1, len(dialogs)-1, 'no translation',[(r[0],r[1]) for r in labels if r[2]=='—'])
if __name__=='__main__':
    for r in labels:
        if '132' in r[3] or r[3].endswith('×47') or 'PLAYERS' in r[0] or 'HOT_SEAT' in r[0]:print(r[:6])
    print([(r[1],r[3]) for r in dialogs])
