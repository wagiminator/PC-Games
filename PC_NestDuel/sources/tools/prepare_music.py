#!/usr/bin/env python3
"""NEST DUEL: the songs (made with ElevenLabs Music through Higgsfield, see the README) for the game.
prepare_music.py RAW_DIR DATA_DIR – cuts each song before its fade-out so that it loops with only a short dip,
evens out the loudness (EBU R128, -17 LUFS) and writes data/music/<song>.ogg."""
import subprocess, sys
raw, data = sys.argv[1], sys.argv[2]
CUT = {"title": (114.5, 1.2), "duel1": (179.5, 0.5), "duel2": (176.5, 1.2), "solo": (174.5, 1.2)}  # end, fade-out (s)
for name, (end, fade) in CUT.items():
    af = f"afade=t=in:st=0:d=0.3,afade=t=out:st={end - fade}:d={fade},loudnorm=I=-17:TP=-1.5:LRA=11"
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", f"{raw}/m_{name}.mp3", "-t", str(end), "-af", af,
                    "-ar", "44100", "-c:a", "libvorbis", "-q:a", "2", f"{data}/music/{name}.ogg"], check=True)
