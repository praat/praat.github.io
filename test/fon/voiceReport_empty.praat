# The pulse count must refer to the supplied PointProcess.
sound = Read from file: "examples/sounds/a.wav"
duration = Get total duration
pitch = To Pitch (raw cross-correlation): 0.0, 75.0, 600.0, 15, "no", 0.03, 0.45, 0.01, 0.35, 0.14
pulses = Create empty PointProcess: "empty", 0.0, duration
@checkPulses: 0.0, 0.0, 0
@checkPulses: 0.0, duration / 4, 0
selectObject: pulses
Add point: duration / 2
@checkPulses: 0.0, 0.0, 1
@checkPulses: 0.0, duration / 4, 0
selectObject: pulses
Remove point: 1
@checkPulses: 0.0, 0.0, 0
removeObject: sound, pitch, pulses

procedure checkPulses: .from, .to, .expected
    selectObject: sound, pitch, pulses
    .report$ = Voice report: .from, .to, 75.0, 600.0, 1.3, 1.6, 0.03, 0.45
    .count = extractNumber (.report$, "Number of pulses: ")
    assert .count = .expected
    assert extractNumber (.report$, "Number of periods: ") = 0
endproc
