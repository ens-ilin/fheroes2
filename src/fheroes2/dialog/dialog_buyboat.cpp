/***************************************************************************
 *   fheroes2: https://github.com/ihhub/fheroes2                           *
 *   Copyright (C) 2019 - 2024                                             *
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

#include "agg_image.h"
#include "castle.h"
#include "cursor.h"
#include "dialog.h"
#include "game_hotkeys.h"
#include "icn.h"
#include "image.h"
#include "kingdom.h"
#include "localevent.h"
#include "math_base.h"
#include "payment.h"
#include "resource.h"
#include "screen.h"
#include "settings.h"
#include "tools.h"
#include "translations.h"
#include "ui_button.h"
#include "ui_dialog.h"
#include "ui_language.h"
#include "ui_text.h"

std::string Dialog::getBoatOrderIssue( const Castle & castle )
{
    if ( !castle.isBuild( BUILD_SHIPYARD ) ) {
        return _( "shipyard|No yard" );
    }
    if ( castle.HasBoatNearby() ) {
        return _( "shipyard|Occupied" );
    }
    if ( castle.getTileIndexToPlaceBoat() < 0 ) {
        return _( "shipyard|No space" );
    }

    const Funds cost = PaymentConditions::BuyBoat();
    const Funds & stock = castle.GetKingdom().GetFunds();
    const int32_t wood = cost.wood - stock.wood;
    const int32_t gold = cost.gold - stock.gold;
    if ( wood <= 0 && gold <= 0 ) {
        return {};
    }
    std::string reason = wood > 0 && gold > 0 ? _( "shipyard|Need both %{wood} %{gold}" )
                                             : ( wood > 0 ? _( "shipyard|Need wood %{wood}" ) : _( "shipyard|Need gold %{gold}" ) );
    if ( wood > 0 ) {
        StringReplace( reason, "%{wood}", wood );
    }
    if ( gold > 0 ) {
        StringReplace( reason, "%{gold}", gold );
    }
    return reason;
}

int Dialog::BuyBoat( const Castle & castle )
{
    fheroes2::Display & display = fheroes2::Display::instance();

    const bool isEvilInterface = Settings::Get().isEvilInterfaceEnabled();
    const bool russian = fheroes2::getCurrentLanguage() == fheroes2::SupportedLanguage::Russian;
    const bool enable = castle.AllowBuyBoat( true );
    const std::string issue = russian && !enable ? getBoatOrderIssue( castle ) : std::string{};

    // setup cursor
    const CursorRestorer cursorRestorer( true, Cursor::POINTER );

    Resource::BoxSprite rbs( PaymentConditions::BuyBoat(), BOXAREA_WIDTH );

    const fheroes2::Sprite & sprite = fheroes2::AGG::GetICN( ICN::BOATWIND, 0 );
    fheroes2::Text text{ issue.empty() ? _( "Build a new ship:" ) : _( "Shipyard" ),
                         russian ? fheroes2::FontType::normalYellow() : fheroes2::FontType::normalWhite() };
    const int spacer = 10;
    const fheroes2::Text explanation( issue, fheroes2::FontType::normalWhite() );
    const int extra = issue.empty() ? 0 : explanation.height( BOXAREA_WIDTH ) + spacer;

    Dialog::FrameBox box( text.height() + spacer + sprite.height() + spacer + text.height() + spacer + rbs.GetArea().height - 20 + extra, true );

    const fheroes2::Rect & box_rt = box.GetArea();
    fheroes2::Point dst_pt( box_rt.x + ( box_rt.width - text.width() ) / 2, box_rt.y );
    text.draw( dst_pt.x, dst_pt.y + 2, display );

    dst_pt.x = box_rt.x + ( box_rt.width - sprite.width() ) / 2;
    dst_pt.y = box_rt.y + text.height() + spacer;
    fheroes2::Blit( sprite, display, dst_pt.x, dst_pt.y );

    text.set( _( "Resource cost:" ), fheroes2::FontType::normalWhite() );
    dst_pt.x = box_rt.x + ( box_rt.width - text.width() ) / 2;
    dst_pt.y = dst_pt.y + sprite.height() + spacer;
    const int32_t costTop = dst_pt.y;
    text.draw( dst_pt.x, dst_pt.y + 2, display );

    rbs.SetPos( box_rt.x, dst_pt.y + spacer );
    rbs.Redraw();

    // buttons
    const int buttonOkayICN = isEvilInterface ? ICN::UNIFORM_EVIL_OKAY_BUTTON : ICN::UNIFORM_GOOD_OKAY_BUTTON;
    dst_pt.x = box_rt.x;
    dst_pt.y = box_rt.y + box_rt.height - fheroes2::AGG::GetICN( buttonOkayICN, 0 ).height();
    fheroes2::Button buttonOkay( dst_pt.x, dst_pt.y, buttonOkayICN, 0, 1 );
    const fheroes2::Rect costArea( box_rt.x, costTop, box_rt.width, dst_pt.y - extra - costTop );
    if ( !issue.empty() ) {
        explanation.draw( box_rt.x, dst_pt.y - extra, box_rt.width, display );
    }

    const int buttonCancelICN = isEvilInterface ? ICN::UNIFORM_EVIL_CANCEL_BUTTON : ICN::UNIFORM_GOOD_CANCEL_BUTTON;

    dst_pt.x = box_rt.x + box_rt.width - fheroes2::AGG::GetICN( buttonCancelICN, 0 ).width();
    dst_pt.y = box_rt.y + box_rt.height - fheroes2::AGG::GetICN( buttonCancelICN, 0 ).height();
    fheroes2::Button buttonCancel( dst_pt.x, dst_pt.y, buttonCancelICN, 0, 1 );

    if ( !enable ) {
        buttonOkay.press();
        buttonOkay.disable();
    }

    buttonOkay.draw();
    buttonCancel.draw();

    display.render();

    LocalEvent & le = LocalEvent::Get();

    // message loop
    while ( le.HandleEvents() ) {
        if ( buttonOkay.isEnabled() )
            le.isMouseLeftButtonPressedInArea( buttonOkay.area() ) ? buttonOkay.drawOnPress() : buttonOkay.drawOnRelease();
        le.isMouseLeftButtonPressedInArea( buttonCancel.area() ) ? buttonCancel.drawOnPress() : buttonCancel.drawOnRelease();

        if ( buttonOkay.isEnabled() && ( Game::HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_OKAY ) || le.MouseClickLeft( buttonOkay.area() ) ) )
            return Dialog::OK;

        if ( Game::HotKeyPressEvent( Game::HotKeyEvent::DEFAULT_CANCEL ) || le.MouseClickLeft( buttonCancel.area() ) )
            return Dialog::CANCEL;

        if ( russian && le.isMouseRightButtonPressedInArea( box_rt ) ) {
            if ( le.isMouseRightButtonPressedInArea( buttonCancel.area() ) ) {
                fheroes2::showStandardTextMessage( _( "CANCEL" ), _( "shipyard|Back" ), Dialog::ZERO );
            }
            else if ( le.isMouseRightButtonPressedInArea( costArea ) ) {
                fheroes2::showStandardTextMessage( _( "Resource cost:" ), _( "shipyard|Cost help" ), Dialog::ZERO );
            }
            else {
                fheroes2::showStandardTextMessage( _( "shipyard|Order" ), issue.empty() ? _( "shipyard|Build help" ) : issue, Dialog::ZERO );
            }
        }
    }

    return Dialog::ZERO;
}
