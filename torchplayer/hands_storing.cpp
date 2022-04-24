#include "game_info.hpp"
#include "range.hpp"
#include "tensorize.hpp"

#include "hands_storing.hpp"

using namespace torch;
using namespace torch::indexing;

void HandsStoring::on_auctions_done(Contract)
{
	/// a Tensor[NB_ROUNDS][NB_CARDS × NB_CARDSETS]
	m_hand_batch = torch::empty({NB_ROUNDS, NB_CARDS * NB_CARDSETS});
	m_turn_id = 0;
}

Card HandsStoring::play_turn(GameRound const& state, std::array<int, 4> hands_size, CardSet playable)
{
	for (auto round: views::iota(0, NB_ROUNDS)) {
		add_to_tensor(m_hand_batch.index({m_turn_id, Slice()}), state.contract().trump, state.hands()[0]);
	}
	m_turn_id++;
	return RandomPlayer::play_turn(state.hands()[state.player().id()], hands_size, state.trick(), playable);
}
