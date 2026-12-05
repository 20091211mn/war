extends Node
# إعلانات Start.io (إضافة أندرويد StartioPlugin). خارج أندرويد/بدون الإضافة: كل الدوال بلا أثر.
# سجل الإعلانات: آخر 60 حدثاً (يُحفظ في user://ads.log ويظهر في الإعدادات > عام).
const APP_ID := "211166213"
const MIN_GAP := 60.0
const LOG := "user://ads.log"
const MAX_LOG := 60
var _p = null
var _deaths := 0
var _last := -999.0
var lines: Array[String] = []
var n_requests := 0
var n_shown := 0
var n_failed := 0
signal rewarded_done
signal log_changed

func _ready() -> void:
	if FileAccess.file_exists(LOG):
		for l in FileAccess.get_file_as_string(LOG).split("\n", false): lines.append(l)
		if lines.size() > MAX_LOG: lines = lines.slice(lines.size() - MAX_LOG)
	_log("-- start (%s) --" % OS.get_name())
	if OS.get_name() != "Android": _log("ads disabled: not Android"); return
	if not Engine.has_singleton("StartioPlugin"): _log("ads disabled: plugin missing in this build"); return
	_p = Engine.get_singleton("StartioPlugin")
	_log("plugin found")
	_p.init(APP_ID)
	_log("init called; " + str(_p.status()))
	set_process(true)

var _poll := 0.0
func _process(dt: float) -> void:
	if _p == null: return
	_poll += dt
	if _poll < 0.4: return
	_poll = 0.0
	var s := str(_p.poll_events())
	if s == "": return
	for m in s.split("\n", false): _on_event(m)

func _on_event(m: String) -> void:
	if m.contains("completed -> reward"): rewarded_done.emit()
	if m.contains("SHOWN"): n_shown += 1
	if m.contains("FAILED") or m.contains("NOT displayed") or m.contains("ERROR"): n_failed += 1
	_log(m)

func _log(m: String) -> void:
	var t := Time.get_datetime_dict_from_system()
	lines.append("%02d:%02d:%02d  %s" % [t.hour, t.minute, t.second, m])
	if lines.size() > MAX_LOG: lines.pop_front()
	var f := FileAccess.open(LOG, FileAccess.WRITE)
	if f != null: f.store_string("\n".join(lines)); f.close()
	log_changed.emit()

func clear_log() -> void:
	lines.clear(); n_requests = 0; n_shown = 0; n_failed = 0; _log("log cleared")

func enabled() -> bool: return _p != null

func summary() -> String:
	if _p == null: return "OFF"
	return "ON  |  req %d  shown %d  fail %d" % [n_requests, n_shown, n_failed]

func test_interstitial() -> void: _show_inter(true)

func _show_inter(force := false) -> void:
	if _p == null: _log("interstitial skipped: ads off"); return
	var now := Time.get_ticks_msec() / 1000.0
	if not force and now - _last < MIN_GAP: _log("interstitial skipped: min gap (%ds left)" % int(MIN_GAP - (now - _last))); return
	_last = now; n_requests += 1
	_log("interstitial: calling plugin (" + str(_p.status()) + ")")
	_p.show_interstitial()

# إعلان بيني بعد كل 3 وفيات للاعب
func player_died() -> void:
	_deaths += 1
	_log("player died (%d)" % _deaths)
	if _deaths % 3 == 0: _show_inter()

# إعلان بيني عند نهاية المباراة
func match_ended() -> void: _log("match ended"); _show_inter()

func rewarded_ready() -> bool: return _p != null and bool(_p.rewarded_ready())
func load_rewarded() -> void:
	if _p != null: _p.load_rewarded()
func show_rewarded() -> void:
	if _p != null: _p.show_rewarded()
