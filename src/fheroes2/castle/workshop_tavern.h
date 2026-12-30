// Local workshop for fheroes2 1.1.1, GPL-2.0-or-later.
// Invoked after loading the disposable scenario. Never run against a player's saved game.
#include <fstream>

bool workshopTavernReport( std::ostream & log )
{
    using namespace Tavern;
    Kingdom & player = world.GetKingdom( 1 );
    const Funds initial = player.GetFunds();
    const Funds charge( Resource::GOLD, fee );
    const Funds shortfall( Resource::GOLD, fee - 1 );
    player.OddFundsResource( initial );
    player.AddFundsResource( shortfall );
    Table table;
    if ( enemies( player ) != 2 || table.enter( player ) || !( player.GetFunds() == shortfall ) ) return false;
    player.AddFundsResource( Funds( Resource::GOLD, 1 ) );
    if ( !table.enter( player ) || !( player.GetFunds() == Funds{} ) || table.goldBeforeEntry != fee ) return false;
    player.AddFundsResource( charge );
    if ( table.enter( player ) ) return false;

    // 6 vs 6, 8 vs 9, then 7 vs 5. All three hands cost one entry.
    const int sequence[] = { 6, 6, 4, 4, 3, 6, 1, 6, 5, 2, 6 };
    size_t i = 0;
    auto roll = [&]() { return i < std::size( sequence ) ? sequence[i++] : 5; };
    table.play( true, roll );
    table.play( false, roll );
    if ( table.state != State::Tie || table.enter( player ) ) return false;
    table.play( true, roll );
    table.play( true, roll );
    if ( table.state != State::Tie || table.player != 8 || table.host != 9 ) return false;
    table.play( true, roll );
    table.play( true, roll );
    if ( table.state != State::Won || table.player != 7 || table.host != 5 || !( player.GetFunds() == charge ) ) return false;
    if ( !table.enter( player ) ) return false;
    table.play( true, roll );
    table.play( false, roll );
    if ( table.state != State::Lost || !table.news.empty() || !( player.GetFunds() == Funds{} ) || i != std::size( sequence ) ) return false;
    player.AddFundsResource( initial );
    log << "tavern 499/500, tie, double bust, free rematches, win, loss, re-entry OK" << std::endl;

    for ( int topic = 0; topic < 4; ++topic ) {
        const std::string clue = whisper( player, topic, initial.gold );
        if ( clue.empty() || clue.find_first_of( "0123456789|" ) != std::string::npos ) return false;
    }
    const std::string rumor = world.getCurrentRumor();
    if ( rumor != world.getCurrentRumor() || rumor.find( "%{" ) != std::string::npos ) return false;
    const std::string longStory = std::string( 1200, 'W' ) + "\n\n" + std::string( 200, ' ' ) + rumor + "\n" + rumor;
    std::string joined;
    for ( const auto & page : pages( longStory ) ) {
        if ( fheroes2::Text( page, fheroes2::FontType::normalWhite() ).height( textWidth ) > pageHeight ) return false;
        joined += page;
    }
    if ( joined != longStory ) return false;
    log << "tavern weekly rumor stable, anonymous clues and author text pagination OK" << std::endl;

    std::ofstream report( "../Workshop/tavern.tsv" );
    report << "id\tpart\twidth\theight\ttext\n";
    for ( int id = 0; id < 6; ++id ) {
        for ( const char * part : { "title", "intro", "a", "b", "first", "second" } ) {
            const bool button = part[1] == 0;
            const std::string value = tale( id, part );
            const fheroes2::Text text( value, button ? fheroes2::FontType( fheroes2::FontSize::BUTTON_RELEASED, fheroes2::FontColor::WHITE )
                                                     : fheroes2::FontType::normalWhite() );
            report << id << '\t' << part << '\t' << text.width() << '\t' << text.height( textWidth ) << '\t' << value << '\n';
        }
    }
    for ( int topic = 0; topic < 4; ++topic ) {
        for ( const char * prefix : { "tavern|Less", "tavern|More" } ) {
            const std::string value = _( ( prefix + std::to_string( topic ) ).c_str() );
            const fheroes2::Text text( value, fheroes2::FontType::normalWhite() );
            report << topic << "\tclue\t" << text.width() << '\t' << text.height( textWidth ) << '\t' << value << '\n';
        }
    }
    report.close();
    return report.good();
}
