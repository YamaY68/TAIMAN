"""床の色テクスチャに陰影を焼き込む（法線マップが効かない環境用）。
gen_floor.py の色 × 高さから求めた陰影 → StageFloor.png を上書きする。
python bake_floor.py   （このフォルダで実行）
"""
import numpy as np
from PIL import Image
here = __file__.replace('bake_floor.py', '')
exec(open(here + 'gen_floor.py').read())              # 色（StageFloor.png）を作る → col
base = col.copy()
src = open(here + 'gen_floor_normal.py').read().split("S=")[0]
exec(src.split("\n", 3)[3])                           # 高さ h（N, x, y, fbm は gen_floor.py のものを使う）
BAKE_S = 14.0       # 陰影用の傾きの強さ
LIGHT = np.array([-0.5, 1.0, -0.5])                   # 光へ向かう向き（ゲームの光 (0.5,-1,0.5) の逆）
LIGHT /= np.linalg.norm(LIGHT)
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * BAKE_S * N / 1024
gz = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * BAKE_S * N / 1024
nrm = np.dstack([-gx, np.ones_like(h), -gz]); nrm /= np.linalg.norm(nrm, axis=2, keepdims=True)
ndl = np.clip((nrm * LIGHT).sum(2), 0, 1)
flat = LIGHT[1]                                       # 平らな面の明るさ
shade = 0.55 + 0.45 * (ndl / flat)                    # 平らな所 = 1.0、光側の縁は明るく、影側は暗く
cavity = 0.6 + 0.4 * np.clip(h, 0, 1)                 # へこみ（目地・溝）を暗く
light = np.clip(shade * cavity, 0.3, 1.25)
out = np.clip(base * light[..., None], 0, 1)
Image.fromarray((out * 255).astype(np.uint8)).save('StageFloor.png')
Image.fromarray((out * 255).astype(np.uint8)).resize((512, 512)).save('StageFloor_small.png')
print('baked')
