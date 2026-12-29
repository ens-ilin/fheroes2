"""Start only the Workshop executable with a separate throwaway profile."""
from pathlib import Path
import os, subprocess, ctypes, sys
w=Path(__file__).resolve().parent
game=w.parent/'Game'
profile=w/'TestProfile/fheroes2'
profile.mkdir(parents=True,exist_ok=True)
cfg=(w.parent/'Profile/fheroes2/fheroes2.cfg').read_bytes().splitlines()
options={b'fullscreen':b'off',b'show game intro':b'off',b'videomode':b'640x480:640x480',b'lang':b'ru',b'music volume':b'0',b'sound volume':b'0'}
lines=[]
for line in cfg:
    key=line.partition(b'=')[0].strip()
    if key in options: line=key+b' = '+options[key]
    lines.append(line)
(profile/'fheroes2.cfg').write_bytes(b'\r\n'.join(lines)+b'\r\n')
env=dict(os.environ,APPDATA=r'..\Workshop\TestProfile',FHEROES2_DATA='.',FH2_WORKSHOP_TEST='1',SDL_AUDIODRIVER='dummy')
env.pop('HOME',None)
if env.get('FH2_CHECK_LIST') == '0':
    env.pop('FH2_CHECK_LIST')
info=subprocess.STARTUPINFO()
info.dwFlags |= subprocess.STARTF_USESHOWWINDOW
info.wShowWindow = 0
ctypes.windll.kernel32.SetErrorMode(2)
result=w/'check.txt'
result.write_bytes(b'')
p=subprocess.run([str(game/'fheroes2.exe')],cwd=game,env=env,timeout=30,startupinfo=info)
log=result.read_text('cp1251')
print('exit',p.returncode,log)
(w/'result.txt').write_text(log,encoding='utf8')
if p.returncode or 'PASS' not in log.splitlines():
    if (profile/'fheroes2.log').exists(): print((profile/'fheroes2.log').read_bytes()[-950:].decode('cp1251','replace'))
    sys.exit(1)
print('OK', (w/'Watch.fh2m').stat().st_size)
