"""Read-only comparison of frames saved by sign_probe.h. Requires Pillow."""
from PIL import Image
from pathlib import Path
import sys
w=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent
bases=[(1,81,113),(5,80,77),(9,80,76),(13,76,43),(17,86,44)]
for res,zoom in [('640x480',3),('1280x720',1),('1920x1080',1)]:
    folder=w/('ru-'+res)
    log=(folder/'capture.txt').read_text('ascii').splitlines()
    assert log[0]==res and log[-1].startswith('PASS') and len(log)==7
    screen=Image.open(folder/'0.png').convert('RGB')
    sheet=Image.open(folder/'states.png').convert('RGB')
    assert screen.size==tuple(map(int,res.split('x')))
    stride=sheet.width//3
    r=5
    for line,(base,bw,bh) in zip(log[1:6],bases):
        tag,i,x,y,W,H,hi,down,ret,err=line.split()
        i,x,y,W,H,hi,down=map(int,(i,x,y,W,H,hi,down))
        assert tag=='button' and ret=='return' and i==base and err=='0' and hi>0 and down>0
        c=(stride-W*zoom)//2
        changes=0
        for v in range(H):
            for u in range(W):
                a,b,p=[sheet.getpixel((c+u*zoom+col*stride,r+v*zoom)) for col in range(3)]
                assert a==screen.getpixel((x+u,y+v))
                X,Y=u*bw//W,v*bh//H
                if a!=b:
                    changes+=1
                    assert sum(b)>sum(a)>sum(p), (res,base,X,Y,a,b,p)
                    if base==1:
                        assert 9<=X<=71 and (26<=Y<=49 or 52<=Y<=77)
                elif base!=1: assert a==p
        assert changes==hi, (res,i,changes,hi)
        if base!=1: assert hi==down
        r+=H*zoom+10
    print(res,'PASS / 5 controls / all highlights brighter, no motion, full frame restored')
eng=w/'en-640x480/0.png'
if eng.exists():
    a=Image.open(eng).convert('RGB')
    b=Image.open(w/'ru-640x480/0.png').convert('RGB')
    regions=[(100,0,260,120),(482,176,81,113),(195,180,80,77),(408,107,80,76),(303,137,76,43),(0,425,86,44)]
    delta=[0]*len(regions)
    for y in range(480):
        for x in range(640):
            if a.getpixel((x,y))==b.getpixel((x,y)): continue
            for j,(sx,sy,rx,ry) in enumerate(regions):
                if sx<=x<sx+rx and sy<=y<sy+ry:
                    delta[j]+=1
                    break
            else: raise ValueError(f'Unexpected edit at {x},{y}')
    assert min(delta)>100
    print('EN/RU differences confined to banner and signs:',delta)
