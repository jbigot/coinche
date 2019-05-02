extends Node2D

class_name Game

enum Player { SOUTH, EAST, NORTH, WEST }

const CardScene = preload("res://Card.tscn")

var played_cards = []

var winning_player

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
	deal(cards, Player.WEST)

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

func get_card_holder(player):
	match player:
		Player.NORTH:
			return $NorthCard
		Player.WEST:
			return $WestCard
		Player.SOUTH:
			return $SouthCard
		Player.EAST:
			return $EastCard

func winner_selection():
	var winning_card = played_cards[0]
	winning_player = (GameRound.starting_player)%4
	for k in range(1, 4):
		if GameRound.card_less(winning_card,played_cards[k]) and (played_cards[k].suit == GameRound.trump or played_cards[k].suit == winning_card.suit):
			winning_card = played_cards[k];
			winning_player = (GameRound.starting_player+k)%4
	$Timer.start()
	
func collect_ply():
	for player in range(4):
		var card = get_card_holder(player).get_children()[0]
		get_card_holder(player).remove_child(card)
	
	get_deck(winning_player).current_turn = true
	played_cards.clear()
	

func deal(cards, dealer):
	for player in range(4):
		var deck = get_deck((dealer+1+player)%4)
		for id in range(3):
			deck.add_card(cards[id+3*player])
	for player in range(4):
		var deck = get_deck((dealer+1+player)%4)
		for id in range(2):
			deck.add_card(cards[12+id+2*player])
	for player in range(4):
		var deck = get_deck((dealer+1+player)%4)
		for id in range(3):
			deck.add_card(cards[20+id+3*player])
	for player in range(4):
		get_deck(player).current_turn = (player == (dealer+1)%4)

func card_played(card: Card, player):
	get_card_holder(player).add_child(card)
	played_cards.append(card)
	card.position.x=0
	card.position.y=0
	card.rotation_degrees = 0
	card.z_index = played_cards.size()
	if played_cards.size() == 4:
		get_deck(player).current_turn = false
		winner_selection()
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
