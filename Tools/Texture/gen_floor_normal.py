import numpy as np
from PIL import Image
exec(open(__file__.replace('gen_floor_normal.py','gen_floor.py')).read().split("col=np.zeros")[0])   # N, x, y, vnoise, fbm
T=36  # gen_floor.py と同じにする
ty_=y*T; row=ty_.astype(int); tx_=x*T+0.5*(row%2); colid=tx_.astype(int)
fx=tx_-colid; fy=ty_-row
edge=np.minimum(np.minimum(fx,1-fx),np.minimum(fy,1-fy))
h=np.clip(edge/0.06,0,1); h=np.sqrt(h)            # 目地へ向かって丸く落ちる
tr=np.random.default_rng(7).random((T+2,T+2))
h=h*(0.85+0.15*tr[row,colid])                     # タイルごとの高さの差
h+=0.08*fbm(40,51,3)*(edge>0.03)                  # 石の面の細かい凹凸
r=np.hypot(x-0.5,y-0.5); ang=np.arctan2(y-0.5,x-0.5)
for r0,w in [(0.09,0.004),(0.16,0.006),(0.175,0.003),(0.30,0.006),(0.315,0.003),(0.44,0.008)]:
    d=np.abs(r-r0); h-=0.35*np.clip(1-d/w,0,1)    # 円の溝
tick=(r>0.285)&(r<0.298)&(((ang/(2*np.pi))*48)%1<0.5); h[tick]-=0.2
moss=fbm(10,21); mm=np.clip((r-0.33)/0.12,0,1)*np.clip((moss-0.45)*4,0,1)
h+=0.1*mm*fbm(60,61,2)
S=6.0   # 強さ
gx=(np.roll(h,-1,1)-np.roll(h,1,1))*S*N/1024; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*S*N/1024
n=np.dstack([-gx, gy, np.ones_like(h)])            # DirectX/OpenGL は下で確認
n/=np.linalg.norm(n,axis=2,keepdims=True)
img=((n*0.5+0.5)*255).astype(np.uint8)
Image.fromarray(img).save('StageFloor_n.png')
Image.fromarray(img).resize((512,512)).save('StageFloor_n_small.png')
Image.fromarray((np.clip(h,0,1)*255).astype(np.uint8)).resize((512,512)).save('height_small.png')
