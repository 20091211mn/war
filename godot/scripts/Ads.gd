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
	_log("diag: has init=%s ping=%s poll=%s" % [_p.has_method("init"), _p.has_method("ping"), _p.has_method("poll_events")])
	_log("diag: ping() -> " + str(_p.ping()) + " | rewarded_ready() -> " + str(_p.rewarded_ready()))
	_p.init(APP_ID)
	_log("init called; status -> " + str(_p.status()))
	set_process(true)

var _poll := 0.0
func _process(dt: float) -> void:
	if _p == null: return
	_poll += dt
	if _poll < 0.4: return
	_poll = 0.0
	var r = _p.poll_events()
	if r != null and str(r) != "":
		for m in str(r).split("\n", false): _on_event(m)
	_poll_file()

# قراءة سجل Java من الملف (قناة احتياطية لا تعتمد على JNI)
var _jlines := 0
func _poll_file() -> void:
	for path in ["/data/user/0/com.warzone.godot/files/startio_java.log", "/data/data/com.warzone.godot/files/startio_java.log"]:
		if not FileAccess.file_exists(path): continue
		var all := FileAccess.get_file_as_string(path).split("\n", false)
		while _jlines < all.size():
			var parts := all[_jlines].split("|", true, 1)
			_jlines += 1
			if parts.size() == 2: _on_event("J: " + parts[1])
		return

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
