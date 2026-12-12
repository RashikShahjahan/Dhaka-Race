extends Node
## The radio and effects are rendered from the supplied Dhaka Drive instruments.
## The 512-step score runs at 108 BPM, including its original stereo delay.
## Speech uses the game's own Bengali recordings and matching original text.

var conversations: Dictionary
var _voice_archive: FileAccess

const MOTOR_SCALE := {"cng": 1.63, "bike": 2.1, "bus": 0.74}
const HORN_SCALE := {"cng": 1.34, "bike": 1.53}
const GAIN_FLOOR := 0.00001
const EFFECTS := ["horn", "impact", "chime", "cycle", "step", "bus", "bird", "cup", "entry", "sip", "bite"]

var vehicle := "car"
var raining := false
var speech_duration := 0.0

var _motor: AudioStreamPlayer
var _road: AudioStreamPlayer
var _skid: AudioStreamPlayer
var _siren: AudioStreamPlayer
var _wind: AudioStreamPlayer
var _rain: AudioStreamPlayer
var _music: AudioStreamPlayer
var _speech: AudioStreamPlayer
var _effects: Dictionary = {}
var _players: Array[AudioStreamPlayer] = []
var _lines_left: Array = []
var _random := RandomNumberGenerator.new()
var _radio := true
var _muted := false
var _paused := false
var _foot := false
var _pace := 0.72
var _hit_cd := 0.0
var _horn_cd := 0.0
var _traffic_cd := 2.3


func _ready() -> void:
	_random.randomize()
	conversations = JSON.parse_string(FileAccess.get_file_as_string("res://audio/dialogue.json"))
	_voice_archive = FileAccess.open("res://audio/speech.bin", FileAccess.READ)
	_motor = _loop("motor.wav")
	_road = _loop("road.wav")
	_skid = _loop("skid.wav")
	_siren = _loop("siren.wav")
	_wind = _loop("wind.wav")
	_rain = _loop("rain.wav")
	_music = _loop("radio.ogg")
	_speech = _player()
	_speech.volume_linear = 0.93
	for effect in EFFECTS:
		var channel := _player()
		channel.stream = load("res://audio/%s.wav" % effect)
		_effects[effect] = channel
	_apply_pause()


func _player() -> AudioStreamPlayer:
	var player := AudioStreamPlayer.new()
	add_child(player)
	_players.append(player)
	return player


func _loop(filename: String) -> AudioStreamPlayer:
	var channel := _player()
	var clip: AudioStream = load("res://audio/" + filename)
	if clip is AudioStreamWAV:
		clip.loop_begin = 0
		clip.loop_end = roundi(clip.get_length() * clip.mix_rate)
		clip.loop_mode = AudioStreamWAV.LOOP_FORWARD
	elif clip is AudioStreamOggVorbis:
		clip.loop = true
	channel.stream = clip
	channel.volume_db = -80.0
	channel.play()
	return channel


func _apply_pause() -> void:
	for channel in _players:
		channel.stream_paused = _muted or _paused


func set_muted(enabled: bool) -> void:
	_muted = enabled
	if enabled and _speech:
		_speech.stop()
	_apply_pause()


func set_radio(enabled: bool) -> void:
	_radio = enabled


func _mix(channel: AudioStreamPlayer, gain: float, dt: float, tau: float) -> void:
	# Let unused effects finish fading, then spare the mixer their looping
	# samples. The radio keeps its place on the live timeline even when off.
	if channel.stream_paused:
		if gain == 0.0:
			return
		channel.stream_paused = false
	var level := lerpf(channel.volume_linear, gain, 1.0 - exp(-dt / tau))
	channel.volume_linear = maxf(GAIN_FLOOR, level)
	if gain == 0.0 and level <= GAIN_FLOOR and channel != _music:
		channel.stream_paused = true


func _rate(channel: AudioStreamPlayer, scale: float, dt: float, tau: float) -> void:
	channel.pitch_scale = lerpf(channel.pitch_scale, scale, 1.0 - exp(-dt / tau))


func update(
	dt: float, speed: float, throttle: float, drift: float, heat: int, foot: bool, paused: bool
) -> void:
	_foot = foot
	if paused != _paused:
		_paused = paused
		_apply_pause()
	if _paused or _muted:
		return
	_hit_cd -= dt
	_horn_cd -= dt
	_traffic_cd -= dt
	var speaking := _speech.playing
	var outside := 0.23 if speaking else 1.0
	var drive := 0.0 if foot or vehicle == "rickshaw" else outside
	var v := absf(speed)
	var gear := mini(4, floori(v / 10.0))
	var accel := clampf(throttle, 0.0, 1.0)
	var rev := minf(3.8, 1.0 + (v - 7.0 * gear) * 0.09 + 0.65 * accel)
	_rate(_motor, rev * float(MOTOR_SCALE.get(vehicle, 1.0)), dt, 0.13)
	_mix(_motor, drive * (0.054 + 0.061 * accel), dt, 0.08)
	_mix(_road, drive * minf(v / 36.0, 1.0) * 0.105, dt, 0.11)
	_mix(_skid, drive * clampf(drift, 0.0, 1.0) * 0.44, dt, 0.04)
	_rate(_skid, 0.8 + 0.011 * v, dt, 0.1)
	_mix(_siren, outside * (0.017 + 0.005 * heat) if heat > 0 else 0.0, dt, 0.42)
	_rate(_siren, 0.9 + 0.04 * heat, dt, 0.3)
	_mix(_wind, outside * (0.105 if foot else 0.068), dt, 0.55)
	_mix(_rain, outside * 0.36 if raining else 0.0, dt, 0.38)
	var level := 0.14 if foot else 0.44
	_mix(_music, level * outside if _radio else 0.0, dt, 0.045 if speaking or not _radio else 0.25)
	if foot and v > 0.35 and not speaking:
		_pace += dt * (1.82 + 0.256 * v) * minf(1.0, v / 1.25)
		if _pace >= 1.0:
			_pace = fmod(_pace, 1.0)
			_play("step", minf(0.23, 0.126 + 0.012 * v), _random.randf_range(0.87, 1.01))
	else:
		_pace = 0.72
	if not speaking and _traffic_cd <= 0.0:
		_traffic_cd = _random.randf_range(4.0, 10.0)
		match _random.randi_range(0, 3):
			0:
				_play("cycle", 0.115)
			1:
				_play("bus", 0.046, _random.randf_range(0.90, 1.0))
			2:
				_play("horn", 0.056, 1.34)
			3:
				if not raining:
					_play("bird", 0.036, _random.randf_range(0.91, 1.3))


func _play(key: String, gain: float, scale := 1.0) -> void:
	if _muted or _paused or not _effects.has(key):
		return
	var channel: AudioStreamPlayer = _effects[key]
	channel.volume_linear = gain
	channel.pitch_scale = scale
	channel.play()


func horn() -> void:
	if _foot or _horn_cd > 0.0:
		return
	_horn_cd = 0.25
	match vehicle:
		"rickshaw":
			_play("cycle", 0.23)
		"bus":
			_play("bus", 0.19)
		_:
			_play("horn", 0.19, float(HORN_SCALE.get(vehicle, 1.0)))


func collision() -> void:
	if _hit_cd <= 0.0:
		_hit_cd = 0.22
		_play("impact", 0.54, _random.randf_range(0.87, 1.13))


func chime() -> void:
	_play("chime", 0.30)


func activity(key: String) -> void:
	_play(key, 0.23)


func talk() -> String:
	# A single greeting when no full conversation is needed.
	if _lines_left.is_empty():
		_lines_left = conversations.groups.adult.duplicate()
	var id := int(_lines_left.pop_at(_random.randi_range(0, _lines_left.size() - 1)))
	var text: String = conversations.stories[id][0]
	speak(text, _random.randi_range(0, 1))
	return text


func speak(text: String, voice: int, pitch := 1.0) -> void:
	# Each phrase has two original MP3s. Seek directly to the requested clip
	# rather than decoding the entire 570-clip archive at startup.
	stop_speech()
	if not conversations.voices.has(text):
		return
	var entry: Array = conversations.voices[text][voice]
	_voice_archive.seek(int(entry[0]))
	var clip := AudioStreamMP3.load_from_buffer(_voice_archive.get_buffer(int(entry[1])))
	speech_duration = clip.get_length() / pitch
	if not _muted and not _paused:
		_speech.stream = clip
		_speech.pitch_scale = pitch
		_speech.play()


func stop_speech() -> void:
	_speech.stop()


func speaking() -> bool:
	return _speech.playing


# Stop before quitting so the audio server can finish its current mix.
func shutdown() -> void:
	for player in _players:
		player.stream_paused = false
		player.stop()


func _exit_tree() -> void:
	shutdown()
