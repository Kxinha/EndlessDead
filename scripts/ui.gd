## Small UI kit: dark horror theme, built in code.
class_name UI
extends RefCounted

static var theme: Theme
static var title_font: Font
static var body_font: Font

static func make_theme() -> Theme:
	if theme:
		return theme
	title_font = load("res://assets/fonts/SpecialElite.ttf")
	var fv := FontVariation.new()
	fv.base_font = load("res://assets/fonts/Oswald.ttf")
	fv.variation_opentype = {"wght": 450}
	body_font = fv
	theme = Theme.new()
	theme.default_font = body_font
	theme.default_font_size = 22
	var flat := func(bg: Color, border: Color, bw: int = 1) -> StyleBoxFlat:
		var sb := StyleBoxFlat.new()
		sb.bg_color = bg
		sb.border_color = border
		sb.set_border_width_all(bw)
		sb.set_corner_radius_all(2)
		sb.content_margin_left = 16; sb.content_margin_right = 16
		sb.content_margin_top = 8; sb.content_margin_bottom = 8
		return sb
	theme.set_stylebox("normal", "Button", flat.call(Color(0.06, 0.06, 0.06, 0.82), Color(0.35, 0.08, 0.06)))
	theme.set_stylebox("hover", "Button", flat.call(Color(0.32, 0.04, 0.03, 0.9), Color(0.85, 0.2, 0.12)))
	theme.set_stylebox("pressed", "Button", flat.call(Color(0.5, 0.05, 0.03, 0.95), Color(1, 0.3, 0.2)))
	theme.set_stylebox("focus", "Button", flat.call(Color(0, 0, 0, 0), Color(0.9, 0.3, 0.2), 2))
	theme.set_stylebox("disabled", "Button", flat.call(Color(0.05, 0.05, 0.05, 0.6), Color(0.2, 0.2, 0.2)))
	theme.set_color("font_color", "Button", Color(0.9, 0.86, 0.8))
	theme.set_color("font_hover_color", "Button", Color(1, 0.95, 0.9))
	theme.set_color("font_disabled_color", "Button", Color(0.45, 0.45, 0.45))
	theme.set_stylebox("panel", "PanelContainer", flat.call(Color(0.03, 0.03, 0.03, 0.88), Color(0.3, 0.07, 0.05)))
	theme.set_stylebox("normal", "LineEdit", flat.call(Color(0.1, 0.1, 0.1, 0.95), Color(0.4, 0.4, 0.4)))
	theme.set_stylebox("focus", "LineEdit", flat.call(Color(0.12, 0.1, 0.1, 0.95), Color(0.85, 0.25, 0.15)))
	theme.set_color("font_color", "Label", Color(0.85, 0.82, 0.76))
	theme.set_stylebox("normal", "OptionButton", flat.call(Color(0.08, 0.08, 0.08, 0.9), Color(0.35, 0.1, 0.08)))
	theme.set_stylebox("hover", "OptionButton", flat.call(Color(0.25, 0.05, 0.04, 0.9), Color(0.8, 0.2, 0.1)))
	theme.set_stylebox("slider", "HSlider", flat.call(Color(0.15, 0.15, 0.15), Color(0.3, 0.3, 0.3)))
	theme.set_stylebox("grabber_area", "HSlider", flat.call(Color(0.6, 0.1, 0.06), Color(0.6, 0.1, 0.06)))
	theme.set_stylebox("grabber_area_highlight", "HSlider", flat.call(Color(0.85, 0.15, 0.08), Color(0.85, 0.15, 0.08)))
	theme.set_stylebox("panel", "TabContainer", flat.call(Color(0.03, 0.03, 0.03, 0.9), Color(0.3, 0.07, 0.05)))
	theme.set_stylebox("tab_selected", "TabContainer", flat.call(Color(0.35, 0.05, 0.03, 0.95), Color(0.85, 0.2, 0.12)))
	theme.set_stylebox("tab_unselected", "TabContainer", flat.call(Color(0.06, 0.06, 0.06, 0.9), Color(0.25, 0.08, 0.06)))
	theme.set_stylebox("tab_hovered", "TabContainer", flat.call(Color(0.2, 0.05, 0.04, 0.95), Color(0.6, 0.15, 0.1)))
	theme.set_color("font_selected_color", "TabContainer", Color(1, 0.95, 0.9))
	theme.set_color("font_unselected_color", "TabContainer", Color(0.75, 0.72, 0.68))
	theme.set_font_size("font_size", "TabContainer", 22)
	theme.set_color("font_color", "CheckBox", Color(0.88, 0.85, 0.8))
	return theme

static func label(t: String, size: int = 22, col: Color = Color(0.85, 0.82, 0.76), font: Font = null) -> Label:
	var l := Label.new()
	l.text = t
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", col)
	if font:
		l.add_theme_font_override("font", font)
	return l

static func button(t: String, cb: Callable, w: float = 320) -> Button:
	var b := Button.new()
	b.text = t
	b.custom_minimum_size = Vector2(w, 52)
	b.add_theme_font_size_override("font_size", 24)
	b.pressed.connect(cb)
	return b

static func body() -> Font:
	make_theme()
	return body_font

static func title() -> Font:
	make_theme()
	return title_font
