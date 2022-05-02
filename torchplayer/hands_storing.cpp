#include "game.cpp.hpp"
#include "game_info.hpp"
#include "game_round.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "hands_storing.hpp"

namespace t = torch;
namespace ti = torch::indexing;

void HandsStoring::on_auctions_done(Contract)
{
	m_trick_id = 0;
	m_round_hands = m_hand_batches.index({m_round_id});
	m_round_expectations = m_expectation_batches.index({m_round_id});
}

Card HandsStoring::play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable)
{
	add_to_tensor(m_round_hands[m_trick_id], state);
	++m_trick_id;
	return RandomPlayer::play_turn(state.hands()[state.player().id()], hands_size, state.trick(), playable);
}

void HandsStoring::on_round_played(std::array<CardList, 2>, std::array<int, 2> round_score, Team, std::array<int, 2>)
{
	for (auto const tt: views::iota(0u, Team::ALL.size())) {
		m_round_expectations.index_put_({ti::Slice(), static_cast<int>(tt)}, round_score[(m_id.team() + tt).id()]);
	}
	++m_round_id;
}

template class Game<HandsStoring>;
