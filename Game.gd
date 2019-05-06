extends Node2D

class_name Game

enum Player { SOUTH, EAST, NORTH, WEST }

const CardScene = preload("res://Card.tscn")

var played_cards = []

var rounds

var points = []

func _ready():
	randomize()
	points = [0,0]
	rounds = 0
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

func winner_detection():
	var winning_card = played_cards[0]
	var current_winner = GameRound.starting_player
	for k in range(1, played_cards.size()):
		if GameRound.card_less(winning_card,played_cards[k]) and (played_cards[k].suit == GameRound.trump or played_cards[k].suit == winning_card.suit):
			winning_card = played_cards[k];
			current_winner = (GameRound.starting_player+k)%4
	return current_winner

func winner_selection():
	$Timer.start()
	
func collect_ply():
	rounds += 1
	for player in range(4):
		var card = get_card_holder(player).get_children()[0]
		get_card_holder(player).remove_child(card)
	GameRound.starting_player = winner_detection()
	get_deck(GameRound.starting_player).current_turn = true
	for card in played_cards:
		points[GameRound.starting_player%2] += GameRound.card_points(card)
	played_cards.clear()
	$Points.text = "N-S: "+str(points[0])+"\nE-W: "+str(points[1])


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

func get_highest_card():
	var highest_card = played_cards[0]
	for current_card in played_cards:
		if GameRound.card_less(highest_card, current_card):
			highest_card = current_card
	return highest_card

func can_play(card, player):
	# are we playing first?
	if played_cards.empty() :
		return true
	# we're not playing first
	# did we follow suit?
	if card.suit == played_cards[0].suit:
		# are we playing a normal suit?
		if card.suit != GameRound.trump:
			return true
		# we're playing trump, do we play higher trump?
		if GameRound.card_less(get_highest_card(), card):
			return true
		# we're not playing a higher trump, do we have one
		if get_deck(player).has_higher_trump(get_highest_card()):
			return false
		# we don't have a higher trump
		return true
	# we're not following suit, do we have it?
	if get_deck(player).has_suit(played_cards[0].suit):
		return false
	# we don't have suit to follow, are we playing normal suit?
	if card.suit != GameRound.trump:
		# do we have trump?
		if get_deck(player).has_suit(GameRound.trump):
			if winner_detection()%2 == player%2:
				return true
			return false
		# we don't have trump
		return true
	# we're playing trump
	if GameRound.card_less(get_highest_card(), card):
		return true
	if get_deck(player).has_higher_trump(get_highest_card()):
		return false
	return true

func card_clicked(card: Card, player):
	if can_play(card, player):
		get_deck(player).remove_card(card)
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

func _on_EastDeck_card_clicked(card: Card):
	card_clicked(card, Player.EAST)

func _on_NorthDeck_card_clicked(card: Card):
	card_clicked(card, Player.NORTH)

func _on_WestDeck_card_clicked(card: Card):
	card_clicked(card, Player.WEST)

func _on_SouthDeck_card_clicked(card: Card):
	card_clicked(card, Player.SOUTH)