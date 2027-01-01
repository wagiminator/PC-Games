"""Cuts the recordings into lines and evens the loudness: data/voice/<language>/<line>.ogg, lengths in data/voice/times.txt"""
import subprocess,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); K='th1 th2 sc1 sc2 de1 de2 tw1 tw2'.split(); N='intro tired asleep bommel upstairs bo_story bo_then bo_night clock'.split()
C=dict(kids_de=[(.95,3.1),(4.8,6.9),(10,12.25),(14.8,16.3),(19.25,21.8),(23.75,27.5),(30.8,32.7),(35.9,37.7)],kids_en=[(.8,2.8),(5.45,7.85),(10.55,13.4),(15.1,16.8),(19.9,22.5),(24.4,28.2),(30.9,32.9),(34.95,37.25)],
 tale_de=[None]*5+[(28.85,31.3),(31.75,34.0),(35.65,40.2),(41.5,43.8)],tale_en=[None]*5+[(33.7,36.0),(37.25,39.85),(41.4,45.3),(49.5,51.9)],
 tale2_de=[(0,6.3),(7.8,12.9),(14.0,18.0),(19.7,24.7),(25.5,32.4),(33.0,40.4),(41.7,49.9),(51.1,57.0),(57.1,68.3),(69.4,73.7),(74.8,81.0),(83.0,87.9),(89.2,92.6),(93.4,98.4),(99.5,101.6)],
 tale2_en=[(0,7.1),(7.9,13.8),(14.8,19.4),(20.6,25.76),(25.9,34.9),(35.5,44.1),(44.7,53.3),(54.5,61.1),(61.2,72.8),(74.6,78.9),(79.3,85.2),(86.4,91.1),(93.1,96.1),(96.8,102.0),(104.1,106.6)],
 kids2_de=[(0,2.7),(3.9,6.1),(7.4,9.8),(11.5,13.1),(14.9,18.4),(18.9,23.3),(24.8,27.4),(28.4,30.5),(33.3,37.9),(39.2,42.3),(44.0,46.1)],
 kids2_en=[(0,2.7),(3.8,6.4),(7.5,10.7),(11.7,14.0),(15.4,20.0),(20.3,23.9),(24.5,28.5),(29.7,31.4),(35.3,39.4),(41.4,45.0),(47.3,49.7)],
 big_de=[(0,3.0),(5.75,9.8),(10.6,14.2),(15.6,20.1),(20.3,26.6),(28.6,32.5),(36.0,40.3),(41.8,46.9),(49.1,54.2)],big_en=[(0,4.1),(6.2,10.1),(11.4,14.2),(15.75,22.7),(23.4,29.7),(30.5,35.0),(37.2,42.8),(44.6,49.2),(50.2,56.4)])
L=dict(kids=K,tale=N,tale2='intro tired asleep up1 up2 up3 up4 up5 up6 up7 up8 end1 end2 end3 end4'.split(),kids2='su1 su2 pi1 pi2 ma1 ma2 hi1 hi2 sl1 no1 no2'.split(),big='wu1 bl1 tr1 wz1 wz2 sc1b pu1 so1 so2'.split())
T=[]
for k,c in C.items():
    l=k[-2:]; os.makedirs(f'{R}/data/voice/{l}',exist_ok=True)
    for n,ab in zip(L[k[:-3]],c):
        if not ab: continue
        a,b=ab
        t='/tmp/v.wav'; subprocess.run(['ffmpeg','-v','error','-y','-ss',str(a),'-t',f'{b-a:.2f}','-i',f'{R}/voice/{k}.wav','-af','highpass=f=90,silenceremove=stop_periods=-1:stop_duration=0.45:stop_threshold=-38dB:stop_silence=0.4,loudnorm=I=-16:TP=-1.5:LRA=7','-ar','44100','-ac','1',t],check=True)
        d=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',t],capture_output=True,text=True).stdout)
        subprocess.run(['ffmpeg','-v','error','-y','-i',t,'-af',f'afade=t=in:d=0.02,afade=t=out:st={d-.09:.2f}:d=0.09','-c:a','libvorbis','-q:a','2.5',f'{R}/data/voice/{l}/{n}.ogg'],check=True); T.append(f'{l}/{n} {d:.2f}')
open(R+'/data/voice/times.txt','w').write('\n'.join(T)+'\n'); print(len(T),' '.join(T))
