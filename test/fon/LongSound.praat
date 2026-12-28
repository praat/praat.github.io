writeInfoLine: "Testing `LongSound: Save as stereo WAV file`..."
@test: 27
@test: 60
@test: 110
@test: 120
@test: 180
@test: 205
for numberOfChannels to 8
	@testCompressed: "FLAC", numberOfChannels
endfor
@testCompressed: "highest quality MP3", 1
@testCompressed: "highest quality MP3", 2
appendInfoLine: "OK"

procedure test: duration
	appendInfoLine: duration, " seconds..."
	orig_float = Create Sound from formula: "sineWithNoise", 2, 0.0, duration, 44100,
	... ~ 1/2 * sin(2*pi*377*x) + randomGauss(0,0.1)
	nowarn Save as WAV file: "kanweg_orig.wav"
	removeObject: orig_float
	orig_16bit = Read from file: "kanweg_orig.wav"
	channel1 = Extract one channel: 1
	Save as WAV file: "kanweg_channel1.wav"
	Remove
	selectObject: orig_16bit
	channel2 = Extract one channel: 2
	Save as WAV file: "kanweg_channel2.wav"
	Remove
	channel1 = Open long sound file: "kanweg_channel1.wav"
	part = Extract part: 0.0, 1.0, "yes"
	channel2 = Open long sound file: "kanweg_channel2.wav"
	selectObject: channel1, channel2
	Save as stereo WAV file: "kanweg_stereo.wav"
	stereo = Read from file: "kanweg_stereo.wav"
	#
	# This failed in 6.1.07 and earlier but was corrected for 6.1.08.
	#
	assert objectsAreIdentical: stereo, orig_16bit ;   'duration'
	removeObject: stereo, orig_16bit
	selectObject: channel1
	partAfterWriting = Extract part: 0.0, 1.0, "yes"
	#
	# This would have failed in 6.1.07 if `Extract part` had used the internal buffer.
	#
	assert objectsAreIdentical: partAfterWriting, part ;   'duration'
	removeObject: channel1, channel2, part, partAfterWriting
endproc

#
# A FLAC or MP3 file has to give the same samples via `Open long sound file` as via `Read from file`.
#
procedure testCompressed: .format$, .numberOfChannels
	appendInfoLine: .format$, ", ", .numberOfChannels, " channels..."
	.original = Create Sound from formula: "noise", .numberOfChannels, 0.0, 3.0, 44100, ~ randomUniform (-0.1, 0.1) * row
	.file$ = if .format$ = "FLAC" then "kanweg.flac" else "kanweg.mp3" fi
	nowarn Save as '.format$' file: .file$
	.sound = Read from file: .file$
	.numberOfSamples = Get number of samples
	.longSound = nowarn Open long sound file: .file$
	#
	# All samples, and then a part that starts and ends in the middle of the file.
	#
	.all = Extract part: 0.0, 0.0, "yes"
	.n = Get number of samples
	assert .n = .numberOfSamples
	Formula: ~ self - object [.sound, row, col]
	.difference = Get absolute extremum: 0.0, 0.0, "none"
	assert .difference = 0.0   ; '.format$' '.numberOfChannels'
	selectObject: .longSound
	.part = Extract part: 1.0, 2.0, "yes"
	Formula: ~ self - object (.sound, x, row)
	.difference = Get absolute extremum: 0.0, 0.0, "none"
	assert .difference < 1e-9   ; '.format$' '.numberOfChannels'
	#
	# The 16-bit samples, which are also used for drawing and playing.
	#
	selectObject: .longSound
	Save as WAV file: "kanweg.wav"
	@compareWithWav: 0
	if .numberOfChannels = 2
		selectObject: .longSound
		Save left channel as WAV file: "kanweg.wav"
		@compareWithWav: 1
		selectObject: .longSound
		Save right channel as WAV file: "kanweg.wav"
		@compareWithWav: 2
	endif
	removeObject: .original, .sound, .longSound, .all, .part
	deleteFile: .file$
	deleteFile: "kanweg.wav"
endproc

procedure compareWithWav: .channel
	Read from file: "kanweg.wav"
	.n = Get number of samples
	assert .n = testCompressed.numberOfSamples
	Formula: ~ self - object [testCompressed.sound, if .channel = 0 then row else .channel fi, col]
	.difference = Get absolute extremum: 0.0, 0.0, "none"
	assert .difference < 1.01 / 32768   ; 'testCompressed.format$' channel '.channel'
	Remove
endproc
