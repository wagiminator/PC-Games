#!/usr/bin/env python3
"""Pre-render the spoken lines of BUBBLE PUFF.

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
    add(["One up!"], 1.5)
    add(["Hurry up!"], 1.4)
    add(["Uh oh! Here comes Skully!"], 1.2)
    add(["It escaped!", "Grr!"], 1.4)
    add(["Round clear!", "Yay! All popped!", "Great job!", "Super!"], 1.5)
    add(["Player 1 is out!", "Player 2 is out!"], 1.4)
    add(["Double pop!", "Combo!"], 1.5)
    add(["Triple pop!", "Amazing!", "Bubble master!", "Wow wow wow!", "Pop!", "Bye bye!", "Gotcha!", "Hee hee!"], 1.6)
    add(["Extend! Extra life!"], 1.4)
    add(["Speedy shoes!", "Rapid bubbles!", "Long range bubbles!"], 1.5)
    add(["Yummy!", "Nom nom!", "Delicious!", "Sweet!"], 1.6)
    add(["Ouch!", "Oopsie!", "Owie!", "That hurt!", "Oh no!"], 1.5)
    add(["Game over. Bubble trouble!"], 1.3)
    add(["You did it! The boss is bubbled!"], 1.4)
    worlds = ["Candy Cave", "Jungle Ruins", "Ice Palace", "Volcano", "Ghost Castle"]
    intro = ["Final round! Here comes the boss!"]
    for r in range(15):
        n = r + 1
        if r % 3 == 0:
            intro.append("Round %d. Welcome to the %s!" % (n, worlds[r // 3]))
        else:
            intro += ["Round %d. Ready? Go!" % n, "Round %d. Bubble time!" % n, "Round %d. Let's pop!" % n]
    add(intro, 1.4)
    add(["Hooray! You popped them all. Thank you for playing!"], 1.4)
    add(["Bubble time!"])            # voice test in the options
    add(["Wow! New high score!"])
    return L

k = Kokoro(os.path.join(model, "kokoro-v1.0.int8.onnx"), os.path.join(model, "voices-v1.0.bin"))
index = []
with tempfile.TemporaryDirectory() as tmp:
    for i, (text, pitch, rate) in enumerate(lines()):
        speak = text.replace("Wow wow wow", "Wow, wow, wow").replace("Nom nom", "Nom, nom").replace("Grr!", "Grrr!")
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
