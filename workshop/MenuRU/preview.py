"""Capture actual game frames, using only the dedicated local test profile."""
import os,sys,subprocess,ctypes,shutil
from pathlib import Path
w=Path(__file__).resolve().parent
game=w.parent.parent/'Game'
profile=w/'TestProfile/fheroes2'
profile.mkdir(parents=True,exist_ok=True)
source=w.parent.parent/'Profile/fheroes2/fheroes2.cfg'
ctypes.windll.kernel32.SetErrorMode(2)
si=subprocess.STARTUPINFO()
si.dwFlags|=subprocess.STARTF_USESHOWWINDOW
si.wShowWindow=0
for spec in sys.argv[1:] or ['640x480']:
    lang='ru'
    if spec.startswith('en-'):
        lang=''
        spec=spec[3:]
    assert spec in ['640x480','1280x720','1920x1080']
    opts={'fullscreen':'off','show game intro':'off','videomode':spec+':'+spec,'lang':lang,'music volume':'0','sound volume':'0'}
    config=[]
    for line in source.read_bytes().splitlines():
        k=line.partition(b'=')[0].strip().decode('ascii','ignore')
        config.append((k+' = '+opts[k]).encode() if k in opts else line)
    (profile/'fheroes2.cfg').write_bytes(b'\r\n'.join(config)+b'\r\n')
    env=dict(os.environ,APPDATA=r'..\Workshop\MenuRU\TestProfile',FHEROES2_DATA='.',FH2_SIGN_CHECK='1',SDL_AUDIODRIVER='dummy')
    for key in ['HOME','FH2_WORKSHOP_TEST']:env.pop(key,None)
    log=w/'capture.txt'
    log.write_text('',encoding='ascii')
    p=subprocess.run([game/'fheroes2.exe'],cwd=game,env=env,timeout=22,startupinfo=si)
    result=log.read_text('ascii')
    print(lang,spec,p.returncode,result,flush=True)
    if p.returncode!=0 or 'PASS' not in result or not result.startswith(spec): raise RuntimeError(result)
    out=w/((lang or 'en')+'-'+spec)
    out.mkdir(exist_ok=True)
    for name in (('0.png','states.png','capture.txt') if lang else ('0.png','capture.txt')):
        (w/name).replace(out/name)
