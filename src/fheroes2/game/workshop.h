// Local workshop for fheroes2 1.1.1, GPL-2.0-or-later.
#include "map_format_info.h"
#include "map_object_info.h"
#include "map_format_helper.h"
#include "maps_fileinfo.h"
#include "world_object_uid.h"
#include "ui_map_object.h"
#include "ground.h"
#include "world.h"
#include "kingdom.h"
#include "heroes.h"
#include "race.h"
#include "difficulty.h"
#include "game_io.h"
#include "game_mode.h"
#include "agg_image.h"
#include "artifact.h"
#include "spell.h"
#include "buildinginfo.h"
#include "castle.h"
#include "maps_tiles.h"
#include "maps_tiles_helper.h"
#include "maps_objects.h"
#include "mp2.h"
#include "castle_building_info.h"
#include "dialog.h"
#include "icn.h"
#include "image_tool.h"
#include "monster.h"
#include "mageguild.h"
#include "payment.h"
#include "players.h"
#include "resource_trading.h"
#include "spell_info.h"
#include "skill.h"
#include "tools.h"
#include "translations.h"
#include "ui_dialog.h"
#include "ui_text.h"
#include <fstream>
#include <chrono>
#include <SDL_stdinc.h>
size_t workshopAudioCheck();
bool workshopRankingsReport( std::ostream & log );
bool workshopTavernReport( std::ostream & log );
bool workshopPlayerNamesTest( std::ostream & log );
bool workshopBattleLabelsTest( std::ostream & log );
bool workshopCombatLabelsTest( std::ostream & log );
bool workshopBattleResultsTest( std::ostream & log );
bool workshopWorldTest( std::ostream & log );
bool workshopRadarTest( std::ostream & log );

static bool workshopMarketReport( std::ostream & log )
{
    std::ofstream report( "../Workshop/market.tsv" );
    report << "markets\tfromId\ttoId\tfrom\tto\tpay\treceive\tratio\twidth\trows\toffer\n";
    int checked = 0;
    for ( uint32_t markets = 1; markets <= 9; ++markets ) {
        for ( uint32_t i = 0; i < 7; ++i ) {
            const int from = Resource::getResourceTypeFromIconIndex( i );
            if ( fheroes2::getTradeCost( markets, from, from ) || fheroes2::getTradeCost( markets, from, Resource::UNKNOWN ) ) {
                return false;
            }
            for ( uint32_t j = 0; j < 7; ++j ) {
                if ( i == j ) {
                    continue;
                }
                const int to = Resource::getResourceTypeFromIconIndex( j );
                const uint32_t rate = fheroes2::getTradeCost( markets, from, to );
                const uint32_t pay = to == Resource::GOLD ? 1 : rate;
                const uint32_t receive = to == Resource::GOLD ? rate : 1;
                const std::string ratio = Dialog::getTradeRatio( from, to, rate );
                std::string offer = Dialog::getTradeOffer( from, to, rate );
                const int32_t width = fheroes2::Text( ratio, fheroes2::FontType::smallWhite() ).width();
                const int32_t rows = fheroes2::Text( offer, fheroes2::FontType::normalWhite() ).rows( BOXAREA_WIDTH );
                if ( rate == 0 || ratio != std::to_string( pay ) + ":" + std::to_string( receive ) || offer.find( "%{" ) != std::string::npos
                     || ( markets == 9 && rate != fheroes2::getTradeCost( 10, from, to ) ) ) {
                    return false;
                }
                for ( char & ch : offer ) {
                    if ( ch == '\n' ) {
                        ch = ' ';
                    }
                }
                report << markets << '\t' << i << '\t' << j << '\t' << Resource::String( from ) << '\t' << Resource::String( to ) << '\t'
                       << pay << '\t' << receive << '\t' << ratio << '\t' << width << '\t' << rows << '\t' << offer << '\n';
                ++checked;
            }
        }
    }
    report.close();
    log << "market rates " << checked << ", trading post equivalent " << fheroes2::tradingPostMarketplaces << std::endl;
    return checked == 378 && report.good() && fheroes2::tradingPostMarketplaces == 3;
}

// Run last, on the disposable map. Give the test castle a single launch tile.
static bool workshopShipyardTest( std::ostream & log )
{
    Castle port( 16, 20, Race::KNGT );
    port.SetColor( 2 );
    Kingdom & kingdom = port.GetKingdom();
    const Funds cost = PaymentConditions::BuyBoat();
    const auto rejected = [&]( const std::string & reason ) {
        const Funds before = kingdom.GetFunds();
        return !port.AllowBuyBoat( true ) && Dialog::getBoatOrderIssue( port ) == reason && !port.BuyBoat() && kingdom.GetFunds() == before;
    };
    if ( cost.wood != 10 || cost.gold != 1000 || port.HasSeaAccess() || !rejected( _( "shipyard|No yard" ) ) ) {
        return false;
    }

    log << "shipyard: test launch space and occupied berth" << std::endl;
    const int32_t index = 22 * world.w() + 16;
    Maps::Tiles & tile = world.GetTiles( index );
    const uint16_t land = tile.getTerrainImageIndex();
    tile.setTerrain( 0, false, false );
    Maps::Map_Format::CastleMetadata metadata;
    metadata.customBuildings = true;
    metadata.builtBuildings = { BUILD_CASTLE, BUILD_SHIPYARD };
    port.loadFromResurrectionMap( metadata );
    if ( !port.HasSeaAccess() || port.getTileIndexToPlaceBoat() != index || !port.AllowBuyBoat( false ) ) {
        return false;
    }
    tile.setTerrain( land, false, false );
    if ( !rejected( _( "shipyard|No space" ) ) ) {
        return false;
    }
    tile.setTerrain( 0, false, false );
    tile.SetObject( MP2::OBJ_HERO );
    if ( !rejected( _( "shipyard|Occupied" ) ) ) {
        return false;
    }
    tile.SetObject( MP2::OBJ_NONE );

    log << "shipyard: test resource shortages" << std::endl;
    const Funds initial = kingdom.GetFunds();
    kingdom.OddFundsResource( initial );
    std::string both = _( "shipyard|Need both %{wood} %{gold}" );
    StringReplace( both, "%{wood}", 10 );
    StringReplace( both, "%{gold}", 1000 );
    if ( !port.AllowBuyBoat( false ) || !rejected( both ) ) {
        return false;
    }
    const Funds wood( Resource::WOOD, 1 );
    const Funds gold( Resource::GOLD, 1 );
    kingdom.AddFundsResource( cost - wood );
    std::string needWood = _( "shipyard|Need wood %{wood}" );
    StringReplace( needWood, "%{wood}", 1 );
    if ( !rejected( needWood ) ) {
        return false;
    }
    kingdom.AddFundsResource( wood );
    kingdom.OddFundsResource( gold );
    std::string needGold = _( "shipyard|Need gold %{gold}" );
    StringReplace( needGold, "%{gold}", 1 );
    if ( !rejected( needGold ) ) {
        return false;
    }
    kingdom.AddFundsResource( gold );
    if ( !Dialog::getBoatOrderIssue( port ).empty() || !port.BuyBoat() || !( kingdom.GetFunds() == Funds{} ) || tile.GetObject() != MP2::OBJ_BOAT
         || tile.getBoatOwnerColor() != kingdom.GetColor() ) {
        return false;
    }
    kingdom.AddFundsResource( cost );
    log << "shipyard: paid 10 wood and 1000 gold, check repeat order" << std::endl;
    return rejected( _( "shipyard|Occupied" ) );
}

// This advances only the temporary test scenario, after its normal save/load checks.
static bool workshopGiftTest( std::ostream & log )
{
    Kingdom & sender = world.GetKingdom( 1 );
    Kingdom & recipient = world.GetKingdom( 2 );
    const Funds initial = sender.GetFunds();
    const Funds gift( Resource::GOLD, 100 );
    if ( fheroes2::sendResourceGift( sender, 0, gift ) || fheroes2::sendResourceGift( sender, 1, gift )
         || fheroes2::sendResourceGift( sender, 2, {} ) || fheroes2::sendResourceGift( sender, 2, initial + gift ) || !( sender.GetFunds() == initial ) ) {
        return false;
    }
    const auto today = world.GetEventsDate( 2 ).size();
    if ( !fheroes2::sendResourceGift( sender, 2, gift ) || !( sender.GetFunds() == initial - gift ) || world.GetEventsDate( 2 ).size() != today ) {
        return false;
    }
    world.NewDay();
    const Funds expected = recipient.GetFunds() + recipient.GetIncome() + gift;
    bool delivered = false;
    recipient.ActionNewDayResourceUpdate( [&]( const EventDate & event, const Funds & amount ) {
        delivered = event.colors == 2 && event.repeatPeriodInDays == 0 && amount == gift && event.message.find( "%{" ) == std::string::npos
                    && event.message.find( Players::Get( 1 )->GetName() ) != std::string::npos;
    } );
    if ( !delivered || !( recipient.GetFunds() == expected ) ) {
        return false;
    }
    world.NewDay();
    log << "gift 100 gold debited immediately, delivered next day, no repeat" << std::endl;
    return world.GetEventsDate( 2 ).empty();
}

// Match showMessage with a single optional reward, then test both FrameBox borders at 640x480.
static bool workshopLessonTest( const Heroes & hero, std::ostream & log )
{
    int checked = 0;
    int32_t minMargin = 480;
    const auto fits = [&]( const std::string & title, const std::string & body, const fheroes2::DialogElement * reward ) {
        if ( body.empty() || body.find( "%{" ) != std::string::npos || ( reward && reward->area().width > BOXAREA_WIDTH ) ) {
            return false;
        }
        const int32_t text = fheroes2::Text( title, fheroes2::FontType::normalYellow() ).height( BOXAREA_WIDTH )
                             + fheroes2::Text( body, fheroes2::FontType::normalWhite() ).height( BOXAREA_WIDTH );
        // 10 px spacing, 40 px for OK and 35 px of usable space in each end of the frame.
        const int32_t middle = std::max( 0, text + 20 + ( reward ? reward->area().height + 20 : 0 ) + 40 - 70 );
        const int32_t y = ( 480 - middle ) / 2;
        for ( const int frame : { ICN::BUYBUILD, ICN::BUYBUILE } ) {
            minMargin = std::min( minMargin, y - fheroes2::AGG::GetICN( frame, 0 ).height() );
            minMargin = std::min( minMargin, 480 - y - middle - fheroes2::AGG::GetICN( frame, 2 ).height() );
        }
        ++checked;
        if ( minMargin < 0 ) {
            log << "Lesson exceeds frame: " << body << std::endl;
            return false;
        }
        return true;
    };
    for ( int id = Skill::Secondary::PATHFINDING; id <= Skill::Secondary::ESTATES; ++id ) {
        const Skill::Secondary skill( id, Skill::Level::BASIC );
        const fheroes2::SecondarySkillDialogElement card( skill, hero );
        const std::string intro = _( "You approach the hut and observe a witch inside studying an ancient tome on %{skill}.\n\n" );
        const char * replies[] = {
            _( "An ancient and immortal witch living in a hut with bird's legs for stilts teaches you %{skill} for her own inscrutable purposes." ),
            _( "As you approach, she turns and speaks.\n\"You already know that which I would teach you. I can help you no further.\"" ),
            _( "As you approach, she turns and focuses her one glass eye on you.\n\"You already know everything you deserve to learn!\" the witch screeches. \"NOW GET OUT OF MY HOUSE!\"" )
        };
        for ( int i = 0; i < 3; ++i ) {
            std::string text = intro + replies[i];
            StringReplace( text, "%{skill}", Skill::Secondary::String( id ) );
            if ( !fits( _( "Witch's Hut" ), text, i == 0 ? &card : nullptr ) ) {
                return false;
            }
        }
    }
    const char * titles[] = { _( "Shrine of the 1st Circle" ), _( "Shrine of the 2nd Circle" ), _( "Shrine of the 3rd Circle" ) };
    const char * stories[] = {
        _( "You come across a small shrine attended by a group of novice acolytes.\nIn exchange for your protection, they agree to teach you a simple spell - '%{spell}'." ),
        _( "You come across an ornate shrine attended by a group of rotund friars.\nIn exchange for your protection, they agree to teach you a spell - '%{spell}'." ),
        _( "You come across a lavish shrine attended by a group of high priests.\nIn exchange for your protection, they agree to teach you a sophisticated spell - '%{spell}'." )
    };
    for ( const int id : Spell::getAllSpellIdsSuitableForSpellBook() ) {
        const Spell spell( id );
        const int level = spell.Level();
        if ( level < 1 || level > 3 ) {
            continue;
        }
        const std::string title = titles[level - 1];
        std::string body = stories[level - 1];
        StringReplace( body, "%{spell}", spell.GetName() );
        const fheroes2::SpellDialogElement card( spell, &hero );
        if ( !fits( title, body, &card ) || !fits( title, body + _( "\nUnfortunately, you have no Magic Book to record the spell with." ), nullptr )
             || !fits( title, body + _( "\nUnfortunately, you already have knowledge of this spell, so there is nothing more for them to teach you." ), nullptr )
             || ( level == 3 && !fits( title, body + _( "\nUnfortunately, you do not have the wisdom to understand the spell, and you are unable to learn it." ), nullptr ) ) ) {
            return false;
        }
    }
    log << "Hut and shrine dialogs " << checked << ", minimum frame margin " << minMargin << " px" << std::endl;
    return checked == 175;
}

// Run after the save/load test. Only the disposable computer player's treasury is used.
static bool workshopGuildReport( std::ostream & log )
{
    Kingdom & kingdom = world.GetKingdom( 2 );
    if ( kingdom.GetHeroes().empty() ) {
        return false;
    }
    Heroes & buyer = *kingdom.GetHeroes().front();
    const int price = PaymentConditions::BuySpellBook().gold;
    if ( buyer.isControlHuman() || buyer.HaveSpellBook() || price != 500 ) {
        return false;
    }
    const Funds initialFunds = kingdom.GetFunds();
    kingdom.OddFundsResource( initialFunds );
    kingdom.AddFundsResource( Funds( Resource::GOLD, price - 1 ) );
    if ( buyer.BuySpellBook( nullptr ) || buyer.HaveSpellBook() || kingdom.GetFunds().gold != price - 1 ) {
        return false;
    }
    kingdom.AddFundsResource( Funds( Resource::GOLD, 1 ) );
    if ( !buyer.BuySpellBook( nullptr ) || !buyer.HaveSpellBook() || kingdom.GetFunds().gold != 0 ) {
        return false;
    }
    kingdom.AddFundsResource( initialFunds );
    if ( buyer.BuySpellBook( nullptr ) || kingdom.GetFunds().gold != initialFunds.gold ) {
        return false;
    }
    log << "book purchase 499/500/duplicate ok" << std::endl;

    MageGuild guild;
    guild.initialize( Race::WZRD, true );
    const size_t slots[] = { 0, 3, 3, 2, 2, 1 };
    for ( int level = 1; level <= 5; ++level ) {
        if ( guild.GetSpells( level, false, level ).size() != slots[level] || guild.GetSpells( level, true, level ).size() != slots[level] + 1
             || !guild.GetSpells( level - 1, true, level ).empty() ) {
            return false;
        }
    }
    SpellStorage spells;
    for ( const int id : Spell::getAllSpellIdsSuitableForSpellBook() ) {
        spells.Append( Spell( id ) );
    }
    for ( int rank = Skill::Level::NONE; rank <= Skill::Level::EXPERT; ++rank ) {
        Heroes student( Heroes::LORDKILBURN, Race::KNGT );
        if ( rank > 0 ) {
            student.GetSecondarySkills().AddSkill( Skill::Secondary( Skill::Secondary::WISDOM, rank ) );
        }
        guild.educateHero( student, 5, true );
        if ( !student.getMagicBookSpells().empty() || !student.SpellBookActivate() ) {
            return false;
        }
        guild.educateHero( student, 5, true );
        for ( const Spell & spell : guild.GetSpells( 5, true ) ) {
            if ( student.HaveSpell( spell, true ) != ( spell.Level() <= rank + 2 ) ) {
                return false;
            }
        }
        student.AppendSpellsToBook( spells );
        for ( const Spell & spell : spells ) {
            if ( student.HaveSpell( spell, true ) != ( spell.Level() <= rank + 2 ) ) {
                return false;
            }
        }
        log << "wisdom " << rank << " learned " << student.getMagicBookSpells().size() << " of " << spells.size() << std::endl;
    }

    std::ofstream report( "../Workshop/spells.tsv" );
    report << "id\tlevel\tcombat\tcost\tguildRows\tbookRows\tname\tdescription\n";
    const auto font = fheroes2::FontType::smallWhite();
    const auto & scroll = fheroes2::AGG::GetICN( ICN::TOWNWIND, 0 );
    // The top caption uses the guild's original scroll. The lower one includes the book's base cost.
    fheroes2::Image samples( 8 * 110, 9 * 122 );
    samples.fill( 36 );
    int32_t index = 0;
    for ( const Spell & spell : spells ) {
        const std::string name = spell.GetName();
        const uint32_t cost = spell.spellPoints();
        const fheroes2::Text label( name, font );
        const fheroes2::Text book( name + ( label.rows( 80 ) == 1 ? '\n' : ' ' ) + '[' + std::to_string( cost ) + ']', font );
        std::string body = fheroes2::getSpellDescription( spell, nullptr );
        if ( index >= 65 ) {
            return false;
        }
        const int32_t x = ( index % 8 ) * 110;
        const int32_t y = ( index / 8 ) * 122;
        const auto & icon = fheroes2::AGG::GetICN( ICN::SPELLS, spell.IndexSprite() );
        fheroes2::Blit( scroll, samples, x, y );
        fheroes2::Blit( icon, samples, x + 3 + ( scroll.width() - icon.width() ) / 2, y + 31 - icon.height() / 2 );
        const int32_t guildRows = fheroes2::drawSpellCaption( label, x + 18, y + 57, 78, samples );
        const int32_t bookRows = fheroes2::drawSpellCaption( book, x + 16, y + 94, 80, samples );
        if ( guildRows > 2 || bookRows != 2 ) {
            log << "check spell layout " << name << std::endl;
            return false;
        }
        ++index;
        if ( spell.Level() < 1 || spell.Level() > 5 || body.empty() || body.find( "%{" ) != std::string::npos ) {
            return false;
        }
        for ( char & ch : body ) {
            if ( ch == '\n' ) {
                ch = ' ';
            }
        }
        report << spell.GetID() << '\t' << spell.Level() << '\t' << spell.isCombat() << '\t' << cost << '\t' << guildRows << '\t' << bookRows
               << '\t' << name << '\t' << body << '\n';
    }
    report.close();
    return spells.size() == 65 && report.good() && fheroes2::Save( samples, "../Workshop/spells.bmp" );
}

// Report the same names, prices and weekly growth as the well and recruitment dialogs.
static bool workshopRecruitmentReport( std::ostream & log )
{
    std::ofstream report( "../Workshop/recruitment.tsv" );
    report << "id\trace\ttier\tname\tplural\tweek\tbase\twell\tboth\tgold\twood\tmercury\tore\tsulfur\tcrystal\tgems\ttitleWidth\tgrowthWidth\n";
    int checked = 0;
    for ( int id = Monster::PEASANT; id <= Monster::WATER_ELEMENT; ++id ) {
        const Monster unit( id );
        const Funds cost = unit.GetCost();
        const bool town = id <= Monster::BONE_DRAGON;
        const uint32_t base = unit.GetGrown();
        const uint32_t well = town ? base + Castle::GetGrownWell() : 0;
        const uint32_t both = town && unit.GetDwelling() == DWELLING_MONSTER1 ? well + Castle::GetGrownWel2() : 0;
        std::string title = _( "Recruit %{name}" );
        StringReplace( title, "%{name}", unit.GetMultiName() );
        std::string growth = _( "well|+%{count} per week" );
        StringReplace( growth, "%{count}", both ? both : well );
        const std::string key = std::string( "weekMonster|" ) + fheroes2::getMonsterData( id ).generalStats.name;
        const int32_t titleWidth = fheroes2::Text( title, fheroes2::FontType::normalYellow() ).width();
        const int32_t growthWidth = town ? fheroes2::Text( growth, fheroes2::FontType::smallWhite() ).width() : 0;
        report << id << '\t' << unit.GetRace() << '\t' << unit.GetMonsterLevel() << '\t' << unit.GetName() << '\t' << unit.GetMultiName() << '\t'
               << ( town ? _( key ) : "" ) << '\t' << base << '\t' << well << '\t' << both << '\t' << cost.gold << '\t' << cost.wood << '\t'
               << cost.mercury << '\t' << cost.ore << '\t' << cost.sulfur << '\t' << cost.crystal << '\t' << cost.gems << '\t' << titleWidth << '\t'
               << growthWidth << '\n';
        ++checked;
    }
    log << "recruitment entries " << checked << std::endl;
    report.close();
    return checked == 66 && report.good();
}

// Use the full set of faction buildings, including upgrades and the expansion shrine.
static bool workshopBuildingReport( std::ostream & log )
{
    const int32_t labelWidth = fheroes2::AGG::GetICN( ICN::CASLXTRA, 1 ).width();
    std::ofstream report( "../Workshop/buildings.tsv" );
    report << "race\tbuilding\tlabelWidth\tnameWidth\tname\tdescription\n";
    int checked = 0;
    for ( const int race : { Race::KNGT, Race::BARB, Race::SORC, Race::WRLK, Race::WZRD, Race::NECR } ) {
        for ( const auto id : fheroes2::getBuildingDrawingPriorities( race, GameVersion::RESURRECTION ) ) {
            const std::string name = fheroes2::getBuildingName( race, id );
            std::string description = BuildingInfo::getBuildingDescription( race, id );
            if ( name.empty() || description.empty() || description.find( "%{" ) != std::string::npos ) {
                return false;
            }
            for ( char & ch : description ) {
                if ( ch == '\n' ) {
                    ch = ' ';
                }
            }
            const int32_t width = fheroes2::Text( name, fheroes2::FontType::smallWhite() ).width();
            if ( id == BUILD_CASTLE ) {
                const std::string expected = race == Race::KNGT ? _( "building|Knight Castle" ) : _( "Castle" );
                if ( name != expected || width > labelWidth ) {
                    return false;
                }
            }
            report << race << '\t' << static_cast<uint32_t>( id ) << '\t' << labelWidth << '\t' << width << '\t' << name << '\t' << description << '\n';
            ++checked;
        }
    }
    log << "castle buildings checked " << checked << std::endl;
    report.close();
    return checked == 171 && report.good();
}

// Called only by the isolated workshop test. Use the actual skill cards and the loaded game font.
static bool workshopSkillReport( Heroes & hero, std::ostream & log )
{
    const fheroes2::FontType small = fheroes2::FontType::smallWhite();
    const auto & frame = fheroes2::AGG::GetICN( ICN::SECSKILL, 15 );
    const int32_t dx = frame.width() + 4;
    const int32_t dy = frame.height() + 4;
    fheroes2::Image sheet( 3 * dx, Skill::Secondary::ESTATES * dy );
    sheet.fill( 36 );
    std::ofstream report( "../Workshop/skills.tsv" );
    report << "id\tlevel\ticonWidth\trawWidth\tnameWidth\tlevelWidth\ttextHeight\tname\trank\ttitle\tdescription\n";
    int checked = 0;
    for ( int id = Skill::Secondary::PATHFINDING; id <= Skill::Secondary::ESTATES; ++id ) {
        for ( int level = Skill::Level::BASIC; level <= Skill::Level::EXPERT; ++level ) {
            const Skill::Secondary skill( id, level );
            if ( !skill.isValid() ) {
                return false;
            }
            const std::string name = Skill::Secondary::String( id );
            const std::string rank = Skill::Level::StringWithBonus( hero, skill );
            const std::string title = skill.GetNameWithBonus( hero );
            std::string body = skill.GetDescription( hero );
            if ( body.empty() || body == "unknown" || body.find( "%{" ) != std::string::npos || title.empty() ) {
                return false;
            }
            const int32_t width = fheroes2::AGG::GetICN( ICN::SECSKILL, skill.GetIndexSprite1() ).width();
            const int32_t nameWidth = fheroes2::Text( name, small ).width();
            const int32_t displayWidth = fheroes2::secondarySkillNameWidth( name, width );
            const int32_t rankWidth = fheroes2::Text( rank, small ).width();
            const int32_t height = fheroes2::Text( title, fheroes2::FontType::normalYellow() ).height( BOXAREA_WIDTH )
                                   + fheroes2::Text( body, fheroes2::FontType::normalWhite() ).height( BOXAREA_WIDTH );
            const fheroes2::SecondarySkillDialogElement card( skill, hero );
            card.draw( sheet, { ( level - 1 ) * dx + 2, ( id - 1 ) * dy + 2 } );
            for ( char & ch : body ) {
                if ( ch == '\n' ) {
                    ch = ' ';
                }
            }
            report << id << '\t' << level << '\t' << width << '\t' << nameWidth << '\t' << displayWidth << '\t' << rankWidth << '\t' << height << '\t'
                   << name << '\t' << rank << '\t' << title << '\t' << body << '\n';
            ++checked;
        }
    }
    log << "skill cards rendered " << checked << std::endl;
    report.close();
    return checked == 42 && report.good() && fheroes2::Save( sheet, "../Workshop/skills.bmp" );
}

static int workshopCheck(Settings & conf)
{
    using G = Maps::ObjectGroup;
    std::ofstream log("../Workshop/check.txt");
    Maps::Map_Format::MapFormat map;
    map.size = 36;
    map.language = fheroes2::SupportedLanguage::Russian;
    map.tiles.resize(1296);
    uint32_t seed = 87;
    for (auto & t: map.tiles) {
        seed = seed * 1664525u + 1013904223u;
        t.terrainIndex = 68 + (seed >> 29);
        t.terrainFlag = (seed >> 15) & 3;
    }
    Maps::setLastObjectUID(0);
    auto put = [&](int pos, G group, uint32_t type) {
        Maps::getNewObjectUID();
        Maps::addObjectToMap(map,pos,group,type);
    };
    auto town = [&](int pos, uint32_t color, uint32_t race, const char *name, const char *hero) {
        put(pos,G::LANDSCAPE_TOWN_BASEMENTS,fheroes2::getTownBasementId(Maps::Ground::GRASS));
        Maps::addObjectToMap(map,pos,G::KINGDOM_TOWNS,race*2);
        Maps::addObjectToMap(map,pos-1,G::LANDSCAPE_FLAGS,color*2);
        Maps::addObjectToMap(map,pos+1,G::LANDSCAPE_FLAGS,color*2+1);
        map.castleMetadata.at(Maps::getLastObjectUID()).customName=name;
        put(pos+36,G::KINGDOM_HEROES,color*7+race);
        map.heroMetadata.at(Maps::getLastObjectUID()).customName=hero;
    };
    Maps::Map_Format::DailyEvent event;
#include "scenario.inc"
    event.humanPlayerColors=1;
    event.computerPlayerColors=2;
    map.dailyEvents.push_back(event);
    map.humanPlayerColors=1;
    map.computerPlayerColors=2;
    log << "scenario prepared" << std::endl;
    if (!Maps::updateMapPlayers(map) || map.availablePlayerColors!=3) return 11;
    const std::string file = System::concatPath(System::concatPath("..", "Workshop"), "Watch.fh2m");
    if (!Maps::Map_Format::saveMap(file,map)) return 12;
    Maps::Map_Format::MapFormat loaded;
    if (!Maps::Map_Format::loadMap(file,loaded) || loaded.name!=map.name || loaded.dailyEvents.size()!=1 ||
        loaded.dailyEvents[0].message!=event.message || loaded.dailyEvents[0].resources.gold!=event.resources.gold) return 13;
    Maps::FileInfo fi;
    if (!fi.readResurrectionMap(file,false)) return 14;
    log << "scenario roundtrip ok. Day " << event.firstOccurrenceDay << " gold " << event.resources.gold << std::endl;
    conf.SetGameType(Game::TYPE_STANDARD);
    conf.SetCurrentFileInfo(fi);
    conf.GetPlayers().SetStartGame();
    if (!world.loadResurrectionMap(file)) return 15;
    log << "world " << world.w() << "x" << world.h() << std::endl;
    for(int id: {1,2}) {
        auto & k=world.GetKingdom(id);
        log << "player " << id << " heroes " << k.GetHeroes().size() << " towns " << k.GetCastles().size() << std::endl;
        if(k.GetHeroes().empty() || k.GetCastles().size()!=1) return 16;
        log << "moves " << k.GetHeroes().front()->GetMaxMovePoints(false) << std::endl;
    }
    log << "AI movement by difficulty";
    for (int i=0;i<5;++i) log << ' ' << Difficulty::GetHeroMovementBonusForAI(i);
    log << std::endl;
    const size_t bytes = workshopAudioCheck();
    log << "verified PCM bytes " << bytes << std::endl;
    if (!bytes) return 17;
    log << "race " << Race::String(Race::KNGT) << std::endl;
    if ( Race::String( Race::KNGT ) != expectedRace || Race::DoubleLinedString( Race::KNGT ) != expectedRace ) {
        return 18;
    }
    using Clock=std::chrono::steady_clock;
    const auto start=Clock::now();
    uint64_t sum=0;
    for(int i=0;i<100000;++i) sum+=static_cast<unsigned char>(Race::String(1<<(i%6))[0]);
    log << "100k race translations us " << std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count() << " checksum " << sum << std::endl;
    conf.SetCurrentColor(1);
    if(event.firstOccurrenceDay<=7) {
        while(world.CountDay()<event.firstOccurrenceDay) world.NewDay();
        auto & k=world.GetKingdom(1);
        const auto gold=k.GetFunds().gold;
        const auto income=world.CountDay()>1?k.GetIncome().gold:0;
        k.ActionNewDayResourceUpdate({});
        log << "event credited " << k.GetFunds().gold-gold-income << std::endl;
        if(k.GetFunds().gold-gold-income!=event.resources.gold) return 19;
    }
    const auto day=world.CountDay();
    const auto gold=world.GetKingdom(1).GetFunds().gold;
    const std::string sav="../Workshop/TestProfile/probe.sav";
    if (!Game::Save(sav)) return 20;
    log << "save ok" << std::endl;
    world.NewDay();
    if (Game::Load(sav)!=fheroes2::GameMode::START_GAME || world.CountDay()!=day || world.GetKingdom(1).GetFunds().gold!=gold) return 21;
    log << "load ok, day " << day << " gold " << gold << std::endl;
    const auto maps=Maps::getAllMapFileInfos(false,1);
    int found=0;
    for (const auto & item:maps) if(System::GetBasename(item.filename)=="Watch.fh2m") ++found;
    log << "scenario list " << maps.size() << " Watch " << found << std::endl;
    if (SDL_getenv("FH2_CHECK_LIST") && found!=1) return 22;
    if ( SDL_getenv( "FH2_CHECK_LIST" ) ) {
        const auto & heroes = world.GetKingdom( 1 ).GetHeroes();
        if ( heroes.empty() || !workshopSkillReport( *heroes.front(), log ) || !workshopLessonTest( *heroes.front(), log ) ) {
            return 23;
        }
        if ( !workshopBuildingReport( log ) ) {
            return 24;
        }
        if ( !workshopRecruitmentReport( log ) ) {
            return 25;
        }
        if ( !workshopGuildReport( log ) ) {
            return 26;
        }
        if ( !workshopMarketReport( log ) ) {
            return 27;
        }
        if ( !workshopRankingsReport( log ) ) {
            return 29;
        }
        if ( !workshopTavernReport( log ) ) {
            return 30;
        }
        if ( !workshopGiftTest( log ) ) {
            return 28;
        }
        if ( !workshopShipyardTest( log ) ) {
            return 31;
        }
        if ( !workshopPlayerNamesTest( log ) ) {
            return 32;
        }
        if ( !workshopBattleLabelsTest( log ) ) {
            return 33;
        }
        if ( !workshopCombatLabelsTest( log ) ) {
            return 34;
        }

        if ( !workshopBattleResultsTest( log ) ) {
            return 36;
        }

        if ( !workshopWorldTest( log ) ) {
            return 39;
        }

        // A separate QA map for the captain, spell book and insufficient ransom dialogs.
        // Leave the regular scenario and the installed map list untouched.
        map = Maps::Map_Format::MapFormat{};
        map.size = 36;
        map.language = fheroes2::SupportedLanguage::Russian;
        map.name = "00 Siege QA";
        // The loader rejects files under 512 bytes. Reuse the generated grass terrain
        // without its objects so a uniform field does not compress below that limit.
        map.tiles.resize( loaded.tiles.size() );
        for ( size_t i = 0; i < loaded.tiles.size(); ++i ) {
            map.tiles[i].terrainIndex = loaded.tiles[i].terrainIndex;
            map.tiles[i].terrainFlag = loaded.tiles[i].terrainFlag;
        }
        Maps::setLastObjectUID( 0 );
        const int gate = 16 * 36 + 16;
        put( gate, G::LANDSCAPE_TOWN_BASEMENTS, fheroes2::getTownBasementId( Maps::Ground::GRASS ) );
        Maps::addObjectToMap( map, gate, G::KINGDOM_TOWNS, 0 );
        Maps::addObjectToMap( map, gate - 1, G::LANDSCAPE_FLAGS, 2 );
        Maps::addObjectToMap( map, gate + 1, G::LANDSCAPE_FLAGS, 3 );
        auto & castle = map.castleMetadata.at( Maps::getLastObjectUID() );
        castle.customName = loaded.castleMetadata.begin()->second.customName;
        castle.customBuildings = true;
        castle.builtBuildings = { BUILD_CASTLE, BUILD_CAPTAIN, BUILD_MAGEGUILD1 };
        castle.defenderMonsterType[0] = Monster::PEASANT;
        castle.defenderMonsterCount[0] = 100;
        put( gate + 72, G::KINGDOM_HEROES, 0 );
        auto & attacker = map.heroMetadata.at( Maps::getLastObjectUID() );
        attacker.armyMonsterType[0] = Monster::PALADIN;
        attacker.armyMonsterCount[0] = 100;
        attacker.artifact[0] = Artifact::MAGIC_BOOK;
        attacker.availableSpells = { Spell::HASTE };
        put( 28 * 36 + 28, G::KINGDOM_HEROES, 7 );
        map.humanPlayerColors = 1;
        map.computerPlayerColors = 2;
        const std::string siegeFile = "../Workshop/SiegeQA.fh2m";
        if ( !Maps::updateMapPlayers( map ) || map.availablePlayerColors != 3 || !Maps::Map_Format::saveMap( siegeFile, map )
             || !fi.readResurrectionMap( siegeFile, false ) || !Maps::Map_Format::loadMap( siegeFile, loaded ) || loaded.castleMetadata.size() != 1
             || loaded.heroMetadata.size() != 2 ) {
            return 35;
        }
        log << "siege QA map saved" << std::endl;

        // On the square below the castle the rival joins its defenders and can offer a ransom.
        map.name = "00 Ransom QA";
        attacker.secondarySkill[0] = Skill::Secondary::NECROMANCY;
        attacker.secondarySkillLevel[0] = Skill::Level::EXPERT;
        put( gate + 36, G::KINGDOM_HEROES, 7 );
        auto & rival = map.heroMetadata.at( Maps::getLastObjectUID() );
        rival.armyMonsterType[0] = Monster::PEASANT;
        rival.armyMonsterCount[0] = 70;
        rival.artifact[0] = Artifact::MEDAL_VALOR;
        rival.artifact[1] = Artifact::ULTIMATE_SWORD;
        const auto saveTestMap = [&]( const std::string & file ) {
            return Maps::updateMapPlayers( map ) && Maps::Map_Format::saveMap( file, map ) && fi.readResurrectionMap( file, false )
                   && Maps::Map_Format::loadMap( file, loaded ) && loaded.heroMetadata.size() == 3;
        };
        if ( !saveTestMap( "../Workshop/RansomQA.fh2m" ) ) {
            return 37;
        }
        // Move the rival out of the castle's reach. A ranged attack can finish the
        // battle before the defender gets a turn, exposing both artifacts and necromancy.
        map.name = "00 Loot QA";
        map.tiles[gate + 73].objects.swap( map.tiles[gate + 36].objects );
        attacker.armyMonsterType[0] = Monster::TITAN;
        if ( !saveTestMap( "../Workshop/LootQA.fh2m" ) ) {
            return 38;
        }
        log << "loot QA map saved" << std::endl;
        if ( !workshopRadarTest( log ) ) {
            return 40;
        }
        map.name = "00 Radar QA";
        attacker.customKnowledge = 10;
        attacker.magicPoints = 100;
        attacker.secondarySkill[0] = Skill::Secondary::WISDOM;
        attacker.availableSpells = { Spell::VIEWMINES, Spell::VIEWRESOURCES, Spell::VIEWARTIFACTS, Spell::VIEWTOWNS,
                                     Spell::VIEWHEROES, Spell::VIEWALL, Spell::DIMENSIONDOOR };
        if ( !saveTestMap( "../Workshop/RadarQA.fh2m" ) ) {
            return 41;
        }

        // The small star has its own number field. Rewards and chests share the large one.
        const auto & smallStar = fheroes2::AGG::GetICN( ICN::HSICONS, 1 );
        const auto & largeStar = fheroes2::AGG::GetICN( ICN::EXPMRL, 4 );
        if ( smallStar.width() != 35 || smallStar.height() != 34 || largeStar.width() != 62 || largeStar.height() != 64
             || smallStar.image()[13 * 35 + 9] != 129 || largeStar.image()[34 * 62 + 18] != 129 ) {
            return 42;
        }
        fheroes2::Image stars( 234, 84 );
        stars.fill( 31 );
        fheroes2::Blit( smallStar, stars, 6, 21 );
        fheroes2::Blit( largeStar, stars, 46, 3 );
        fheroes2::ExperienceDialogElement( 1000 ).draw( stars, { 110, 3 } );
        fheroes2::ExperienceDialogElement( 0 ).draw( stars, { 172, 3 } );
        if ( !fheroes2::Save( stars, "../Workshop/experience.bmp" ) ) {
            return 43;
        }

        // Keep enough room before the next level for a gazebo and a chest in either order.
        map.name = "00 Experience QA";
        map.tiles[gate + 180].objects.swap( map.tiles[gate + 73].objects );
        attacker.customExperience = 22100;
        const auto putAdventureObject = [&]( int tile, G group, MP2::MapObjectType type, uint32_t variant = 0 ) {
            const auto & objects = Maps::getObjectsByGroup( group );
            for ( uint32_t i = 0; i < objects.size(); ++i ) {
                if ( objects[i].objectType == type ) {
                    if ( variant > 0 ) {
                        --variant;
                        continue;
                    }
                    put( tile, group, i );
                    return true;
                }
            }
            return false;
        };
        if ( !putAdventureObject( gate + 73, G::ADVENTURE_POWER_UPS, MP2::OBJ_GAZEBO )
             || !putAdventureObject( gate + 71, G::ADVENTURE_TREASURES, MP2::OBJ_TREASURE_CHEST )
             || !putAdventureObject( gate + 70, G::ADVENTURE_TREASURES, MP2::OBJ_TREASURE_CHEST )
             || !saveTestMap( "../Workshop/ExperienceQA.fh2m" ) ) {
            return 44;
        }
        log << "Experience stars and QA map PASS" << std::endl;

        // Collect the left reward first, then the right one with a full bag.
        // Set the rewards after loading so normal map generation keeps its random distribution.
        const int center = gate + 36 * 9;
        map.tiles[center].objects.swap( map.tiles[gate + 72].objects );
        // Move the rival away from the rectangle that will become open water.
        map.tiles[gate + 180].objects.swap( map.tiles[7 * 36 + 6].objects );
        // Like the base-game scenario, these test maps only use Succession Wars assets.
        // Keep the temporary Watch separate from the scenario used for the map list test.
        const auto loadRewardMap = [&]() {
            const std::string path = System::concatPath( "../Workshop/TestProfile", "Watch.fh2m" );
            if ( !saveTestMap( path ) ) {
                return false;
            }
            conf.SetCurrentFileInfo( fi );
            conf.GetPlayers().SetStartGame();
            conf.SetCurrentColor( 1 );
            if ( !world.loadResurrectionMap( path ) || world.GetKingdom( 1 ).GetHeroes().size() != 1 ) {
                return false;
            }
            world.NewDay();
            return true;
        };
        const auto rewardMap = map;
        const auto makeSea = [&]() {
            for ( int y = -5; y <= 5; ++y ) {
                for ( int x = -7; x <= 7; ++x ) {
                    // Indices 0-15 draw the shoreline. Use open water around the ship.
                    auto & tile = map.tiles[center + y * 36 + x];
                    tile.terrainIndex = 16 + tile.terrainIndex % 14;
                }
            }
        };
        const auto saveRewards = [&]( const std::string & name, const G group, const MP2::MapObjectType type ) {
            map = rewardMap;
            map.name = name;
            const bool sea = group == G::ADVENTURE_WATER;
            if ( sea ) {
                makeSea();
            }

            const bool seaChest = type == MP2::OBJ_SEA_CHEST;
            const bool wagon = type == MP2::OBJ_WAGON;
            const bool flotsam = type == MP2::OBJ_FLOTSAM;
            const bool fourRewards = seaChest || wagon || flotsam;
            if ( !putAdventureObject( center - 1, group, type ) || !putAdventureObject( center + 1, group, type )
                 || ( fourRewards && ( !putAdventureObject( center - 36, group, type ) || !putAdventureObject( center + 36, group, type ) ) )
                 || !loadRewardMap() ) {
                return false;
            }
            Heroes & collector = *world.GetKingdom( 1 ).GetHeroes().front();
            collector.SetShipMaster( sea );
            auto & bag = collector.GetBagArtifacts();
            const Artifact empty( Artifact::UNKNOWN );
            if ( collector.GetIndex() != center || bag.Count( empty ) == 0 ) {
                return false;
            }
            while ( bag.Count( empty ) > 1 ) {
                if ( !bag.PushArtifact( Artifact( Artifact::MEDAL_VALOR ) ) ) {
                    return false;
                }
            }
            // The first two objects are west and east. Extra rewards are north and south.
            const int positions[] = { center - 1, center + 1, center - 36, center + 36 };
            const int count = fourRewards ? 4 : 2;
            for ( int i = 0; i < count; ++i ) {
                auto & tile = world.GetTiles( positions[i] );
                if ( tile.GetObject() != type || tile.isWater() != sea ) {
                    return false;
                }
                Maps::resetObjectMetadata( tile );
                auto & data = tile.metadata();
                if ( flotsam ) {
                    // Both mixed rewards, an empty wreck and wood alone.
                    constexpr uint32_t wood[] = { 10, 5, 0, 5 };
                    constexpr uint32_t goldAmount[] = { 500, 200, 0, 0 };
                    data[0] = wood[i];
                    data[1] = goldAmount[i];
                }
                else if ( i < 2 ) {
                    data[0] = sea ? Artifact::SAILORS_ASTROLABE_MOBILITY : Artifact::GOLDEN_BOW;
                    if ( seaChest ) {
                        data[1] = 1000;
                    }
                }
                else if ( i == 3 ) {
                    if ( wagon ) {
                        data[1] = Resource::ORE;
                        data[2] = 4;
                    }
                    else {
                        data[1] = 1500;
                    }
                }
            }
            const std::string savePath = "../Workshop/" + name + ".sav";
            if ( ( !wagon && !flotsam && GoldInsteadArtifact( type ) != ( seaChest ? 1500u : 1000u ) ) || !Game::Save( savePath )
                 || Game::Load( savePath ) != fheroes2::GameMode::START_GAME || world.GetTiles( center - 1 ).GetObject() != type ) {
                return false;
            }
            if ( wagon || flotsam ) {
                const Funds cargo = Maps::getFundsFromTile( world.GetTiles( center + 36 ) );
                const auto & north = world.GetTiles( center - 36 );
                if ( ( wagon && ( Maps::doesTileContainValuableItems( north ) || cargo.ore != 4 ) )
                     || ( flotsam && ( Maps::getFundsFromTile( north ).GetValidItemsCount() != 0 || cargo.wood != 5 || cargo.gold != 0 ) ) ) {
                    return false;
                }
            }
            log << name << " save and load PASS" << std::endl;
            return true;
        };
        if ( !saveRewards( "LandQA", G::ADVENTURE_TREASURES, MP2::OBJ_TREASURE_CHEST ) || !saveRewards( "SeaQA", G::ADVENTURE_WATER, MP2::OBJ_SEA_CHEST )
             || !saveRewards( "SkeletonQA", G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_SKELETON )
             || !saveRewards( "SurvivorQA", G::ADVENTURE_WATER, MP2::OBJ_SHIPWRECK_SURVIVOR )
             || !saveRewards( "WagonQA", G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_WAGON ) || !saveRewards( "FlotsamQA", G::ADVENTURE_WATER, MP2::OBJ_FLOTSAM ) ) {
            return 45;
        }

        // The lean-to pays once. The other three permanent objects refill on day eight.
        map = rewardMap;
        map.name = "Supplies QA";
        const int fire = center + 36;
        const int shelter = center - 1;
        const int garden = center + 1;
        const int wheel = center - 73;
        const int mill = center - 71;
        if ( !putAdventureObject( fire, G::ADVENTURE_TREASURES, MP2::OBJ_CAMPFIRE )
             || !putAdventureObject( shelter, G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_LEAN_TO )
             || !putAdventureObject( garden, G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_MAGIC_GARDEN )
             || !putAdventureObject( wheel, G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_WATER_WHEEL, 1 )
             || !putAdventureObject( mill, G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_WINDMILL ) || !loadRewardMap() ) {
            return 46;
        }
        world.GetKingdom( 1 ).GetHeroes().front()->IncreaseMovePoints( 2000 );
        const auto reward = []( const int pos ) { return Maps::getFundsFromTile( world.GetTiles( pos ) ); };
        Maps::setResourceOnTile( world.GetTiles( fire ), Resource::WOOD, 5 );
        Maps::setResourceOnTile( world.GetTiles( garden ), Resource::GEMS, 5 );
        Maps::setResourceOnTile( world.GetTiles( shelter ), Resource::ORE, 4 );
        Maps::setResourceOnTile( world.GetTiles( mill ), Resource::CRYSTAL, 2 );
        const std::string supplies = "../Workshop/SuppliesQA.sav";
        if ( !Game::Save( supplies ) || Game::Load( supplies ) != fheroes2::GameMode::START_GAME || world.CountDay() != 1
             || reward( fire ).wood != 5 || reward( fire ).gold != 500 || reward( shelter ).ore != 4 || reward( garden ).gems != 5
             || reward( mill ).crystal != 2 || reward( wheel ).gold != 500 ) {
            return 47;
        }
        log << "Supplies QA day 1: camp 5 wood + 500 gold, shelter 4 ore, garden 5 gems, mill 2 crystals, wheel 500 gold" << std::endl;
        for ( const int pos : { shelter, garden, mill, wheel } ) {
            Maps::resetObjectInfoOnTile( world.GetTiles( pos ) );
        }
        while ( world.CountDay() < 7 ) {
            world.NewDay();
            for ( const int pos : { shelter, garden, mill, wheel } ) {
                if ( reward( pos ).GetValidItemsCount() != 0 ) {
                    return 48;
                }
            }
        }
        world.NewDay();
        const Funds millFunds = reward( mill );
        const Funds gardenFunds = reward( garden );
        if ( world.CountDay() != 8 || reward( shelter ).GetValidItemsCount() != 0 || reward( wheel ).gold != 1000
             || ( gardenFunds.gold != 500 && gardenFunds.gems != 5 ) || millFunds.GetValidItemsCount() != 1
             || millFunds.wood != 0 || millFunds.gold != 0 || millFunds.getFirstValidResource().second != 2 ) {
            return 49;
        }
        log << "Supplies QA days 1-7 empty, day 8: shelter empty, garden and mill refilled, wheel 1000 gold PASS" << std::endl;

        // The hut teaches just enough Wisdom to return to the third shrine.
        map = rewardMap;
        map.name = "Shrines QA";
        const int first = center - 1;
        const int second = center + 1;
        const int third = center - 71;
        const int hut = center - 73;
        if ( !putAdventureObject( first, G::ADVENTURE_POWER_UPS, MP2::OBJ_SHRINE_FIRST_CIRCLE )
             || !putAdventureObject( second, G::ADVENTURE_POWER_UPS, MP2::OBJ_SHRINE_SECOND_CIRCLE )
             || !putAdventureObject( third, G::ADVENTURE_POWER_UPS, MP2::OBJ_SHRINE_THIRD_CIRCLE )
             || !putAdventureObject( hut, G::ADVENTURE_MISCELLANEOUS, MP2::OBJ_WITCHS_HUT ) || !loadRewardMap() ) {
            return 50;
        }
        const auto pupil = []() -> Heroes & { return *world.GetKingdom( 1 ).GetHeroes().front(); };
        const auto roundTrip = []( const std::string & name ) {
            const std::string path = "../Workshop/" + name + ".sav";
            return Game::Save( path ) && Game::Load( path ) == fheroes2::GameMode::START_GAME;
        };
        Maps::setSpellOnTile( world.GetTiles( first ), Spell::HASTE );
        Maps::setSpellOnTile( world.GetTiles( second ), Spell::LIGHTNINGBOLT );
        Maps::setSpellOnTile( world.GetTiles( third ), Spell::FIREBALL );
        world.GetTiles( hut ).metadata()[0] = Skill::Secondary::WISDOM;
        pupil().GetSecondarySkills() = Skill::SecSkills{};
        pupil().IncreaseMovePoints( 2000 );
        // Reveal the second shrine. The spell is available on a scroll but not yet in the book.
        pupil().SetVisited( second, Visit::GLOBAL );
        Artifact scroll( Artifact::SPELL_SCROLL );
        scroll.SetSpell( Spell::LIGHTNINGBOLT );
        if ( !pupil().GetBagArtifacts().PushArtifact( scroll ) || !roundTrip( "ShrinesQA" )
             || !pupil().HaveSpell( Spell::LIGHTNINGBOLT ) || pupil().HaveSpell( Spell::LIGHTNINGBOLT, true )
             || pupil().HaveSpell( Spell::HASTE, true ) || pupil().HaveSpell( Spell::FIREBALL, true )
             || Maps::getSpellFromTile( world.GetTiles( first ) ).GetID() != Spell::HASTE
             || Maps::getSpellFromTile( world.GetTiles( second ) ).GetID() != Spell::LIGHTNINGBOLT
             || Maps::getSpellFromTile( world.GetTiles( third ) ).GetID() != Spell::FIREBALL ) {
            return 51;
        }
        const auto wisdom = Maps::getSecondarySkillFromWitchsHut( world.GetTiles( hut ) );
        if ( wisdom.Skill() != Skill::Secondary::WISDOM || wisdom.Level() != Skill::Level::BASIC || pupil().CanLearnSpell( Spell::FIREBALL ) ) {
            return 52;
        }
        pupil().LearnSkill( wisdom );
        pupil().AppendSpellToBook( Spell::FIREBALL );
        if ( !pupil().HaveSpell( Spell::FIREBALL, true ) ) {
            return 53;
        }
        pupil().SpellBookDeactivate();
        pupil().GetSecondarySkills() = Skill::SecSkills{};
        for ( int id = Skill::Secondary::PATHFINDING; id <= Skill::Secondary::MYSTICISM; ++id ) {
            if ( id != Skill::Secondary::WISDOM ) {
                pupil().LearnSkill( Skill::Secondary( id, Skill::Level::BASIC ) );
            }
        }
        if ( !roundTrip( "FullSkillsQA" ) || pupil().HaveSpellBook() || !pupil().HasMaxSecondarySkill() || pupil().HasSecondarySkill( wisdom.Skill() ) ) {
            return 54;
        }
        log << "Shrines and hut: scroll, basic Wisdom, no book and full skills PASS" << std::endl;

        // Keep one authored message intact and simulate missing sign data for the other bottle.
        map = rewardMap;
        map.name = "Bottles QA";
        makeSea();
        if ( !putAdventureObject( first, G::ADVENTURE_WATER, MP2::OBJ_BOTTLE ) || !putAdventureObject( second, G::ADVENTURE_WATER, MP2::OBJ_BOTTLE ) ) {
            return 55;
        }
        const std::string note = "Meet me at the lighthouse. - Flint";
        map.signMetadata.at( map.tiles[first].objects.back().id ).message = note;
        if ( !loadRewardMap() || !world.GetMapObject( second ) ) {
            return 56;
        }
        pupil().SetShipMaster( true );
        world.RemoveMapObject( world.GetMapObject( second ) );
        if ( !roundTrip( "BottlesQA" ) || world.GetMapObject( second ) || world.GetTiles( second ).GetObject() != MP2::OBJ_BOTTLE ) {
            return 57;
        }
        const auto * sign = dynamic_cast<const MapSign *>( world.GetMapObject( first ) );
        if ( !sign || sign->message != note ) {
            return 58;
        }
        log << "Bottles: authored text and missing sign PASS" << std::endl;

        // Two wells share a daily limit per hero. Each two-tile spring has a weekly limit across kingdoms.
        map = rewardMap;
        map.name = "Mana QA";
        const int eastSpring = center - 71;
        const int westSpring = center - 74;
        const int rivalSpring = center + 3;
        constexpr auto springType = MP2::OBJ_ARTESIAN_SPRING;
        constexpr auto wellType = MP2::OBJ_MAGIC_WELL;
        if ( !putAdventureObject( first, G::ADVENTURE_POWER_UPS, wellType ) || !putAdventureObject( second, G::ADVENTURE_POWER_UPS, wellType, 1 )
             || !putAdventureObject( eastSpring, G::ADVENTURE_POWER_UPS, springType ) || !putAdventureObject( westSpring, G::ADVENTURE_POWER_UPS, springType )
             || !putAdventureObject( rivalSpring, G::ADVENTURE_POWER_UPS, springType ) || !loadRewardMap() || world.GetKingdom( 2 ).GetHeroes().empty() ) {
            return 59;
        }
        pupil().SetSpellPoints( 35 );
        pupil().IncreaseMovePoints( 2000 );
        // Simulate a rival visiting the far half of the easternmost spring before the player's turn.
        world.GetKingdom( 2 ).GetHeroes().front()->SetVisitedWideTile( rivalSpring + 1, springType, Visit::GLOBAL );
        const auto springUsed = []( const int pos ) { return world.isAnyKingdomVisited( MP2::OBJ_ARTESIAN_SPRING, pos ); };
        if ( !roundTrip( "ManaQA" ) || pupil().GetMaxSpellPoints() != 100 || pupil().GetSpellPoints() != 35 || !pupil().HaveSpell( Spell::VIEWMINES )
             || !springUsed( rivalSpring ) || !springUsed( rivalSpring + 1 ) || pupil().isVisited( world.GetTiles( rivalSpring ), Visit::GLOBAL )
             || springUsed( eastSpring ) || springUsed( westSpring ) || pupil().isObjectTypeVisited( wellType ) ) {
            return 60;
        }
        // Exercise the same visit records and calendar as the interactive checks, without changing ManaQA.
        pupil().SetVisited( first );
        pupil().SetVisitedWideTile( eastSpring, springType, Visit::GLOBAL );
        pupil().SetSpellPoints( 2 * pupil().GetMaxSpellPoints() );
        if ( !pupil().isObjectTypeVisited( wellType ) || pupil().isVisited( world.GetTiles( second ) )
             || world.GetKingdom( 2 ).GetHeroes().front()->isObjectTypeVisited( wellType ) ) {
            return 61;
        }
        for ( uint32_t expectedDay = 2; expectedDay <= 8; ++expectedDay ) {
            world.NewDay();
            if ( world.CountDay() != expectedDay || pupil().isObjectTypeVisited( wellType ) || pupil().GetSpellPoints() != 200
                 || springUsed( westSpring ) || springUsed( westSpring + 1 ) ) {
                return 62;
            }
            for ( const int pos : { eastSpring, eastSpring + 1, rivalSpring, rivalSpring + 1 } ) {
                if ( springUsed( pos ) != ( expectedDay < 8 ) ) {
                    return 63;
                }
            }
        }
        pupil().SetSpellPoints( 35 );
        // Loading a save after day 1 skips the initial scouting pass in game_startgame.cpp.
        world.ClearFog( pupil().GetColor() );
        if ( !roundTrip( "ManaWeekQA" ) || world.CountDay() != 8 || springUsed( rivalSpring ) || springUsed( eastSpring )
             || world.GetTiles( center ).isFog( pupil().GetColor() ) || world.GetTiles( rivalSpring ).isFog( pupil().GetColor() ) ) {
            return 64;
        }
        log << "Mana: daily hero limit cleared on day 2, both kingdoms' springs reset on day 8, 200/100 retained PASS" << std::endl;
    }
    log << "PASS" << std::endl;
    return 0;
}
