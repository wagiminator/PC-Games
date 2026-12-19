#!/usr/bin/env python3
"""CRANE DANCE: find the beats of every song (librosa) and write data/music/<song>.txt.
Line 1: "bpm <tempo> bar <index of the first downbeat>", then one line per beat: "<seconds> <accent> <offbeat accent>".
Accents are the onset strength of the percussive part at the beat and halfway to the next beat, relative to the song's mean.
The game builds its dance steps from these lines (charts are not stored)."""
import librosa, numpy as np, sys, os
SONGS = [("title", 72), ("stage1", 76), ("stage2", 84), ("stage3", 90), ("stage4", 96), ("stage5", 80)]
d = sys.argv[1] if len(sys.argv) > 1 else "data/music"
for name, bpm in SONGS:
    y, sr = librosa.load(os.path.join(d, name + ".mp3"), sr=22050, mono=True)
    yh, yp = librosa.effects.hpss(y)
    hop = 256
    o = librosa.onset.onset_strength(y=yp, sr=sr, hop_length=hop)
    lo = librosa.onset.onset_strength(y=yp, sr=sr, hop_length=hop, fmax=200)  # kick / low drum
    _, beats = librosa.beat.beat_track(onset_envelope=o, sr=sr, hop_length=hop, start_bpm=bpm, tightness=100)
    bt = librosa.frames_to_time(beats, sr=sr, hop_length=hop)
    fr = sr / hop
    def at(ts, env):
        i = np.clip(np.round(ts * fr).astype(int), 0, len(env) - 1)
        return np.array([env[max(0, k - 2):k + 3].max() for k in i]) / env.mean()
    acc = at(bt, o)
    half = at((bt[:-1] + bt[1:]) / 2, o); half = np.append(half, 0)
    low = at(bt, lo)
    bar = int(np.argmax([low[k::4].sum() for k in range(4)]))
    tempo = 60 / np.median(np.diff(bt))
    with open(os.path.join(d, name + ".txt"), "w") as f:
        f.write(f"bpm {tempo:.2f} bar {bar} length {len(y) / sr:.3f}\n")
        for t, a, h in zip(bt, acc, half): f.write(f"{t:.4f} {a:.2f} {h:.2f}\n")
    print(f"{name}: {tempo:.2f} BPM, {len(bt)} beats, first {bt[0]:.2f} s, bar phase {bar}")
