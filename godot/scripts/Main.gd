extends Node3D
# المشهد الرئيسي: القائمة والإعدادات، بناء المباراة، الأسلحة (Hitscan)، الصوت، المشاهد حسب الجودة (أشجار/نوافذ)

var data: Dictionary
var weapons: Array = []
var maps: Array = []
var state := "menu"        # menu | play | pause | over
var inp := {"mv": Vector2.ZERO, "look": Vector2.ZERO, "fire": false, "jump": false, "reload": false, "ads": false, "sprint": false, "next": false, "use": false, "seat": false, "gren": false, "crouch": false, "c4": false, "det": false, "drone": false, "tup": false, "tdn": false}
var map_idx := 2
var diff := 1
var ffa := false        # كل واحد ضد الكل (الجميع أعداء؛ النقاط بعدد القتلات)
var ffa_pref := false   # اختيار القائمة
var bots_per_team := 5
var player: Player = null
var fighters: Array = []
var vehicles: Array = []
var jets: Array = []
var air := false
var foot_t := 0.0
var nav_map := RID()
var nav_ready := false
var hud: Hud
var world: Node3D
var map_w := 100.0
var map_d := 100.0
var map_info := {}
var score := [0, 0]
var score_lim := 30
var time_left := 600.0
var resp_t := 0.0
var time := 0.0
var show_touch := false
var ui: CanvasLayer
var ui_root: Control
var lan: Lan
var time_cap := 600.0   # 0 = بلا حد (يُعرض الوقت المنقضي)
var match_t := 0.0
var overlay := false   # في LAN: قائمة الإيقاف تُعرض فوق اللعب دون إيقاف المحاكاة
var menu_root: Control
var pause_root: Control
var board_root: Control
var board_cols: HBoxContainer
var board_title: Label
var board_t := 0.0
var over_label: Label
var sfx := {}
var scenery: Node3D
var selftest := false
var gren_test := false
var dbg_board := false
var dbg_look := 0.0
var fall_test := false
var ft_f := 0
var air_test := false
var to_test := false
var cine_mode := false
var cine_dir := 0.0
var cine_warm := 0
var cine_bg := false
var cine_f0 := 0
var cine_cam: Camera3D = null
var cine_seg := -1
var cine_foc: Fighter = null
var cine_ang := 0.0
var at_j: Jet = null
var near = null
var at_f := 0
var gt_f := 0
var lan_test := ""
var updater: Updater
var dedicated := false   # خادم مخصص بلا واجهة: godot --headless -- --dedicated --port=9330 --maxp=6 --nbots=2
var lan_frames := 500
var test_frames := 0
var shot_path := ""
var menu_shot := ""
var dbg_picker := false
var dbg_loadout := false
var dbg_settings := false
var dbg_sp := false
var dbg_editui := false
var dbg_setlang := -1
var dbg_setlang2 := -1
var dbg_lanhost := false
var dbg_online := false
var gyro_test := false   # اختبار: يحقن قراءات جيرو وهمية
var gyro_fake := Vector3.ZERO
var gyro_grav := Vector3(0, 9.8, 0)
var _set_ov: Control
var thumb_path := ""
var _mf := 0
var dbg_wpn := -1
var dbg_rl := -1.0
var dbg_ads := false
var dbg_fire := false
var dbg_botcam := false
var dbg_vehcam := -1
var veh_test := -1
var veh_shot := ""

# زر الرجوع في أندرويد + إيقاف تلقائي عند مغادرة التطبيق أثناء اللعب
func _notification(what: int) -> void:
	if what == NOTIFICATION_APPLICATION_FOCUS_OUT or what == NOTIFICATION_APPLICATION_PAUSED:
		if state == "play" and not dedicated and hud != null: open_pause()
	elif what == NOTIFICATION_WM_GO_BACK_REQUEST:
		if state == "play": open_pause()
		elif state == "pause": resume()
		elif state == "menu":
			var any := false
			for r in lan.screens() + [_sp_ov.get_meta("root") if _sp_ov != null else null, _set_ov.get_meta("root") if _set_ov != null else null]:
				if r != null and r.visible: r.visible = false; any = true
			if not any: _confirm_exit()

func _ready() -> void:
	get_viewport().size_changed.connect(_apply_scale)
	var f := FileAccess.open("res://data/game.json", FileAccess.READ)
	data = JSON.parse_string(f.get_as_text())
	maps = data["maps"]; weapons = data["weapons"]
	_make_sfx()
	for ua in OS.get_cmdline_user_args(): if ua.begins_with("--updurl="): Updater.BASES = [ua.substr(9)]
	updater = Updater.new(); add_child(updater); updater.checked.connect(func(stt: int, _r: String): if stt == 1 and Settings.auto_update: updater.download())
	if Settings.auto_update and Updater.state == -1 and OS.get_name() != "Web": updater.check()
	ui = CanvasLayer.new(); ui.layer = 10; ui.process_mode = Node.PROCESS_MODE_ALWAYS; add_child(ui)
	ui_root = Control.new(); ui_root.theme = UiTheme.make(); ui_root.mouse_filter = Control.MOUSE_FILTER_IGNORE; ui.add_child(ui_root)
	hud = Hud.new(); hud.game = self; ui.add_child(hud)
	Settings.changed.connect(_on_settings)
	lan = Lan.new(); lan.game = self; lan.process_mode = Node.PROCESS_MODE_ALWAYS; lan.name = "Lan"; add_child(lan)
	_build_menu(); _build_pause(); _build_board()
	lan.build_ui(); Settings.changed.connect(lan.rebuild_ui)
	_show_menu()
	var args := OS.get_cmdline_user_args()
	selftest = "--selftest" in args
	for a in args:
		if a.begins_with("--shot="): shot_path = a.substr(7)
		if a.begins_with("--menushot="): menu_shot = a.substr(11)
		if a.begins_with("--introat="): dbg_intro_at = float(a.substr(10)); menu_shot = "/tmp/intro.png"
		if a == "--picker": dbg_picker = true
		if a == "--loadout": dbg_loadout = true
		if a == "--settings": dbg_settings = true
		if a == "--sp": dbg_sp = true
		if a.begins_with("--updurl="): Updater.BASES = [a.substr(9)]
		if a == "--dbglanhost": dbg_lanhost = true
		if a == "--dbgonline": dbg_online = true
		if a == "--gyrotest": gyro_test = true; Settings.gyro = true; gyro_fake = Vector3(0, 0.5, 0.2)
		if a.begins_with("--setlang="): dbg_setlang = int(a.substr(10))
		if a.begins_with("--setlang2="): dbg_setlang2 = int(a.substr(11))
		if a.begins_with("--tab="): _set_tab = int(a.substr(6))
		if a.begins_with("--thumb="): thumb_path = a.substr(8)
		if a.begins_with("--quality="): Settings.quality = int(a.substr(10))
		if a.begins_with("--lang="): Settings.lang = int(a.substr(7))
		if a.begins_with("--map="): map_idx = int(a.substr(6))
		if a.begins_with("--wpn="): dbg_wpn = int(a.substr(6))
		if a.begins_with("--rl="): dbg_rl = float(a.substr(5))
		if a == "--ads": dbg_ads = true
		if a == "--fire": dbg_fire = true
		if a == "--botcam": dbg_botcam = true
		if a == "--touch": show_touch = true
		if a == "--editui": dbg_editui = true
		if a.begins_with("--vshot="): veh_shot = a.substr(8)
		if a.begins_with("--vehtest="): veh_test = int(a.substr(10))
		if a == "--grentest": gren_test = true
		if a == "--board": dbg_board = true
		if a.begins_with("--look="): dbg_look = float(a.substr(7))
		if a == "--falltest": fall_test = true
		if a == "--airtest": air_test = true
		if a == "--takeofftest": to_test = true
		if a.begins_with("--vehcam="): dbg_vehcam = int(a.substr(9))
		if a == "--ffa": ffa_pref = true
		if a == "--cine": cine_mode = true
		if a == "--cinebg": cine_mode = true; cine_bg = true
		if a == "--lanhost": lan_test = "host"
		if a == "--dedicated": lan_test = "host"; dedicated = true
		if a.begins_with("--port="): lan.GPORT = int(a.substr(7)); lan.DPORT = lan.GPORT + 1
		if a.begins_with("--maxp="): lan.room["maxp"] = clampi(int(a.substr(7)), 0, 6)
		if a.begins_with("--nbots="): lan.room["bots"] = clampi(int(a.substr(8)), 0, 3)
		if a.begins_with("--frames="): lan_frames = int(a.substr(9))
		if a.begins_with("--lanjoin="): lan_test = "join:" + a.substr(10)
	if cine_mode: shot_path = "x"
	if not (selftest or shot_path != ""):
		_refresh(); _build_preview()
		if menu_shot == "" and thumb_path == "" or dbg_intro_at >= 0.0: _play_intro()
		else: intro_done = true; menu_enter()
	if lan_test == "host": selftest = true; lan.host_start()
	elif lan_test.begins_with("join:"): selftest = true; lan.join(lan_test.substr(5))
	elif selftest or shot_path != "":
		start_match()
		if dbg_wpn >= 0 and player != null: player.setup_weapon(dbg_wpn); player.rebuild_viewmodel()
		if dbg_rl >= 0.0 and player != null: player.dbg_rp = dbg_rl
		if dbg_ads: inp["ads"] = true
		if dbg_fire: inp["fire"] = true

func cam_pos() -> Vector3:
	if state == "menu" and prev_cam != null and is_instance_valid(prev_cam): return prev_cam.global_position
	if player != null and player.cam != null: return player.cam.global_position
	return Vector3.ZERO

# ---------------------------------------------------------------- الصوت (يُولَّد بالكود)
func _make_sfx() -> void:
	for i in 3: sfx["shot%d" % i] = _gunshot(i)
	sfx["shot"] = sfx["shot0"]
	sfx["reload"] = _clack(0.12, 0.6)
	sfx["mag_out"] = _mag_out(); sfx["mag_in"] = _mag_in(); sfx["bolt"] = _bolt()
	sfx["casing"] = _casing(); sfx["dry"] = _dry()
	sfx["boom"] = _noise(0.5, 1.0, 3.0, 220.0)
	# ملفات حقيقية (ogg/mp3) في assets/sfx تحلّ محل المولَّد بالاسم نفسه (مثل shot0 أو mag_in)
	for k in sfx.keys():
		for ext in ["ogg", "mp3", "wav"]:
			var p := "res://assets/sfx/%s.%s" % [k, ext]
			if ResourceLoader.exists(p): sfx[k] = load(p); break
	sfx["hit"] = _noise(0.05, 0.7, 10.0, 1800.0)
	sfx["chirp"] = _chirp(0.16, [3200.0, 4600.0, 3600.0], 0.35)
	sfx["chirp2"] = _chirp(0.28, [2400.0, 3800.0, 2600.0, 4200.0], 0.3)
	sfx["rooster"] = _chirp(1.5, [420.0, 760.0, 600.0, 520.0, 380.0], 0.5, 6.0)
	sfx["wind"] = _wind(4.0)

# ---- مؤثرات سلاح مركّبة بالكود (طبقات: فرقعة + دفعة منخفضة + صدى بيئة) ----
func _mk(dur: float, f: Callable, rate := 22050) -> AudioStreamWAV:
	var n := int(dur * rate); var b := PackedByteArray(); b.resize(n * 2)
	for i in n:
		var v: float = tanh(f.call(float(i) / rate) * 1.4)
		b.encode_s16(i * 2, int(clampf(v, -1.0, 1.0) * 29000.0))
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = rate; w.data = b
	return w

func _gunshot(variant: int) -> AudioStreamWAV:
	var rng := RandomNumberGenerator.new(); rng.seed = 700 + variant * 31
	var dur := 0.75; var rate := 22050; var n := int(dur * rate)
	var raw := PackedFloat32Array(); raw.resize(n); var lp := 0.0; var lp2 := 0.0
	for i in n:
		var t := float(i) / rate
		var nz := rng.randf_range(-1.0, 1.0)
		lp += (nz - lp) * 0.55; lp2 += (nz - lp2) * 0.07
		var crack := (nz - lp * 0.5) * exp(-t * 90.0) * 1.2                         # فرقعة حادة قصيرة
		var boom := sin(TAU * (48.0 + 70.0 * exp(-t * 30.0)) * t) * exp(-t * 14.0) * 1.0   # دفعة منخفضة
		var body := lp2 * exp(-t * 16.0) * 1.1                                      # جسم الصوت
		raw[i] = crack + boom + body
	# أصداء انعكاس البيئة (3 ارتدادات بتخفيت)
	var delays := [0.07 + variant * 0.01, 0.16 + variant * 0.015, 0.31]; var gains := [0.35, 0.22, 0.12]
	var out := PackedFloat32Array(); out.resize(n); var tail := 0.0
	for i in n:
		var v: float = raw[i]
		for k in 3:
			var j: int = i - int(float(delays[k]) * rate)
			if j >= 0: v += raw[j] * float(gains[k]) * 0.6
		tail += (v - tail) * 0.25
		out[i] = lerpf(v, tail, 0.35 * minf(1.0, float(i) / (0.05 * rate)))
	return _mk(dur, func(t: float) -> float: return out[mini(int(t * rate), n - 1)] * 0.8)

func _tickf(t: float, t0: float, f1: float, f2: float, dec: float, amp: float) -> float:
	var u := t - t0
	if u < 0.0: return 0.0
	return (sin(TAU * f1 * u) * 0.6 + sin(TAU * f2 * u) * 0.4) * exp(-u * dec) * amp

func _clack(dur: float, amp: float) -> AudioStreamWAV:
	var rng := RandomNumberGenerator.new(); rng.seed = 5
	return _mk(dur, func(t: float) -> float: return _tickf(t, 0.0, 1900.0, 3300.0, 130.0, amp) + rng.randf_range(-1, 1) * exp(-t * 220.0) * amp * 0.5)

func _mag_out() -> AudioStreamWAV:
	var rng := RandomNumberGenerator.new(); rng.seed = 6
	return _mk(0.3, func(t: float) -> float:
		var v := _tickf(t, 0.0, 1500.0, 2600.0, 160.0, 0.55)                       # زر تحرير المخزن
		v += rng.randf_range(-1, 1) * (exp(-maxf(t - 0.04, 0.0) * 40.0) * 0.18 if t > 0.04 and t < 0.16 else 0.0)  # احتكاك انزلاق
		v += _tickf(t, 0.2, 380.0, 900.0, 60.0, 0.6)                              # سقوط المخزن
		return v)

func _mag_in() -> AudioStreamWAV:
	var rng := RandomNumberGenerator.new(); rng.seed = 7
	return _mk(0.35, func(t: float) -> float:
		var v := rng.randf_range(-1, 1) * (sin(clampf(t / 0.12, 0.0, 1.0) * PI) * 0.16 if t < 0.12 else 0.0)   # انزلاق للأعلى
		v += _tickf(t, 0.12, 700.0, 1700.0, 70.0, 0.75)                          # استقرار المخزن
		v += _tickf(t, 0.14, 2200.0, 3600.0, 200.0, 0.4)
		return v)

func _bolt() -> AudioStreamWAV:
	var rng := RandomNumberGenerator.new(); rng.seed = 8
	return _mk(0.38, func(t: float) -> float:
		var v := rng.randf_range(-1, 1) * (0.22 * exp(-t * 18.0) if t < 0.11 else 0.0)                         # سحب الترباس
		v += _tickf(t, 0.1, 1100.0, 2800.0, 90.0, 0.6)                                                          # اصطدام خلفي
		v += _tickf(t, 0.22, 800.0, 2000.0, 80.0, 0.8) + _tickf(t, 0.225, 3000.0, 4200.0, 220.0, 0.35)         # إغلاق الترباس
		return v)

func _casing() -> AudioStreamWAV:
	return _mk(0.32, func(t: float) -> float:
		var v := 0.0
		for k in 4:
			var t0: float = [0.0, 0.085, 0.145, 0.185][k]; var a: float = [0.55, 0.32, 0.18, 0.09][k]
			v += _tickf(t, t0, 4300.0 + k * 220.0, 6200.0, 95.0, a)
		return v)

func _dry() -> AudioStreamWAV:
	return _mk(0.1, func(t: float) -> float: return _tickf(t, 0.0, 2400.0, 4100.0, 170.0, 0.7))

func _noise(dur: float, vol: float, decay: float, tone: float) -> AudioStreamWAV:
	var rate := 22050; var n := int(dur * rate); var b := PackedByteArray(); b.resize(n * 2)
	var lp := 0.0
	for i in n:
		var tt := float(i) / rate
		var raw := randf_range(-1.0, 1.0)
		lp += (raw - lp) * clampf(tone / rate * 6.28, 0.02, 1.0)
		var v := lp * exp(-tt * decay * 4.0) * vol
		b.encode_s16(i * 2, int(clampf(v, -1.0, 1.0) * 30000.0))
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = rate; w.data = b
	return w

# نغمة متغيّرة التردد بين نقاط (زقزقة/صياح) مع غلاف سعة
func _chirp(dur: float, pts: Array, vol: float, vib := 0.0) -> AudioStreamWAV:
	var rate := 22050; var n := int(dur * rate); var b := PackedByteArray(); b.resize(n * 2); var ph := 0.0
	for i in n:
		var u := float(i) / n; var seg := u * (pts.size() - 1); var k := mini(int(seg), pts.size() - 2)
		var f: float = lerpf(pts[k], pts[k + 1], seg - k) * (1.0 + sin(u * 40.0) * vib * 0.01)
		ph += TAU * f / rate
		var env := sin(u * PI) * (1.0 - u * 0.3)
		var v := (sin(ph) + 0.35 * sin(ph * 2.0) + 0.15 * sin(ph * 3.0)) * env * vol
		b.encode_s16(i * 2, int(clampf(v, -1.0, 1.0) * 30000.0))
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = rate; w.data = b
	return w

# ريح متكررة بلا قطع: ضوضاء مفلترة بسعة بطيئة التموّج (الحلقة تنتهي بقيمة قريبة من بدايتها)
func _wind(dur: float) -> AudioStreamWAV:
	var rate := 11025; var n := int(dur * rate); var b := PackedByteArray(); b.resize(n * 2); var lp := 0.0
	for i in n:
		lp += (randf_range(-1.0, 1.0) - lp) * 0.06
		var u := float(i) / n
		var env := 0.55 + 0.45 * sin(u * TAU * 2.0)
		b.encode_s16(i * 2, int(clampf(lp * env * 2.2, -1.0, 1.0) * 14000.0))
	var w := AudioStreamWAV.new(); w.format = AudioStreamWAV.FORMAT_16_BITS; w.mix_rate = rate; w.data = b
	w.loop_mode = AudioStreamWAV.LOOP_FORWARD; w.loop_begin = 0; w.loop_end = n
	return w

# طلقة بتنويع (3 تسجيلات + تغيير طفيف في الدرجة) وصوت الفوارغ للاعب المحلي
func sfx_shot(pos: Vector3, local: bool, vol_db := 0.0) -> void:
	sfx_play("shot%d" % (randi() % 3), pos, vol_db, randf_range(0.94, 1.06))
	if local:
		get_tree().create_timer(randf_range(0.28, 0.42)).timeout.connect(func(): sfx_play("casing", pos + Vector3(0.6, -1.0, 0.3), -6.0, randf_range(0.9, 1.1)))

# تسلسل التعبئة: تحرير المخزن، إدخاله، ثم شدّ الترباس إن كان السلاح فارغاً
func sfx_reload_seq(pos: Vector3, total: float, empty: bool) -> void:
	if pos.distance_to(cam_pos()) > 45.0: return
	var tr := get_tree()
	sfx_play("mag_out", pos, -3.0)
	tr.create_timer(total * 0.5).timeout.connect(func(): sfx_play("mag_in", pos, -2.0))
	if empty: tr.create_timer(maxf(total - 0.35, total * 0.7)).timeout.connect(func(): sfx_play("bolt", pos, -1.0))

# أجواء المزرعة: ريح دائمة + زقزقة وصياح ديك عشوائيان من أماكن بعيدة
func _farm_ambience() -> void:
	if selftest or not str(maps[map_idx]["name"]).contains("الحصاد"): return
	var wp := AudioStreamPlayer.new(); wp.stream = sfx["wind"]; wp.volume_db = -16.0; wp.autoplay = true; world.add_child(wp)
	var t := Timer.new(); t.wait_time = 2.5; t.autostart = true; world.add_child(t)
	t.timeout.connect(func():
		t.wait_time = randf_range(1.5, 5.0)
		if player == null or not is_instance_valid(player): return
		var a := randf() * TAU; var d := randf_range(14.0, 60.0)
		var pos := player.global_position + Vector3(cos(a) * d, 2.0, sin(a) * d)
		var r := randf()
		sfx_play("rooster" if r < 0.1 else ("chirp2" if r < 0.5 else "chirp"), pos))

func sfx_play(name: String, pos: Vector3, vol_db := 0.0, pitch := 1.0) -> void:
	if selftest or not sfx.has(name): return
	var p := AudioStreamPlayer3D.new(); p.stream = sfx[name]; p.unit_size = 14.0; p.max_distance = 140.0; p.volume_db = vol_db; p.pitch_scale = pitch; add_child(p); p.global_position = pos; p.play()
	p.finished.connect(p.queue_free)

# ---------------------------------------------------------------- القوائم (واجهة حديثة)
var _rows: Array = []
var _title: Label
var _start_btn: Button
var _res_btn: Button
var _menu_btn: Button
var _pause_title: Label

func _card(parent: Control, min_w := 0.0) -> VBoxContainer:
	var pc := PanelContainer.new(); pc.add_theme_stylebox_override("panel", UiTheme.flat(UiTheme.CARD, 28, UiTheme.BORDER, 1, 24)); pc.custom_minimum_size = Vector2(min_w, 0)
	parent.add_child(pc)
	var m := MarginContainer.new(); m.add_theme_constant_override("margin_left", 26); m.add_theme_constant_override("margin_right", 26); m.add_theme_constant_override("margin_top", 22); m.add_theme_constant_override("margin_bottom", 22); pc.add_child(m)
	var vb := VBoxContainer.new(); vb.add_theme_constant_override("separation", 14); m.add_child(vb); return vb

func _glass_label(t: String, size: int, col := UiTheme.TEXT) -> Label:
	var l := Label.new(); l.text = t; l.add_theme_font_size_override("font_size", size); l.add_theme_color_override("font_color", col)
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.55)); l.add_theme_constant_override("outline_size", 6); return l

# صف خيارات: شرائح (Segmented) بدل الأسهم — لمسة واحدة لاختيار القيمة
func _seg(parent: Control, label_ar: String, opts: Callable, get_i: Callable, set_i: Callable, fs := 22) -> void:
	var box := VBoxContainer.new(); box.add_theme_constant_override("separation", 8); parent.add_child(box)
	var lab := Label.new(); lab.add_theme_font_size_override("font_size", 19); lab.add_theme_color_override("font_color", UiTheme.MUTED); box.add_child(lab)
	var row := HBoxContainer.new(); row.add_theme_constant_override("separation", 8); box.add_child(row)
	var chips: Array = []
	var n: int = (opts.call() as Array).size()
	if n >= 5: fs = mini(fs, 16)   # خمس رقائق في صف واحد: نصّ أصغر حتى لا يُقصّ
	for i in n:
		var b := Button.new(); b.custom_minimum_size = Vector2(0, 64); b.size_flags_stretch_ratio = 1.0; b.size_flags_horizontal = Control.SIZE_EXPAND_FILL; b.clip_text = false
		b.add_theme_font_size_override("font_size", fs); UiTheme.juicy(b)
		var idx := i
		b.pressed.connect(func(): set_i.call(idx); _refresh.call_deferred())
		row.add_child(b); chips.append(b)
	_rows.append({"lab": lab, "chips": chips, "ar": label_ar, "opts": opts, "get": get_i})

func _style_chip(b: Button, on: bool) -> void:
	var sel := UiTheme.flat(UiTheme.ACCENT, 18, Color(1, 1, 1, 0.3), 1, 10) if on else UiTheme.flat(Color(1, 1, 1, 0.06), 18, UiTheme.BORDER, 1)
	b.add_theme_stylebox_override("normal", sel)
	b.add_theme_stylebox_override("hover", sel if on else UiTheme.flat(Color(1, 1, 1, 0.12), 18, UiTheme.ACCENT, 1))
	b.add_theme_stylebox_override("pressed", UiTheme.flat(Color("3868cc") if on else Color(1, 1, 1, 0.2), 18))
	b.add_theme_color_override("font_color", Color.WHITE if on else UiTheme.MUTED)

func _bg_layer(root: Control, dim: bool) -> void:
	var bg := ColorRect.new(); bg.set_anchors_preset(Control.PRESET_FULL_RECT); bg.color = Color(0.02, 0.03, 0.07, 0.8 if dim else 0.0); bg.mouse_filter = Control.MOUSE_FILTER_STOP; root.add_child(bg)

# ---- إعدادات مختصرة داخل بطاقة الإيقاف المؤقت ----
func _settings_rows(vb: Control) -> void:
	_seg(vb, "الجودة", func(): return Settings.QUALS.map(func(x): return Settings.t(x)), func(): return Settings.quality, func(i): Settings.quality = i; Settings.save(), 16)
	_slider(vb, "حساسية النظر", 0.3, 2.5, 0.05, func(): return Settings.sens, func(v): Settings.sens = v; Settings.save())
	_seg(vb, "اللغة", func(): return Settings.LANGS, func(): return Settings.lang, func(i): Settings.lang = i; Settings.save())

func _toggle(parent: Control, ar: String, get_b: Callable, set_b: Callable) -> void:
	_seg(parent, ar, func(): return ["مفعّل", "متوقف"].map(func(x): return Settings.t(x)), func(): return 0 if get_b.call() else 1, func(i): set_b.call(i == 0); Settings.save())

var _sliders: Array = []
static var _grab_tex: ImageTexture
func _grabber() -> ImageTexture:
	if _grab_tex != null: return _grab_tex
	var n := 44; var im := Image.create(n, n, false, Image.FORMAT_RGBA8)
	for y in n:
		for x in n:
			var d := Vector2(x + 0.5, y + 0.5).distance_to(Vector2(n * 0.5, n * 0.5))
			var a := clampf((n * 0.5 - 1.0 - d) * 1.0, 0.0, 1.0); var ring := clampf(d - (n * 0.5 - 8.0), 0.0, 1.0)
			im.set_pixel(x, y, Color(0.31, 0.55, 1.0, a).lerp(Color(1, 1, 1, a), ring))
	_grab_tex = ImageTexture.create_from_image(im); return _grab_tex

func _slider(parent: Control, ar: String, mn: float, mx: float, step: float, get_v: Callable, set_v: Callable, fmt := "%.2f") -> void:
	var box := VBoxContainer.new(); box.add_theme_constant_override("separation", 4); parent.add_child(box)
	var hb := HBoxContainer.new(); box.add_child(hb)
	var lab := Label.new(); lab.add_theme_font_size_override("font_size", 19); lab.add_theme_color_override("font_color", UiTheme.MUTED); lab.size_flags_horizontal = Control.SIZE_EXPAND_FILL; hb.add_child(lab)
	var vl := Label.new(); vl.add_theme_font_size_override("font_size", 20); vl.add_theme_color_override("font_color", Color.WHITE); vl.text_direction = Control.TEXT_DIRECTION_LTR; hb.add_child(vl)
	var sl := HSlider.new(); sl.min_value = mn; sl.max_value = mx; sl.step = step; sl.custom_minimum_size = Vector2(0, 40); sl.focus_mode = Control.FOCUS_NONE; sl.layout_direction = Control.LAYOUT_DIRECTION_LTR
	var tr := StyleBoxFlat.new(); tr.bg_color = Color(1, 1, 1, 0.14); tr.set_corner_radius_all(4); tr.content_margin_top = 4; tr.content_margin_bottom = 4
	var fl := tr.duplicate() as StyleBoxFlat; fl.bg_color = UiTheme.ACCENT
	sl.add_theme_stylebox_override("slider", tr); sl.add_theme_stylebox_override("grabber_area", fl); sl.add_theme_stylebox_override("grabber_area_highlight", fl)
	for k in ["grabber", "grabber_highlight", "grabber_disabled"]: sl.add_theme_icon_override(k, _grabber())
	box.add_child(sl)
	sl.value_changed.connect(func(v: float): set_v.call(v); vl.text = fmt % v)
	_sliders.append({"lab": lab, "vl": vl, "sl": sl, "ar": ar, "get": get_v, "fmt": fmt})

var _set_tabs: Array = []
var _set_pages: Array = []
var _set_tab := 0
func _build_settings_screen() -> VBoxContainer:
	var st := _overlay("الإعدادات", 860)
	var tabs := HBoxContainer.new(); tabs.add_theme_constant_override("separation", 8); st.add_child(tabs)
	for i in 3:
		var b := Button.new(); b.custom_minimum_size = Vector2(0, 58); b.size_flags_horizontal = Control.SIZE_EXPAND_FILL; b.add_theme_font_size_override("font_size", 22); UiTheme.juicy(b)
		var idx := i; b.pressed.connect(func(): _set_tab = idx; _refresh())
		tabs.add_child(b); _set_tabs.append(b)
	var sc := ScrollContainer.new(); sc.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED; sc.custom_minimum_size = Vector2(0, 380); sc.size_flags_vertical = Control.SIZE_EXPAND_FILL; st.add_child(sc)
	var hm := MarginContainer.new(); hm.size_flags_horizontal = Control.SIZE_EXPAND_FILL; for k in ["left", "right"]: hm.add_theme_constant_override("margin_" + k, 22)
	sc.add_child(hm)
	var holder := VBoxContainer.new(); holder.size_flags_horizontal = Control.SIZE_EXPAND_FILL; hm.add_child(holder)
	for i in 3:
		var pg := VBoxContainer.new(); pg.add_theme_constant_override("separation", 16); pg.size_flags_horizontal = Control.SIZE_EXPAND_FILL; holder.add_child(pg); _set_pages.append(pg)
	# ---- عام ----
	var g: VBoxContainer = _set_pages[0]
	_seg(g, "اللغة", func(): return Settings.LANGS, func(): return Settings.lang, func(i): Settings.lang = i; Settings.save())
	_slider(g, "مستوى الصوت", 0.0, 100.0, 5.0, func(): return Settings.volume * 100.0, func(v): Settings.volume = v / 100.0; Settings.save(), "%.0f%%")
	_toggle(g, "التحديث التلقائي", func(): return Settings.auto_update, func(b): Settings.auto_update = b)
	_update_row(g)
	_ads_log_row(g)
	# ---- الرسوميات ----
	var r: VBoxContainer = _set_pages[1]
	_seg(r, "الجودة", func(): return Settings.QUALS.map(func(x): return Settings.t(x)), func(): return Settings.quality, func(i): Settings.quality = i; Settings.save(), 16)
	_seg(r, "دقة العرض", func(): return [Settings.t("تلقائي"), "50%", "75%", "100%"], func(): return Settings.res_pct, func(i): Settings.res_pct = i; Settings.save())
	_toggle(r, "توفير البطارية (30 إطار)", func(): return Settings.battery, func(b): Settings.battery = b)
	_seg(r, "سقف الإطارات", func(): return ["30", "60", "90", "120"], func(): return Settings.fps_cap, func(i): Settings.fps_cap = i; Settings.save())
	_slider(r, "مجال الرؤية FOV", 60.0, 100.0, 1.0, func(): return Settings.fov, func(v): Settings.fov = v; Settings.save(), "%.0f")
	# ---- التحكم ----
	var c: VBoxContainer = _set_pages[2]
	_slider(c, "حساسية النظر", 0.3, 2.5, 0.05, func(): return Settings.sens, func(v): Settings.sens = v; Settings.save(), "%.2f")
	_slider(c, "حساسية التصويب (ADS)", 0.3, 1.5, 0.05, func(): return Settings.ads_sens, func(v): Settings.ads_sens = v; Settings.save(), "%.2f")
	_toggle(c, "عكس المحور الرأسي", func(): return Settings.invert_y, func(b): Settings.invert_y = b)
	_toggle(c, "التصويب بالجيروسكوب", func(): return Settings.gyro, func(b): Settings.gyro = b)
	_slider(c, "حساسية الجيروسكوب", 0.3, 3.0, 0.05, func(): return Settings.gyro_sens, func(v): Settings.gyro_sens = v; Settings.save(), "%.2f")
	_seg(c, "وقت عمل الجيروسكوب", func(): return ["دائماً", "عند التصويب فقط"].map(func(x): return Settings.t(x)), func(): return Settings.gyro_mode, func(i): Settings.gyro_mode = i; Settings.save(), 20)
	_toggle(c, "عكس اتجاه الجيروسكوب", func(): return Settings.gyro_flip, func(b): Settings.gyro_flip = b)
	var cb := Button.new(); cb.custom_minimum_size = Vector2(0, 56); cb.add_theme_font_size_override("font_size", 22); UiTheme.style_ghost(cb); UiTheme.juicy(cb); cb.text = Settings.t("معايرة الجيروسكوب (ثبّت الهاتف ثانية)")
	cb.pressed.connect(func(): Gyro.calibrate(); cb.text = Settings.t("جارٍ المعايرة… ثبّت الهاتف"); get_tree().create_timer(1.1).timeout.connect(func(): cb.text = Settings.t("تمت المعايرة")))
	c.add_child(cb)
	var eb := Button.new(); eb.custom_minimum_size = Vector2(0, 56); eb.add_theme_font_size_override("font_size", 22); UiTheme.style_ghost(eb); UiTheme.juicy(eb); eb.text = Settings.t("تعديل مواضع وحجم الأزرار")
	eb.pressed.connect(start_layout_edit); c.add_child(eb); _edit_btn = eb
	return st

func _ads_log_row(vb: Control) -> void:
	var box := VBoxContainer.new(); box.add_theme_constant_override("separation", 8); vb.add_child(box)
	var head := Label.new(); head.add_theme_font_size_override("font_size", 22); box.add_child(head)
	var log := Label.new(); log.add_theme_font_size_override("font_size", 15); log.add_theme_color_override("font_color", UiTheme.MUTED)
	log.autowrap_mode = TextServer.AUTOWRAP_ARBITRARY; log.size_flags_horizontal = Control.SIZE_EXPAND_FILL; box.add_child(log)
	var row := HBoxContainer.new(); row.add_theme_constant_override("separation", 8); box.add_child(row)
	var bt := Button.new(); bt.custom_minimum_size = Vector2(0, 56); bt.size_flags_horizontal = Control.SIZE_EXPAND_FILL; bt.add_theme_font_size_override("font_size", 20); UiTheme.style_ghost(bt); UiTheme.juicy(bt); bt.text = Settings.t("اختبار إعلان"); row.add_child(bt)
	var bc := Button.new(); bc.custom_minimum_size = Vector2(0, 56); bc.size_flags_horizontal = Control.SIZE_EXPAND_FILL; bc.add_theme_font_size_override("font_size", 20); UiTheme.style_ghost(bc); UiTheme.juicy(bc); bc.text = Settings.t("مسح السجل"); row.add_child(bc)
	var btm := Button.new(); btm.custom_minimum_size = Vector2(0, 56); btm.add_theme_font_size_override("font_size", 20); UiTheme.style_ghost(btm); UiTheme.juicy(btm); box.add_child(btm)
	var tm_txt := func(): btm.text = "%s: %s" % [Settings.t("إعلانات تجريبية"), Settings.t("تشغيل") if Ads.test_mode() else Settings.t("إيقاف")]
	tm_txt.call()
	btm.pressed.connect(func(): Ads.toggle_test_mode(); tm_txt.call())
	var bb := Button.new(); bb.custom_minimum_size = Vector2(0, 56); bb.add_theme_font_size_override("font_size", 20); UiTheme.style_ghost(bb); UiTheme.juicy(bb); bb.text = Settings.t("اختبار بانر"); box.add_child(bb)
	bb.pressed.connect(func(): Ads.test_banner())
	bt.pressed.connect(func(): Ads.test_interstitial())
	bc.pressed.connect(func(): Ads.clear_log())
	var paint := func():
		head.text = "%s: %s" % [Settings.t("سجل الإعلانات"), Ads.summary()]
		var tail: Array = Ads.lines.slice(maxi(0, Ads.lines.size() - 14))
		tail.reverse()
		log.text = "\n".join(tail)
	Ads.log_changed.connect(paint)
	box.tree_exiting.connect(func(): Ads.log_changed.disconnect(paint))
	paint.call()

func _update_row(vb: Control) -> void:
	var box := VBoxContainer.new(); box.add_theme_constant_override("separation", 8); vb.add_child(box)
	var ver := Label.new(); ver.add_theme_font_size_override("font_size", 19); ver.add_theme_color_override("font_color", UiTheme.MUTED); box.add_child(ver)
	var st := Label.new(); st.add_theme_font_size_override("font_size", 19); st.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; box.add_child(st)
	var btn := Button.new(); btn.custom_minimum_size = Vector2(0, 64); btn.add_theme_font_size_override("font_size", 22); UiTheme.juicy(btn); box.add_child(btn)
	var upd := updater
	var paint := func():
		ver.text = "%s  %s" % [Settings.t("رقم الإصدار"), Updater.version()]
		var col := UiTheme.MUTED
		match Updater.state:
			-2: st.text = Settings.t("جارٍ الفحص...")
			0: st.text = Settings.t("أنت على آخر إصدار"); col = Color(0.45, 0.9, 0.55)
			1: st.text = "%s (%s)" % [Settings.t("يوجد إصدار أحدث"), Updater.remote]; col = Color(1.0, 0.8, 0.3)
			2: st.text = Settings.t("تعذّر التحديث، تأكد من الاتصال وأعد المحاولة"); col = Color(1.0, 0.45, 0.45)
			3: st.text = "%s %d%%" % [Settings.t("جارٍ التنزيل"), int(Updater.progress * 100.0)]; col = Color(1.0, 0.8, 0.3)
			4: st.text = Settings.t("التحديث جاهز: أغلق اللعبة وافتحها لتطبيقه"); col = Color(0.45, 0.9, 0.55)
			_: st.text = ""
		st.add_theme_color_override("font_color", col)
		if Updater.state == 1: btn.text = Settings.t("حدّث الآن"); UiTheme.style_accent(btn)
		elif Updater.state == 4: btn.text = Settings.t("أغلق اللعبة الآن"); UiTheme.style_accent(btn)
		else: btn.text = Settings.t("تحقق من التحديث"); UiTheme.style_ghost(btn)
		btn.disabled = Updater.state == -2 or Updater.state == 3
	btn.pressed.connect(func():
		if Updater.state == 1: upd.download()
		elif Updater.state == 4: get_tree().quit()
		else: upd.check()
		paint.call())
	var cb := func(_s, _r): paint.call()
	upd.checked.connect(cb)
	box.tree_exiting.connect(func(): upd.checked.disconnect(cb))
	Settings.changed.connect(paint)
	box.tree_exiting.connect(func(): Settings.changed.disconnect(paint))
	paint.call()

var _map_cards: Array = []
var _map_lab: Label
var _map_main: PanelContainer
var _map_strip: HBoxContainer
var _map_picker: Control
var _map_title: Label
var _map_meta: Label

func _thumb(i: int, h: float) -> Control:
	var path := "res://assets/maps/map%d.png" % i
	var tr := TextureRect.new(); tr.mouse_filter = Control.MOUSE_FILTER_IGNORE; tr.expand_mode = TextureRect.EXPAND_IGNORE_SIZE; tr.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_COVERED; tr.custom_minimum_size = Vector2(0, h)
	if ResourceLoader.exists(path): tr.texture = load(path)
	return tr

func _map_card(i: int) -> Control:
	var m: Dictionary = maps[i]; var cols: Array = m["theme"]["cols"]
	var pc := PanelContainer.new(); pc.custom_minimum_size = Vector2(200, 150); pc.clip_contents = true
	var vb := VBoxContainer.new(); vb.add_theme_constant_override("separation", 0); pc.add_child(vb)
	vb.add_child(_thumb(i, 96))
	var l := Label.new(); l.name = "nm"; l.add_theme_font_size_override("font_size", 20); l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	l.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; l.size_flags_vertical = Control.SIZE_EXPAND_FILL; l.mouse_filter = Control.MOUSE_FILTER_IGNORE; vb.add_child(l)
	var btn := Button.new(); btn.set_anchors_preset(Control.PRESET_FULL_RECT); btn.focus_mode = Control.FOCUS_NONE; btn.flat = true
	btn.add_theme_stylebox_override("normal", StyleBoxEmpty.new()); btn.add_theme_stylebox_override("hover", StyleBoxEmpty.new()); btn.add_theme_stylebox_override("pressed", UiTheme.flat(Color(1, 1, 1, 0.12), 20))
	btn.pressed.connect(_pick_map.bind(i))
	pc.add_child(btn); return pc

var _overlays: Array = []
func _overlay(title_ar: String, min_w: float, parent: Control = null) -> VBoxContainer:
	var root := Control.new(); root.set_anchors_preset(Control.PRESET_FULL_RECT); root.visible = false; (parent if parent != null else menu_root).add_child(root)
	var dim := ColorRect.new(); dim.color = Color(0.03, 0.05, 0.09, 0.86); dim.set_anchors_preset(Control.PRESET_FULL_RECT); dim.mouse_filter = Control.MOUSE_FILTER_STOP; root.add_child(dim)
	var cc := CenterContainer.new(); cc.set_anchors_preset(Control.PRESET_FULL_RECT); root.add_child(cc)
	var vb := _card(cc, min_w)
	var hb := HBoxContainer.new(); vb.add_child(hb)
	var t := _glass_label("", 38); t.size_flags_horizontal = Control.SIZE_EXPAND_FILL; t.set_meta("ar", title_ar); hb.add_child(t)
	var x := Button.new(); MenuFx.attach_icon(x, "close", Color.WHITE, 14.0); x.custom_minimum_size = Vector2(64, 64); x.add_theme_font_size_override("font_size", 26); UiTheme.style_ghost(x); UiTheme.juicy(x); x.pressed.connect(func(): root.visible = false); hb.add_child(x)
	vb.set_meta("root", root); vb.set_meta("title", t); _overlays.append(vb); return vb

func _open(vb: Control) -> void:
	_refresh(); (vb.get_meta("root") as Control).visible = true

func _pick_map(i: int) -> void:
	map_idx = i; _flash()
	if _map_picker != null: (_map_picker.get_meta("root") as Control).visible = false
	_refresh(); _build_preview()

var _start_lab: Label
var _vig: ColorRect
var _chev: Array = []
var _menu_items: Array = []
var _title_fx: Array = []
var intro_done := false
var cine_t := -1.0
var dbg_intro_at := -1.0

func _icon_btn(kind: String, sz: Vector2) -> Button:
	var b := Button.new(); b.custom_minimum_size = sz; UiTheme.style_ghost(b); UiTheme.juicy(b); MenuFx.attach_icon(b, kind, Color.WHITE, 16.0); return b

var _menu_rows: Array = []
var _ver_lab: Label
var _sp_ov: VBoxContainer
func _menu_row(icon: String, ar: String, cb: Callable, primary := false) -> Button:
	var b := Button.new(); b.custom_minimum_size = Vector2(0, 58); UiTheme.juicy(b)
	if primary: UiTheme.style_accent(b)
	else:
		b.add_theme_stylebox_override("normal", UiTheme.flat(Color(0.05, 0.08, 0.15, 0.55), 16, Color(1, 1, 1, 0.14), 1))
		b.add_theme_stylebox_override("hover", UiTheme.flat(Color(0.12, 0.2, 0.38, 0.75), 16, UiTheme.ACCENT, 1))
		b.add_theme_stylebox_override("pressed", UiTheme.flat(Color(0.2, 0.3, 0.55, 0.85), 16))
	var h := HBoxContainer.new(); h.set_anchors_preset(Control.PRESET_FULL_RECT); h.mouse_filter = Control.MOUSE_FILTER_IGNORE; h.add_theme_constant_override("separation", 18); h.offset_left = 22; h.offset_right = -22; b.add_child(h)
	var ic := MenuFx.icon(icon, Color.WHITE if primary else Color(0.8, 0.88, 1.0)); ic.custom_minimum_size = Vector2(34, 34); ic.size_flags_vertical = Control.SIZE_SHRINK_CENTER; h.add_child(ic)
	var l := Label.new(); l.add_theme_font_size_override("font_size", 28 if primary else 25); l.size_flags_horizontal = Control.SIZE_EXPAND_FILL; l.mouse_filter = Control.MOUSE_FILTER_IGNORE; l.vertical_alignment = VERTICAL_ALIGNMENT_CENTER; h.add_child(l)
	b.pressed.connect(cb); _menu_rows.append({"lab": l, "ar": ar}); return b

func _build_menu() -> void:
	menu_root = Control.new(); menu_root.name = "Menu"; menu_root.set_anchors_preset(Control.PRESET_FULL_RECT); menu_root.mouse_filter = Control.MOUSE_FILTER_IGNORE; ui_root.add_child(menu_root)
	MenuFx.grade(menu_root); _vig = MenuFx.vignette(menu_root); MenuFx.embers(menu_root); MenuFx.letterbox(menu_root)
	var mg := MarginContainer.new(); mg.set_anchors_preset(Control.PRESET_FULL_RECT)
	for k in ["left", "right"]: mg.add_theme_constant_override("margin_" + k, 64)
	for k in ["top", "bottom"]: mg.add_theme_constant_override("margin_" + k, 40)
	menu_root.add_child(mg)
	var hb := HBoxContainer.new(); hb.add_theme_constant_override("separation", 40); mg.add_child(hb)
	# ---- عمود القائمة (يمين في العربية / يسار في غيرها) والمشهد الحي حرّ في الجهة الأخرى ----
	var lc := VBoxContainer.new(); lc.size_flags_horizontal = Control.SIZE_EXPAND_FILL; lc.size_flags_stretch_ratio = 0.8; lc.alignment = BoxContainer.ALIGNMENT_CENTER; lc.add_theme_constant_override("separation", 9); hb.add_child(lc)
	var free := Control.new(); free.size_flags_horizontal = Control.SIZE_EXPAND_FILL; free.size_flags_stretch_ratio = 1.2; free.mouse_filter = Control.MOUSE_FILTER_IGNORE; hb.add_child(free)
	var tagrow := HBoxContainer.new(); tagrow.add_theme_constant_override("separation", 12); lc.add_child(tagrow)
	for cc in [UiTheme.ACCENT2, Color(0.35, 0.6, 1.0)]:
		var bar := ColorRect.new(); bar.color = cc; bar.custom_minimum_size = Vector2(46, 6); bar.size_flags_vertical = Control.SIZE_SHRINK_CENTER; tagrow.add_child(bar)
	var tag := Label.new(); tag.text = "RED  VS  BLUE"; tag.add_theme_font_size_override("font_size", 20); tag.add_theme_color_override("font_color", UiTheme.MUTED); tagrow.add_child(tag)
	var tstack := Control.new(); tstack.custom_minimum_size = Vector2(0, 92); lc.add_child(tstack)
	var tcols := [Color(1.0, 0.25, 0.3, 0.8), Color(0.3, 0.55, 1.0, 0.8), Color.WHITE]
	for i in 3:
		var tl := Label.new(); tl.text = "WARZONE"; tl.text_direction = Control.TEXT_DIRECTION_LTR; tl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; tl.clip_text = true; tl.add_theme_font_size_override("font_size", 74); tl.add_theme_color_override("font_color", tcols[i]); tl.set_anchors_preset(Control.PRESET_FULL_RECT); tl.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
		if i == 2: tl.material = MenuFx.shine_material(); tl.add_theme_color_override("font_outline_color", Color(0, 0, 0, 0.55)); tl.add_theme_constant_override("outline_size", 8); _title = tl
		else: _title_fx.append(tl)
		tstack.add_child(tl)
	var sp0 := Control.new(); sp0.custom_minimum_size = Vector2(0, 6); lc.add_child(sp0)
	var rows: Array = []
	var b_sp := _menu_row("user", "لعب فردي", func(): _open(_sp_ov), true); lc.add_child(b_sp); rows.append(b_sp)
	var b_on := _menu_row("globe", "لعب أونلاين", func(): lan.show_online()); lc.add_child(b_on); rows.append(b_on)
	var b_host := _menu_row("host", "إنشاء غرفة LAN", func(): lan.show_host()); lc.add_child(b_host); rows.append(b_host)
	var b_join := _menu_row("join", "الانضمام إلى LAN", func(): lan.show_join()); lc.add_child(b_join); rows.append(b_join)
	var b_lo := _menu_row("grid", "تجهيز السلاح", func(): _open(_loadout_ov)); lc.add_child(b_lo); rows.append(b_lo)
	var b_set := _menu_row("gear", "الإعدادات", func(): _open(_set_ov)); lc.add_child(b_set); rows.append(b_set)
	if not OS.has_feature("ios") and not OS.has_feature("web"):
		var b_exit := _menu_row("exit", "خروج", func(): _confirm_exit()); lc.add_child(b_exit); rows.append(b_exit)
	_ver_lab = Label.new(); _ver_lab.add_theme_font_size_override("font_size", 17); _ver_lab.add_theme_color_override("font_color", Color(0.55, 0.62, 0.8, 0.8))
	_lvl_lab = Label.new(); _lvl_lab.add_theme_font_size_override("font_size", 19); _lvl_lab.add_theme_color_override("font_color", Color(0.75, 0.85, 1.0)); lc.add_child(_lvl_lab)
	_lvl_bar = ProgressBar.new(); _lvl_bar.show_percentage = false; _lvl_bar.add_theme_font_size_override("font_size", 1); _lvl_bar.custom_minimum_size = Vector2(0, 6); _lvl_bar.max_value = 1.0
	_lvl_bar.add_theme_stylebox_override("background", UiTheme.flat(Color(1, 1, 1, 0.1), 4)); _lvl_bar.add_theme_stylebox_override("fill", UiTheme.flat(UiTheme.ACCENT, 4)); _lvl_bar.size_flags_vertical = Control.SIZE_SHRINK_CENTER; lc.add_child(_lvl_bar)
	lc.add_child(_ver_lab)
	_menu_items = [tagrow, tstack] + rows + [_lvl_lab, _lvl_bar, _ver_lab]
	# ---- شاشة «لعب فردي»: الخريطة + الصعوبة + النمط ثم ابدأ ----
	_sp_ov = _overlay("لعب فردي", 820)
	_map_lab = Label.new(); _map_lab.add_theme_font_size_override("font_size", 19); _map_lab.add_theme_color_override("font_color", UiTheme.MUTED); _sp_ov.add_child(_map_lab)
	var mc := PanelContainer.new(); mc.custom_minimum_size = Vector2(0, 150); _sp_ov.add_child(mc); _map_main = mc
	var mh := HBoxContainer.new(); mh.add_theme_constant_override("separation", 8); mc.add_child(mh)
	var prevb := _icon_btn("chev_a", Vector2(60, 0)); prevb.size_flags_vertical = Control.SIZE_EXPAND_FILL; mh.add_child(prevb)
	var midp := Control.new(); midp.size_flags_horizontal = Control.SIZE_EXPAND_FILL; midp.custom_minimum_size = Vector2(0, 124); midp.clip_contents = true; mh.add_child(midp)
	_map_strip = HBoxContainer.new(); _map_strip.set_anchors_preset(Control.PRESET_FULL_RECT); _map_strip.mouse_filter = Control.MOUSE_FILTER_IGNORE; midp.add_child(_map_strip)
	var shade := ColorRect.new(); shade.set_anchors_preset(Control.PRESET_FULL_RECT); shade.color = Color(0, 0, 0, 0.32); shade.mouse_filter = Control.MOUSE_FILTER_IGNORE; midp.add_child(shade)
	var tv := VBoxContainer.new(); tv.set_anchors_preset(Control.PRESET_FULL_RECT); tv.alignment = BoxContainer.ALIGNMENT_END; tv.mouse_filter = Control.MOUSE_FILTER_IGNORE; tv.offset_left = 14; tv.offset_right = -14; tv.offset_bottom = -8; midp.add_child(tv)
	_map_title = _glass_label("", 30); _map_title.mouse_filter = Control.MOUSE_FILTER_IGNORE; tv.add_child(_map_title)
	_map_meta = Label.new(); _map_meta.add_theme_font_size_override("font_size", 17); _map_meta.add_theme_color_override("font_color", Color(0.85, 0.9, 1.0, 0.85)); _map_meta.mouse_filter = Control.MOUSE_FILTER_IGNORE; tv.add_child(_map_meta)
	var gi := MenuFx.icon("grid", Color(1, 1, 1, 0.85)); gi.set_anchors_preset(Control.PRESET_TOP_RIGHT); gi.offset_left = -46; gi.offset_top = 10; gi.offset_right = -12; gi.offset_bottom = 44; midp.add_child(gi)
	var mbtn := Button.new(); mbtn.set_anchors_preset(Control.PRESET_FULL_RECT); mbtn.flat = true; mbtn.focus_mode = Control.FOCUS_NONE; mbtn.action_mode = BaseButton.ACTION_MODE_BUTTON_PRESS
	for st in ["normal", "hover"]: mbtn.add_theme_stylebox_override(st, StyleBoxEmpty.new())
	mbtn.add_theme_stylebox_override("pressed", UiTheme.flat(Color(1, 1, 1, 0.1), 20)); midp.add_child(mbtn)
	var nextb := _icon_btn("chev_b", Vector2(60, 0)); nextb.size_flags_vertical = Control.SIZE_EXPAND_FILL; mh.add_child(nextb)
	_chev = [prevb, nextb]
	prevb.pressed.connect(func(): _pick_map((map_idx + maps.size() - 1) % maps.size()))
	nextb.pressed.connect(func(): _pick_map((map_idx + 1) % maps.size()))
	_seg(_sp_ov, "الصعوبة", func(): return ["سهل", "عادي", "صعب"].map(func(x): return Settings.t(x)), func(): return diff, func(i): diff = i)
	_seg(_sp_ov, "النمط", func(): return ["فرق", "كل واحد ضد الكل"].map(func(x): return Settings.t(x)), func(): return 1 if ffa_pref else 0, func(i): ffa_pref = i == 1)
	_start_btn = Button.new(); _start_btn.custom_minimum_size = Vector2(0, 84); UiTheme.style_accent(_start_btn); UiTheme.juicy(_start_btn)
	var sh := HBoxContainer.new(); sh.set_anchors_preset(Control.PRESET_FULL_RECT); sh.alignment = BoxContainer.ALIGNMENT_CENTER; sh.mouse_filter = Control.MOUSE_FILTER_IGNORE; sh.add_theme_constant_override("separation", 18); _start_btn.add_child(sh)
	var pi := MenuFx.icon("play"); pi.custom_minimum_size = Vector2(36, 36); pi.size_flags_vertical = Control.SIZE_SHRINK_CENTER; sh.add_child(pi)
	_start_lab = Label.new(); _start_lab.add_theme_font_size_override("font_size", 36); _start_lab.mouse_filter = Control.MOUSE_FILTER_IGNORE; sh.add_child(_start_lab)
	_start_btn.pressed.connect(func(): (_sp_ov.get_meta("root") as Control).visible = false; _start_loading()); _sp_ov.add_child(_start_btn)
	# ---- شاشة اختيار الخرائط (شبكة بطاقات) + الإعدادات ----
	var pk := _overlay("اختر الخريطة", 1180)
	var sc := ScrollContainer.new(); sc.horizontal_scroll_mode = ScrollContainer.SCROLL_MODE_DISABLED; sc.custom_minimum_size = Vector2(0, 400); pk.add_child(sc)
	var gr := GridContainer.new(); gr.columns = 5; gr.add_theme_constant_override("h_separation", 14); gr.add_theme_constant_override("v_separation", 14); gr.size_flags_horizontal = Control.SIZE_EXPAND_FILL; sc.add_child(gr)
	for i in maps.size():
		var c := _map_card(i); c.size_flags_horizontal = Control.SIZE_EXPAND_FILL; gr.add_child(c); _map_cards.append(c)
	_map_picker = pk
	mbtn.pressed.connect(func(): _open(pk))
	_set_ov = _build_settings_screen()
	_refresh()
	Patcher.boot_ok()

func _confirm_exit() -> void:
	get_tree().quit()

func _build_pause() -> void:
	pause_root = Control.new(); pause_root.name = "Pause"; pause_root.set_anchors_preset(Control.PRESET_FULL_RECT); pause_root.mouse_filter = Control.MOUSE_FILTER_IGNORE; ui_root.add_child(pause_root); _bg_layer(pause_root, true)
	var cc := CenterContainer.new(); cc.set_anchors_preset(Control.PRESET_FULL_RECT); pause_root.add_child(cc)
	var vb := _card(cc, 620)
	_pause_title = Label.new(); _pause_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; _pause_title.add_theme_font_size_override("font_size", 44); vb.add_child(_pause_title)
	over_label = Label.new(); over_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; over_label.add_theme_font_size_override("font_size", 34); over_label.add_theme_color_override("font_color", UiTheme.ACCENT2); vb.add_child(over_label)
	_settings_rows(vb)
	_res_btn = Button.new(); _res_btn.custom_minimum_size = Vector2(0, 80); _res_btn.add_theme_font_size_override("font_size", 30); UiTheme.style_accent(_res_btn); UiTheme.juicy(_res_btn); _res_btn.pressed.connect(resume); vb.add_child(_res_btn)
	_loadout_ov = _build_loadout()
	var lb := Button.new(); lb.custom_minimum_size = Vector2(0, 72); lb.add_theme_font_size_override("font_size", 26); UiTheme.style_ghost(lb); UiTheme.juicy(lb); lb.pressed.connect(func(): _open(_loadout_ov)); lb.set_meta("ar", "تجهيز السلاح"); _loadout_btns.append(lb); vb.add_child(lb)
	_menu_btn = Button.new(); _menu_btn.custom_minimum_size = Vector2(0, 72); _menu_btn.add_theme_font_size_override("font_size", 26); UiTheme.style_ghost(_menu_btn); UiTheme.juicy(_menu_btn); _menu_btn.pressed.connect(_show_menu); vb.add_child(_menu_btn)

# شاشة تجهيز السلاح: الملحقات تنطبق على سلاح اللاعب في المباراة (تُفتح من القائمة الرئيسية وقائمة الإيقاف)
var _loadout_ov: VBoxContainer
var _loadout_btns: Array = []
func _build_loadout() -> VBoxContainer:
	var vb := _overlay("تجهيز السلاح", 640, ui_root)
	for at in [["كاتم صوت (ارتداد أقل)", 1], ["منظار (تقريب وتصويب أدق)", 2], ["مخزن موسّع (+40% ذخيرة)", 4]]:
		var bit: int = at[1]
		_toggle(vb, at[0], func(): return (Settings.attach & bit) != 0, func(b): Settings.attach = (Settings.attach | bit) if b else (Settings.attach & ~bit); _wmod.clear())
	var note := _glass_label("", 18, Color(0.7, 0.76, 0.86)); note.set_meta("ar", "الملحقات لا تؤثر على الشوتغن والقاذف"); note.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART; vb.add_child(note); _loadout_btns.append(note)
	return vb

func _build_board() -> void:
	board_root = Control.new(); board_root.name = "Board"; board_root.set_anchors_preset(Control.PRESET_FULL_RECT); board_root.visible = false; board_root.mouse_filter = Control.MOUSE_FILTER_STOP; ui_root.add_child(board_root)
	var dim := ColorRect.new(); dim.color = Color(0.03, 0.05, 0.09, 0.82); dim.set_anchors_preset(Control.PRESET_FULL_RECT); board_root.add_child(dim)
	var cc := CenterContainer.new(); cc.set_anchors_preset(Control.PRESET_FULL_RECT); board_root.add_child(cc)
	var vb := _card(cc, 820)
	var hb := HBoxContainer.new(); vb.add_child(hb)
	board_title = Label.new(); board_title.add_theme_font_size_override("font_size", 36); board_title.size_flags_horizontal = Control.SIZE_EXPAND_FILL; board_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; hb.add_child(board_title)
	var x := Button.new(); MenuFx.attach_icon(x, "close", Color.WHITE, 14.0); x.custom_minimum_size = Vector2(60, 60); x.add_theme_font_size_override("font_size", 24); UiTheme.style_ghost(x); UiTheme.juicy(x); x.pressed.connect(func(): toggle_board(0)); hb.add_child(x)
	board_cols = HBoxContainer.new(); board_cols.add_theme_constant_override("separation", 22); vb.add_child(board_cols)

func _board_label(t: String, sz: int, col: Color, w := 0.0, al := HORIZONTAL_ALIGNMENT_LEFT) -> Label:
	var l := Label.new(); l.text = t; l.add_theme_font_size_override("font_size", sz); l.add_theme_color_override("font_color", col); l.horizontal_alignment = al
	if w > 0.0: l.custom_minimum_size = Vector2(w, 0)
	else: l.size_flags_horizontal = Control.SIZE_EXPAND_FILL; l.clip_text = true
	return l

func fill_board() -> void:
	for c in board_cols.get_children(): c.queue_free()
	for tm in (1 if ffa else 2):
		var col := VBoxContainer.new(); col.size_flags_horizontal = Control.SIZE_EXPAND_FILL; col.add_theme_constant_override("separation", 6); board_cols.add_child(col)
		var tc := Color(1.0, 0.42, 0.38) if tm == 0 else Color(0.42, 0.65, 1.0)
		var hd := HBoxContainer.new(); col.add_child(hd)
		hd.add_child(_board_label(Settings.t("كل واحد ضد الكل") if ffa else (Settings.t("الفريق الأحمر") if tm == 0 else Settings.t("الفريق الأزرق")), 26, tc))
		if not ffa: hd.add_child(_board_label(str(score[tm]), 30, tc, 60, HORIZONTAL_ALIGNMENT_RIGHT))
		var hh := HBoxContainer.new(); col.add_child(hh)
		hh.add_child(_board_label(Settings.t("اللاعب"), 16, Color(0.6, 0.68, 0.8)))
		hh.add_child(_board_label(Settings.t("القتل"), 16, Color(0.6, 0.68, 0.8), 54, HORIZONTAL_ALIGNMENT_CENTER))
		hh.add_child(_board_label(Settings.t("القتلى"), 16, Color(0.6, 0.68, 0.8), 54, HORIZONTAL_ALIGNMENT_CENTER))
		var arr: Array = []
		for f in fighters:
			if is_instance_valid(f) and (ffa or f.team == tm): arr.append(f)
		arr.sort_custom(func(a, b) -> bool: return a.kills > b.kills or (a.kills == b.kills and a.deaths < b.deaths))
		for f in arr:
			var me: bool = f == player
			var rc := Color(1, 0.95, 0.55) if me else (Color(0.92, 0.95, 1.0) if f.alive else Color(0.55, 0.6, 0.68))
			var row := HBoxContainer.new(); col.add_child(row)
			row.add_child(_board_label(("★ " if me else "") + f.fname, 22, rc))
			row.add_child(_board_label(str(f.kills), 22, rc, 54, HORIZONTAL_ALIGNMENT_CENTER))
			row.add_child(_board_label(str(f.deaths), 22, rc, 54, HORIZONTAL_ALIGNMENT_CENTER))

func toggle_board(force := -1) -> void:
	if board_root == null: return
	var on := (not board_root.visible) if force < 0 else force == 1
	if on:
		board_title.text = Settings.t("لوحة النتائج"); fill_board(); board_t = 0.0
	board_root.visible = on
	if state == "play" or state == "over": hud.visible = not on

func _refresh() -> void:
	if _title == null: return
	_start_lab.text = Settings.t("ابدأ اللعب")
	var rtl0 := Settings.lang == 0
	for mr in _menu_rows:
		var ml: Label = mr["lab"]; ml.text = Settings.t(mr["ar"]); ml.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
	if _lvl_lab != null:
		var lv := Settings.level(); var a := Settings.xp_floor(lv); var b := Settings.xp_floor(lv + 1)
		_lvl_lab.text = "%s %d  ·  %d/%d" % [Settings.t("المستوى"), lv, Settings.xp - a, b - a]; _lvl_lab.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
		_lvl_bar.value = float(Settings.xp - a) / float(b - a)
	if _edit_btn != null: _edit_btn.text = Settings.t("تعديل مواضع وحجم الأزرار")
	if _ver_lab != null: _ver_lab.text = "%s  %s" % [Settings.t("رقم الإصدار"), Updater.version()]; _ver_lab.horizontal_alignment = HORIZONTAL_ALIGNMENT_LEFT
	for sd in _sliders:
		(sd["lab"] as Label).text = Settings.t(sd["ar"]); var sv: float = sd["get"].call(); (sd["sl"] as HSlider).set_value_no_signal(sv); (sd["vl"] as Label).text = (sd["fmt"] as String) % sv
	var tnames := ["عام", "الرسوميات", "التحكم"]
	for ti in _set_tabs.size():
		(_set_tabs[ti] as Button).text = Settings.t(tnames[ti]); _style_chip(_set_tabs[ti], ti == _set_tab); (_set_pages[ti] as Control).visible = ti == _set_tab
	for r in _rows:
		r["lab"].text = Settings.t(r["ar"])
		var o: Array = r["opts"].call(); var g: int = r["get"].call(); var chips: Array = r["chips"]
		for i in chips.size():
			(chips[i] as Button).text = str(o[i]); _style_chip(chips[i], i == g)
	if _pause_title != null:
		var ov := state == "over"
		_pause_title.text = Settings.t("انتهت المباراة" if ov else "إيقاف مؤقت"); _res_btn.text = Settings.t("مباراة جديدة" if ov else "متابعة"); _menu_btn.text = Settings.t("القائمة الرئيسية")
	for i in _map_cards.size():
		var pc: PanelContainer = _map_cards[i]; var on := i == map_idx
		pc.add_theme_stylebox_override("panel", UiTheme.flat(Color(0.2, 0.35, 0.75, 0.92) if on else Color(0.08, 0.1, 0.18, 0.82), 20, UiTheme.ACCENT if on else UiTheme.BORDER, 3 if on else 1, 12 if on else 0))
		(pc.find_child("nm", true, false) as Label).text = Settings.t(maps[i]["name"])
	for o in _overlays:
		var tl := o.get_meta("title") as Label; tl.text = Settings.t(tl.get_meta("ar"))
	for lb in _loadout_btns:
		if is_instance_valid(lb): (lb as Control).set("text", Settings.t(lb.get_meta("ar")))
	if _map_title != null:
		_map_lab.text = Settings.t("الخريطة"); _map_title.text = Settings.t(maps[map_idx]["name"])
		_map_meta.text = "%d × %d m" % [int(maps[map_idx]["W"]), int(maps[map_idx]["D"])]
		_map_main.add_theme_stylebox_override("panel", UiTheme.flat(Color(1, 1, 1, 0.07), 18, UiTheme.BORDER, 1, 10))
		for c in _map_strip.get_children(): c.queue_free()
		var th := _thumb(map_idx, 0); th.size_flags_horizontal = Control.SIZE_EXPAND_FILL; _map_strip.add_child(th)
	var rtl := Settings.lang == 0
	ui_root.layout_direction = Control.LAYOUT_DIRECTION_RTL if rtl else Control.LAYOUT_DIRECTION_LTR
	if _vig != null: (_vig.material as ShaderMaterial).set_shader_parameter("flip", 1.0 if rtl else 0.0)
	for c in _chev: (c as Control).queue_redraw(); for ch in (c as Control).get_children(): (ch as Control).queue_redraw()

# معاينة ثلاثية الأبعاد حيّة خلف القائمة (كاميرا تدور ببطء)
var prev_world: Node3D
var prev_cam: Camera3D
func _build_preview() -> void:
	if prev_world != null and is_instance_valid(prev_world): prev_world.queue_free()
	prev_world = Node3D.new(); prev_world.name = "Preview"; add_child(prev_world)
	var m: Dictionary = maps[map_idx]
	MapBuilder.build(m, prev_world)
	# القائمة: خلفية أخف على الأجهزة الضعيفة (بلا ظلال/توهج، دقة أقل) حتى تبقى الواجهة سلسة
	for n in prev_world.find_children("*", "DirectionalLight3D", true, false): (n as DirectionalLight3D).shadow_enabled = Settings.quality >= 3
	for n in prev_world.find_children("*", "WorldEnvironment", true, false):
		var we := n as WorldEnvironment
		if we.environment != null: we.environment.glow_enabled = false; we.environment.ssao_enabled = false
	prev_cam = Camera3D.new(); prev_cam.fov = 62.0; prev_cam.far = 600.0; prev_world.add_child(prev_cam); prev_cam.current = true
	_orbit(0.0)
	_menu_actors_build()

# جنود حيّون خلف القائمة (دمى شبكية: نفس الموديل والأنيميشن) يتقدّم الفريقان نحو بعضهما
var _actors: Array = []
func _menu_actors_build() -> void:
	_actors.clear()
	var m: Dictionary = maps[map_idx]; var W := float(m["W"]); var D := float(m["D"])
	for k in (6 if Settings.quality >= 2 else 4):
		var t := k & 1; var b := Bot.new(); b.game = self; b.team = t; b.fname = "M%d" % k; b.net_ctrl = true; b.alive = true
		prev_world.add_child(b)
		var lane := (float(k / 2) - 1.0) * D * 0.09
		b.set_meta("lane", lane); b.set_meta("ph", k * 1.7); b.set_meta("sx", -1.0 if t == 0 else 1.0); b.set_meta("w", W)
		b.global_position = Vector3(-b.get_meta("sx") * W * 0.11, 0.3, lane); b.net_pos = b.global_position
		_actors.append(b)

func _menu_actors_step() -> void:
	var tt := Time.get_ticks_msec() / 1000.0
	for a in _actors:
		var b := a as Bot
		if b == null or not is_instance_valid(b): continue
		var sx: float = b.get_meta("sx"); var W: float = b.get_meta("w"); var lane: float = b.get_meta("lane"); var ph: float = b.get_meta("ph")
		var u := fmod(tt * 0.045 + ph * 0.13, 1.0)             # 0→1 تقدّم من نقطة البدء نحو الوسط ثم يعيد
		var x := lerpf(-sx * W * 0.11, -sx * W * 0.015, u)
		var z := lane + sin(tt * 0.7 + ph) * 3.0
		b.net_pos = Vector3(x, 0.3, z); b.net_yaw = -sx * PI / 2.0   # يتحرك باتجاه sx على المحور x
		b.net_aim = 0.0
		# إطلاق نار على دفعات: ارتداد + وميض الفوهة + خط تتبّع نحو الخصم
		var cyc := fmod(tt * 1.3 + ph, 3.0)
		if cyc < 1.0 and fmod(tt * 9.0 + ph * 3.0, 1.0) < 0.12 and b.kick < 0.2:
			b.kick = 1.0
			if randf() < 0.5 and menu_shot == "": sfx_play("shot", b.muzzle_pos())
			var mp := b.muzzle_pos(); var dir := Vector3(sx, 0, 0).rotated(Vector3.UP, randf_range(-0.05, 0.05))
			var tr := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = Vector3(0.05, 0.05, 14.0); tr.mesh = bm
			var tm := StandardMaterial3D.new(); tm.albedo_color = Color(1.0, 0.8, 0.35, 0.9); tm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; tm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; tr.material_override = tm
			tr.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; prev_world.add_child(tr); tr.look_at_from_position(mp + dir * 8.0, mp + dir * 16.0, Vector3.UP)
			var tw := tr.create_tween(); tw.tween_property(tm, "albedo_color:a", 0.0, 0.09); tw.tween_callback(tr.queue_free)

func _orbit(t: float) -> void:
	if prev_cam == null or not is_instance_valid(prev_cam): return
	var m: Dictionary = maps[map_idx]; var r := minf(float(m["W"]), float(m["D"])) * 0.32
	var a := t * 0.12
	prev_cam.h_offset = 6.0; prev_cam.position = Vector3(cos(a) * r, 5.0 + r * 0.1, sin(a) * r)
	prev_cam.look_at(Vector3(0, 1.4, 0))

# حركة كاميرا سينمائية أثناء الافتتاحية: اقتراب منخفض سريع فوق الخريطة
func _cine(t: float) -> void:
	var m: Dictionary = maps[map_idx]; var r := minf(float(m["W"]), float(m["D"]))
	var k := clampf(t / 5.0, 0.0, 1.0); var a := -0.8 + t * 0.35
	var rad := lerpf(r * 0.5, r * 0.22, k); var h := lerpf(3.2, 9.0, k * k)
	prev_cam.position = Vector3(cos(a) * rad, h, sin(a) * rad); prev_cam.fov = lerpf(78.0, 58.0, k)
	prev_cam.look_at(Vector3(0, 1.6 + k * 2.0, 0))

var match_xp := 0
var _lvl_lab: Label
var _lvl_bar: ProgressBar
var _q_sig := ""
var _edit_btn: Button
var _edit_prev := {}
func start_layout_edit() -> void:
	_edit_prev = {"menu": menu_root.visible, "pause": pause_root.visible, "hud": hud.visible}
	menu_root.visible = false; pause_root.visible = false; hud.start_edit()
func finish_layout_edit() -> void:
	menu_root.visible = _edit_prev.get("menu", true); pause_root.visible = _edit_prev.get("pause", false); hud.visible = _edit_prev.get("hud", false)
	hud.queue_redraw()

func _on_settings() -> void:
	_refresh()
	# إعادة بناء المشهد/الدقة فقط إن تغيّر ما يخص الرسوميات (تبديل اللغة أو الصوت لا يعيد البناء)
	var sig := "%d|%d|%d|%s" % [Settings.quality, Settings.res_pct, Settings.fps_cap, Settings.battery]
	if sig != _q_sig: _q_sig = sig; apply_quality()

func _fade_in(c: Control) -> void:
	c.modulate.a = 0.0; var tw := c.create_tween(); tw.tween_property(c, "modulate:a", 1.0, 0.18)

# ---- افتتاحية سينمائية + دخول عناصر القائمة بتتابع + وميض عند تبديل الخريطة ----
func _play_intro() -> void:
	cine_t = 0.0; menu_root.modulate.a = 0.0
	MenuFx.intro(self, ui_root, func(): cine_t = -1.0; intro_done = true; menu_root.modulate.a = 1.0; menu_enter())

func menu_enter() -> void:
	menu_root.modulate.a = 1.0
	if menu_shot != "" or thumb_path != "": return
	var i := 0
	for n in _menu_items:
		var c := n as Control; c.modulate.a = 0.0; c.pivot_offset = c.size * 0.5; c.scale = Vector2(1.06, 1.06)
		var tw := c.create_tween(); tw.set_parallel(true)
		tw.tween_property(c, "modulate:a", 1.0, 0.45).set_delay(0.06 * i); tw.tween_property(c, "scale", Vector2.ONE, 0.5).set_delay(0.06 * i).set_trans(Tween.TRANS_QUART).set_ease(Tween.EASE_OUT)
		i += 1

func _flash() -> void:
	if menu_shot != "" or ui_root == null: return
	var f := ColorRect.new(); f.color = Color(1, 1, 1, 0.55); f.set_anchors_preset(Control.PRESET_FULL_RECT); f.mouse_filter = Control.MOUSE_FILTER_IGNORE; menu_root.add_child(f); menu_root.move_child(f, 1)
	var tw := f.create_tween(); tw.tween_property(f, "color:a", 0.0, 0.35); tw.tween_callback(f.queue_free)

func _menu_fade() -> void:
	if intro_done: _fade_in(menu_root)
	else: menu_root.modulate.a = 0.0

func _show_menu() -> void:
	if lan != null: lan.leave()
	overlay = false
	state = "menu"; menu_root.visible = true; _menu_fade(); pause_root.visible = false; board_root.visible = false; hud.visible = false; map_info.clear()
	Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; get_tree().paused = false
	if world != null: world.queue_free(); world = null
	for f in fighters: if is_instance_valid(f): f.queue_free()
	fighters.clear(); player = null; _refresh(); _build_preview()
	if intro_done: menu_enter()

func _set_paused(b: bool) -> void:
	get_tree().paused = b and lan.role == 0

func open_pause() -> void:
	if state != "play": return
	overlay = lan.role != 0
	state = "pause" if lan.role == 0 else "play"; pause_root.visible = true; over_label.text = ""; _fade_in(pause_root); _set_paused(true); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; hud.mouse_look = false
	_release_inputs(); _refresh()

# تفريغ كل المدخلات واللمسات العالقة (عند الإيقاف/نهاية المباراة) كي لا يبقى جويستيك أو إطلاق وهمي
func _release_inputs() -> void:
	inp["fire"] = false; inp["mv"] = Vector2.ZERO; inp["look"] = Vector2.ZERO; inp["ads"] = false; inp["sprint"] = false; inp["jump"] = false; inp["use"] = false; inp["seat"] = false; inp["gren"] = false; inp["crouch"] = false; inp["c4"] = false; inp["det"] = false; inp["drone"] = false; inp["tup"] = false; inp["tdn"] = false
	hud.reset_touch()

func resume() -> void:
	overlay = false
	if state == "over":  # بعد نهاية المباراة: الزر "مباراة جديدة" وليس متابعة المباراة المنتهية
		get_tree().paused = false
		if lan.role == 1: lan.host_restart()
		elif lan.role == 0: start_match()
		return
	state = "play"; pause_root.visible = false; get_tree().paused = false

# ---------------------------------------------------------------- بناء المباراة
func _start_loading() -> void:
	if ui_root.has_node("LoadOv"): return
	var ov := ColorRect.new(); ov.name = "LoadOv"; ov.color = Color(0.02, 0.03, 0.06, 0.0); ov.set_anchors_preset(Control.PRESET_FULL_RECT); ov.mouse_filter = Control.MOUSE_FILTER_STOP; ui_root.add_child(ov)
	var lb := Label.new(); lb.text = Settings.t("جارٍ تجهيز المعركة…"); lb.set_anchors_preset(Control.PRESET_CENTER); lb.grow_horizontal = Control.GROW_DIRECTION_BOTH; lb.grow_vertical = Control.GROW_DIRECTION_BOTH; lb.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER; lb.add_theme_font_size_override("font_size", 30); lb.modulate.a = 0.0; ov.add_child(lb)
	var bar := ColorRect.new(); bar.color = Color(0.31, 0.55, 1.0); bar.set_anchors_preset(Control.PRESET_CENTER); bar.size = Vector2(0, 4); bar.position = Vector2(-170, 40); bar.pivot_offset = Vector2.ZERO; ov.add_child(bar)
	var tw := ov.create_tween(); tw.set_parallel(true)
	tw.tween_property(ov, "color:a", 0.92, 0.35); tw.tween_property(lb, "modulate:a", 1.0, 0.35)
	tw.tween_property(bar, "size:x", 340.0, 0.8).set_delay(0.2)
	tw.chain().tween_callback(start_match)

func start_match() -> void:
	if ui_root != null and ui_root.has_node("LoadOv"): ui_root.get_node("LoadOv").queue_free()
	if prev_world != null and is_instance_valid(prev_world): prev_world.queue_free()
	prev_world = null; prev_cam = null
	if world != null: world.queue_free()
	for f in fighters: if is_instance_valid(f): f.queue_free()
	fighters.clear(); vehicles.clear()
	world = Node3D.new(); world.name = "World"; add_child(world)
	var m: Dictionary = maps[map_idx]
	map_info = MapBuilder.build(m, world); map_w = m["W"]; map_d = m["D"]
	_farm_ambience()
	ffa = ffa_pref and map_idx != 8
	score = [0, 0]; time_left = 600.0; time_cap = 600.0; match_t = 0.0; resp_t = 0.0; score_lim = 30
	player = Player.new(); player.game = self; player.team = 0; player.fname = Settings.t("اللاعب"); world.add_child(player)
	player.setup_weapon(0); fighters.append(player); player.respawn(spawn_point(0))
	for t in 2:
		for i in bots_per_team - (1 if t == 0 else 0):
			var b := Bot.new(); b.game = self; b.team = 1 if ffa else t; b.fname = "BOT%d" % (fighters.size()); b.acc = [0.09, 0.055, 0.03][diff]
			world.add_child(b); fighters.append(b); b.respawn(spawn_point(t))
	scenery = Node3D.new(); world.add_child(scenery); build_scenery(); apply_quality()
	air = map_idx == 8; jets.clear()
	if air:
		nav_ready = false; air_init()
	else:
		spawn_vehicles(m)
		nav_ready = false; nav_map = RID(); Nav.bake(self, m, world)
	menu_root.visible = false; pause_root.visible = false; board_root.visible = false; hud.visible = true; state = "play"
	hud.say(Settings.t("اختر سلاحك") if false else m["name"])

# مباراة LAN: role 1 مضيف (slot 0 = لاعب المضيف) أو 2 عميل (slot = خانتي). كل الخانات n؛ الفريق = رقم الخانة & 1
func start_lan_match(role: int, slot: int, cfg: Dictionary) -> void:
	if prev_world != null and is_instance_valid(prev_world): prev_world.queue_free()
	prev_world = null; prev_cam = null
	if world != null: world.queue_free()
	for f in fighters: if is_instance_valid(f): f.queue_free()
	fighters.clear()
	map_idx = int(cfg["map"]); if map_idx == 8: map_idx = 0   # حرب الجو لاعب واحد فقط حالياً
	ffa = bool(cfg.get("ffa", false))
	air = false; jets.clear(); world = Node3D.new(); world.name = "World"; add_child(world)
	var m: Dictionary = maps[map_idx]
	map_info = MapBuilder.build(m, world); map_w = m["W"]; map_d = m["D"]
	score = [0, 0]; score_lim = int(cfg["lim"]); var mins := int(cfg["mins"]); time_cap = mins * 60.0; time_left = time_cap if mins > 0 else 1.0e9; match_t = 0.0; resp_t = 0.0
	var n := int(cfg["n"]); var nbots := int(cfg["bots"])
	for i in n:
		if i == slot:
			player = Player.new(); player.game = self; player.team = i & 1; player.fname = Settings.t("اللاعب"); world.add_child(player)
			player.setup_weapon(0); fighters.append(player); player.respawn(spawn_point(player.team))
		else:
			var b := Bot.new(); b.game = self; b.team = i & 1; b.fname = "P%d" % i if role == 2 else "BOT%d" % i; b.acc = [0.09, 0.055, 0.03][diff]
			world.add_child(b); fighters.append(b)
			if role == 2: b.net_ctrl = true; b.net_pos = spawn_point(b.team); b.visible = false; b.alive = false   # دمية: الحالة تأتي من المضيف
			elif i > nbots: b.off = true; b.alive = false; b.visible = false; b.fname = "-"; b.global_position = Vector3(0, -50, 0)
			else: b.respawn(spawn_point(b.team))
	scenery = Node3D.new(); world.add_child(scenery); build_scenery(); apply_quality()
	menu_root.visible = false; pause_root.visible = false; for r in lan.screens(): r.visible = false
	board_root.visible = false; hud.visible = true; state = "play"; overlay = false; get_tree().paused = false
	hud.say(m["name"])

func foe(a: Fighter, b: Fighter) -> bool:
	return a != b and (ffa or a.team != b.team)

func _ffa_score() -> void:
	var best := 0
	for f in fighters:
		if is_instance_valid(f) and f != player: best = maxi(best, f.kills)
	score = [player.kills if player != null else 0, best]

func spawn_point(team: int) -> Vector3:
	if ffa: team = randi() & 1
	var arr: Array = maps[map_idx]["red"] if team == 0 else maps[map_idx]["blue"]
	var p: Array = arr[randi() % arr.size()]
	return Vector3(p[0], 0.3, p[1])

func random_point() -> Vector3:
	return Vector3(randf_range(-map_w * 0.45, map_w * 0.45), 0.3, randf_range(-map_d * 0.45, map_d * 0.45))

func random_weapon() -> int:
	return [0, 0, 1, 2, 4, 5, 6][randi() % 7]

func switch_weapon(f: Fighter, d: int) -> void:
	var order := [0, 1, 2, 5, 3, 4, 6, 7, 8]
	var i := order.find(f.wi); if i < 0: i = 0
	f.setup_weapon(order[(i + d + order.size()) % order.size()])
	if f is Player: (f as Player).rebuild_viewmodel(); hud.say(Settings.t(f.weapon()["name"]))

# ---------------------------------------------------------------- الإطلاق والضرر
# ملحقات السلاح للاعب المحلي: كاتم (ارتداد أقل)، منظار (تقريب أكبر وتصويب أدق)، مخزن موسّع (+40% ذخيرة) — لا تغيّر الضرر فتبقى المباريات عادلة
var _wmod := {}
func mod_weapon(i: int) -> Dictionary:
	var a := Settings.attach
	if a == 0: return weapons[i]
	var key := i * 8 + a
	if _wmod.has(key): return _wmod[key]
	var w: Dictionary = (weapons[i] as Dictionary).duplicate()
	var k := String(w["kind"]); var heavy := k == "launcher" or k == "shotgun"
	if a & 1 and not heavy: w["recm"] = 0.65; w["hip"] = float(w["hip"]) * 0.9
	if a & 2 and not heavy:
		w["ads"] = float(w["ads"]) * 0.75
		if float(w["zoom"]) < 2.0: w["zoom"] = float(w["zoom"]) * 1.35
	if a & 4 and k != "launcher": w["mag"] = int(ceil(float(w["mag"]) * 1.4))
	_wmod[key] = w; return w

func hitscan(shooter: Fighter, from: Vector3, dir: Vector3, w: Dictionary, muz := Vector3.INF) -> void:
	if lan.role == 2 and shooter == player: lan.send_fire(from, dir, shooter.wi)   # العميل: المضيف يحسم الضرر
	if lan.role == 1: lan.send_fx(fighters.find(shooter), from, dir)
	var to := from + dir * 220.0
	var ex: Array = [shooter.get_rid()]
	if shooter.veh != null: ex.append((shooter.veh as Vehicle).hit_body.get_rid()); ex.append(shooter.veh.get_rid())
	var q := PhysicsRayQueryParameters3D.create(from, to, 7, ex)
	var r := get_world_3d().direct_space_state.intersect_ray(q)
	var endp := to
	if w["kind"] == "launcher" and not jets.is_empty():
		var bd := (r["position"] as Vector3).distance_to(from) if not r.is_empty() else 220.0
		for j in jets:
			var J := j as Jet
			if not J.alive or J.team == shooter.team: continue
			var pv := J.position - from; var tc := pv.dot(dir)
			if tc > 0.0 and tc < bd and (pv - dir * tc).length() < 6.5:
				_explode(shooter, from + dir * tc); _tracer(from + dir * 0.8, from + dir * tc); return
	if not r.is_empty():
		endp = r["position"]
		var c: Object = r["collider"]
		if w["kind"] == "launcher":
			_explode(shooter, endp)
		elif c is Fighter and foe(shooter, c as Fighter):
			var f := c as Fighter
			var d := from.distance_to(endp)
			var r0: float = w["range"][0]; var r1: float = w["range"][1]
			var k := lerpf(1.0, float(w["minMul"]), clampf((d - r0) / maxf(r1 - r0, 1.0), 0.0, 1.0))
			var head: bool = endp.y > f.global_position.y + 1.5
			f.take_damage(float(w["dmg"]) * k * (float(w["head"]) if head else 1.0), shooter, head)
			_puff(endp, r["normal"], Color(0.8, 0.75, 0.7, 0.5), 4)
			if shooter == player: hud.hitmark()
			elif lan.role == 1 and shooter is Bot and (shooter as Bot).human: lan.send_hit(fighters.find(shooter), head)
		elif c is StaticBody3D and (c as StaticBody3D).has_meta("veh"):
			var v: Vehicle = (c as StaticBody3D).get_meta("veh")
			if v.team < 0 or v.team != shooter.team: v.take_hit(float(w["dmg"]), int(r["shape"]), shooter)
			_spark(endp)
		else:
			_impact(endp, r["normal"], c)
	if shooter == player or from.distance_to(cam_pos()) < 60.0:
		var st: Vector3 = muz
		if st == Vector3.INF: st = (shooter as Fighter).muzzle_pos() if shooter.has_method("muzzle_pos") else from + dir * 0.8
		_tracer(st, endp); _bullet(st, endp)

# مؤثرات طلقة لاعب آخر على العميل (رسم فقط بلا ضرر)
func fx_shot(slot: int, from: Vector3, dir: Vector3) -> void:
	if slot < 0 or slot >= fighters.size(): return
	var f: Fighter = fighters[slot]
	if not is_instance_valid(f): return
	var to := from + dir * 220.0
	var r := get_world_3d().direct_space_state.intersect_ray(PhysicsRayQueryParameters3D.create(from, to, 3, [f.get_rid()]))
	var endp: Vector3 = r["position"] if not r.is_empty() else to
	if f is Bot: (f as Bot).kick = 1.0
	sfx_play("shot", from)
	if from.distance_to(cam_pos()) < 90.0:
		var st: Vector3 = (f as Bot).muzzle_pos() if f is Bot else from
		_tracer(st, endp); _bullet(st, endp)

func _explode(src: Fighter, p: Vector3) -> void:
	blast(src, p, 5.0, float(weapons[8]["dmg"]), 420.0)
	fx_blast(p, 0.7)

# انفجار عام: أذى للمقاتلين (بلا أذى للفريق إلا الذات) وللمركبات
func blast(src: Fighter, p: Vector3, R: float, pd: float, vd: float) -> void:
	sfx_play("boom", p)
	for f in fighters:
		if not is_instance_valid(f) or not f.alive or f.jet != null: continue
		var d: float = f.global_position.distance_to(p)
		if d < R and (foe(src, f) or f == src):
			f.take_damage(pd * pow(1.0 - d / R, 0.9), src, false)
	for v in vehicles:
		if not is_instance_valid(v) or v.dead: continue
		if v.team >= 0 and v.team == src.team and not (v.driver == src or v.gunner == src): continue
		var d := maxf(0.0, Vector2(v.global_position.x - p.x, v.global_position.z - p.z).length() - 1.6)
		if d < R + 1.5: v.take_damage(vd * pow(1.0 - d / (R + 1.5), 1.1), src)
	for j in jets.duplicate():
		var J := j as Jet
		if not is_instance_valid(J) or not J.alive or J.team == src.team: continue
		var dj := J.position.distance_to(p)
		if dj < R + 5.0: J.hurt(vd * 0.5 * (1.0 - dj / (R + 5.0)), src, true)
	_spark(p, 14)

# قذيفة مدفع الدبابة
func cannon_hit(src: Fighter, p: Vector3, from_v: Vehicle) -> void:
	blast(src, p, 6.5, 230.0, 420.0)
	fx_blast(p, 0.9)

# كرة نار + دخان + شظايا + وميض ضوئي
func fx_blast(p: Vector3, s: float) -> void:
	if world == null or Settings.quality < 1 and s < 0.9: return
	var ball := MeshInstance3D.new(); var sm := SphereMesh.new(); sm.radius = 1.0; sm.height = 2.0; sm.radial_segments = 12; sm.rings = 6; ball.mesh = sm
	var m := StandardMaterial3D.new(); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.albedo_color = Color(1, 0.6, 0.2, 0.9); m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; m.blend_mode = BaseMaterial3D.BLEND_MODE_ADD; ball.material_override = m
	ball.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(ball); ball.global_position = p; ball.scale = Vector3.ONE * 0.3 * s
	var tw := create_tween(); tw.set_parallel(true)
	tw.tween_property(ball, "scale", Vector3.ONE * 3.2 * s, 0.35).set_ease(Tween.EASE_OUT)
	tw.tween_property(m, "albedo_color:a", 0.0, 0.5)
	tw.chain().tween_callback(ball.queue_free)
	if Settings.quality >= 2:
		var l := OmniLight3D.new(); l.light_color = Color(1, 0.65, 0.3); l.light_energy = 6.0 * s; l.omni_range = 18.0 * s; l.shadow_enabled = false; world.add_child(l); l.global_position = p + Vector3(0, 1.0, 0)
		var tl := create_tween(); tl.tween_property(l, "light_energy", 0.0, 0.5); tl.tween_callback(l.queue_free)
	var sp := CPUParticles3D.new(); sp.one_shot = true; sp.emitting = true; sp.amount = int(20 * s * [0.3, 0.6, 1.0, 1.2, 1.5][Settings.quality]) + 4; sp.lifetime = 2.4; sp.explosiveness = 0.9; sp.direction = Vector3.UP; sp.spread = 50.0
	sp.initial_velocity_min = 2.0 * s; sp.initial_velocity_max = 6.0 * s; sp.gravity = Vector3(0, 0.6, 0); sp.scale_amount_min = 1.2 * s; sp.scale_amount_max = 2.6 * s
	var qm := QuadMesh.new(); var pm := StandardMaterial3D.new(); pm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; pm.vertex_color_use_as_albedo = true; pm.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES; pm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; pm.cull_mode = BaseMaterial3D.CULL_DISABLED; qm.material = pm; sp.mesh = qm
	var g := Gradient.new(); g.set_color(0, Color(0.25, 0.22, 0.2, 0.85)); g.set_color(1, Color(0.1, 0.1, 0.1, 0.0)); sp.color_ramp = g
	sp.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(sp); sp.global_position = p
	get_tree().create_timer(3.0).timeout.connect(sp.queue_free)
	if s >= 0.9: _spark(p, 30)

func spawn_vehicles(m: Dictionary) -> void:
	if lan != null and lan.role != 0: return   # المركبات في اللعب الفردي (LAN لاحقاً)
	for vd in m["vehicles"]:
		var v := Vehicle.new(); world.add_child(v); v.setup(self, int(vd[3]), float(vd[0]), float(vd[1]), float(vd[2])); vehicles.append(v)

# ركوب/نزول: أقرب مركبة ضمن 2.8م من الجسم
func near_vehicle(f: Fighter) -> Vehicle:
	var best: Vehicle = null; var bd := 2.8
	for v in vehicles:
		if not is_instance_valid(v) or v.seat_for(f) < 0: continue
		var l: Vector3 = v.to_local(f.global_position)
		var dd := Vector2(maxf(0.0, absf(l.x) - float(v.P["hw"])), maxf(0.0, absf(l.z) - float(v.P["hl"]))).length()
		if dd < bd and l.y < 2.3: bd = dd; best = v
	return best

func try_use(f: Fighter) -> void:
	if air:
		if f.jet != null: air_eject(f as Player); return
		var J := near_jet(f)
		if J != null: air_board(f as Player, J); return
	if f.veh != null: (f.veh as Vehicle).leave(f); return
	var v := near_vehicle(f)
	if v != null: v.enter(f, v.seat_for(f))

func _spark(p: Vector3, n := 3) -> void:
	if Settings.quality < 1: return
	n = int(n * [0.3, 0.6, 1.0, 1.2, 1.6][Settings.quality])
	for i in n:
		var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = Vector3.ONE * 0.07; mi.mesh = bm
		var m := StandardMaterial3D.new(); m.albedo_color = Color(1, 0.7, 0.2); m.emission_enabled = true; m.emission = Color(1, 0.6, 0.1); mi.material_override = m
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi); mi.global_position = p
		var tw := create_tween(); tw.tween_property(mi, "global_position", p + Vector3(randf_range(-1, 1), randf_range(0.2, 1.2), randf_range(-1, 1)) * 0.6, 0.25); tw.tween_callback(mi.queue_free)

# أثر طلقة على سطح: ثقب داكن يتلاشى + غبار/شظايا صغيرة (حسب الجودة)
var _holes: Array = []
static var _hole_tex: GradientTexture2D
static var _hole_m: StandardMaterial3D
func _impact(p: Vector3, n: Vector3, c: Object) -> void:
	if world == null or Settings.quality < 1: return
	if n == Vector3.ZERO: n = Vector3.UP
	var metal := c is StaticBody3D and (c as StaticBody3D).has_meta("veh")
	if metal: _spark(p, 4)
	if _hole_m == null:
		_hole_tex = GradientTexture2D.new(); _hole_tex.fill = GradientTexture2D.FILL_RADIAL; _hole_tex.fill_from = Vector2(0.5, 0.5); _hole_tex.fill_to = Vector2(1.0, 0.5); _hole_tex.width = 32; _hole_tex.height = 32
		var g := Gradient.new(); g.colors = PackedColorArray([Color(0, 0, 0, 0.9), Color(0.03, 0.03, 0.03, 0.85), Color(0, 0, 0, 0)]); g.offsets = PackedFloat32Array([0.0, 0.42, 1.0]); _hole_tex.gradient = g
		_hole_m = StandardMaterial3D.new(); _hole_m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; _hole_m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; _hole_m.albedo_texture = _hole_tex; _hole_m.cull_mode = BaseMaterial3D.CULL_DISABLED; _hole_m.no_depth_test = false
	if Settings.quality >= 2:
		var mi := MeshInstance3D.new(); var qm := QuadMesh.new(); qm.size = Vector2.ONE * randf_range(0.11, 0.17); mi.mesh = qm; mi.material_override = _hole_m
		mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi)
		var up := Vector3.UP if absf(n.y) < 0.95 else Vector3.RIGHT
		mi.look_at_from_position(p + n * 0.012, p + n, up); mi.rotate_object_local(Vector3.FORWARD, randf() * TAU)
		_holes.append(mi)
		if _holes.size() > 70:
			var o = _holes.pop_front()
			if is_instance_valid(o): (o as Node).queue_free()
		var tw := mi.create_tween(); tw.tween_interval(14.0); tw.tween_callback(func(): _holes.erase(mi)); tw.tween_callback(mi.queue_free)
	_puff(p, n, Color(0.62, 0.58, 0.5, 0.55), 6)
	_spark(p, 2)

# نفثة غبار صغيرة تنفجر عن السطح
func _puff(p: Vector3, n: Vector3, col: Color, cnt: int) -> void:
	if world == null or Settings.quality < 1: return
	var sp := CPUParticles3D.new(); sp.one_shot = true; sp.emitting = true; sp.amount = maxi(2, int(cnt * [0.4, 0.7, 1.0, 1.3, 1.6][Settings.quality])); sp.lifetime = 0.55; sp.explosiveness = 1.0
	sp.direction = n; sp.spread = 38.0; sp.initial_velocity_min = 0.6; sp.initial_velocity_max = 1.8; sp.gravity = Vector3(0, -1.2, 0); sp.damping_min = 2.0; sp.damping_max = 3.0; sp.scale_amount_min = 0.6; sp.scale_amount_max = 1.2
	var qm := QuadMesh.new(); qm.size = Vector2(0.16, 0.16); var pm := StandardMaterial3D.new(); pm.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; pm.vertex_color_use_as_albedo = true; pm.billboard_mode = BaseMaterial3D.BILLBOARD_PARTICLES; pm.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; pm.albedo_texture = _hole_tex
	qm.material = pm; sp.mesh = qm
	var g := Gradient.new(); g.set_color(0, col); g.set_color(1, Color(col.r, col.g, col.b, 0.0)); sp.color_ramp = g
	var sc := Curve.new(); sc.add_point(Vector2(0, 0.5)); sc.add_point(Vector2(1, 1.8)); sp.scale_amount_curve = sc
	sp.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(sp); sp.global_position = p + n * 0.03
	get_tree().create_timer(1.0).timeout.connect(sp.queue_free)

# رصاصة مرئية (كبسولة نحاسية متوهجة تنطلق من الفوهة إلى نقطة الإصابة)
func _bullet(a: Vector3, b: Vector3) -> void:
	if Settings.quality < 1: return
	var l := a.distance_to(b)
	if l < 2.0: return
	var mi := MeshInstance3D.new(); var cm := CapsuleMesh.new(); cm.radius = 0.014; cm.height = 0.16; cm.radial_segments = 6; cm.rings = 2; mi.mesh = cm
	var m := StandardMaterial3D.new(); m.albedo_color = Color(1.0, 0.75, 0.3); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; mi.material_override = m
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi)
	mi.look_at_from_position(a, b, Vector3.UP); mi.rotate_object_local(Vector3.RIGHT, PI * 0.5)  # محور الكبسولة Y -> اتجاه الإطلاق
	var tw := create_tween(); tw.tween_property(mi, "global_position", b, clampf(l / 380.0, 0.02, 0.4)); tw.tween_callback(mi.queue_free)

# ظرف فارغ يُطرد من فتحة الإخراج ويسقط بتأثير الجاذبية
func eject_shell(p: Vector3, bs: Basis) -> void:
	if Settings.quality < 2 or world == null: return
	var mi := MeshInstance3D.new(); var cm := CylinderMesh.new(); cm.top_radius = 0.006; cm.bottom_radius = 0.007; cm.height = 0.045; cm.radial_segments = 6; mi.mesh = cm
	var m := StandardMaterial3D.new(); m.albedo_color = Color(0.85, 0.65, 0.2); m.metallic = 0.9; m.roughness = 0.35; mi.material_override = m
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi); mi.global_position = p
	var v := bs.x.normalized() * randf_range(1.6, 2.4) + bs.y.normalized() * randf_range(1.0, 1.8) + bs.z.normalized() * randf_range(0.2, 0.6)
	var spin := Vector3(randf_range(-9, 9), randf_range(-9, 9), randf_range(-9, 9))
	var tw := mi.create_tween(); tw.tween_method(func(t: float):
		if is_instance_valid(mi): mi.global_position = p + v * t + Vector3(0, -4.9 * t * t, 0); mi.rotation = spin * t, 0.0, 0.7, 0.7)
	tw.tween_callback(mi.queue_free)

func _tracer(a: Vector3, b: Vector3) -> void:
	var l := a.distance_to(b)
	if l < 1.0: return
	var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = Vector3(0.025, 0.025, l); mi.mesh = bm
	var m := StandardMaterial3D.new(); m.albedo_color = Color(1, 0.85, 0.4, 0.8); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; mi.material_override = m
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi); mi.look_at_from_position((a + b) * 0.5, b, Vector3.UP)
	var tw := create_tween(); tw.tween_property(m, "albedo_color:a", 0.0, 0.08); tw.tween_callback(mi.queue_free)

func on_kill(src: Fighter, victim: Fighter, head: bool) -> void:
	if src != null and src != victim:
		if ffa: _ffa_score()
		else: score[src.team] += 1
	var kn := (src.fname if src != null else Settings.t("سقوط"))
	hud.add_feed("%s  ✕  %s%s" % [kn, victim.fname, "  ★" if head else ""])
	if src != null and src != victim:
		var ms: int = int(src.get_meta("streak", 0)) + 1; src.set_meta("streak", ms)
		var lt := Time.get_ticks_msec() / 1000.0; var multi: int = (int(src.get_meta("multi", 0)) + 1) if lt - float(src.get_meta("lastk", -9.0)) < 4.0 else 1
		src.set_meta("multi", multi); src.set_meta("lastk", lt)
		if src == player:
			match_xp += 15 if head else 10
			if Settings.add_xp(15 if head else 10): hud.say(Settings.t("مستوى جديد!") + " " + str(Settings.level()))
			var sm := {3: "ثلاث قتلات متتالية!", 5: "خمس قتلات - لا يُوقف!", 7: "سلسلة مرعبة x7", 10: "أسطورة! عشر قتلات"}
			var mm := {2: "قتل مزدوج", 3: "قتل ثلاثي", 4: "قتل رباعي"}
			if sm.has(ms): hud.say(Settings.t(sm[ms]))
			elif mm.has(multi): hud.say(Settings.t(mm[multi]))
			else: hud.say(Settings.t("تصويبة رأس!") if head else victim.fname)
	victim.set_meta("streak", 0); victim.set_meta("multi", 0)
	if false: pass
	if lan.role == 1: lan.send_feed("%s  ✕  %s%s" % [kn, victim.fname, "  ★" if head else ""])
	if victim == player: resp_t = 3.0; Ads.player_died()
	else:
		if victim is Bot and not air: (victim as Bot).play_death(src.global_position if src != null else victim.global_position)
		get_tree().create_timer(2.2).timeout.connect(func(): if is_instance_valid(victim) and not victim.alive: victim.visible = false)
		var hum := victim is Bot and (victim as Bot).net_ctrl
		get_tree().create_timer(3.4 if hum else 2.6).timeout.connect(func():
			if is_instance_valid(victim) and state != "menu" and not (victim as Bot).off:
				if air: air_spawn(victim)
				elif hum: lan.respawn_human(victim as Bot)
				else: (victim as Bot).respawn(spawn_point(victim.team)))
	if score[0] >= score_lim or score[1] >= score_lim: _end_match()

func _end_match() -> void:
	if state == "over": return
	var my_t: int = player.team if player != null else 0
	var won: bool = true
	if ffa:
		for f in fighters:
			if is_instance_valid(f) and player != null and f.kills > player.kills: won = false
	else: won = score[my_t] >= score[1 - my_t]
	var gain := (50 if won else 20); match_xp += gain; Settings.add_xp(gain); Settings.save()
	Ads.match_ended()
	state = "over"; overlay = false; pause_root.visible = true; _set_paused(true); Input.mouse_mode = Input.MOUSE_MODE_VISIBLE; hud.mouse_look = false; _release_inputs(); _refresh()
	if ffa:
		var top: Fighter = null
		for f in fighters:
			if is_instance_valid(f) and (top == null or f.kills > top.kills): top = f
		over_label.text = Settings.t("الفائز") + ": " + (top.fname if top != null else "-")
	else: over_label.text = Settings.t("فاز الفريق الأحمر") if score[0] >= score[1] else Settings.t("فاز الفريق الأزرق")
	over_label.text += "   +%d XP" % match_xp; match_xp = 0
	toggle_board(1); board_title.text = over_label.text

# ---------------------------------------------------------------- الجودة والمشاهد
# دقة ديناميكية: في الوضع التلقائي تُخفَّض الدقة عند هبوط الإطارات وتُرفع عند الفائض (لا بكسلات زائدة تسبّب لاق)
var dyn_scale := 1.0
var _dyn_t := 0.0
var _dyn_frames := 0
func _apply_scale() -> void:
	var vp := get_viewport()
	var sz := Vector2i(vp.get_visible_rect().size * vp.get_final_transform().get_scale()) if vp != null else Vector2i(1280, 720)
	var base := Settings.res_scale(DisplayServer.window_get_size() if DisplayServer.window_get_size().x > 0 else sz)
	var sc := clampf(base * (dyn_scale if Settings.res_pct == 0 else 1.0), 0.4, 1.0)
	if state == "menu" and Settings.quality < 2: sc = minf(sc, 0.7)
	if absf(vp.scaling_3d_scale - sc) > 0.004: vp.scaling_3d_scale = sc
	var ms: int = [Viewport.MSAA_DISABLED, Viewport.MSAA_2X, Viewport.MSAA_4X][Settings.msaa(sc)]
	if vp.msaa_3d != ms: vp.msaa_3d = ms

func _dyn_update(dt: float) -> void:
	if Settings.res_pct != 0 or state != "play" or DisplayServer.get_name() == "headless": _dyn_t = 0.0; _dyn_frames = 0; return
	_dyn_t += dt; _dyn_frames += 1
	if _dyn_t < 0.6: return
	var fps := float(_dyn_frames) / _dyn_t; _dyn_t = 0.0; _dyn_frames = 0
	var hz := DisplayServer.screen_get_refresh_rate(); if hz <= 0.0: hz = 60.0
	var target := minf(float(Settings.FPS_CAPS[Settings.fps_cap]), hz)
	var old := dyn_scale
	if fps < target * 0.88: dyn_scale = maxf(dyn_scale - 0.07, 0.6)
	elif fps > target * 0.97 and dyn_scale < 1.0: dyn_scale = minf(dyn_scale + 0.025, 1.0)
	if dyn_scale != old: _apply_scale()

func apply_quality() -> void:
	var vp := get_viewport()
	_apply_scale()
	vp.use_taa = false
	if map_info.has("sun") and is_instance_valid(map_info["sun"]) and world != null:
		(map_info["sun"] as DirectionalLight3D).shadow_enabled = Settings.shadows()
		var th: Dictionary = map_info["theme"]; var env: Environment = map_info["env"]
		var k := Settings.fog_k()
		env.fog_depth_begin = float(th["fogN"]) * k; env.fog_depth_end = float(th["fogF"]) * k
		env.fog_mode = Environment.FOG_MODE_DEPTH; env.fog_depth_curve = 1.0; env.fog_density = 1.0
		env.glow_enabled = Settings.quality >= 3
	if world != null and scenery != null and is_instance_valid(scenery): build_scenery()

var _tree_shader: Shader
func _get_tree_shader() -> Shader:
	if _tree_shader == null:
		_tree_shader = Shader.new()
		_tree_shader.code = "shader_type spatial;\nuniform vec3 col : source_color = vec3(0.15,0.4,0.15);\nuniform float y0 = 0.0;\nvoid vertex(){ float ph = INSTANCE_CUSTOM.x; float h = max(VERTEX.y + y0, 0.0); float s = sin(TIME*1.25+ph)*0.09 + sin(TIME*3.1+ph*2.0)*0.025; VERTEX.x += s*h*0.35; VERTEX.z += s*h*0.2; }\nvoid fragment(){ ALBEDO = col; ROUGHNESS = 1.0; }\n"
	return _tree_shader

func build_scenery() -> void:
	for c in scenery.get_children(): c.queue_free()
	var m: Dictionary = maps[map_idx]
	var th: Dictionary = m["theme"]
	var snow := map_idx == 3; var desert := map_idx in [1, 4, 5, 7]
	var nt := Settings.trees()
	if nt > 0 and map_idx < 8:
		var pts := _tree_points(m, nt)
		if pts.size() > 0:
			var kind := 1 if snow else (2 if map_idx in [1, 4, 5] else 0)
			var tmm := MultiMesh.new(); tmm.transform_format = MultiMesh.TRANSFORM_3D; tmm.use_colors = true; tmm.use_custom_data = true
			tmm.mesh = TreeFx.mesh(kind); tmm.instance_count = pts.size()
			var trng := RandomNumberGenerator.new(); trng.seed = 99 + map_idx
			for i in pts.size():
				var p: Vector3 = pts[i]; var s := p.y * trng.randf_range(0.9, 1.25)
				tmm.set_instance_transform(i, Transform3D(Basis.from_euler(Vector3(0, trng.randf() * TAU, 0)).scaled(Vector3(s, s * trng.randf_range(0.9, 1.15), s)), Vector3(p.x, 0, p.z)))
				tmm.set_instance_color(i, Color.WHITE); tmm.set_instance_custom_data(i, Color(trng.randf() * 6.28, trng.randf(), 0, 0))
			var tmi := MultiMeshInstance3D.new(); tmi.multimesh = tmm; tmi.material_override = TreeFx.mat(0.7 if snow else 0.0); scenery.add_child(tmi)
	var nw := 0 if DesertFx.is_real(m) else Settings.windows()   # الواجهات صارت بالشيدر (كل الجودات)
	if nw > 0 and map_idx < 8:
		var dark: Array = []; var lit: Array = []
		var used := 0
		for bx in m["boxes"]:
			if used >= nw: break
			var bw: float = bx[3] - bx[0]; var bd: float = bx[5] - bx[2]; var bh: float = bx[4] - bx[1]
			if bh < 4.0 or bx[1] > 2.0 or maxf(bw, bd) > 50.0 or minf(bw, bd) < 2.5: continue
			var cx: float = (bx[0] + bx[3]) * 0.5; var cz: float = (bx[2] + bx[5]) * 0.5
			for f in 4:
				if used >= nw: break
				var zf := f < 2; var face: float = bx[2] if f == 0 else (bx[5] if f == 1 else (bx[0] if f == 2 else bx[3]))
				var ln := bw if zf else bd; var cnt := maxi(1, int(ln / 2.6)); var step := ln / cnt
				for i2 in cnt:
					var wy: float = bx[1] + 1.6
					while wy < bx[4] - 1.2 and used < nw:
						var o := (i2 + 0.5) * step - ln * 0.5
						var pos := Vector3(cx + o, wy + 0.7, face + (-0.03 if f == 0 else 0.03)) if zf else Vector3(face + (-0.03 if f == 2 else 0.03), wy + 0.7, cz + o)
						var t := Transform3D(Basis.from_scale(Vector3(1.1, 1.4, 0.08) if zf else Vector3(0.08, 1.4, 1.1)), pos)
						if ((i2 * 7 + int(wy * 3) + map_idx) % 5) == 0: lit.append(t)
						else: dark.append(t)
						used += 1; wy += 3.2
		_win_mm(dark, Color(0.1, 0.2, 0.32), false); _win_mm(lit, Color(0.95, 0.85, 0.5), true)

func _win_mm(arr: Array, c: Color, emit: bool) -> void:
	if arr.is_empty(): return
	var mm := MultiMesh.new(); mm.transform_format = MultiMesh.TRANSFORM_3D; mm.mesh = BoxMesh.new(); mm.instance_count = arr.size()
	for i in arr.size(): mm.set_instance_transform(i, arr[i])
	var mi := MultiMeshInstance3D.new(); mi.multimesh = mm
	var mat := StandardMaterial3D.new(); mat.albedo_color = c; mat.roughness = 0.2; mat.metallic = 0.3
	if emit: mat.emission_enabled = true; mat.emission = c; mat.emission_energy_multiplier = 0.9
	mi.material_override = mat; mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; scenery.add_child(mi)

func _tree_points(m: Dictionary, nt: int) -> Array:
	var rng := RandomNumberGenerator.new(); rng.seed = 7919 * (map_idx + 7)
	var out: Array = []
	var W: float = m["W"]; var D: float = m["D"]
	var tries := 0
	while out.size() < nt and tries < 900:
		tries += 1
		var x := (rng.randf() - 0.5) * W * 0.96; var z := (rng.randf() - 0.5) * D * 0.96; var bad := false
		for bx in m["boxes"]:
			if x > bx[0] - 2.2 and x < bx[3] + 2.2 and z > bx[2] - 2.2 and z < bx[5] + 2.2 and bx[4] > 0.3: bad = true; break
		if not bad:
			for sp in m["red"] + m["blue"]:
				if (x - sp[0]) * (x - sp[0]) + (z - sp[1]) * (z - sp[1]) < 100.0: bad = true; break
		if bad: continue
		out.append(Vector3(x, 0.8 + rng.randf() * 0.6, z))
	return out

# ---------------------------------------------------------------- الحلقة
func _process(dt: float) -> void:
	_dyn_update(dt)
	if gyro_test and player != null and Engine.get_process_frames() % 60 == 0: print("GYROTEST yaw=", snappedf(player.yaw, 0.01), " pitch=", snappedf(player.pitch, 0.01))
	if board_root != null and board_root.visible and state == "play":
		board_t += dt
		if board_t > 0.6: board_t = 0.0; fill_board()
	if state == "menu" and prev_cam != null and thumb_path == "":
		if cine_t >= 0.0: cine_t += dt; _cine(cine_t)
		else: _orbit(Time.get_ticks_msec() / 1000.0)
		_menu_actors_step()
		var tt := Time.get_ticks_msec() / 1000.0; var gl := 3.0 + 1.5 * sin(tt * 1.3) + (9.0 if fmod(tt, 7.0) < 0.1 else 0.0)
		for k in _title_fx.size(): (_title_fx[k] as Label).offset_left = (-gl if k == 0 else gl); (_title_fx[k] as Label).offset_right = (-gl if k == 0 else gl)
		if dbg_intro_at >= 0.0 and cine_t >= dbg_intro_at: get_viewport().get_texture().get_image().save_png(menu_shot); get_tree().quit(0)
	if thumb_path != "":
		_mf += 1
		if state == "menu" and _mf == 5:
			_orbit(14.0 + map_idx * 3.0); ui_root.visible = false
			for n in prev_world.get_children():
				if n is WorldEnvironment: (n as WorldEnvironment).environment.fog_enabled = false
			if map_idx == 8:
				prev_cam.position = Vector3(-75, 45, 40); prev_cam.fov = 68.0; prev_cam.look_at(Vector3(-15, 55, -30))
				for k in 4:
					var pj := Jet.make(self, k & 1, prev_world); pj.alive = false; pj.yaw = -0.6 + k * 0.35; pj.pitch = 0.08; pj.roll = 0.5 - k * 0.3
					pj.position = Vector3(-50 + k * 22, 52 + (k % 2) * 8, -10 - k * 14); pj._apply_tf()
			if map_idx == 0:
				var mw: float = maps[0]["W"]; var md: float = maps[0]["D"]
				prev_cam.position = Vector3(-mw * 0.42, 5.2, md * 0.42); prev_cam.fov = 80.0; prev_cam.look_at(Vector3(mw * 0.05, 0.6, -md * 0.05))
		if _mf == 25:
			var im := get_viewport().get_texture().get_image(); im.resize(512, 288, Image.INTERPOLATE_LANCZOS); im.save_png(thumb_path); get_tree().quit(0)
	if menu_shot != "":
		if dbg_picker and _map_picker != null: _open(_map_picker)
		if dbg_loadout and _loadout_ov != null: _open(_loadout_ov)
		if dbg_settings and _set_ov != null: _open(_set_ov)
		if dbg_sp and _sp_ov != null: _open(_sp_ov)
		_mf += 1
		if (_mf == 8 and dbg_setlang >= 0) or (_mf == 16 and dbg_setlang2 >= 0):
			for r in _rows:
				if r["ar"] == "اللغة": (r["chips"][dbg_setlang if _mf == 8 else dbg_setlang2] as Button).pressed.emit(); break
		if _mf == 14 and dbg_editui: Settings.btn_pos["fire"] = [0.5, 0.5]; start_layout_edit()
		if _mf == 14 and dbg_lanhost: lan.show_host()
		if _mf == 14 and dbg_online: lan.show_online()
		if _mf == 30 and dbg_intro_at < 0.0:
			get_viewport().get_texture().get_image().save_png(menu_shot); get_tree().quit(0)
	var vs := get_viewport().get_visible_rect().size
	for c in [hud, ui_root]:
		if c != null and c.size != vs: c.position = Vector2.ZERO; c.size = vs

func _physics_process(dt: float) -> void:
	if state != "play": return
	time += dt; match_t += dt
	if lan.role != 2:
		time_left -= dt
		if time_left <= 0.0: _end_match()
		if player != null and not player.alive:
			resp_t -= dt
			if resp_t <= 0.0:
				if air: air_spawn(player)
				else: player.respawn(spawn_point(player.team))
		if air and player != null and player.alive and player.jet == null:
			foot_t += dt; _air_foot()
	if cine_mode and player != null:
		_cine_director(dt); return
	if shot_path != "":
		test_frames += 1
		inp["mv"] = Vector2(0, -0.3)
		if dbg_botcam and fighters.size() > 3:  # كاميرا ثالثة تتابع بوتاً من الجانب (لفحص حركة الجري والإطلاق)
			var bt: Fighter = fighters[3]; player.global_position = Vector3(0, 80, 0); player.velocity = Vector3.ZERO
			var side := bt.global_transform.basis.x * 2.4 + bt.global_transform.basis.z * -1.6 + Vector3(0, 1.3, 0)
			player.cam.global_position = bt.global_position + side; player.cam.look_at(bt.global_position + Vector3(0, 1.05, 0)); player.gun_parts.visible = false; player.arm_r.visible = false; player.arm_l.visible = false
		if dbg_vehcam >= 0 and dbg_vehcam < vehicles.size():
			var vv: Vehicle = vehicles[dbg_vehcam]
			var off := vv.global_transform.basis.x * 5.2 + vv.global_transform.basis.z * -4.6
			player.global_position = vv.global_position + off + Vector3(0, 0.05, 0); player.velocity = Vector3.ZERO
			(player as Player).yaw = atan2(off.x, off.z); (player as Player).pitch = -0.1; player.gun_parts.visible = false; player.arm_r.visible = false; player.arm_l.visible = false
		if dbg_botcam and test_frames == 120 and fighters.size() > 3:
			(fighters[3] as Bot).alive = false; (fighters[3] as Bot).play_death(fighters[3].global_position + Vector3(0, 0, -3))
		if dbg_look != 0.0 and test_frames >= 5 and test_frames < 140: (player as Player).pitch = deg_to_rad(dbg_look)
		if dbg_board and test_frames == 100:
			for i in fighters.size(): fighters[i].kills = (i * 7) % 11; fighters[i].deaths = (i * 5) % 7
			toggle_board(1)
		if test_frames == 149 and OS.get_cmdline_user_args().has("--perf"):
			var cnt := {}
			var stack: Array = [self]
			while not stack.is_empty():
				var nd: Node = stack.pop_back()
				if nd is MeshInstance3D or nd is MultiMeshInstance3D:
					var an: Node = nd
					while an.get_parent() != null and an.get_parent() != world and an.get_parent() != self: an = an.get_parent()
					var key := str(an.get_class()) + ":" + str(an.name).substr(0, 14) + (":" + str(an.get_script().resource_path.get_file()) if an.get_script() != null else "")
					cnt[key] = int(cnt.get(key, 0)) + 1
				stack.append_array(nd.get_children())
			var keys := cnt.keys(); keys.sort_custom(func(a, b): return cnt[a] > cnt[b])
			for k in keys.slice(0, 8): print("  MESHES ", k, " ", cnt[k])
			print("PERF scale=", snappedf(get_viewport().scaling_3d_scale, 0.01), " msaa=", get_viewport().msaa_3d, " map=", map_idx, " draws=", int(Performance.get_monitor(Performance.RENDER_TOTAL_DRAW_CALLS_IN_FRAME)), " objs=", int(Performance.get_monitor(Performance.RENDER_TOTAL_OBJECTS_IN_FRAME)), " prims=", int(Performance.get_monitor(Performance.RENDER_TOTAL_PRIMITIVES_IN_FRAME)), " nodes=", int(Performance.get_monitor(Performance.OBJECT_NODE_COUNT)), " phys=", int(Performance.get_monitor(Performance.PHYSICS_3D_ACTIVE_OBJECTS)))
		if test_frames == 150:
			get_viewport().get_texture().get_image().save_png(shot_path); print("SHOT saved"); get_tree().quit(0)
		return
	if lan_test != "":
		test_frames += 1
		if state == "play" and lan_test.begins_with("join:"): inp["mv"] = Vector2(0, -1); inp["look"] = Vector2(1, 0); inp["fire"] = (test_frames / 120) % 2 == 0   # يطلق نصف الوقت
		if test_frames % 150 == 0 or (test_frames == lan_frames and lan_test.begins_with("join:") or (test_frames == 1300 and not dedicated and lan_test == "host")):
			var hum := 0; var info := []
			for i in fighters.size():
				var b := fighters[i] as Bot
				if b != null and b.human: hum += 1; info.append("%d@%s" % [i, str(b.global_position.snapped(Vector3(1, 1, 1)))])
			var net := ""
			if dedicated and lan.multiplayer.multiplayer_peer is ENetMultiplayerPeer:
				var hc: ENetConnection = (lan.multiplayer.multiplayer_peer as ENetMultiplayerPeer).host
				net = " out_kBps=%.1f in_kBps=%.1f" % [hc.pop_statistic(ENetConnection.HOST_TOTAL_SENT_DATA) / 1024.0 / 2.5, hc.pop_statistic(ENetConnection.HOST_TOTAL_RECEIVED_DATA) / 1024.0 / 2.5]
			if dedicated: print("DED f=", test_frames, net, " humans=", hum, " fighters=", fighters.size(), " proc_ms=", snappedf(Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0, 0.01), " phys_ms=", snappedf(Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0, 0.01), " fps=", Engine.get_frames_per_second())
			else: print("LANTEST ", lan_test.get_slice(":", 0), " role=", lan.role, " state=", state, " slot=", lan.my_slot, " humans=", hum, " ", info, " me=", (str(player.global_position.snapped(Vector3(1, 1, 1))) if player != null else "-"), " fighters=", fighters.size(), " score=", score)
			if (test_frames == lan_frames and lan_test.begins_with("join:") or (test_frames == 1300 and not dedicated and lan_test == "host")): get_tree().quit(0)
		return
	if to_test and air and player != null:
		at_f += 1
		if at_f == 5:
			var sj: Jet = null
			for j in jets: if (j as Jet).spare and (j as Jet).team == player.team: sj = j; break
			if player.jet != null: air_eject(player as Player)
			player.global_position = sj.position + Vector3(6, 0.2, 0); near = sj
			air_board(player as Player, sj); at_j = sj
		if at_f > 5 and is_instance_valid(at_j):
			inp["tup"] = at_f < 200
			inp["mv"] = Vector2(0, 1.0 if (at_j.vel.length() > 60.0 and at_j.position.y < 150.0) else 0.0)
			if at_f % 60 == 0: print("TO f=", at_f, " y=", snappedf(at_j.position.y, 0.1), " v=", snappedf(at_j.vel.length(), 0.1), " th=", snappedf(at_j.th, 0.01), " pitch=", snappedf(at_j.pitch, 0.01), " gnd=", at_j.gnd, " alive=", at_j.alive)
		if at_f == 1500: get_tree().quit(0)
		return
	if air_test and air:
		at_f += 1
		if at_f == 1: print("AT start")
		if at_f == 100:
			for j in jets.duplicate(): if j.pilot != null and j.pilot != player: (j as Jet).pilot.jet = null; jet_die(j, null)
			at_j = Jet.make(self, 0); at_j.pilot = fighters[3]; at_j.position = Vector3(600, 150, 0); at_j.yaw = -1.5708; at_j.vel = Vector3(105, 0, 0); at_j.th = 0.7; jets.append(at_j)
		if at_f > 100 and at_f % 120 == 0 and is_instance_valid(at_j): print("AT x=", int(at_j.position.x), " y=", int(at_j.position.y), " yaw=", snappedf(at_j.yaw, 0.01), " roll=", snappedf(at_j.roll, 0.01), " v=", int(at_j.speed()))
		if at_f == 190 and not player.alive: air_spawn(player)
		if at_f == 200: player.spawn_prot = 20.0; inp["use"] = true
		if at_f == 230: print("AT eject: jet=", player.jet != null, " wi=", player.wi, " pos=", player.global_position.snapped(Vector3.ONE), " alive=", player.alive)
		if at_f == 900: print("AT foot_t=", snappedf(foot_t, 0.1), " near=", near_jet(player) != null)
		if at_f == 910 and near_jet(player) != null: inp["use"] = true
		if at_f == 960: print("AT board: jet=", player.jet != null, " th=", (player.jet.th if player.jet != null else -1.0))
		if at_f == 1200: get_tree().quit(0)
	if fall_test and not air:
		ft_f += 1; var pf := player as Player
		if ft_f == 100: pf.spawn_prot = 0.0; pf.global_position += Vector3(0, 25.0, 0); pf.velocity = Vector3.ZERO; print("FT start hp=", pf.hp)
		if ft_f > 100: pf.spawn_prot = 0.0
		if ft_f == 102 or ft_f == 110 or ft_f == 130: print("FT y=", snappedf(pf.global_position.y, 0.1), " vy=", snappedf(pf.velocity.y, 0.1), " alive=", pf.alive, " st=", state)
		if ft_f == 700: print("FT after 9m drop: hp=", int(pf.hp), " alive=", pf.alive, " deaths=", pf.deaths); get_tree().quit(0)
	if gren_test:
		gt_f += 1
		var pl := player as Player
		pl.spawn_prot = 5.0; pl.drone_cd = 0.0 if gt_f < 466 else pl.drone_cd
		if gt_f >= 400 and gt_f < 460: inp["crouch"] = true
		if gt_f == 30: inp["gren"] = true
		if gt_f == 460: print("GT after gren=", pl.gren, " crouch_t=", snappedf(pl.crouch_t, 0.01), " camy=", snappedf(pl.cam.position.y, 0.01), " nodes=", get_tree().get_nodes_in_group("x").size())
		if gt_f == 465: inp["drone"] = true
		if gt_f == 470 or gt_f == 500: print("GT d? ", pl.drone != null, " cd=", pl.drone_cd, " veh=", pl.veh, " t=", (pl.drone.t if pl.drone != null else -1.0), " alive=", pl.alive)
		if gt_f > 466 and gt_f < 560: inp["mv"] = Vector2(0, -1); inp["fire"] = false
		if gt_f == 560: print("GT drone=", pl.drone != null, " dpos=", pl.drone.global_position.snapped(Vector3(0.1, 0.1, 0.1)) if pl.drone != null else "-", " cur=", get_viewport().get_camera_3d() == (pl.drone.cam if pl.drone != null else null)); inp["fire"] = true
		if gt_f == 575: print("GT after boom drone=", pl.drone != null, " cd=", snappedf(pl.drone_cd, 0.1), " cam=", get_viewport().get_camera_3d() == pl.cam)
		if gt_f == 580: get_tree().quit(0)
	if veh_test >= 0:
		test_frames += 1
		var vv: Vehicle = vehicles[veh_test]
		if test_frames == 5: player.global_position = vv.to_global(Vector3(-3.5 if vv.vtype == 0 else -3.9, 0.3, 0)); inp["use"] = true
		if test_frames == 12: print("VT entered=", player.veh != null, " seat=", player.veh_seat if player.veh != null else -1, " team=", vv.team)
		if test_frames > 20 and test_frames < 220: inp["mv"] = Vector2(0.0, -1.0); inp["look"] = Vector2(0.4, 0) if test_frames > 100 else Vector2.ZERO
		if test_frames > 150 and test_frames < 215 and vv.vtype == 1: inp["fire"] = true
		if test_frames == 100: print("VT t=100 speed=", snappedf(vv.speed, 0.1), " pos=", vv.global_position.snapped(Vector3(0.1, 0.1, 0.1)), " cam=", player.cam.global_position.snapped(Vector3(0.1, 0.1, 0.1)))
		if test_frames == 220: print("VT t=220 speed=", snappedf(vv.speed, 0.1), " pos=", vv.global_position.snapped(Vector3(0.1, 0.1, 0.1)), " hp=", int(vv.hp), " turret=", snappedf(vv.ty, 0.01), " h=", snappedf(vv.h, 0.01)); inp["mv"] = Vector2.ZERO; inp["fire"] = false; inp["use"] = true
		if test_frames == 240: print("VT exited=", player.veh == null, " pos=", player.global_position.snapped(Vector3(0.1, 0.1, 0.1)), " camY=", player.cam.position.y); get_tree().quit(0)
		if test_frames == 200 and veh_shot != "": get_viewport().get_texture().get_image().save_png(veh_shot)
		return
	if selftest:
		test_frames += 1
		if not (gren_test and gt_f > 460): inp["fire"] = true; inp["mv"] = Vector2(0, -1); inp["look"] = Vector2.ZERO if gyro_test else Vector2(3, 0)
		if test_frames == 20:  # نهاية المباراة ثم "مباراة جديدة": يجب أن تبدأ مباراة نظيفة
			hud.touches[0] = {"role": "stick", "origin": Vector2.ZERO}; score[0] = score_lim; _end_match()
			var ok1 := state == "over" and get_tree().paused and hud.touches.is_empty() and _res_btn.text == Settings.t("مباراة جديدة")
			resume()
			var ok2 := state == "play" and not get_tree().paused and score == [0, 0] and not pause_root.visible and fighters.size() == 10
			print("OVERTEST ", "ok" if (ok1 and ok2) else "FAIL %s %s" % [ok1, ok2])
		if air and test_frames % 300 == 0:
			var a := []
			for j in jets: a.append("t%d%s p%.0f y%.0f v%.0f r%.2f" % [(j as Jet).team, "P" if (j as Jet).pilot != null else "-", (j as Jet).position.x, (j as Jet).position.y, (j as Jet).speed(), (j as Jet).roll])
			print("AIR f=", test_frames, " n=", jets.size(), " score=", score, " ", a)
		if test_frames == 1800:
			for v in vehicles: print("VEH type=", v.vtype, " team=", v.team, " driver=", (v.driver.fname if v.driver != null else "-"), " gunner=", (v.gunner.fname if v.gunner != null else "-"), " hp=", int(v.hp), " moved=", snappedf(v.global_position.distance_to(v.home), 0.1), " dead=", v.dead)
			if nav_ready:
				var pa := NavigationServer3D.map_get_path(nav_map, Vector3(-60, 0, 0), Vector3(60, 0, 0), true)
				print("NAV ready path_pts=", pa.size(), " straight=", 120, " len=", snappedf(Vector3(-60, 0, 0).distance_to(pa[0]) if pa.size() > 0 else 0.0, 0.1))
			else: print("NAV not ready")
			print("SELFTEST ok map=", maps[map_idx]["name"], " fighters=", fighters.size(), " score=", score, " player_hp=", player.hp, " ammo=", player.ammo)
			get_tree().quit(0)

# ---------------------------------------------------------------- حرب الجو (خريطة 8): مقاتلات F-35
func air_init() -> void:
	foot_t = 0.0
	for f in fighters: air_spawn(f)
	for k in 4: _jet_ground(k / 2, 6 + k % 2)
	hud.say(Settings.t("دمّر 30 طائرة معادية بالمدفع"))

func _jet_ground(tm: int, slot: int) -> void:
	var arr: Array = maps[map_idx]["blue"] if tm != 0 else maps[map_idx]["red"]
	var sp: Array = arr[slot % arr.size()]
	var J := Jet.make(self, tm); J.yaw = 1.5708 if tm != 0 else -1.5708; J.position = Vector3(sp[0], 0.0, sp[1]); J.th = 0.0; J.spare = true; J.gnd = true; J.pilot = null
	J._apply_tf(); jets.append(J)

func air_spawn(f: Fighter) -> void:
	var tm := f.team; var J := Jet.make(self, tm)
	J.yaw = 1.5708 if tm != 0 else -1.5708
	J.position = Vector3((1.0 if tm != 0 else -1.0) * (map_w * 0.5 - 150.0 - randf() * 70.0), 110.0 + randf() * 60.0, (randf() - 0.5) * map_d * 0.5)
	J.vel = Vector3(-sin(J.yaw), 0, -cos(J.yaw)) * 105.0; J.th = 0.7; J.pilot = f; J._apply_tf(); jets.append(J)
	f.hp = 100.0; f.alive = true; f.spawn_prot = 2.0; f.jet = J; f.collision_layer = 0
	if f is Player: (f as Player).enter_jet(J)
	else: f.visible = false; f.global_position = J.position

func near_jet(f: Fighter) -> Jet:
	var best: Jet = null; var bd := 18.0
	for j in jets:
		var J := j as Jet
		if not J.alive or J.pilot != null or J.team != f.team or not J.gnd or J.speed() > 8.0: continue
		var d := Vector2(J.position.x - f.global_position.x, J.position.z - f.global_position.z).length()
		if d < bd: bd = d; best = J
	return best

func air_board(pl: Player, J: Jet) -> void:
	J.pilot = pl; J.th = 1.0; J.vel = Vector3.ZERO; foot_t = 0.0; pl.enter_jet(J)
	hud.say(Settings.t("الدفع كامل — اسحب العصا للأسفل عند 150 كم/س للإقلاع"))

func air_eject(pl: Player) -> void:
	var J := pl.jet as Jet; if J == null: return
	var on_gnd := J.gnd and J.speed() < 10.0
	J.pilot = null; J.th = 0.0
	var pos := Vector3(J.position.x, 0.1, J.position.z)
	if on_gnd: pos += J.basis.x * 9.0; J.vel = Vector3.ZERO; hud.say(Settings.t("نزلت من الطائرة — لديك RPG"))
	else: hud.say(Settings.t("قفزت بالمظلة — الطائرة تحلّق بلا طيار"))
	pl.exit_jet(pos, J.yaw); pl.setup_weapon(8); pl.rebuild_viewmodel(); foot_t = 0.0

func _air_foot() -> void:
	if foot_t > 10.0 and near_jet(player) == null:
		var J := Jet.make(self, player.team); J.yaw = player.yaw; J.position = player.global_position + player.global_transform.basis.x * 12.0; J.position.y = 0.0
		J.th = 0.0; J.spare = true; J.gnd = true; J._apply_tf(); jets.append(J); foot_t = 0.0
		hud.say(Settings.t("وصلت طائرة بديلة بجانبك"))

func jet_tracer(a: Vector3, b: Vector3) -> void:
	var l := a.distance_to(b)
	if l < 2.0: return
	var mi := MeshInstance3D.new(); var bm := BoxMesh.new(); bm.size = Vector3(0.18, 0.18, l); mi.mesh = bm
	var m := StandardMaterial3D.new(); m.albedo_color = Color(1, 0.9, 0.4, 0.9); m.shading_mode = BaseMaterial3D.SHADING_MODE_UNSHADED; m.transparency = BaseMaterial3D.TRANSPARENCY_ALPHA; mi.material_override = m
	mi.cast_shadow = GeometryInstance3D.SHADOW_CASTING_SETTING_OFF; world.add_child(mi); mi.look_at_from_position((a + b) * 0.5, b, Vector3.UP)
	var tw := create_tween(); tw.tween_property(m, "albedo_color:a", 0.0, 0.1); tw.tween_callback(mi.queue_free)

func jet_die(J: Jet, by: Fighter) -> void:
	if not J.alive: return
	J.alive = false; jets.erase(J)
	var pos := J.position; var p := J.pilot; J.pilot = null
	fx_blast(pos, 2.4); sfx_play("boom", pos)
	for k in 6: fx_blast(pos + Vector3(randf_range(-5, 5), randf_range(-2, 3), randf_range(-5, 5)), 0.9)
	var jteam := J.team
	if J.spare: get_tree().create_timer(25.0).timeout.connect(func(): if air and state == "play": _jet_ground(jteam, 6 + randi() % 2))
	if p != null:
		p.alive = false; p.deaths += 1; p.jet = null; p.collision_layer = 2
		if p == player:
			player.exit_jet(Vector3(pos.x, maxf(pos.y, 0.5), pos.z), J.yaw, true); hud.say(Settings.t("أُسقطت طائرتك!")); resp_t = 5.0
		else:
			p.visible = false
			get_tree().create_timer(5.0).timeout.connect(func(): if is_instance_valid(p) and state == "play" and air and not p.alive: air_spawn(p))
	if by != null and by.team != J.team:
		by.kills += 1; score[by.team] += 1
		hud.add_feed("%s  ✕  F-35 (%s)" % [by.fname, p.fname if p != null else Settings.t("طائرة")])
		if by == player: hud.say("%s %d / %d" % [Settings.t("أسقطت طائرة!"), score[by.team], score_lim])
		if score[0] >= score_lim or score[1] >= score_lim: _end_match()
	J.queue_free()


# ---- مخرج سينمائي: لقطات تتبّع/مدار/رافعة/منخفضة فوق معركة حقيقية بين البوتات (للتصوير: --cine --write-movie) ----
func _cine_pick() -> Fighter:
	var best: Fighter = null; var bs := -1.0
	for f in fighters:
		var b := f as Bot
		if b == null or b.off or not b.alive or f == player: continue
		var sc := 0.0
		for g in fighters:
			var o := g as Bot
			if o == null or o.off or not o.alive or o.team == b.team: continue
			var d := b.global_position.distance_to(o.global_position)
			if d < 45.0: sc += 45.0 - d
		sc += randf() * 4.0
		if sc > bs: bs = sc; best = b
	return best

func _cine_director(dt: float) -> void:
	if cine_warm < 700:   # تسخين: نسرّع المحاكاة حتى تلتحم الفرق ثم نبدأ التصوير
		cine_warm += 1; Engine.time_scale = 6.0
		if cine_warm == 700: Engine.time_scale = 1.0; cine_f0 = Engine.get_frames_drawn(); print("CINE START ", cine_f0)
		player.global_position = Vector3(0, 80, 0); player.velocity = Vector3.ZERO; player.spawn_prot = 99.0; hud.visible = false; return
	var t := float(Engine.get_frames_drawn() - cine_f0) / 30.0
	player.global_position = Vector3(0, 80, 0); player.velocity = Vector3.ZERO; player.spawn_prot = 99.0; player.hp = 100.0
	hud.visible = false; player.gun_parts.visible = false; player.arm_r.visible = false; player.arm_l.visible = false
	if cine_bg:   # خلفية القائمة: دوران بطيء فوق ساحة المعركة
		if cine_cam == null: cine_cam = Camera3D.new(); cine_cam.far = 900.0; add_child(cine_cam); cine_cam.make_current()
		var kk := t / 14.0; var aa := -0.9 + t * 0.10; var rr := lerpf(34.0, 26.0, kk); var hh := lerpf(12.0, 7.5, kk)
		cine_cam.global_position = Vector3(cos(aa) * rr * 1.5, hh, sin(aa) * rr * 0.9); cine_cam.look_at(Vector3(0, 2.2, 0)); cine_cam.fov = lerpf(62.0, 50.0, kk)
		if t >= 14.0: get_tree().quit(0)
		return
	var seg := int(t / 3.0)
	if seg != cine_seg or cine_foc == null:
		cine_seg = seg; cine_foc = _cine_pick(); cine_ang = randf() * TAU
		Engine.time_scale = 0.4 if (seg % 5 == 1 or seg % 5 == 4) else 1.0
	if cine_foc == null: return
	var u := t - float(seg) * 3.0; var fp := cine_foc.global_position
	var fwd := -cine_foc.global_transform.basis.z; fwd.y = 0.0; fwd = fwd.normalized()
	var rt := Vector3(-fwd.z, 0, fwd.x); var up := Vector3.UP
	var pos := Vector3.ZERO; var look := Vector3.ZERO; var fov := 58.0
	match seg % 5:
		0: pos = fp - fwd * (3.4 - 0.25 * u) + rt * 0.85 + up * 1.55; look = fp + up * 1.35 + fwd * 5.0; fov = 62.0
		1:
			var a := cine_ang + u * 0.55; pos = fp + Vector3(cos(a), 0, sin(a)) * 4.6 + up * (0.9 + u * 0.15); look = fp + up * 1.2; fov = 52.0
		2: pos = fp - fwd * 15.0 + up * (11.0 + u * 1.8); look = fp + fwd * 9.0; fov = 66.0
		3: pos = fp - fwd * 8.0 + rt * 1.4 + up * 0.35 + fwd * (u * 1.8); look = fp + fwd * 14.0 + up * 1.5; fov = 78.0
		4: pos = fp + fwd * (4.0 + u * 2.4) + rt * 0.6 + up * 1.45; look = fp + up * 1.25; fov = 44.0
	pos.y = maxf(pos.y, 0.25)
	var rq := PhysicsRayQueryParameters3D.create(look, pos, 1); var rh := get_world_3d().direct_space_state.intersect_ray(rq)
	if not rh.is_empty(): pos = (rh["position"] as Vector3) + (look - pos).normalized() * 0.3
	pos += Vector3(sin(t * 3.1), sin(t * 4.3), sin(t * 2.7)) * 0.02   # اهتزاز كاميرا خفيف
	if cine_cam == null:
		cine_cam = Camera3D.new(); cine_cam.far = 900.0; add_child(cine_cam); cine_cam.make_current()
	cine_cam.global_position = pos; cine_cam.look_at(look); cine_cam.fov = fov
	if t >= 15.0: get_tree().quit(0)
