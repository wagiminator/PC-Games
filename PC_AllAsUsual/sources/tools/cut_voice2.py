"""Cuts the recordings of the other residents (times found with speech recognition) and shortens the pauses inside a line."""
import subprocess,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); N='hm always wrong usual ooh thief tea a b c d'.split()
C=dict(cap_de=[(.8,1.35),(2.9,5.6),(8.05,10.8),(13.05,18.05),(20.75,22.1),(23.45,27.9),(31.2,33.75),(35.95,39.4),(41.95,46.35),(49.45,52.2),(54.25,56.25)],
 cap_en=[(1.8,2.4),(4,7.4),(9.05,12.5),(13.75,17.15),(19,20.1),(21.05,25.3),(29.05,31.55),(34.7,37.7),(39.55,41.85),(44.7,48.4),(50.55,52.45)],
 mus_de=[(1.55,1.9),(3.75,5.75),(7.85,10.2),(12.2,16.45),(18.05,18.8),(19.6,24.05),(29.4,31.15),(33.2,37.95),(39.75,41.8),(46.2,49.3),(52.8,55.85)],
 mus_en=[(.4,2.05),(7.4,10.75),(11.2,14.4),(16.1,21.25),(23.35,24.1),(25.55,28.65),(31.35,33.45),(35.9,38.6),(39.15,41.45),(43.3,46.15),(49,52.4)],
 art_de=[(.85,1.4),(3.25,6.4),(8.4,10.65),(12,15.95),(17.7,18.7),(20.3,26.3),(28.4,30.55),(33.85,37.3),(39.55,43.7),(46.4,49.55),(51.95,57.3)],
 art_en=[(.8,1.45),(2.9,7.3),(8.3,11.2),(12,16.05),(18.1,18.85),(19.75,26),(29.45,31.95),(35.05,38.3),(39.6,43.95),(46.4,50.6),(51.9,57.45)])
for k,c in C.items():
    p,l=k.split('_'); os.makedirs(f'{R}/data/voice/{l}/{p}',exist_ok=True)
    for n,(a,b) in zip(N,c):
        tmp='/tmp/pv/v.wav'; subprocess.run(['ffmpeg','-v','error','-y','-ss',str(max(0,a-.07)),'-t',f'{b-a+.2:.2f}','-i',f'{R}/voice/{k}.wav','-af','highpass=f=90,silenceremove=stop_periods=-1:stop_duration=0.32:stop_threshold=-40dB:stop_silence=0.26,loudnorm=I=-17:TP=-2:LRA=7,aresample=44100','-ac','1',tmp],check=True)
        T=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',tmp],capture_output=True,text=True).stdout)
        subprocess.run(['ffmpeg','-v','error','-y','-i',tmp,'-af',f'afade=t=in:d=0.02,afade=t=out:st={T-.09:.2f}:d=0.09','-c:a','libvorbis','-q:a','4',f'{R}/data/voice/{l}/{p}/{n}.ogg'],check=True)
