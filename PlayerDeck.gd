extends Node2D

export(bool) var is_human = true
export(bool) var current_turn = false setget set_current_turn
export(float) var spread = 100

var cards = []

signal card_clicked(card)

func _on_Card_clicked(event, card):
	if is_human and current_turn:
		emit_signal("card_clicked", card)

func set_current_turn(turn: bool):
	current_turn = turn
	if current_turn:
		$Line2D.default_color = Color(0, 1, 0)
	else:
		$Line2D.default_color = Color(1, 0, 0)

func add_card(card):
	add_child(card)
	card.connect("clicked", self, "_on_Card_clicked", [card])
	cards.append(card)
	update_cards()

func remove_card(card):
	remove_child(card)
	card.disconnect("clicked", self, "_on_Card_clicked")
	cards.erase(card)
	update_cards()

func card_handsort_less(c1, c2):
	if ( c1.suit<c2.suit ):
		return true
	if ( c1.suit>c2.suit ):
		return false
	var v1 = GameRound.card_points(c1)
	var v2 = GameRound.card_points(c2)
	if ( v1<v2 ):
		return true
	if ( v1>v2 ):
		return false
	return c1.value < c2.value

func update_cards():
	cards.sort_custom(self, "card_handsort_less")
	cards.invert()
	var pos = spread/2*(1-cards.size())
	for card in cards:
		remove_child(card)
		add_child(card)
		card.face_visible = is_human
		card.position.x = pos
		card.position.y = 0
		pos += spread
		
func has_suit(suit):
	for card in cards:
		if card.suit == suit:
			return true
	return false

func has_higher_trump(card):
	for current_card in cards:
		if GameRound.card_less(card, current_card):
			return true
	return false