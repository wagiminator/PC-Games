#!/usr/bin/env python3
"""Pre-render the spoken lines of DEEP DINER.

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

def lines():
    """(text, pitch, rate) of every A.say() in js/game.js and js/screens.js"""
    L = []
    add = lambda texts, pitch=1.0, rate=1.0: L.extend((t, pitch, rate) for t in texts)
    add(["Shark! Swim for your life!", "Uh oh. Big teeth incoming!", "Something big is coming!"], 0.8)
    add(["Extra life!"])
    add(["Feeding frenzy!"], 0.55, 0.95)
    add(["Double frenzy!"], 0.5, 0.9)
    add(["Frog legs! Fancy!", "Ribbit... gulp!", "What a catch!"], 1.1)
    add(["Giddy up!", "Yee-haw!", "Bonus snack!"], 1.3)
    add(["Delicious!", "Burp!", "Tasty!", "Now that's a meal!", "Om nom nom!", "Excuse me."], 1.1)
    add(["Growth spurt!", "Bigger is better!", "Look at you, all grown up!", "Size upgrade!"], 1.1)
    add(["Kaboom! That was a mine.", "Oops. Explosive snack.", "You got eaten. Rude!", "Ouch! That's gotta hurt.",
         "Hey! I was swimming here!", "Somebody had you for lunch."])
    add(["Skipping ahead!", "Next course, please!"])
    add(["Delicious! Level complete.", "Burp! Level complete.", "All you can eat! Level complete."])
    add(["Too spiky!", "Ouch, prickly!"], 1.2)
    add(["Ouch, jelly!", "Zzzap! Shocking!", "That stings!"], 1.2)
    add(["Shiny!", "Ooh, a pearl!", "Treasure!"], 1.3)
    add(["Game over. You're fish food.", "Game over. Sleep with the fishes."])
    intro = ["Eat, or be eaten!"]
    for n in range(2, 11):
        intro += ["Level %d. Dinner time!" % n, "Level %d. All you can eat!" % n, "Level %d. Bon appetit!" % n]
    intro += ["Welcome to the %s!" % w for w in ("Coral Reef", "Kelp Forest", "Sunken Ship", "Frozen Sea", "The Abyss")]
    add(intro, 0.9)
    add(["Congratulations! You are the king of the deep. Burp!"], 0.9)
    add(["Feeding frenzy!"])            # voice test in the options
    add(["New high score! Tasty!"])
    return L

k = Kokoro(os.path.join(model, "kokoro-v1.0.int8.onnx"), os.path.join(model, "voices-v1.0.bin"))
index = []
with tempfile.TemporaryDirectory() as tmp:
    for i, (text, pitch, rate) in enumerate(lines()):
        speak = text.replace("Om nom nom", "Om, nom, nom").replace("Zzzap", "Zzap")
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
