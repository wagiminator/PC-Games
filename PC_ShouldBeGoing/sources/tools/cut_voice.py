"""Cuts the two recordings into lines and evens the loudness: data/voice/<language>/<line>.ogg, lengths in data/voice/times.txt"""
import subprocess,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); N='ka1 ka2 ge1 ge2 ju1 sb1 bb1 sb2 fi1 ku1 ku2 he1 he2 he3 he4 ge_bye ka_bye ju_bye host1 host2 lost won opa'.split()
C=dict(de=[(0,3.3),(4.3,6.35),(8.3,10.7),(12.7,14.4),(16.3,18.0),(20.1,22.3),(23.95,25.8),(27.05,29.15),(30.95,33.8),(34.95,36.6),(37.3,40.2),(42.25,46.7),(48.15,50.2),(52.1,54.75),(56.85,63.25),(65.0,66.9),(69.2,70.75),(71.7,73.4),(75.95,78.0),(80.35,85.5),(87.8,95.7),(98.8,105.3),(108.3,111.15)],
 en=[(0,3.75),(5.5,7.9),(9.45,12.45),(13.3,15.55),(16.85,19.05),(20.1,22.7),(23.6,25.3),(26.3,29.4),(30.6,33.15),(34.8,37.3),(38.1,40.65),(42.25,46.2),(47.1,48.85),(50.3,53.95),(55.75,62.2),(63.85,66.25),(68.05,71.3),(72.85,74.75),(76.2,78.55),(79.75,83.45),(84.45,88.05),(89.4,94.95),(97.75,101.9)])
W=dict(de=[(0,3.9),(5.7,8.3),(10.15,13.15),(15.2,17.66)],en=[(0,3.75),(4.35,7.15),(8.05,10.95),(11.4,13.83)])   # Waltraut has recordings of her own
# the guests of the later parties: two recordings for each language
M=dict(n1='ma1 ma2 mi1 cl1 cl2 bi1 sa1 sa2 th1 th2 gi1 oy1 oy2'.split(),n2='kn1 kn2 la1 co1 co2 fe1 de1 de2 de3 wa4 wa5 host3 count'.split())
Q=dict(n1_de=[(0,2.6),(4.7,9.05),(10.4,12.75),(13.7,16.15),(16.8,19.25),(20,24.65),(25.6,29.9),(30.6,36.3),(37.3,41.35),(42.2,44.95),(45.4,48.85),(49.8,55.05),(55.1,60.2)],n2_de=[(0,4.5),(6.3,9.75),(11.1,14.85),(15.6,20),(22.5,24.75),(25.9,29.2),(30.5,31.65),(33.3,36.1),(37,39.85),(40.5,44.35),(44.8,47.65),(49.1,52.55),(54.2,63.35)],
 n1_en=[(0,3.35),(5,9.35),(10.9,13.95),(14.4,16.95),(17.4,20.05),(20.4,26.15),(27.9,32.55),(33.6,38.3),(39.2,43.45),(44.9,47.2),(48.7,52.05),(52.9,58.15),(58.3,63.34)],n2_en=[(0,5.5),(7,11.7),(13.2,17.7),(18.8,23.4),(24.5,27.05),(28.5,32.6),(35.3,36.95),(38.5,42.25),(44.7,47.85),(49.1,54.05),(55.7,58.75),(61.6,65.45),(70.3,79.78)])
T=[]
for l,c in [(l,[(f'{l}',*x) for x in c]) for l,c in C.items()]:
    os.makedirs(f'{R}/data/voice/{l}',exist_ok=True); assert len(c)==len(N); c=c+[('wa_'+l,*x) for x in W[l]]+[(f'{m}_{l}',*x) for m in M for x in Q[f'{m}_{l}']]
    for n,(f,a,b) in zip(N+['wa1','wa2','wa3','wa_bye']+M['n1']+M['n2'],c):
        t='/tmp/v.wav'; subprocess.run(['ffmpeg','-v','error','-y','-ss',str(a),'-t',f'{b-a:.2f}','-i',f'{R}/voice/{f}.wav','-af','highpass=f=80,'+('' if n=='count' else 'silenceremove=stop_periods=-1:stop_duration=0.5:stop_threshold=-38dB:stop_silence=0.45,')+'loudnorm=I=-16:TP=-1.5:LRA=7','-ar','44100','-ac','1',t],check=True)
        d=float(subprocess.run(['ffprobe','-v','error','-show_entries','format=duration','-of','csv=p=0',t],capture_output=True,text=True).stdout)
        subprocess.run(['ffmpeg','-v','error','-y','-i',t,'-af',f'afade=t=in:d=0.02,afade=t=out:st={d-.09:.2f}:d=0.09','-c:a','libvorbis','-q:a','2.5',f'{R}/data/voice/{l}/{n}.ogg'],check=True); T.append(f'{l}/{n} {d:.2f}')
open(R+'/data/voice/times.txt','w').write('\n'.join(T)+'\n'); print(len(T),' '.join(T))
