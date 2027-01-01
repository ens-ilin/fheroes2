from pathlib import Path
import csv,json
out=Path(__file__).resolve().parent
data={}
for name in 'Review Menu Buttons Tips Baked ICN Frames'.split():
    with (out/(name+'.csv')).open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.reader(f,delimiter=';'))
    assert all(len(r)==len(rows[0]) for r in rows),name
    data[name]=rows
if (out/'Buildings.csv').is_file():
    with (out/'Buildings.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.reader(f,delimiter=';'))
    assert len(rows)==172 and all(len(r)==5 for r in rows)
    data['Buildings']=rows
    if (out/'Recruitment.csv').is_file():
        with (out/'Recruitment.csv').open(encoding='utf-8-sig',newline='') as f:
            rows=list(csv.reader(f,delimiter=';'))
        assert len(rows)==67 and all(len(r)==9 for r in rows)
        data['Recruitment']=rows
        if (out/'Spells.csv').is_file():
            with (out/'Spells.csv').open(encoding='utf-8-sig',newline='') as f:
                rows=list(csv.reader(f,delimiter=';'))
            assert len(rows)==66 and all(len(r)==6 for r in rows)
            data['Spells']=rows
            for name,count,width in [('Market',42,11),('Rankings',14,4),('Tavern',6,4)]:
                path=out/(name+'.csv')
                if not path.is_file():
                    break
                with path.open(encoding='utf-8-sig',newline='') as f:
                    rows=list(csv.reader(f,delimiter=';'))
                assert len(rows)==count+1 and all(len(r)==width for r in rows)
                data[name]=rows
assert sum(int(r[1]) for r in data['ICN'][1:])==len(data['Frames'])-1
assert all(r[1] for r in data['Buttons'][1:])
page=(out/'template.html').read_text('utf8').replace('/*DATA*/',json.dumps(data,ensure_ascii=False,separators=(',',':')).replace('<',r'\u003c'))
screens={'../MenuRU/ru-640x480/0.png':'Главное меню','new.png':'Новая игра','load.png':'Загрузка','multi.png':'Совместная игра','players.png':'Число игроков'}
screens.update({k.replace('.png','-press.png'):v+' · нажатие' for k,v in list(screens.items())[1:]})
screens.update({'../TextRU/after/'+k+'.png':v for k,v in {
    'multi':'Совместная игра · подсказка','loadMulti':'Загрузка · подсказка','battle':'Битва',
    'standard':'Зал славы · карты','campaign':'Зал славы · кампании','quit':'Выход'}.items()})
screens.update({'../TextRU/files-02/files.png':'Файловое меню · светлое',
                '../TextRU/files-02/dark/files.png':'Файловое меню · тёмное'})
screens['../TextRU/scenario-02/regular/list.png']='Список карт'
screens.update({'../TextRU/scenario-02/final/'+k+'.png':v for k,v in {
    'list':'Тестовая карта','size':'Размеры карт','time':'Срок победы','detail-gold':'Запас золота'}.items()})
screens.update({'../TextRU/settings-01/'+k+'.png':v for k,v in {
    'settings':'Настройки игры','language':'Язык игры','keys':'Горячие клавиши'}.items()})
screens.update({'../TextRU/settings-02/'+k+'.png':v for k,v in {
    'keys3':'Клавиши кампаний','graphics':'Графика','resolution':'Разрешение','audio':'Звук'}.items()})
screens.update({'../TextRU/system-02/'+k+'.png':v for k,v in {
    'system':'Настройки системы · светлое','dark-system':'Настройки системы · тёмное',
    'interface':'Интерфейс · светлое','dark-interface':'Интерфейс · тёмное',
    'hidden':'Панели поверх карты','dark-battle-tip':'Режим боя'}.items()})
screens.update({'../TextRU/commands-02/'+k+'.png':v for k,v in {
    'actions':'Игровые действия · светлое','dark/actions':'Игровые действия · тёмное',
    'info-press':'О карте · нажатие','dark/info-press':'О карте · нажатие в тёмном оформлении'}.items()})
screens.update({'../TextRU/kingdom-02/'+k+'.png':v for k,v in {
    'heroes':'Королевство · герои','towns':'Королевство · города и замки',
    'income':'Доход королевства','lighthouse':'Маяки'}.items()})
screens.update({'../TextRU/hero-02/'+k+'.png':v for k,v in {
    'hero':'Окно героя','mana':'Очки магии','spread':'Разомкнутый строй',
    'scouting':'Разведка','mysticism':'Мистицизм','redistribute':'Разделение отряда'}.items()})
screens.update({'../TextRU/castle-03/'+k+'.png':v for k,v in {
    'spread':'Строй гарнизона','move':'Отряды гарнизона','requires':'Условия постройки',
    'hero-offer':'Наём героя'}.items()})
screens.update({'../TextRU/castle-04/'+k+'.png':v for k,v in {
    'second':'Окно замка','castle2':'Башни и ров'}.items()})
screens.update({'../TextRU/well-01/'+k+'.png':v for k,v in {
    'end':'Новый месяц','growth':'Колодец','all':'Общий наём','full':'Наём отряда',
    'downgrade':'Выбор базового существа','max-tip':'Порядок найма'}.items()})
screens.update({'../TextRU/guild-03/'+k+'.png':v for k,v in {
    'guild':'Гильдия магов','dispel-all':'Снять все чары','steel':'Стальная кожа',
    'with-book':'Гильдия с героем','book':'Книга заклинаний','mana':'Запас магии','haunt':'Охрана шахты'}.items()})
screens.update({'../TextRU/market-01/'+k+'.png':v for k,v in {
    'main':'Рынок','maximum':'Продажа древесины','reserved':'Покупка самоцветов','rate-tip':'Курс обмена',
    'gift-help':'Как отправить дар','planned':'Дар двум игрокам','dark/maximum':'Обмен · тёмное оформление',
    'dark/planned':'Дар · тёмное оформление'}.items()})
screens.update({'../TextRU/thieves-02/'+k+'.png':v for k,v in {
    'main':'Гильдия воров','ties':'Равные места','rare':'Редкие ресурсы','monster':'Сильнейшее существо',
    'dark/main':'Гильдия воров · тёмное оформление'}.items()})
screens['../TextRU/thieves-02/ranking-six.bmp']='Шесть цветов · тест флагов'
screens['../TextRU/thieves-02/ranking-5.bmp']='Все сведения · тест движка'
screens.update({'../TextRU/tavern-01/'+k+'.png':v for k,v in {
    'main':'Слух недели','story':'У очага','dice':'До семи','rules':'Правила игры',
    'confirm':'Взнос за партию','playing':'Бросок кости','roll2':'Победа и намёк','dark/next-result':'Поражение',
    'dark/main':'Таверна · тёмное оформление'}.items()})
screens.update({'../TextRU/shipyard-01/'+k+'.png':v for k,v in {
    'offer':'Постройка верфи','ship':'Заказ корабля','cost-tip':'Плата за корабль','ok-tip':'Посадка на корабль',
    'blocked':'Занятый причал','dark/shortage':'Нехватка древесины'}.items()})
screens.update({'../TextRU/colors-02/'+k+'.png':v for k,v in {
    'dark/six':'Выбор шести игроков','dark/players':'Цвет и позиция','dark/classes':'Смена класса',
    'dark/name':'Имя игрока','dark/penalty':'Штраф к ресурсам','handicap':'Без штрафа'}.items()})
screens.update({'../TextRU/knight-01/'+k+'.png':v for k,v in {
    'card':'Цвета игроков','setup':'Класс рыцаря','bonus':'Бонус к ходу','castle':'Рыцарский замок','info':'Защита города'}.items()})
screens.update({'../TextRU/battle-02/'+k+'.png':v for k,v in {
    'setup':'Подготовка к битве','empty':'Армия без героя','select':'Выбор героя','duplicate':'Повторный выбор героя',
    'human':'Игра вдвоём','ai-tip':'Управление ИИ','reset-tip':'Сброс армий','dark/rivals':'Два героя'}.items()})
screens.update({'../TextRU/combat-01/'+k+'.png':v for k,v in {
    'field':'Панель боя','auto-tip':'Автобой','skip-tip':'Конец хода отряда','settings':'Настройки боя',
    'dark/magic-tip':'Магия в автобою','unit':'Очередь ходов','history':'Журнал боя','dark/finish-tip':'Завершение боя'}.items()})
screens.update({'../TextRU/combat-hero-02/'+k+'.png':v for k,v in {
    'hero':'Действия героя','enemy':'Герой противника','retreat':'Подтверждение отступления',
    'surrender-tip':'Как рассчитывают выкуп','price':'Предложение выкупа','dark/surrender-tip':'Противник без героя',
    'dark/cast-tip':'Нет книги заклинаний'}.items()})
screens.update({'../TextRU/combat-hero-05/siege/'+k+'.png':v for k,v in {
    'captain':'Капитан противника','shortage':'Не хватает золота на выкуп','book':'Книга в бою',
    'spell':'Цель заклинания','round':'Повторное заклинание','log':'Заклинание в журнале'}.items()})
screens.update({'../TextRU/combat-result-02/'+k+'.png':v for k,v in {
    'ransom':'Выкуп и опыт','accept':'Принять итог боя','replay':'Переиграть бой вручную',
    'manual':'Осада после повтора','replayed':'Итог повторного боя','decision':'Сдача за выкуп',
    'dark/decision':'Отступление героя','dark/result':'Потери в бою','dark/loot':'Захваченный артефакт',
    'dark/info':'Свойства трофея','dark/ultimate':'Исчезновение артефакта','dark/skeletons':'Некромантия после боя'}.items()})
screens.update({'../TextRU/world-02/'+k+'.png':v for k,v in {
    'world':'Обзор мира · светлый','zoom':'Мелкий масштаб · светлый','zoom2':'Крупный масштаб · светлый',
    'dark/world':'Обзор мира · тёмный','dark/zoom':'Мелкий масштаб · тёмный','dark/zoom2':'Крупный масштаб · тёмный',
    'en/world':'Обзор мира · английский','panels':'Все 14 панелей и значки ресурсов'}.items()})
screens.update({'../TextRU/radar-01/'+k+'.png':v for k,v in {
    'puzzle':'Карта-головоломка · светлая','dark/puzzle':'Карта-головоломка · тёмная',
    'mines':'Шахты на карте','resources':'Ресурсы на карте','artifacts':'Артефакты на карте',
    'towns':'Города на карте','heroes':'Герои на карте','all':'Показать всё на карте',
    'dark/mines':'Шахты · тёмный','dark/resources':'Ресурсы · тёмный','dark/artifacts':'Артефакты · тёмный',
    'dark/towns':'Города · тёмный','dark/heroes':'Герои · тёмный','dark/all':'Показать всё · тёмный',
    'portal':'Портал · светлый','dark/portal':'Портал · тёмный','panels':'Панели мини-карты'}.items()})
screens.update({'../TextRU/xp-01/'+k+'.png':v for k,v in {
    'hero':'Звезда опыта у героя','experience':'Опыт до следующего уровня','gazebo':'Награда в беседке',
    'reward-help':'Подсказка на звезде','chest':'Золото или опыт','after-help':'Опыт после наград',
    'dark/gazebo':'Беседка · тёмная тема','dark/chest':'Ларец · тёмная тема','en/hero':'Звезда героя · английский',
    'en/gazebo':'Звезда награды · английский','panels':'Звёзды опыта в исходном размере'}.items()})
screens.update({'../TextRU/chest-02/'+k+'.png':v for k,v in {
    'land-art':'Ларец · Золотой лук','land-full':'Ларец · полная сумка',
    'empty':'Пустой морской сундук','sea-gold':'Морской сундук · золото',
    'sea-art':'Морской сундук · Астролябия и золото','sea-full':'Морской сундук · полная сумка',
    'skeleton-art':'Останки · находка','skeleton-full':'Останки · полная сумка','skeleton-empty':'Останки · повторный осмотр',
    'sailor-art':'Награда матроса','sailor-full':'Матрос · полная сумка',
    'dark/empty':'Пустой сундук · тёмная тема','dark/sea-gold':'Золото · тёмная тема',
    'dark/sea-art':'Астролябия · тёмная тема','dark/sea-full':'Полная сумка · тёмная тема',
    'en/sea-full':'Морской сундук · английский','en/skeleton-full':'Останки · английский'}.items()})
screens.update({'../TextRU/wagon-01/'+k+'.png':v for k,v in {
    'empty':'Пустая повозка','artifact':'Повозка · артефакт','full':'Повозка · полная сумка',
    'again':'Повозка · повторный осмотр','cargo':'Повозка · груз руды',
    'nothing':'Пустые обломки','wood':'Обломки · древесина','gold200':'Обломки · 200 золота','gold500':'Обломки · 500 золота',
    'dark/full':'Повозка · полная сумка в тёмной теме','dark/cargo':'Груз в тёмной теме',
    'dark/nothing':'Пустые обломки в тёмной теме','dark/gold500':'Награда в тёмной теме',
    'en/artifact':'Повозка · английский','en/full':'Полная сумка · английский'}.items()})
screens.update({'../TextRU/supplies-01/'+k+'.png':v for k,v in {
    'camp':'Костёр · золото и припасы','shelter':'Тайник у навеса','shelter-again':'Пустой навес',
    'garden':'Горшочек лепрекона','garden-again':'Пустой волшебный сад','mill':'Припасы мельника',
    'mill-again':'Мельница · повторный визит','wheel':'Водяное колесо · золото','wheel-again':'Колесо · повторный визит',
    'dark/camp':'Костёр · тёмная тема','dark/shelter':'Навес · тёмная тема','dark/garden':'Сад · тёмная тема',
    'dark/mill':'Мельница · тёмная тема','dark/wheel':'Колесо · тёмная тема',
    'en/garden':'Волшебный сад · английский','en/wheel-again':'Водяное колесо · английский'}.items()})
screens.update({'../TextRU/shrine-01/'+k+'.png':v for k,v in {
    'light/Shrines/first':'Святилище 1-го круга','light/Shrines/known':'Знакомое заклинание',
    'light/Shrines/scroll':'Молния на свитке','light/Shrines/second':'Святилище 2-го круга',
    'light/Shrines/learned':'Молния в книге','light/Shrines/need':'Не хватает Мудрости',
    'light/FullSkills/book':'Святилище без книги заклинаний',
    'light/Bottles/note':'Записка автора карты','light/Bottles/empty':'Бутылка без записки',
    'dark/Bottles/empty':'Пустая бутылка в тёмной теме',
    'en/Shrines/hut':'Хижина ведьмы · английский','en/Shrines/third':'Святилище · английский',
    'en/Bottles/empty':'Бутылка · английский'}.items()})
screens.update({'../TextRU/shrine-03/'+k+'.png':v for k,v in {
    'light/Shrines/hut':'Хижина ведьмы · урок','light/Shrines/again':'Второй визит к ведьме',
    'light/Shrines/skill':'Изученный навык','light/Shrines/third':'Святилище 3-го круга',
    'light/FullSkills/full':'Восемь навыков','dark/Shrines/hut':'Урок в тёмной теме',
    'dark/Shrines/third':'Огненный шар в тёмной теме','dark/FullSkills/full':'Нет места для навыка'}.items()})
screens.update({'../TextRU/mana-02/light/Mana/'+k+'.png':v for k,v in {
    'before':'Колодец · начальный запас магии','well':'Колодец · восстановление магии',
    'restored':'Колодец · полный запас магии','full':'Колодец · повтор при полном запасе',
    'daily':'Колодец · повтор в тот же день','after-daily':'Колодец · 99 очков после заклинания',
    'rival-tip':'Источник · до вашего визита','rival':'Источник · после соперника',
    'spring':'Источник · двойной запас','double':'Источник · 200 очков из 100',
    'used-spring':'Источник · подсказка на соседней клетке','weekly':'Источник · повторный визит',
    'enough':'Источник · запас уже удвоен','dry':'Источник · иссяк без прибавки'}.items()})
screens.update({'../TextRU/mana-04/'+k+'.png':v for k,v in {
    'light/Week/well-tip':'Колодец · до первого глотка','light/Week/used-tip':'Колодец · до завтра',
    'light/Week/refilled':'Источник · новая неделя'}.items()})
screens.update({'../TextRU/mana-03/'+k+'.png':v for k,v in {
    'dark/Mana/well':'Колодец · тёмное оформление',
    'dark/Mana/enough':'Двойной запас · тёмное оформление','dark/Mana/spring':'Источник · тёмное оформление',
    'en/Mana/well':'Колодец · английский','en/Mana/spring':'Источник · английский'}.items()})
if (out/'Осмотр.html').is_file():
    page=page.replace('<!--SKILLS-->', '<p><a style="color:#abd9ca" href="Осмотр.html">Осмотр графики →</a></p><!--SKILLS-->')
skills=out/'Навыки.html'
page=page.replace('<!--SKILLS-->', '<p><a style="color:#abd9ca" href="Навыки.html">Все 14 навыков героя на трёх уровнях →</a></p>' if skills.is_file() else '')
page=page.replace('/*READER*/',(out/'reader.js').read_text('utf8')).replace('/*SCREENS*/',json.dumps({k:v for k,v in screens.items() if (out/k).is_file()},ensure_ascii=False))
temp=out/'atlas.tmp'
temp.write_text(page,'utf8')
temp.replace(out/'Атлас.html')
print({k:len(v)-1 for k,v in data.items()})
