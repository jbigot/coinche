extends Node2D

var cards = []

export(bool) var is_human = true
export(bool) var current_turn = false
export(float) var spread = 100

signal card_played(card)

func _on_Card_input_event(viewport, event, shape_idx, card):
	if is_human and current_turn and event is InputEventMouseButton:
		if event.pressed and event.button_index == 1:
			remove_card(card)

func add_card(card):
	add_child(card)
	card.connect("input_event", self, "_on_Card_input_event", [card])
	cards.append(card)
	update_cards()

func remove_card(card):
	remove_child(card)
	card.disconnect("input_event", self, "_on_Card_input_event")
	emit_signal("card_played", card)
	cards.erase(card)
	update_cards()

func compare_cards(c1, c2):
	if ( c1.suit<c2.suit ):
		return true
	if ( c1.suit>c2.suit ):
		return false
	var v1 = c1.NORMAL_VALUE[c1.value]
	var v2 = c2.NORMAL_VALUE[c2.value]
	if ( v1<v2 ):
		return true
	if ( v1>v2 ):
		return false
	return c1.value < c2.value

func update_cards():
	cards.sort_custom(self, "compare_cards")
	cards.invert()
	var pos = spread/2*(1-cards.size())
	var z_pos = 0
	for card in cards:
		card.face_visible = is_human
		card.position.x = pos
		card.position.y = 0
		card.z_index = z_pos
		z_pos += 1
		pos += spread
