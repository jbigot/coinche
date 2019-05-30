#include "local_game.h"

#include "game_view.h"
#include "local_game.h"

using namespace godot;
using namespace std;

class GodotPlayer
{

};

void GameView::_register_methods()
{
	register_method( "_process", &GameView::_process );
	register_method( "connect", &GameView::join );
	register_method( "bid", &GameView::bid );
	register_method( "play", &GameView::play );
	register_signal<GameView>( "game_started" );
	register_signal<GameView>( "auctions_started", "starting_player", GODOT_VARIANT_TYPE_INT,  "cards", GODOT_VARIANT_TYPE_ARRAY );
	register_signal<GameView>( "bid_done", "player", GODOT_VARIANT_TYPE_INT, "value", GODOT_VARIANT_TYPE_INT, "suit", GODOT_VARIANT_TYPE_INT );
	register_signal<GameView>( "auctions_done", "winning_player", GODOT_VARIANT_TYPE_INT, "value", GODOT_VARIANT_TYPE_INT, "suit", GODOT_VARIANT_TYPE_INT );
	register_signal<GameView>( "trick_started", "cards", GODOT_VARIANT_TYPE_ARRAY,  "starting_player", GODOT_VARIANT_TYPE_ARRAY );
	register_signal<GameView>( "turn_played", "player", GODOT_VARIANT_TYPE_INT,  "trick", GODOT_VARIANT_TYPE_ARRAY );
	register_signal<GameView>( "trick_played", "trick", GODOT_VARIANT_TYPE_ARRAY, "winning_player", GODOT_VARIANT_TYPE_ARRAY, "round_score", GODOT_VARIANT_TYPE_ARRAY );
	register_signal<GameView>( "round_played", "tricks", GODOT_VARIANT_TYPE_ARRAY, "round_score", GODOT_VARIANT_TYPE_ARRAY, "winning_team", GODOT_VARIANT_TYPE_INT, "game_score", GODOT_VARIANT_TYPE_ARRAY );
	register_signal<GameView>( "game_played ", "game_score", GODOT_VARIANT_TYPE_ARRAY );
}

void GameView::_init()
{
}

void GameView::_process( float )
{
}

void GameView::join( LocalGame* )
{
}

void GameView::bid( int, int )
{
}

void GameView::play( int, int )
{
}
