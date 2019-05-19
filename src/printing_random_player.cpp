#include <iostream>

#include "game_info.h"
#include "printing_random_player.h"
#include "range.h"

using namespace std;
using namespace std::chrono;

PrintingRandomPlayer::PrintingRandomPlayer(PlayerId id):
		RandomPlayer(id),
		m_round_played(0),
		m_start(high_resolution_clock::now())
{}

void PrintingRandomPlayer::on_game_started(const GameInfo& game)
{
	m_game = &game;
}

void PrintingRandomPlayer::on_round_started(const RoundInfo& round)
{
	if ( (++m_round_played) % PRINT_PERIOD ) return;
	m_round = &round;
	cout << "Game:  "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<m_game->score[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<m_game->score[1]<<endl;
	cout << endl;
	cout << "   ==== "<<endl;
	cout << endl;
}

void PrintingRandomPlayer::on_bidding_ended()
{
	if ( m_round_played % PRINT_PERIOD ) return;
	cout << NAMES[m_round->taker]<<" bids "<<m_round->bid<<" "<<m_round->trump.to_string()<<endl;
	cout << endl;
}

void PrintingRandomPlayer::on_trick_ended(const TrickInfo& trick)
{
	if ( m_round_played % PRINT_PERIOD ) return;
	for ( unsigned ii: view::iota(0,4) ) {
		int pp = (ii+trick.starter)%4;
		cout << NAMES[pp];
		if ( trick.winner == pp ) cout << "*";
		else cout << " ";
		cout << ": "<<trick.cards[ii].to_string()<<"  ";
	}
	cout << endl;
}

void PrintingRandomPlayer::on_round_ended(const RoundInfo& round)
{
	if ( m_round_played % PRINT_PERIOD ) return;
	cout << "Round: "<<NAMES[0]<<"/"<<NAMES[2]<<(round.winner==0?"*":" ")<<": "<<round.score[0]<<", ";
	cout <<            NAMES[1]<<"/"<<NAMES[3]<<(round.winner==1?"*":" ")<<": "<<round.score[1]<<endl;
	cout << endl;
}

void PrintingRandomPlayer::on_game_ended(const GameInfo&)
{
	cout << "Game:  "<<NAMES[0]<<"/"<<NAMES[2]<<": "<<m_game->score[0]<<", "<<NAMES[1]<<"/"<<NAMES[3]<<": "<<m_game->score[1]<<endl;
	cout << endl;
	cout << endl;
	cout << "   ========="<<endl;
	cout << endl;
	cout << "Freq:  "<<(m_round_played/duration_cast<duration<double,ratio<1>>>(high_resolution_clock::now()-m_start).count())<<" games/s"<< endl;
	cout << endl;
	cout << endl;
}

