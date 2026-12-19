#!/usr/bin/env python3
"""Pre-render the spoken lines of MOLE MAYHEM.

The browser version speaks through the Web Speech API, that is with a voice of the operating system. The native
version plays recordings instead, made once with the open Kokoro speech model (Apache 2.0, voice af_heart) and the
pitch and rate the game asks for: the pitch is shifted with rubberband (0.75 * 12 * log2(pitch) semitones, about as
far as Chrome's voices move), the rate is Kokoro's speed.

Writes data/voice/vNNN.mp3 and data/voice/index.txt with lines "file|pitch|rate|text".
Needs: pip install kokoro-onnx soundfile; kokoro-v1.0.int8.onnx and voices-v1.0.bin from
https://github.com/thewh1teagle/kokoro-onnx/releases (model-files-v1.0); rubberband and ffmpeg.

usage: make_voice.py <folder with the model files> <output data folder>
"""
import math, os, subprocess, sys, tempfile
import numpy as np, soundfile as sf
from kokoro_onnx import Kokoro

model, out = sys.argv[1], os.path.join(os.path.abspath(sys.argv[2]), "voice")
os.makedirs(out, exist_ok=True)
VOICE = "af_heart"

NAMES = ["Digby", "Mo", "Clod", "Burrows", "Nibs", "Tunnel", "Molly", "Pip", "Rufus", "Soot", "Velvet", "Grub", "Bramble", "Truffle", "Loam", "Clay",
         "Pebble", "Dusty", "Spade", "Root", "Mossy", "Basil", "Hazel", "Flint", "Gravel", "Cocoa", "Patch", "Wiggles", "Snout", "Biscuit", "Mudge", "Tater"]
TEAMS = ["Red Diggers", "Blue Burrowers", "Green Gophers", "Yellow Tunnelers"]

def lines():
    """(text, pitch, rate) of every A.say() in js/play.js"""
    L = []
    add = lambda texts, pitch=1.3, rate=1.0: L.extend((t, pitch, rate) for t in texts)
    add([n + ", your turn" for n in NAMES])
    add([t + " win!" for t in TEAMS])
    add(["Air strike!", "Sudden death!", "We give up!"])
    add(["Ouch!", "Oof!", "Hey!", "Ow!", "Help!", "Glub!", "Can't swim!"], 1.6)
    return L

k = Kokoro(os.path.join(model, "kokoro-v1.0.int8.onnx"), os.path.join(model, "voices-v1.0.bin"))
index = []
with tempfile.TemporaryDirectory() as tmp:
    for i, (text, pitch, rate) in enumerate(lines()):
        speak = text
        s, sr = k.create(speak, voice=VOICE, speed=rate, lang="en-us")
        s = np.asarray(s, dtype=np.float32)
        # trim silence, even loudness (RMS of the voiced part), no clipping
        on = np.where(np.abs(s) > 0.01)[0]
        if len(on): s = s[max(0, on[0] - int(sr * 0.02)):on[-1] + int(sr * 0.08)]
        voiced = s[np.abs(s) > 0.02]
        rms = math.sqrt(float(np.mean(voiced ** 2))) if len(voiced) else 0.1
        s = s * (0.16 / rms)
        s = s / max(1.0, float(np.max(np.abs(s))) / 0.95)
        a, b = os.path.join(tmp, "a.wav"), os.path.join(tmp, "b.wav")
        sf.write(a, s, sr)
        semis = 0.75 * 12 * math.log2(pitch)
        if abs(semis) > 0.05:
            subprocess.run(["rubberband", "-q", "-p", "%.3f" % semis, a, b], check=True)
            a = b
        name = "v%03d.mp3" % i
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", a, "-ac", "1", "-ar", "24000", "-b:a", "48k", os.path.join(out, name)], check=True)
        index.append("%s|%.2f|%.2f|%s" % (name, pitch, rate, text))
        print(name, "%.2f %.2f" % (pitch, rate), text)
open(os.path.join(out, "index.txt"), "w", encoding="utf-8").write("\n".join(index) + "\n")
