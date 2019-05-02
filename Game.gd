extends Node2D

class_name Game

enum Player { SOUTH, EAST, NORTH, WEST }

const CardScene = preload("res://Card.tscn")

var n_cards_played = 0


func _ready():
	randomize()
	var cards = []
	for suit in Card.Suits.values():
		for value in range(7,15):
			var new_card = CardScene.instance()
			new_card.suit = suit
			new_card.value = value
			cards.append(new_card)
	
	cards.shuffle()
	for id in range(0,8):
		$SouthDeck.add_card(cards[id])
	for id in range(8,16):
		$EastDeck.add_card(cards[id])
	for id in range(16,24):
		$NorthDeck.add_card(cards[id])
	for id in range(24,32):
		$WestDeck.add_card(cards[id])
	$SouthDeck.current_turn = true

func get_deck(player):
	match player:
		Player.NORTH:
			return $NorthDeck
		Player.WEST:
			return $WestDeck
		Player.SOUTH:
			return $SouthDeck
		Player.EAST:
			return $EastDeck

func get_card(player):
	match player:
		Player.NORTH:
			return $NorthCard
		Player.WEST:
			return $WestCard
		Player.SOUTH:
			return $SouthCard
		Player.EAST:
			return $EastCard

func collect_ply():
	n_cards_played = 0
	for player in range(4):
		get_card(player).remove_child(get_card(player).get_children()[0])

func card_played(card: Card, player):
	get_card(player).add_child(card)
	card.position.x=0
	card.position.y=0
	card.rotation_degrees = 0
	card.z_index = n_cards_played
	n_cards_played += 1
	if n_cards_played == 4:
		collect_ply()
	else:
		get_deck(player).current_turn = false
		get_deck((player+1)% Player.size()).current_turn = true

func _on_EastDeck_card_played(card: Card):
	card_played(card, Player.EAST)

func _on_NorthDeck_card_played(card: Card):
	card_played(card, Player.NORTH)

func _on_WestDeck_card_played(card: Card):
	card_played(card, Player.WEST)

func _on_SouthDeck_card_played(card: Card):
	card_played(card, Player.SOUTH)
