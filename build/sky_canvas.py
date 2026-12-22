"""Deterministic woven canvas, weathering and stitched seams. DDS BGRA8 with full mip chain."""
import sys,struct
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent/'render_deps'))
import numpy as np
from build_flat_deck_model import SKY_DIR
n=1024
rng=np.random.default_rng(360)
y,x=np.mgrid[:n,:n]
def field(nx,ny):
    t=rng.normal(size=(ny,nx))
    u=x*nx/n;v=y*ny/n
    i=u.astype(int);j=v.astype(int);u-=i;v-=j
    u=u*u*(3-2*u);v=v*v*(3-2*v)
    return ((1-v)*((1-u)*t[j,i]+u*t[j,(i+1)%nx])+v*((1-u)*t[(j+1)%ny,i]+u*t[(j+1)%ny,(i+1)%nx]))
dust=field(6,6)*.7+field(17,17)*.5+field(36,36)*.24+field(104,104)*.28
v=162+dust*17+field(56,5)*7+rng.normal(size=(n,n))*6
v+=np.sin(x*np.pi*.5)*5+np.sin(y*np.pi*.5)*4
v-=np.clip((-dust-.56)*32,0,46)
for a,b,k in [(x,y,3),(y,x,2)]:
    gap=((a+field(4,8)*2.6)*k/n+.5)%1-.5
    d=abs(gap)*n/k
    v-=35*np.exp(-d/14)+37*(d<2)
    v+=24*((d>4)&(d<6)&(b%11<7))
v=np.clip(v,45,211)
rgb=np.stack([v*1.06,v*.905-4,v*.69-6],axis=-1).astype('uint8')
header=[124,0x2100f,n,n,n*4,0,11]+[0]*11+[32,65,0,32,0xff0000,0xff00,255,0xff000000,0x401008,0,0,0,0]
data=b'DDS '+struct.pack('<31I',*header)
im=np.dstack([rgb[:,:,::-1],np.full((n,n),255,dtype='uint8')])
for i in range(11):
    data+=im.tobytes()
    if i<10:im=im.reshape(n//2,2,n//2,2,4).mean((1,3)).astype('uint8');n//=2
path=SKY_DIR/'FBSkyCanvas.dds'
if '--check' in sys.argv:assert path.read_bytes()==data
else:path.write_bytes(data)
if '--preview' in sys.argv:
    import mitsuba as mi
    mi.set_variant('scalar_rgb')
    mi.Bitmap(rgb).write(str(Path(__file__).parent/'airship-preview-36/canvas.png'))
print('Canvas',len(data))
