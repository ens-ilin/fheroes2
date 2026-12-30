/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2019 - 2023                                             *
 *                                                                         *
 *   Free Heroes2 Engine: http://sourceforge.net/projects/fheroes2         *
 *   Copyright (C) 2009 by Andrey Afletdinov <fheroes2@gmail.com>          *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 *   This program is distributed in the hope that it will be useful,       *
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of        *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         *
 *   GNU General Public License for more details.                          *
 *                                                                         *
 *   You should have received a copy of the GNU General Public License     *
 *   along with this program; if not, write to the                         *
 *   Free Software Foundation, Inc.,                                       *
 *   59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.             *
 ***************************************************************************/

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "castle.h"
#include "cursor.h"
#include "dialog.h"
#include "game_delays.h"
#include "game_hotkeys.h"
#include "icn.h"
#include "localevent.h"
#include "race.h"
#include "screen.h"
#include "settings.h"
#include "tavern_table.h"
#include "translations.h"
#include "ui_button.h"
#include "ui_dialog.h"
#include "ui_language.h"
#include "ui_text.h"
#include "ui_window.h"
#include "world.h"

namespace Tavern
{
    constexpr int width = 544;
    constexpr int height = 354;
    constexpr int textWidth = 278;
    constexpr int center = 375;
    constexpr int pageHeight = 136;

    const char * sign( const int race )
    {
        switch ( race ) {
        case Race::BARB: return _( "tavern|Barbarian" );
        case Race::SORC: return _( "tavern|Sorceress" );
        case Race::WRLK: return _( "tavern|Warlock" );
        case Race::WZRD: return _( "tavern|Wizard" );
        case Race::NECR: return _( "tavern|Necromancer" );
        default: return _( "tavern|Knight" );
        }
    }

    std::string tale( const int id, const char * part )
    {
        const std::string key = "tavern|Tale " + std::to_string( id ) + " " + part;
        return _( key.c_str() );
    }

    // Use the actual localized font, retaining every byte of a map author's text, including line breaks.
    std::vector<std::string> pages( const std::string & text )
    {
        std::vector<std::string> result;
        size_t start = 0;
        do {
            size_t lo = start;
            size_t hi = std::min( text.size(), start + 1024 );
            while ( lo < hi ) {
                const size_t mid = lo + ( hi - lo + 1 ) / 2;
                if ( fheroes2::Text( text.substr( start, mid - start ), fheroes2::FontType::normalWhite() ).height( textWidth ) <= pageHeight ) {
                    lo = mid;
                }
                else {
                    hi = mid - 1;
                }
            }
            if ( lo < text.size() && lo > start ) {
                const size_t split = text.find_last_of( " \n", lo - 1 );
                if ( split != std::string::npos && split > start ) {
                    lo = split + 1;
                }
            }
            if ( lo == start && start < text.size() ) {
                ++lo;
            }
            result.emplace_back( text.substr( start, lo - start ) );
            start = lo;
        } while ( start < text.size() );
        return result;
    }

    void lettering( fheroes2::Image & output, const std::string & str, const int x, const int y, const int limit, const fheroes2::FontType font )
    {
        fheroes2::Text text( str, font );
        if ( text.width() > limit ) {
            text.fitToOneRow( limit );
        }
        text.draw( x - text.width() / 2, y, output );
    }

    void paragraph( fheroes2::Image & output, const fheroes2::Point & p, const std::string & str, const int mid )
    {
        if ( str.empty() ) {
            return;
        }
        const fheroes2::Text text( str, fheroes2::FontType::normalWhite() );
        text.draw( p.x + center - textWidth / 2, p.y + mid - text.height( textWidth ) / 2, textWidth, output );
    }

    void brass( fheroes2::Image & output, const int x, const int y, const int half )
    {
        const uint8_t dark = fheroes2::GetColorId( 62, 33, 17 );
        const uint8_t gold = fheroes2::GetColorId( 216, 151, 59 );
        const uint8_t light = fheroes2::GetColorId( 255, 227, 139 );
        for ( const int d : { -1, 1 } ) {
            const int left = d < 0 ? x - half : x + 7;
            fheroes2::Fill( output, left, y + 1, half - 6, 1, dark );
            fheroes2::Fill( output, left, y, half - 6, 1, gold );
            fheroes2::Fill( output, x + d * ( half + 3 ) - 1, y - 1, 3, 3, dark );
            fheroes2::Fill( output, x + d * ( half + 3 ) - 1, y - 1, 2, 2, light );
        }
        for ( int i = -4; i <= 4; ++i ) {
            const int w = 4 - std::abs( i );
            fheroes2::Fill( output, x - w, y + i, 2 * w + 1, 1, i < 0 ? light : dark );
            if ( w > 1 ) {
                fheroes2::Fill( output, x - w + 1, y + i, 2 * w - 1, 1, gold );
            }
        }
    }

    void candle( fheroes2::Image & output, const int x, const int y, const int frame )
    {
        // Brass saucer, pooling wax and a two-tone flame.
        const uint8_t shade = fheroes2::GetColorId( 65, 36, 16 );
        const uint8_t metal = fheroes2::GetColorId( 196, 123, 40 );
        const uint8_t wax = fheroes2::GetColorId( 255, 219, 148 );
        const uint8_t white = fheroes2::GetColorId( 255, 250, 203 );
        const auto bar = [&]( int dx, int dy, int w, int h, uint8_t color ) { fheroes2::Fill( output, x + dx, y + dy, w, h, color ); };
        bar( -7, 27, 15, 3, shade );
        bar( -5, 27, 9, 1, metal );
        bar( -2, 20, 5, 7, shade );
        bar( -1, 20, 2, 7, metal );
        bar( -9, 16, 19, 3, shade );
        bar( -6, 19, 13, 3, metal );
        bar( -8, 16, 17, 1, wax );
        bar( -4, 0, 9, 16, shade );
        bar( -3, 0, 7, 15, metal );
        bar( -3, 0, 5, 14, wax );
        bar( -2, 0, 1, 12, white );
        bar( 2, 1, 2, 6, wax );
        bar( -4, -1, 9, 2, white );
        bar( 0, -4, 1, 4, shade );
        const int lean[] = { 0, 1, 2, 0, -1, -2, -1, 0 };
        const int dx = lean[frame % 8];
        for ( int i = 0; i < 11; ++i ) {
            const int w = i < 3 ? i + 1 : ( 11 - i ) / 2;
            const int shift = dx * i / 7;
            bar( shift - w, -4 - i, 2 * w + 1, 1, fheroes2::GetColorId( 246, 108, 12 ) );
            if ( w > 0 ) {
                bar( shift - w + 1, -4 - i, 2 * w - 1, 1, i < 5 ? white : wax );
            }
        }
    }

    void dieFace( fheroes2::Image & output, const int x, const int y, const int face )
    {
        const uint8_t ink = fheroes2::GetColorId( 54, 25, 16 );
        const uint8_t ivory = fheroes2::GetColorId( 255, 233, 182 );
        fheroes2::Fill( output, x - 13, y - 10, 27, 26, ink );
        fheroes2::Fill( output, x - 12, y - 12, 25, 26, fheroes2::GetColorId( 181, 133, 86 ) );
        fheroes2::Fill( output, x - 11, y - 12, 23, 23, ivory );
        fheroes2::Fill( output, x - 10, y - 12, 21, 1, fheroes2::GetColorId( 255, 255, 255 ) );
        const auto pip = [&]( int dx, int dy ) { fheroes2::Fill( output, x + dx - 2, y + dy - 2, 4, 4, face == 1 ? fheroes2::GetColorId( 184, 20, 16 ) : ink ); };
        if ( face % 2 ) pip( 0, 0 );
        for ( const int s : { -7, 7 } ) {
            if ( face >= 2 ) pip( s, -s );
            if ( face >= 4 ) pip( s, s );
            if ( face == 6 ) pip( s, 0 );
        }
    }
    enum View { Counter, Hearth, Dice };

    void visit( const Castle & castle )
    {
        using namespace fheroes2;
        const CursorRestorer cursor( true, ::Cursor::POINTER );
        Display & display = Display::instance();
        const bool evil = Settings::Get().isEvilInterfaceEnabled();
        StandardWindow window( width, height, true );
        const Rect area = window.activeArea();
        const Point p = area.getPosition();
        const Rect panel( p.x + 222, p.y + 62, 306, 235 );
        const Point picture( p.x + 18, p.y + 65 );
        window.applyTextBackgroundShading( panel );
        const FontType yellow = FontType::normalYellow();
        const FontType small = FontType::smallWhite();
        lettering( display, sign( castle.GetRace() ), p.x + width / 2, p.y + 10, 414, yellow );
        std::string week = _( "tavern|Week %{week}" );
        StringReplace( week, "%{week}", world.CountWeek() );
        lettering( display, castle.GetName() + "   /   " + week, p.x + width / 2, p.y + 32, 424, small );
        brass( display, p.x + width / 2, p.y + 50, 201 );
        brass( display, p.x + center, p.y + 97, 105 );
        brass( display, p.x + 112, p.y + 175, 73 );
        brass( display, p.x + width / 2, p.y + 306, 249 );
        AnimationDialogElement scene( ICN::TAVWIN, { 0, 1 }, 0, Game::getAnimationDelayValue( Game::CASTLE_TAVERN_DELAY ) );
        scene.draw( display, picture );
        Image backdrop( width, height );
        Copy( display, p.x, p.y, backdrop, 0, 0, width, height );

        Kingdom & kingdom = castle.GetKingdom();
        const std::vector<std::string> rumors = pages( world.getCurrentRumor() );
        const int story = static_cast<int>( ( world.GetMapSeed() + castle.GetIndex() + world.CountWeek() ) % 6 );
        size_t page = 0;
        int choice = 0;
        Table table;
        // Dice and flavor choices must never advance the adventure or battle random stream.
        std::mt19937 local( static_cast<uint32_t>( std::chrono::steady_clock::now().time_since_epoch().count() ) );
        auto die = [&]() { return std::uniform_int_distribution<int>( 1, 6 )( local ); };
        int lastTopic = -1;
        View view = Counter;
        ButtonSprite nav[4];
        ButtonSprite actions[2];
        const char * const tabs[] = { "tavern|Rumor", "tavern|Fire", "tavern|Dice", "tavern|Exit" };
        const auto button = [&]( ButtonSprite & b, const std::string & label, int x, int y, int w ) {
            b.release();
            if ( label.empty() ) {
                b.hide();
                return;
            }
            b.show();
            window.renderButtonSprite( b, label, w, { x, y }, evil, StandardWindow::Padding::TOP_LEFT );
        };
        int tick = 0;
        const auto lights = [&]() {
            for ( const int col : { 33, width - 33 } ) {
                Copy( backdrop, col - 9, 3, display, p.x + col - 9, p.y + 3, 19, 47 );
                candle( display, p.x + col, p.y + 19, tick + ( col == 33 ? 0 : 3 ) );
            }
        };
        const auto redraw = [&]() {
            // Preserve the animated image, including changes between menu selections.
            Copy( display, picture.x, picture.y, backdrop, 18, 65, 188, 100 );
            Copy( backdrop, 0, 0, display, area );
            lights();
            for ( int i = 0; i < 4; ++i ) {
                button( nav[i], _( tabs[i] ), i == 3 ? 421 : 28, i == 3 ? 317 : 187 + 39 * i, i == 3 ? 94 : 158 );
            }
            const int mark = p.y + 200 + 39 * view;
            for ( const int x : { p.x + 16, p.x + 208 } ) {
                brass( display, x, mark, 7 );
            }
            std::string title, left, right, note, body;
            int middle = 177;
            if ( view == Counter ) {
                title = _( "tavern|Host" );
                body = rumors[page];
                note = _( "tavern|RumorHint" );
                if ( rumors.size() > 1 ) {
                    title += "   " + std::to_string( page + 1 ) + "/" + std::to_string( rumors.size() );
                    if ( page > 0 ) left = _( "tavern|Previous" );
                    if ( page + 1 < rumors.size() ) right = _( "tavern|Next" );
                }
                else {
                    middle = 189;
                    brass( display, p.x + center, p.y + 268, 48 );
                }
            }
            else if ( view == Hearth ) {
                title = tale( story, "title" );
                body = tale( story, choice == 0 ? "intro" : ( choice == 1 ? "first" : "second" ) );
                left = choice == 0 ? tale( story, "a" ) : _( "tavern|Again" );
                if ( choice == 0 ) right = tale( story, "b" );
                note = _( "tavern|FireHint" );
            }
            else {
                title = _( "tavern|Seven" );
                note = _( "tavern|Wallet %{gold}" );
                StringReplace( note, "%{gold}", kingdom.GetFunds().gold );
                if ( table.state == State::Ready ) {
                    body = price( "tavern|Guide %{fee}" );
                    left = _( "tavern|Play" );
                    right = _( "tavern|RulesButton" );
                    note += "   " + std::string( _( "tavern|DiceHint" ) );
                }
                else {
                    const auto score = []( int value ) { return value ? std::to_string( value ) : std::string( "-" ); };
                    lettering( display, std::string( _( "tavern|Player" ) ) + "  " + score( table.player ), p.x + 298, p.y + 118, 113, yellow );
                    lettering( display, std::string( _( "tavern|Host" ) ) + "  " + score( table.host ), p.x + 451, p.y + 118, 118, small );
                    dieFace( display, p.x + center, p.y + 123, table.face );
                    middle = 195;
                    if ( table.active() ) {
                        body = _( table.state == State::Tie ? "tavern|Tie" : "tavern|Hold" );
                        left = _( "tavern|Roll" );
                        right = _( table.state == State::Tie ? "tavern|RulesButton" : "tavern|Stop" );
                        note += "   " + std::string( _( "tavern|PayHint" ) );
                    }
                    else {
                        if ( table.state == State::Won ) title = _( "tavern|Win" );
                        body = table.state == State::Won ? table.news : _( "tavern|Loss" );
                        left = _( "tavern|Again" );
                        right = _( "tavern|RulesButton" );
                        note += "   " + price( "tavern|AgainHint %{fee}" );
                    }
                }
            }
            lettering( display, title, p.x + center, p.y + 74, textWidth, yellow );
            paragraph( display, p, body, middle );
            button( actions[0], left, !right.empty() ? 235 : 310, 255, 120 );
            button( actions[1], right, !left.empty() ? 386 : 310, 255, 120 );
            Text hint( note, small );
            hint.draw( p.x + 12, p.y + 329 - hint.height( 397 ) / 2, 397, display );
            display.render( window.totalArea() );
        };
        redraw();
        LocalEvent & le = LocalEvent::Get();
        const auto clicked = [&]( ButtonSprite & b ) {
            if ( b.isHidden() ) return false;
            b.drawOnState( le.isMouseLeftButtonPressedInArea( b.area() ) );
            return le.MouseClickLeft( b.area() );
        };
        const auto rules = []() { showStandardTextMessage( _( "tavern|Seven" ), _( "tavern|Rules" ), Dialog::OK ); };
        const auto play = [&]( bool roll ) {
            table.play( roll, die );
            if ( table.state == State::Won ) {
                int topic;
                do {
                    topic = std::uniform_int_distribution<int>( 0, 3 )( local );
                } while ( topic == lastTopic );
                lastTopic = topic;
                table.news = whisper( kingdom, topic, table.goldBeforeEntry );
            }
        };

        while ( le.HandleEvents() ) {
            if ( clicked( nav[3] ) || Game::HotKeyCloseWindow() ) {
                if ( !table.active() || showStandardTextMessage( _( "tavern|Seven" ), _( "tavern|Leave" ), Dialog::YES | Dialog::NO ) == Dialog::YES ) {
                    break;
                }
                redraw();
                continue;
            }
            bool changed = false;
            for ( int i = 0; i < 3; ++i ) {
                if ( clicked( nav[i] ) ) {
                    view = static_cast<View>( i );
                    changed = true;
                }
            }
            if ( changed ) {
                redraw();
                continue;
            }
            if ( le.isMouseRightButtonPressedInArea( area ) ) {
                if ( view == Dice && table.state == State::Won && le.isMouseRightButtonPressedInArea( panel ) ) {
                    showStandardTextMessage( _( "tavern|StakeTitle" ), _( "tavern|Veil" ), Dialog::ZERO );
                }
                else if ( le.isMouseRightButtonPressedInArea( nav[2].area() ) || view == Dice ) {
                    showStandardTextMessage( _( "tavern|Seven" ), _( "tavern|Rules" ), Dialog::ZERO );
                }
                else {
                    showStandardTextMessage( sign( castle.GetRace() ), _( "tavern|Help" ), Dialog::ZERO );
                }
                redraw();
                continue;
            }
            const bool first = clicked( actions[0] );
            const bool second = clicked( actions[1] );
            if ( view == Counter ) {
                if ( page > 0 && ( first || le.isKeyPressed( Key::KEY_LEFT ) || le.isMouseWheelUpInArea( panel ) ) ) {
                    --page;
                    changed = true;
                }
                else if ( page + 1 < rumors.size() && ( second || le.isKeyPressed( Key::KEY_RIGHT ) || le.isMouseWheelDownInArea( panel ) ) ) {
                    ++page;
                    changed = true;
                }
            }
            else if ( first || second ) {
                if ( view == Hearth ) {
                    choice = choice ? 0 : ( first ? 1 : 2 );
                }
                else if ( second && table.state != State::Playing ) {
                    rules();
                }
                else if ( table.active() ) {
                    play( first );
                }
                else if ( !enemies( kingdom ) || kingdom.GetFunds().gold < fee ) {
                    showStandardTextMessage( _( "tavern|StakeTitle" ), enemies( kingdom ) ? price( "tavern|NoGold %{fee}" ) : _( "tavern|NoEnemy" ), Dialog::OK );
                }
                else if ( showStandardTextMessage( _( "tavern|StakeTitle" ), price( "tavern|Confirm %{fee}" ), Dialog::YES | Dialog::NO ) == Dialog::YES
                          && table.enter( kingdom ) ) {
                    play( true );
                }
                changed = true;
            }
            if ( changed ) {
                redraw();
            }
            else if ( scene.update( display, picture ) ) {
                ++tick;
                lights();
                display.render( { p.x, p.y, width, 166 } );
            }
        }
    }
}

void Castle::OpenTavern() const
{
    if ( fheroes2::getCurrentLanguage() == fheroes2::SupportedLanguage::Russian ) {
        Tavern::visit( *this );
        return;
    }

    std::string body( _( "A generous tip for the barkeep yields the following rumor:" ) );
    body += "\n\n";
    body += world.getCurrentRumor();

    const fheroes2::AnimationDialogElement imageUI( ICN::TAVWIN, { 0, 1 }, 0, Game::getAnimationDelayValue( Game::CASTLE_TAVERN_DELAY ) );
    const fheroes2::TextDialogElement textBodyUI( std::make_shared<fheroes2::Text>( std::move( body ), fheroes2::FontType::normalWhite() ) );

    fheroes2::showMessage( fheroes2::Text( GetStringBuilding( BUILD_TAVERN ), fheroes2::FontType::normalYellow() ), fheroes2::Text( "", {} ), Dialog::OK,
                           { &imageUI, &textBodyUI } );
}

#include "workshop_tavern.h"
