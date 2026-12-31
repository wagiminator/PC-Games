import subprocess,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
N='hm always glasses wrong usual ooh thief tea portrait clock gram bust lamp vase candle egg'.split()
C=dict(de=[(.71,1.18),(2.59,4.49),(5.98,7.97),(9.33,11.70),(12.73,16.65),(18.16,18.94),(20.54,24.52),(25.69,28.91),(30.84,33.80),(34.75,36.60),(37.88,39.96),(40.90,43.35),(44.73,47.35),(48.75,51.20),(52.32,55.08),(56.37,58.70)],
 en=[(1.41,1.81),(3.43,5.69),(7.08,8.93),(10.45,13.01),(14.07,17.21),(18.49,19.53),(20.46,23.59),(25.29,28.49),(30.07,32.91),(34.71,36.87),(38.04,40.19),(41.59,44.45),(46.45,49.22),(51.06,54.56),(56.47,58.70),(60.57,63.34)])
for l,c in C.items():
    for n,(a,b) in zip(N,c): d=b-a+.18; subprocess.run(['ffmpeg','-v','error','-y','-ss',str(a-.06),'-t',f'{d:.2f}','-i',f'{R}/voice/{l}.wav','-af',f'highpass=f=90,afade=t=in:d=0.02,afade=t=out:st={d-.09:.2f}:d=0.09,loudnorm=I=-17:TP=-2:LRA=7,aresample=44100','-ac','1','-c:a','libvorbis','-q:a','4',f'{R}/data/voice/{l}/{n}.ogg'],check=True)
