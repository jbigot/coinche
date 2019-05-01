extends Area2D

enum Suits { SPADES, HEARTS, CLUBS, DIAMONDS }

export(int, 7, 14) var value = 7 setget set_value
export(Suits) var suit = Suits.SPADES setget set_suit
export(bool) var face_visible = true setget set_face_visible
const NORMAL_VALUE = {7: 0, 8: 0, 9: 0, 10: 10, 11: 2, 12: 3, 13: 4, 14: 11}

var face_texture = load("res://Card/cards.png")
var back_texture = load("res://Card/back.png")

func _ready():
	set_process_input(false)
	set_process_unhandled_input(false)
	update_texture()

func set_value(val):
	if val > 14 or val < 7: return
	value = val
	update_texture()

func set_suit(val):
	suit = val
	update_texture()

func set_face_visible(val):
	face_visible = val
	update_texture()

func card_value(card):
	var v1 = card.value
	if v1==14:
		v1 = 15
	if v1==10:
		v1=14
	return v1

func update_texture():
	if not face_visible:
		$Sprite.texture = back_texture
		$Sprite.region_rect.position.x = 0
		$Sprite.region_rect.position.y = 0
		return
	$Sprite.texture = face_texture
	$Sprite.region_rect.position.x = 384*(14-value)
	$Sprite.region_rect.position.y = 512*suit
