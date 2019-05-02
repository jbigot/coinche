extends Node2D

var cards = []

export(bool) var is_human = true
export(bool) var current_turn = false setget set_current_turn
export(float) var spread = 100

signal card_played(card)

func _on_Card_clicked(event, card):
	if is_human and current_turn:
		play_card(card)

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

func play_card(card):
	remove_child(card)
	card.disconnect("clicked", self, "_on_Card_clicked")
	cards.erase(card)
	update_cards()
	emit_signal("card_played", card)

func compare_cards(c1, c2):
	if ( c1.suit<c2.suit ):
		return true
	if ( c1.suit>c2.suit ):
		return false
	var v1 = Card.NORMAL_VALUE[c1.value]
	var v2 = Card.NORMAL_VALUE[c2.value]
	if ( v1<v2 ):
		return true
	if ( v1>v2 ):
		return false
	return c1.value < c2.value

func update_cards():
	cards.sort_custom(self, "compare_cards")
	cards.invert()
	var pos = spread/2*(1-cards.size())
	for card in cards:
		remove_child(card)
		add_child(card)
		card.face_visible = is_human
		card.position.x = pos
		card.position.y = 0
		pos += spread
