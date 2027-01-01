"""Transcriptions from the original ICN frames. Numeric indices start at zero."""
from inventory import write,out
import csv
with (out/'Frames.csv').open(encoding='utf-8-sig') as f:
    sizes={(r[0],int(r[1])):r[4]+'×'+r[5] for r in list(csv.reader(f,delimiter=';'))[1:]}
table=[['ICN','Кадры','Надпись в архиве','Размер кадра','Группа','Тип','Порядок проверки']]
group='Главное меню'
def add(names,start,text,count=1,kind='фон',priority='2 · в игре'):
    for name in names.split():
        name+='.ICN'
        frames=range(start,start+count)
        dims=' / '.join(dict.fromkeys(sizes[name,i] for i in frames))
        table.append([name,str(start) if count==1 else f'{start}–{start+count-1}',text,dims,group,kind,priority])
def pairs(names,start,labels,priority='2 · в игре'):
    for i,text in enumerate(labels.split('|')):add(names,start+i*2,text,2,'пара',priority)
add('HEROES',0,'Heroes of Might and Magic II · The Succession Wars · NEW GAME · LOAD GAME · HIGH SCORES · CREDITS · QUIT',priority='готово · слой RU')
for i,text in enumerate(['NEW GAME','LOAD GAME','HIGH SCORES','CREDITS','QUIT']):
    add('BTNSHNGL',4*i,text,4,'группа вывески','готово · слой RU')
group='Новая игра и загрузка'
seen='осмотрено · RU'
pairs('BTNNEWGM',0,'STANDARD GAME|CAMPAIGN GAME|MULTI-PLAYER GAME|CANCEL',seen)
pairs('BTNDCCFG',4,'CONFIG',seen)
pairs('BTNHOTST',0,'2 PLAYERS|3 PLAYERS|4 PLAYERS|5 PLAYERS|6 PLAYERS',seen)
pairs('BTNMP',0,'HOT SEAT',seen)
group='Сеть и старые экраны'
unused='3 · сверить доступность'
pairs('BTNBAUD BTNCMPGN',0,'2400 BAUD|9600 BAUD|19,200 BAUD|38,400 BAUD|CANCEL',unused)
pairs('BTNCOM',0,'COM 1|COM 2|COM 3|COM 4|CANCEL',unused)
pairs('BTNDC BTNNET',0,'HOST|GUEST|CANCEL',unused)
pairs('BTNDCCFG',0,'HOST|GUEST',unused)
pairs('BTNDCCFG',6,'CANCEL',unused)
pairs('BTNHOTST',10,'CANCEL',unused)
pairs('BTNMCFG',0,'HOST (DIALS)|GUEST (ANSWERS)|MODEM CONFIG|CANCEL',unused)
pairs('BTNMODEM',0,'HOST (DIALS)|GUEST (ANSWERS)|CANCEL',unused)
pairs('BTNMP',2,'NETWORK|MODEM|DIRECT CONNECT|CANCEL',unused)
pairs('BTNNET2',0,'IPX|TCP/IP|NETBIOS|CANCEL',unused)
group='Редактор'
add('EDITOR',0,'Heroes of Might and Magic II · EDITOR')
pairs('BTNEMAIN',0,'NEW MAP|LOAD MAP|CANCEL')
pairs('BTNENEW',0,'FROM SCRATCH|RANDOM|CANCEL')
pairs('BTNESIZE',0,'36 X 36|72 X 72|108 X 108|144 X 144|CANCEL')
pairs('EDITBTNS',14,'UNDO|NEW|SPECS')
for i,s in enumerate(['Cell Details','Streams','Roads','Erase']):add('EDITPANL',2+i,s)
pairs('CELLWIN',13,'ADD|EDIT|DELETE')
for i in range(6):
    for j,s in enumerate(['N/A','HUM. ONLY','COMP. ONLY','COMP. OR HUM.']):add('CELLWIN',19+4*i+j,s,kind='цвет игрока')
pairs('ECPANEL',0,'NEW MAP|LOAD MAP|SAVE MAP|QUIT|CANCEL')
group='Файлы и настройки'
pairs('APANEL APANELE',4,'INFO')
pairs('APANEL APANELE',8,'CANCEL')
pairs('CPANEL CPANELE',0,'NEW GAME|LOAD GAME|SAVE GAME|QUIT|CANCEL')
pairs('CSPANBTE CSPANBTN ESPANBTN SPANBTN SPANBTNE',0,'OKAY')
pairs('SYSTEM SYSTEME',1,'OKAY|CANCEL|YES|NO|LEARN')
add('APANBKG APANBKGE',0,'INFO · CANCEL')
add('CPANBKG CPANBKGE',0,'NEW GAME · LOAD GAME · SAVE GAME · QUIT · CANCEL')
add('CSPANBKG CSPANBKE ESPANBKG SPANBKG SPANBKGE',0,'OKAY')
group='Выбор сценария'
pairs('REQUEST REQUESTS',1,'OKAY|CANCEL')
pairs('REQUESTS',9,'S|M|L|X-L|ALL')
pairs('NGEXTRA',64,'SELECT|OKAY|CANCEL')
add('NGHSBKG NGMPBKG NGSPBKG',0,'SELECT · OKAY · CANCEL')
add('REQBKG',0,'CANCEL · OKAY')
add('REQSBKG',0,'S · M · L · X-L · ALL · OKAY')
add('SCENIBKG',0,'OKAY')
group='Кампании и рекорды'
pairs('CAMPXTRG CAMPXTRE',0,'VIEW INTRO|RESTART|OKAY|CANCEL')
for name,lord in [('CAMPBKGG','Roland'),('CAMPBKGE','Archibald')]:
    add(name,0,lord+"'s Campaign · Days Spent · Scenario · Awards · Choice")
add('CONGRATS',0,'Congratulations')
pairs('HISCORE',0,'CAMPAIGN|STANDARD|EXIT')
add('HISCORE',6,'PLAYER · LAND · DAYS · RATING')
add('HISCORE',7,'PLAYER · LIEGE · DAYS')
add('HSBKG',0,'LEGENDARY HEROES OF MIGHT & MAGIC II · 1–10 · CAMPAIGN · EXIT')
group='Герой, армия, обзор'
pairs('HSBTNS',0,'DISMISS|EXIT')
add('HEROBKG',0,'EXIT')
pairs('LGNDXTRA LGNDXTRE',2,'EXIT')
pairs('LGNDXTRA LGNDXTRE',4,'EXIT')
add('OVERBACK',0,'KINGDOM OVERVIEW',priority='готово · текст RU')
pairs('OVERVIEW',0,'HEROES|TOWNS/CASTLES|EXIT',seen)
pairs('SWAPBTN',0,'EXIT')
add('SWAPWIN',0,'EXIT')
pairs('VIEWARMY VIEWARME',1,'DISMISS|EXIT|UPGRADE')
group='Город, обмен и бой'
pairs('TEXTBAR',0,'SKIP','готово · текст RU')
pairs('TEXTBAR',4,'AUTO','готово · текст RU')
pairs('SURRENDE SURRENDR',0,'ACCEPT|DECLINE')
pairs('WINCMBBE WINCMBTB',0,'OKAY')
add('WINLOSE WINLOSEE',0,'OKAY')
pairs('TREASURY',1,'EXIT')
pairs('WELLXTRA',0,'EXIT')
pairs('TRADPOSE TRADPOST',15,'TRADE|EXIT')
pairs('RECRUIT',4,'MAX|CANCEL|OKAY')
add('RECRBKG',0,'Cost per troop · MAX · OKAY · CANCEL')
add('RECR2BKG',0,'Cost per troop')
add('TOWNWIND',3,'Cost per troop')
pairs('TOWNWIND',9,'MAX')
pairs('TOWNWIND',20,'RECRUIT')
add('CASLWIND',0,'EXIT')
group='Книга заклинаний'
add('BOOK',5,'EXIT',kind='закладка',priority='готово · слой RU')
group='Обзор мира'
panel='готово · панель мини-карты RU'
legend=' · town · mine · hero · artifact · resource · EXIT'
for suffix,title in [('HROS','Heroes'),('MINE','Mines'),('RSRC','Resources'),('RTFX','Artifacts'),
                     ('TWNS','Towns'),('WRLD','World'),('_ALL','All')]:
    key=' · W=wood · J=gems · C=crystal · O=ore · S=sulfur · G=gold · M=mercury' if suffix=='RSRC' else ''
    add(f'VIEW{suffix} EVIW{suffix}',0,'View '+title+key+legend,priority='готово · заголовок и легенда RU')
for i,s in enumerate('WMOSCJG'):
    mark=('Д · древесина','Рт · ртуть','Ру · руда','С · сера','К · кристаллы','Са · самоцветы','З · золото')[i]
    add('LETTER4 LETTER6 LETTER12',i,s,kind='буква ресурса',priority='готово · '+mark)
add('VIEWDDOR EVIWDDOR',0,'Select Destination · EXIT',priority=panel)
add('VIEWPUZL EVIWPUZL',0,'View Puzzle · EXIT',priority=panel)
group='Герой и награды'
for name,i in [('HSICONS',1),('EXPMRL',4)]:
    add(name,i,'EXP',kind='значок опыта',priority='1 · герой и сундук')
add('PORTMEDI',0,'Standard',kind='портрет',priority=unused)
group='Выбор сценария'
for i,s in enumerate(['S','M','L','XL'],26):
    add('REQUESTS',i,s,kind='размер карты',priority='слой RU при ширине до 15 px')
group='Метки карты и редактора'
for i in range(6,42,7):
    add('MINIHERO',i,'RANDOM HERO',kind='герой',priority=unused)
for i,s in enumerate(['MON','MON 1','MON 2','MON 3','MON 4','HERO'],66):
    add('MONS32',i,s,kind='маркер',priority=unused)
for i,s in [(163,'ART'),(164,'ULT ART'),(167,'ART 1'),(169,'ART 2'),(171,'ART 3')]:
    add('OBJNARTI',i,s,kind='маркер',priority=unused)
add('OBJNMUL2',163,'Evnt',kind='маркер',priority=unused)
add('OBJNRSRC',17,'RES',kind='маркер',priority=unused)
for i,s in [(7,'RANDOM CASTLE'),(23,'RANDOM TOWN')]:
    add('OBJNTWRD',i,s,3,'три части',unused)
for i,s in enumerate('KBSW',8):
    add('TENT',i,s,kind='буква',priority=unused)
group='Артефакты'
for name,i in [('ARTIFACT',40),('ARTFX',39),('OBJNARTI',79)]:
    add(name,i,'N · E · S · W',kind='компас',priority='условные обозначения')
assert len(set(tuple(r[:2]) for r in table))==len(table)
write('Baked.csv',table)
print(len(table)-1,len(set(r[0] for r in table[1:])))
