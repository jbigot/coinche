#include "game_info.hpp"
#include "playnn.hpp"

#include "hands_storing.hpp"

void HandsStoring::on_auctions_done(Contract)
{
	hands_batch = torch::empty({32, PlayerId::ALL.size(), PlayNNImpl::NB_INPUT_FEATURE});
}


Card HandsStoring::play_turn(CardSet my_hand, std::array<int, 4> hands_size, CardList trick, CardSet playable)
{
}

void HandsStoring::on_turn_played(CardSet hand, std::array<int, 4>, CardList trick)
{
	hands_batch.index_put_({turn_id, Slice(), Slice()},
			PlayNNImpl::tensorize(m_info.hand, m_info.played, m_info.won, m_info.contract, m_info.starter)[0]);
}
