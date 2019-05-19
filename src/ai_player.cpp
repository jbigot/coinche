#include "ai_player.h"

#include "range.h"

AiPlayer::AiPlayer(PlayerId id):
		m_id(id)
{
}

void AiPlayer::on_round_started(const RoundInfo& round)
{
	for ( auto&& played: m_played ) {
		played.clear();
	}
	static constexpr CardSet ALL_CARDS(true);
	for ( auto&& c: ALL_CARDS ) {
		for ( auto&& p: view::iota(0, 4) ) {
			if ( round.hands[m_id].contains(c) ) {
				m_hands_proba[p][c.id()] = (p==m_id?1:0);
			} else {
				m_hands_proba[p][c.id()] = (p==m_id?0:1./3);
			}
		}
	}
}


void AiPlayer::on_turn_ended(const TurnInfo& turn)
{
	m_played[turn.player].insert(turn.played);
	for ( auto&& p: m_hands_proba ) {
		p[turn.played.id()] = 0;
	}
}


Card AiPlayer::play(const TurnInfo& turn)
{
	return turn.playable[uniform_int_distribution<int>(0, turn.playable.size())(m_rand)];
	
}
