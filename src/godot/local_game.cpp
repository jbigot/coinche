#include <random_player.h>

#include "game_view.h"
#include "local_game.h"

using namespace godot;
using namespace std;

namespace
{

unordered_map<string, function<void( DynamicPlayer& )>> player_factories()
{
	unordered_map<string, function<void( DynamicPlayer& )>> result;
	result["random"] = []( DynamicPlayer& p ) {
		p.init<RandomPlayer>();
	};
	return result;
}

}

const unordered_map<string, function<void( DynamicPlayer& )>>
		LocalGame::s_player_factories = player_factories();

LocalGame::LocalGame()
{
}

void LocalGame::_register_methods()
{
	register_method( "start", &LocalGame::start );
	register_method( "get_player_types", &LocalGame::get_player_types );
	register_method( "set_player_type", &LocalGame::set_player_type );
	register_method( "connect", &LocalGame::connect );
}

void LocalGame::_init()
{
	m_game.player( SOUTH ).init<RandomPlayer>();
	m_game.player( EAST ).init<RandomPlayer>();
	m_game.player( NORTH ).init<RandomPlayer>();
	m_game.player( WEST ).init<RandomPlayer>();
}

void LocalGame::start()
{
// 	m_game.playGame();
}

Array LocalGame::get_player_types()
{
	Array result;
	for ( auto&& p: s_player_factories ) {
		result.append( p.first.c_str() );
	}
	return result;
}

void LocalGame::set_player_type( int id, String type )
{
	s_player_factories.at( type.utf8().get_data() )( m_game.player( id ) );
}

void LocalGame::connect( GameView*, int )
{
}
