extends Node2D

const Card = preload("res://Card.tscn")

func _ready():
	randomize()
	var cards = []
	for suit in Card.instance().Suits.values():
		for value in range(7,15):
			var new_card = Card.instance()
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

func _on_EastDeck_card_played(card):
	card.position.x=592
	card.position.y=300
	card.rotation_degrees = 270
	add_child(card)

func _on_NorthDeck_card_played(card):
	card.position.x=512
	card.position.y=220
	card.rotation_degrees = 180
	add_child(card)

func _on_WestDeck_card_played(card):
	card.position.x=432
	card.position.y=300
	card.rotation_degrees = 90
	add_child(card)


func _on_SouthDeck_card_played(card):
	card.position.x=512
	card.position.y=380
	card.rotation_degrees = 0
	add_child(card)
