#!/usr/bin/env python3
"""CRANE DANCE: cut the crane calls out of the generated field recordings (ElevenLabs Music, see the README).
cut_calls.py RAW_DIR OUT_DIR – high-pass at 250 Hz, short fades, normalized, MP3 112 kbit/s mono."""
import sys, subprocess
import numpy as np, librosa, soundfile as sf, scipy.signal as sg
raw, out = sys.argv[1], sys.argv[2]
CUTS = {"call1": ("crane_field", 10.15, 11.7), "call2": ("crane_field", 14.75, 15.95), "call3": ("c_duet", 18.45, 19.6),
        "call4": ("c_duet", 9.8, 10.85), "call5": ("c_duet", 15.3, 16.0), "call6": ("crane_calls", 20.7, 21.75),
        "unison": ("crane_calls", 20.65, 23.95), "duet": ("c_duet", 15.2, 20.9), "flock": ("c_flock", 10.0, 27.5)}
for k, (n, a, b) in CUTS.items():
    y, sr = librosa.load(f"{raw}/{n}.mp3", sr=44100, offset=a, duration=b - a)
    y = sg.sosfilt(sg.butter(2, 250 / (sr / 2), "high", output="sos"), y)
    fi, fo = (int(1.5 * sr), int(2.5 * sr)) if k == "flock" else (int(0.02 * sr), int(0.08 * sr))
    y[:fi] *= np.linspace(0, 1, fi); y[-fo:] *= np.linspace(1, 0, fo)
    y = y / np.abs(y).max() * 0.89
    sf.write(f"/tmp/{k}.wav", y.astype(np.float32), sr)
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", f"/tmp/{k}.wav", "-ac", "1", "-c:a", "libvorbis", "-q:a", "4", f"{out}/{k}.ogg"], check=True)
