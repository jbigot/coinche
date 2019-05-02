extends Node

const CardScene = preload("res://Card.tscn")

const NORMAL_CARD_POINTS = {7: 0, 8: 0, 9: 0, 10: 10, 11: 2, 12: 3, 13: 4, 14: 11}

const TRUMP_CARD_POINTS = {7: 0, 8: 0, 9: 14, 10: 10, 11: 20, 12: 3, 13: 4, 14: 11}

var trump = Card.Suits.HEARTS

var starting_player = Game.Player.SOUTH

func card_points(card: Card):
	if card.suit == trump:
		return TRUMP_CARD_POINTS[card.value]
	else:
		return NORMAL_CARD_POINTS[card.value]

func card_less(c1, c2):
	if( c1.suit == trump and c2.suit != trump):
		return false
	if( c1.suit != trump and c2.suit == trump):
		return true
				
	if ( c1.suit<c2.suit ):
		return true
	if ( c1.suit>c2.suit ):
		return false
	var v1 = card_points(c1)
	var v2 = card_points(c2)
	if ( v1<v2 ):
		return true
	if ( v1>v2 ):
		return false
	return c1.value < c2.value