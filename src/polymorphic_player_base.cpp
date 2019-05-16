#include "polymorphic_forwarder_player.h"
#include "polymorphic_player_base.h"

PolymorphicPlayerBase::PolymorphicPlayerBase( PolymorphicForwarderPlayer& w )
{
	w.m_p = this;
}
