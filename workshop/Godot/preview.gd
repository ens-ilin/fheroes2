extends Node2D
# Original schematic of the editable Workshop scenario. No game graphics required.
const CELL = 18
const ORIGIN = Vector2(30, 36)
var board: Dictionary
var grid := AStarGrid2D.new()
var route: Array[Vector2i] = []
var start: Vector2i
var goal: Vector2i
var tip: String = ""
var test := "--verify" in OS.get_cmdline_user_args()

func point(row: Array) -> Vector2i:
	return Vector2i(int(row[0]), int(row[1]))

func center(tile: Vector2i) -> Vector2:
	return ORIGIN + (Vector2(tile) + Vector2(0.5, 0.5)) * CELL

func _ready():
	var path := ProjectSettings.globalize_path("res://../scenario.json").simplify_path()
	var raw = JSON.parse_string(FileAccess.get_file_as_string(path))
	if typeof(raw) != TYPE_DICTIONARY:
		push_error("Нет данных scenario.json")
		get_tree().quit(1)
		return
	board = raw
	var n := int(board["size"])
	grid.region = Rect2i(0,0,n,n)
	grid.diagonal_mode = AStarGrid2D.DIAGONAL_MODE_NEVER
	grid.update()
	for row in board.groves:
		grid.set_point_solid(point(row))
	start = point(board.towns[0]) + Vector2i.DOWN
	goal = point(board.towns[1])
	select(goal)
	if test:
		var valid: bool = n == 36 and board.towns.size() == 2 and route.size() > 1
		valid = valid and route.front() == start and route.back() == goal
		var previous := start
		for tile in route:
			valid = valid and not grid.is_point_solid(tile) and (previous - tile).length_squared() <= 1
			previous = tile
		for row in board.supplies:
			valid = valid and not grid.get_id_path(start, point(row)).is_empty()
		if "--capture" in OS.get_cmdline_user_args():
			for i in range(24):
				await get_tree().process_frame
			await RenderingServer.frame_post_draw
			var screenshot := get_viewport().get_texture().get_image()
			valid = valid and screenshot.save_png("res://preview.png") == OK
			await get_tree().process_frame
		var report := JSON.stringify({"ok":valid, "scenario":board.name, "steps":route.size()-1, "supplies":board.supplies.size(),"groves":board.groves.size(), "version":Engine.get_version_info().string})
		var f := FileAccess.open("res://report.json",FileAccess.WRITE)
		f.store_line(report)
		f.close()
		print(report)
		get_tree().quit(0 if valid else 2)

func select(tile: Vector2i):
	if not grid.region.has_point(tile):
		return
	goal = tile
	route = grid.get_id_path(start,goal)
	tip = "Нет прохода" if route.is_empty() else "Длина пути   %d" % (route.size()-1)
	queue_redraw()

func _unhandled_input(e):
	if e is InputEventMouseButton and e.pressed:
		if e.button_index == MOUSE_BUTTON_LEFT:
			select(Vector2i(((e.position-ORIGIN)/CELL).floor()))
		if e.button_index == MOUSE_BUTTON_RIGHT:
			select(point(board.towns[1]))
	if e.is_action_pressed("ui_cancel"):
		get_tree().quit()

func label_at(y:int, value:String, size_px:int, color:String):
	draw_string(ThemeDB.fallback_font,Vector2(712,y),value,HORIZONTAL_ALIGNMENT_LEFT,280,size_px,Color(color))

func _draw():
	if board.is_empty():
		return
	var pale := "ecedda"
	var muted := "9cbcb3"
	var gold := "f3c474"
	draw_rect(Rect2(ORIGIN-Vector2(4,4), Vector2(656,656)),Color("507267"),false,1)
	for y in range(36):
		for x in range(36):
			var p := center(Vector2i(x,y))
			var c := Color("24483f") if (x+y)%2==0 else Color("284c43")
			draw_rect(Rect2(p-Vector2(9,9),Vector2(18,18)),c)
	for row in board.groves:
		var p := center(point(row))
		draw_colored_polygon(PackedVector2Array([p+Vector2(-8,7),p+Vector2(8,7),p+Vector2(0,-9)]),Color("8ab287"))
	for row in board.supplies:
		draw_circle(center(point(row)),4,Color(gold))
	for i in range(1,route.size()):
		draw_line(center(route[i-1]),center(route[i]),Color("efddae"),3,true)
	for i in range(2):
		var p := center(point(board.towns[i]))
		var c := Color("78d0ff" if i==0 else "ff9477")
		draw_rect(Rect2(p-Vector2(10,9),Vector2(20,18)),c)
		for a in [-1,0,1]:
			draw_rect(Rect2(p+Vector2(a*8-2,-14),Vector2(4,6)),c)
	draw_circle(center(start),6,Color("d9f4ff"))
	draw_arc(center(goal),13,0,TAU,32,Color(gold),2,true)
	label_at(62,"МАСТЕРСКАЯ    /    GODOT",14,gold)
	label_at(110,board.name,24,pale)
	label_at(146,"Схема маршрута   ·   36 × 36",16,muted)
	label_at(218,"01    "+board.towns[0][3],20,"78d0ff")
	label_at(255,"02    "+board.towns[1][3],20,"ff9477")
	label_at(318,tip,21,gold)
	label_at(356,"Один шаг на клетку",16,muted)
	label_at(408,"Рощи закрывают проход.",16,pale)
	label_at(436,"Золотые точки — припасы.",16,pale)
	label_at(496,"Обоз на %d-й день" % int(board.day),17,pale)
	label_at(524,"+ %d золота" % int(board.gold),18,gold)
	label_at(606,"ЛКМ    Выбрать цель",16,muted)
	label_at(635,"ПКМ    Путь к крепости",16,muted)
	label_at(664,"Esc       Закрыть",16,muted)
