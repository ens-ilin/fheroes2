// Local workshop for fheroes2 1.1.1, GPL-2.0-or-later.
// Included by dialog_thievesguild.cpp so the disposable scenario exercises the same drawing and sorting routines.
#include "ai_personality.h"
#include "image_tool.h"
#include <fstream>

bool workshopRankingsReport( std::ostream & log )
{
    const Colors players( Game::GetActualKingdomColors() );
    if ( players.size() != 2 || !isRussianReport() ) {
        return false;
    }

    std::ofstream report( "../Workshop/rankings.tsv" );
    report << "guilds\tsection\tlabel\twidth\thelp\trows\n";
    for ( const RankingRow & row : rankingRows ) {
        const fheroes2::Text label( _( row.label ), fheroes2::FontType::normalWhite() );
        const fheroes2::Text help( rankingHelp( row, 1 ), fheroes2::FontType::normalWhite() );
        report << row.minimum << '\t' << ( row.value ? "rank" : "player" ) << '\t' << _( row.label ) << '\t' << label.width() << '\t'
               << _( row.help ) << '\t' << help.rows( BOXAREA_WIDTH ) << '\n';
    }
    report.close();

    const size_t expected[] = { 4, 7, 10, 13, 14, 14 };
    for ( size_t i = 0; i < std::size( expected ); ++i ) {
        const uint32_t guilds = i == 5 ? 0xFF : static_cast<uint32_t>( i + 1 );
        size_t visible = 0;
        for ( const RankingRow & row : rankingRows ) {
            if ( row.visible( guilds ) ) {
                ++visible;
            }
        }
        if ( visible != expected[i] ) {
            return false;
        }
        fheroes2::Image page( 640, 461 );
        page.fill( 36 );
        drawRankingTable( players, guilds, { 0, 0 }, false, page );
        if ( !fheroes2::Save( page, "../Workshop/ranking-" + std::to_string( i + 1 ) + ".bmp" ) ) {
            return false;
        }
        log << "rankings " << guilds << " guilds, visible " << visible << std::endl;
    }

    const Colors six( Color::ALL );
    std::vector<ValueColors> groups;
    getInfo( groups, six, []( int color ) { return color == Color::BLUE || color == Color::RED ? 9 : color == Color::GREEN ? 6 : 1; } );
    if ( groups.size() != 3 || groups[0].second != ( Color::BLUE | Color::RED ) || groups[1].second != Color::GREEN
         || groups[2].second != ( Color::YELLOW | Color::ORANGE | Color::PURPLE ) ) {
        return false;
    }
    fheroes2::Image sample( 640, 310 );
    sample.fill( 36 );
    drawRankingHeadings( six, { 0, 0 }, sample );
    drawFlags( groups, { firstColumn, 31 }, columnWidth, six.size(), sample );
    getInfo( groups, six, []( int ) { return 0; } );
    if ( groups.size() != 1 || groups.front().second != Color::ALL ) {
        return false;
    }
    drawFlags( groups, { firstColumn, 55 }, columnWidth, six.size(), sample );
    getInfo( groups, six, []( int color ) { return color; } );
    if ( groups.size() != 6 || groups.front().second != Color::PURPLE || groups.back().second != Color::BLUE ) {
        return false;
    }
    drawFlags( groups, { firstColumn, 79 }, columnWidth, six.size(), sample );
    for ( const int color : six ) {
        const fheroes2::Text name( Color::String( color ), fheroes2::FontType::smallWhite() );
        log << "color " << color << " width " << name.width() << std::endl;
    }
    const auto font = fheroes2::FontType::smallWhite();
    int32_t widest = 0;
    for ( int value = 0; value <= 255; ++value ) {
        widest = std::max( widest, fheroes2::Text( std::to_string( value ), font ).width() );
    }
    for ( const char * label : { "Att.", "Def.", "Power", "Knowl" } ) {
        const int32_t width = fheroes2::Text( _( label ), font ).width() + widest;
        log << "skill label plus widest value " << width << std::endl;
        if ( width > 60 ) {
            return false;
        }
    }
    int32_t x = firstColumn;
    for ( const AI::Personality type : { AI::Personality::WARRIOR, AI::Personality::BUILDER, AI::Personality::EXPLORER } ) {
        const fheroes2::Text style( AI::getPersonalityString( type ), fheroes2::FontType::smallWhite() );
        style.draw( x - style.width() / 2, 110, sample );
        log << "style width " << style.width() << std::endl;
        if ( style.width() >= columnWidth ) {
            return false;
        }
        x += columnWidth;
    }
    log << "six players, equal and mixed ranks ok" << std::endl;
    return report.good() && fheroes2::Save( sample, "../Workshop/ranking-six.bmp" );
}
