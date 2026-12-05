extends Node
# إعلانات Start.io (إضافة أندرويد StartioPlugin). خارج أندرويد/بدون الإضافة: كل الدوال بلا أثر.
const APP_ID := "211166213"
const MIN_GAP := 60.0
var _p = null
var _deaths := 0
var _last := -999.0
signal rewarded_done

func _ready() -> void:
	if OS.get_name() != "Android" or not Engine.has_singleton("StartioPlugin"): return
	_p = Engine.get_singleton("StartioPlugin")
	_p.connect("rewarded_completed", func(): rewarded_done.emit())
	_p.init(APP_ID)

func enabled() -> bool: return _p != null

func _show_inter() -> void:
	if _p == null: return
	var now := Time.get_ticks_msec() / 1000.0
	if now - _last < MIN_GAP: return
	_last = now
	_p.show_interstitial()

# إعلان بيني بعد كل 3 وفيات للاعب
func player_died() -> void:
	_deaths += 1
	if _deaths % 3 == 0: _show_inter()

# إعلان بيني عند نهاية المباراة
func match_ended() -> void: _show_inter()

func rewarded_ready() -> bool: return _p != null and bool(_p.rewarded_ready())
func load_rewarded() -> void:
	if _p != null: _p.load_rewarded()
func show_rewarded() -> void:
	if _p != null: _p.show_rewarded()
