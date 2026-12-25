#!/usr/bin/env python3
"""Pre-render the spoken lines of DINO HAVEN.

The browser version speaks through the Web Speech API, that is with a voice of the operating system. The native
version plays recordings instead, made once with the open Kokoro speech model (Apache 2.0, voice af_heart) and the
pitch and rate the game asks for: the pitch is shifted with rubberband (0.75 * 12 * log2(pitch) semitones, about as
far as Chrome's voices move), the rate is Kokoro's speed.

Writes data/voice/vNNN.mp3 and data/voice/index.txt with lines "file|pitch|rate|text". Lines that are in the index already
keep their recording, new ones are added, and those the game no longer speaks are removed.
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
# names the phonemizer gets wrong
SAY = {"Estemmenosuchus": "ɛstˌɛmənəsˈuːkəs", "Deinocheirus": "dˌaɪnəkˈaɪɹəs", "Iguanodon": "ɪɡwˈɑːnədɑːn", "Therizinosaurus": "θˌɛɹəzˌɪnəsˈɔːɹəs",
       "Diplodocus": "dɪplˈɑːdəkəs", "Giganotosaurus": "dʒˌɪɡənˌoʊɾəsˈɔːɹəs", "Carnotaurus": "kˌɑːɹnətˈɔːɹəs"}

def lines():
    """(text, pitch, rate) of every A.say() in js/game.js and the shared screens (all with the default pitch and rate)"""
    L = []
    add = lambda texts, pitch=1.0, rate=1.0: L.extend((t, pitch, rate) for t in texts)
    islands = [("Isla Primera", "A small island to start your dream: build paths, an enclosure and hatch your first herbivores."),
               ("Fern Cove", "Pachycephalosaurus, Parasaurolophus and Ankylosaurus join the park – keep them healthy with a vet."),
               ("Raptor Ridge", "The first carnivores, from Velociraptor to the horned Carnotaurus. Steel fences and security keep the guests safe."),
               ("Permian Point", "Creatures older than the dinosaurs: Moschops, Scutosaurus and Estemmenosuchus – hunted by Dimetrodon and Gorgonopsid."),
               ("Long Neck Lagoon", "Bring the giants Brachiosaurus and Diplodocus and open a restaurant for the crowds."),
               ("Sail Fin Delta", "A delta full of water – perfect for the mighty Spinosaurus and the strange Deinocheirus."),
               ("Tyrant Peak", "The king arrives. Can your fences hold a Tyrannosaurus? Therizinosaurus brings claws of its own."),
               ("Dino Haven", "Everything you have learned, on one big island, with the gigantic Giganotosaurus: build the perfect park.")]
    add(["Island %d: %s. %s" % (n + 1, name, text) for n, (name, text) in enumerate(islands)])
    add(["Welcome to your sandbox island!", "Welcome back to your sandbox!"])
    add(["Welcome back to %s!" % name for name, _ in islands])
    add(["Warning! A dinosaur has escaped!", "A storm is coming!", "Great start! Now keep your guests and dinosaurs happy."])
    species = ["Gallimimus", "Triceratops", "Stegosaurus", "Parasaurolophus", "Ankylosaurus", "Dilophosaurus", "Velociraptor",
               "Moschops", "Dimetrodon", "Brachiosaurus", "Spinosaurus", "Tyrannosaurus", "Iguanodon", "Pachycephalosaurus",
               "Carnotaurus", "Scutosaurus", "Estemmenosuchus", "Gorgonopsid", "Diplodocus", "Amargasaurus", "Deinocheirus",
               "Allosaurus", "Therizinosaurus", "Giganotosaurus"]
    add(["Your first %s has hatched!" % s for s in species])
    add(["Your park now has 1 star!"] + ["Your park now has %d stars!" % n for n in range(2, 6)])
    add(["Island complete! %s is now open." % name for name, _ in islands[1:]])
    add(["Incredible! You built the greatest dinosaur park in the world!", "The island had to close. Try again!"])
    add(["Welcome to Dino Haven!", "New high score! Your park is legendary!"])
    return L

k = Kokoro(os.path.join(model, "kokoro-v1.0.int8.onnx"), os.path.join(model, "voices-v1.0.bin"))
path = os.path.join(out, "index.txt")
old = [l.split("|", 3) for l in open(path, encoding="utf-8").read().splitlines() if l] if os.path.exists(path) else []
have = {(t, "%.2f" % float(p), "%.2f" % float(r)): f for f, p, r, t in old}
wanted = lines()
for key, f in have.items():
    if key not in {(t, "%.2f" % p, "%.2f" % r) for t, p, r in wanted}: os.remove(os.path.join(out, f))
used = {f for key, f in have.items() if os.path.exists(os.path.join(out, f))}
free = iter("v%03d.mp3" % i for i in range(1000) if "v%03d.mp3" % i not in used)
index = []
with tempfile.TemporaryDirectory() as tmp:
    for text, pitch, rate in wanted:
        name = have.get((text, "%.2f" % pitch, "%.2f" % rate))
        if name:
            index.append("%s|%.2f|%.2f|%s" % (name, pitch, rate, text))
            continue
        speak = k.tokenizer.phonemize(text, "en-us")
        for name in SAY: speak = speak.replace(k.tokenizer.phonemize(name, "en-us").strip(), SAY[name])
        s, sr = k.create(speak, voice=VOICE, speed=rate, lang="en-us", is_phonemes=True)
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
        name = next(free)
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", a, "-ac", "1", "-ar", "24000", "-b:a", "48k", os.path.join(out, name)], check=True)
        index.append("%s|%.2f|%.2f|%s" % (name, pitch, rate, text))
        print(name, "%.2f %.2f" % (pitch, rate), text)
open(path, "w", encoding="utf-8").write("\n".join(index) + "\n")
