import numpy as np
from PIL import Image
N=2048; rng=np.random.default_rng(3)
y,x=np.mgrid[0:N,0:N]/N            # uv 0..1
def vnoise(freq,seed):
    r=np.random.default_rng(seed); g=r.random((freq+2,freq+2))
    fx=x*freq; fy=y*freq; ix=fx.astype(int); iy=fy.astype(int); tx=fx-ix; ty=fy-iy
    tx=tx*tx*(3-2*tx); ty=ty*ty*(3-2*ty)
    a=g[iy,ix];b=g[iy,ix+1];c=g[iy+1,ix];d=g[iy+1,ix+1]
    return (a*(1-tx)+b*tx)*(1-ty)+(c*(1-tx)+d*tx)*ty
def fbm(f,s,o=4):
    v=0;a=0.5;t=0
    for i in range(o): v+=a*vnoise(f*2**i,s+i); t+=a; a*=0.5
    return v/t
col=np.zeros((N,N,3))+np.array([0.84,0.84,0.80])
# 石畳（互い違い）
T=36  # タイル数（横）
ty_=y*T; row=ty_.astype(int); tx_=x*T+0.5*(row%2); colid=tx_.astype(int)
fx=tx_-colid; fy=ty_-row
tr=np.random.default_rng(7).random((T+2,T+2))
col*= (0.94+0.08*tr[row,colid])[...,None]
grout=(np.minimum(np.minimum(fx,1-fx),np.minimum(fy,1-fy))<0.03)
col[grout]*=0.75
# 汚れ
st=fbm(6,11); col*=(0.88+0.2*st)[...,None]
# 同心円
r=np.hypot(x-0.5,y-0.5)
def ring(r0,w): return np.abs(r-r0)<w
for r0,w in [(0.09,0.004),(0.16,0.006),(0.175,0.003),(0.30,0.006),(0.315,0.003),(0.44,0.008)]:
    col[ring(r0,w)]*=0.6
# 円の間の目盛り（0.16-0.30 の帯）
ang=np.arctan2(y-0.5,x-0.5)
band=(r>0.18)&(r<0.295)
tick=(r>0.285)&(r<0.298)&(((ang/(2*np.pi))*48)%1<0.5)
col[tick]*=0.72
inner=r<0.16; col[inner]*=1.04   # 中央を少し明るく
# 苔：外周と目地
moss=fbm(10,21)
mm=np.clip((r-0.33)/0.12,0,1)*np.clip((moss-0.45)*4,0,1)
mm=np.maximum(mm, grout*np.clip((moss-0.55)*5,0,1)*0.8)
mosscol=np.array([0.36,0.50,0.30])*(0.8+0.4*fbm(30,31))[...,None]
col=col*(1-mm[...,None])+mosscol*mm[...,None]
# 外周の縁
col[(r>0.47)&(r<0.5)]*=0.82
Image.fromarray((np.clip(col,0,1)*255).astype(np.uint8)).save('StageFloor.png')
Image.open('StageFloor.png').resize((512,512)).save('StageFloor_small.png')
