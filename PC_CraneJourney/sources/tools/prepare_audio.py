#!/usr/bin/env python3
"""CRANE JOURNEY: songs and the wind (made with ElevenLabs Music through Higgsfield, see the README).
prepare_audio.py RAW_DIR DATA_DIR
  songs: cut before the fade-out so that they loop with only a short dip, -17 LUFS, Ogg Vorbis
  the wind: its end blended into its start so that it loops without a seam, -30 LUFS"""
import subprocess, sys
raw, data = sys.argv[1], sys.argv[2]
SONGS = {"title": (119.0, 1.0), "leg1": (158.0, 2.0), "leg2": (174.5, 1.0), "leg3": (165.0, 1.5), "leg4": (168.5, 1.5), "leg5": (153.5, 0.8), "leg6": (175.0, 1.0), "finale": (59.8, 1.5)}
def run(*a): subprocess.run(["ffmpeg", "-loglevel", "error", "-y", *a], check=True)
for name, (end, fade) in SONGS.items():
    af = f"afade=t=in:st=0:d=0.2,afade=t=out:st={end - fade}:d={fade},loudnorm=I=-17:TP=-1.5:LRA=11"
    run("-i", f"{raw}/{name}.mp3", "-t", str(end), "-af", af, "-ar", "44100", "-c:a", "libvorbis", "-q:a", "2", f"{data}/music/{name}.ogg")
# nature: (start, end) of a clean stretch; its last X seconds are blended over its first X
import numpy as np, os, tempfile
AMB = {"amb_wind": (1, 59)}   # the rain and the birds of the dehesa come from MOOR MEADOW
X = 3.0
R = 44100
for name, (a, b) in AMB.items():
    src = "wind" if name == "amb_wind" else name
    pcm = subprocess.run(["ffmpeg", "-loglevel", "error", "-ss", str(a), "-t", str(b - a), "-i", f"{raw}/{src}.mp3", "-af", "highpass=f=60",
                          "-f", "f32le", "-ac", "2", "-ar", str(R), "-"], capture_output=True, check=True).stdout
    y = np.frombuffer(pcm, dtype=np.float32).reshape(-1, 2).copy()
    n = int(X * R)
    ramp = np.linspace(0, 1, n, dtype=np.float32)[:, None]
    # equal power blend of the tail into the head; the loop then runs head(blended) .. end-before-tail
    head = y[:n] * np.sqrt(ramp) + y[-n:] * np.sqrt(1 - ramp)
    loop = np.concatenate([head, y[n:-n]])
    tmp = os.path.join(tempfile.gettempdir(), name + ".f32")
    loop.astype(np.float32).tofile(tmp)
    run("-f", "f32le", "-ac", "2", "-ar", str(R), "-i", tmp, "-af", "loudnorm=I=-30:TP=-6:LRA=11", "-ar", str(R), "-c:a", "libvorbis", "-q:a", "3", f"{data}/sfx/{name}.ogg")
