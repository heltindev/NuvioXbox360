"""Generate embedded, synthetic H.264/AAC self-test clips. Requires FFmpeg with libx264."""
from pathlib import Path
import hashlib,json,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
def main():
    chunks=['// Generated from synthetic testsrc2/sine, not third-party media.\n#ifndef NUVIO_DIAGNOSTIC_CLIPS_H\n#define NUVIO_DIAGNOSTIC_CLIPS_H\n']
    records=[]
    with tempfile.TemporaryDirectory(prefix='nuvio-clips-') as work:
        for name,w,h in [('480',854,480),('720',1280,720)]:
            path=Path(work)/(name+'.mp4')
            command=['ffmpeg','-hide_banner','-loglevel','error','-f','lavfi','-i',f'testsrc2=size={w}x{h}:rate=24','-f','lavfi','-i','sine=frequency=440:sample_rate=48000','-t','1','-c:v','libx264','-preset','fast','-crf','36','-profile:v','main','-pix_fmt','yuv420p','-bf','2','-threads','1','-c:a','aac','-b:a','48k','-movflags','+faststart',str(path)]
            subprocess.run(command,check=True,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
            data=path.read_bytes()
            chunks.append(f'static const unsigned char kDiagnosticClip{name}[]={{\n')
            for i in range(0,len(data),24):chunks.append(','.join('0x%02x'%v for v in data[i:i+24])+',\n')
            chunks.append('};\n')
            records.append({'id':name,'width':w,'height':h,'frames':24,'sha256':hashlib.sha256(data).hexdigest(),'bytes':len(data)})
    chunks.append('#endif\n')
    (ROOT/'VisualStudio2010/src/NuvioDiagnosticClips.h').write_text(''.join(chunks),encoding='utf-8')
    (ROOT/'docs/DIAGNOSTIC-CLIPS.json').write_text(json.dumps(records,indent=2)+'\n')
    print(json.dumps(records))
if __name__=='__main__':main()