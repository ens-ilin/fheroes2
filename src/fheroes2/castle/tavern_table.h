// Local workshop for fheroes2 1.1.1, GPL-2.0-or-later.
#pragma once

#include <algorithm>
#include <cstdint>
#include <string>

#include "color.h"
#include "game.h"
#include "kingdom.h"
#include "players.h"
#include "resource.h"
#include "tools.h"
#include "translations.h"
#include "world.h"

namespace Tavern
{
    constexpr int fee = 500;

    inline std::string price( const char * key )
    {
        std::string result = _( key );
        StringReplace( result, "%{fee}", fee );
        return result;
    }

    inline int enemies( const Kingdom & player )
    {
        const int self = player.GetColor();
        const Player * owner = Players::Get( self );
        return owner ? Game::GetActualKingdomColors() & ~( self | owner->GetFriends() ) : 0;
    }

    // One bit about the entire opposing side. No names, exact figures or map coordinates.
    inline std::string whisper( const Kingdom & player, const int topic, const int goldBeforeEntry )
    {
        const auto value = [topic]( const Kingdom & kingdom ) -> double {
            switch ( topic ) {
            case 0: return kingdom.GetArmiesStrength();
            case 1: return kingdom.GetIncome().gold;
            case 2: return kingdom.GetFunds().gold;
            default: return static_cast<double>( kingdom.GetHeroes().size() );
            }
        };
        const double own = topic == 2 ? goldBeforeEntry : value( player );
        const double threshold = topic == 3 ? own : std::max( 0.0, own ) * 1.25;
        bool ahead = false;
        for ( const int color : Colors( enemies( player ) ) ) {
            if ( value( world.GetKingdom( color ) ) > threshold ) {
                ahead = true;
                break;
            }
        }
        const char * const messages[][2] = { { "tavern|Less0", "tavern|More0" }, { "tavern|Less1", "tavern|More1" },
                                             { "tavern|Less2", "tavern|More2" }, { "tavern|Less3", "tavern|More3" } };
        return _( messages[topic][ahead ? 1 : 0] );
    }

    enum class State { Ready, Playing, Tie, Won, Lost };

    inline State compare( const int player, const int host )
    {
        const int left = player > 7 ? 0 : player;
        const int right = host > 7 ? 0 : host;
        return left == right ? State::Tie : ( left > right ? State::Won : State::Lost );
    }

    struct Table
    {
        State state = State::Ready;
        int player = 0;
        int host = 0;
        int face = 0;
        int goldBeforeEntry = 0;
        std::string news;

        bool active() const
        {
            return state == State::Playing || state == State::Tie;
        }

        bool enter( Kingdom & kingdom )
        {
            const Funds cost( Resource::GOLD, fee );
            if ( active() || !enemies( kingdom ) || !kingdom.AllowPayment( cost ) ) {
                return false;
            }
            goldBeforeEntry = kingdom.GetFunds().gold;
            kingdom.OddFundsResource( cost );
            player = host = face = 0;
            news.clear();
            state = State::Playing;
            return true;
        }

        template <class Die>
        void play( const bool roll, Die & die )
        {
            if ( state == State::Tie && roll ) {
                player = host = face = 0;
                state = State::Playing;
            }
            if ( state != State::Playing || ( !roll && player == 0 ) ) {
                return;
            }
            if ( roll ) {
                face = die();
                player += face;
                if ( player < 7 ) {
                    return;
                }
            }
            // Even after the player busts, the host must roll: a double bust is a free rematch.
            while ( host < 5 ) {
                host += die();
            }
            state = compare( player, host );
        }
    };
}
