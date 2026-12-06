extends Node
# إعلانات Start.io: كلاس Java ثابت (org.warzone.startio.Bridge) يُستدعى عبر JavaClassWrapper + AndroidRuntime.
# خارج أندرويد/بدون الإضافة: كل الدوال بلا أثر. السجل: آخر 60 حدثاً (user://ads.log) ويظهر في الإعدادات > عام.
const APP_ID := "211166213"
const MIN_GAP := 60.0
const LOG := "user://ads.log"
const TESTF := "user://ads_test"
var _tap_t := -1000
func _tap_ok() -> bool:
	var n := Time.get_ticks_msec()
	if n - _tap_t < 600: return false
	_tap_t = n
	return true
func toggle_test_mode() -> void:
	if _tap_ok(): set_test_mode(not test_mode())
func test_mode() -> bool: return FileAccess.file_exists(TESTF)
func set_test_mode(on: bool) -> void:
	if on:
		var f := FileAccess.open(TESTF, FileAccess.WRITE); f.store_string("1")
	elif FileAccess.file_exists(TESTF): DirAccess.remove_absolute(ProjectSettings.globalize_path(TESTF))
	_log("test mode " + ("ON" if on else "OFF") + " (restart the game) [saved=" + str(test_mode()) + "]")
const MAX_LOG := 60
var _b = null          # JavaClass لـ Bridge
var _act = null        # Activity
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
	if not Engine.has_singleton("AndroidRuntime"): _log("ads disabled: no AndroidRuntime"); return
	_act = Engine.get_singleton("AndroidRuntime").getActivity()
	_b = JavaClassWrapper.wrap("org.warzone.startio.Bridge")
	if _b == null: _log("ads disabled: Bridge class missing in this build"); return
	_log("bridge ok; ping -> " + str(_b.ping()))
	_b.initSdk(_act, APP_ID, test_mode())
	_log("init called; " + str(_b.status()))

var _poll := 0.0
func _process(dt: float) -> void:
	if _b == null: return
	_poll += dt
	if _poll < 0.4: return
	_poll = 0.0
	var r = _b.pollEvents()
	if r != null and str(r) != "":
		for m in str(r).split("\n", false): _on_event(m)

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

func show_banner() -> void:
	if _b == null: _log("banner: unavailable"); return
	_b.showBanner(_act)
func hide_banner() -> void:
	if _b != null: _b.hideBanner(_act)
func test_banner() -> void:
	if _tap_ok(): show_banner()
func clear_log() -> void:
	lines.clear(); n_requests = 0; n_shown = 0; n_failed = 0; _log("log cleared")

func enabled() -> bool: return _b != null

func summary() -> String:
	if _b == null: return "OFF"
	return "ON  |  req %d  shown %d  fail %d" % [n_requests, n_shown, n_failed]

func test_interstitial() -> void:
	if _tap_ok(): _show_inter(true)

func _show_inter(force := false) -> void:
	if _b == null: _log("interstitial skipped: ads off"); return
	var now := Time.get_ticks_msec() / 1000.0
	if not force and now - _last < MIN_GAP: _log("interstitial skipped: min gap (%ds left)" % int(MIN_GAP - (now - _last))); return
	_last = now; n_requests += 1
	_b.showInterstitial(_act, force)

# إعلان بيني بعد كل 3 وفيات للاعب
func player_died() -> void:
	_deaths += 1
	_log("player died (%d)" % _deaths)
	if _deaths % 3 == 0: _show_inter()

# إعلان بيني عند نهاية المباراة
func match_ended() -> void: _log("match ended"); _show_inter()

func rewarded_ready() -> bool: return _b != null and bool(_b.isRewardedReady())
func load_rewarded() -> void:
	if _b != null: _b.loadRewarded(_act)
func show_rewarded() -> void:
	if _b != null: _b.showRewarded(_act)
