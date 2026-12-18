"""床のテクスチャ（色 StageFloor.png と法線マップ StageFloor_n.png）を作る。
python gen_floor.py   （このフォルダに書き出す。Data/Model/Stage/Stage.fbm/ へコピーして使う）
色と凹凸は同じ場所から作るので、欠けやひびは色と法線マップでぴったり重なる。
"""
import numpy as np
from PIL import Image

# ---- 調整用 ----
N = 2048            # テクスチャの大きさ
T = 36              # タイル数（横）
GROUT = 0.03        # 目地の幅（タイルに対する割合）
CHIP_RATE = 0.30    # 角が欠ける割合（角1つごと）
EDGE_CHIP = 2.0     # 縁の細かい欠けの量（0 でなし）
CRACK_RATE = 0.25   # ひびが入るタイルの割合
BROKEN_RATE = 0.05  # 割れて段差があるタイルの割合
DIRT = 1.8          # 汚れ・シミの強さ（0 でなし）
CENTER_CLEAN = 0.16 # この半径（UV）より内側は汚れと欠けを弱める（攻撃範囲の表示を見やすく）
NORMAL_S = 6.0      # 法線マップの強さ

y, x = np.mgrid[0:N, 0:N] / N            # uv 0..1

def vnoise(freq, seed):
    r = np.random.default_rng(seed); g = r.random((freq + 2, freq + 2))
    fx = x * freq; fy = y * freq; ix = fx.astype(int); iy = fy.astype(int); tx = fx - ix; ty = fy - iy
    tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty)
    a = g[iy, ix]; b = g[iy, ix + 1]; c = g[iy + 1, ix]; d = g[iy + 1, ix + 1]
    return (a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty

def fbm(f, s, o=4):
    v = 0; a = 0.5; t = 0
    for i in range(o): v += a * vnoise(f * 2 ** i, s + i); t += a; a *= 0.5
    return v / t

# ---- タイル（互い違い） ----
ty_ = y * T; row = ty_.astype(int); tx_ = x * T + 0.5 * (row % 2); colid = tx_.astype(int)
fx = tx_ - colid; fy = ty_ - row
edge = np.minimum(np.minimum(fx, 1 - fx), np.minimum(fy, 1 - fy))
R = lambda seed: np.random.default_rng(seed).random((T + 2, T + 2))[row, colid]   # タイルごとの乱数

r = np.hypot(x - 0.5, y - 0.5); ang = np.arctan2(y - 0.5, x - 0.5)
clean = np.clip((r - CENTER_CLEAN * 0.6) / (CENTER_CLEAN * 0.4), 0.3, 1.0)       # 中央は汚れを弱める

# ---- 高さ（1：タイルの面、0：目地の底）と、色を変える場所 ----
h = np.sqrt(np.clip((edge - GROUT * 0.5) / 0.06, 0, 1))                          # 縁へ丸く落ちる
h *= 0.88 + 0.12 * R(7)                                                            # タイルごとの高さの差
damage = np.zeros_like(h)    # 欠け・すり減り（明るさを落とす）
crack = np.zeros_like(h)     # ひび・割れ目（暗く）

# 縁の細かい欠け：縁の近くをノイズで削る
nh = fbm(T * 3, 41, 3)
bite = (edge < GROUT + 0.09 * np.clip((nh - 0.55) * 5, 0, 1) * EDGE_CHIP * clean)
h = np.where(bite, np.minimum(h, 0.35 + 0.3 * nh), h); damage = np.maximum(damage, bite * 0.6)

# 角の欠け：角ごとに CHIP_RATE の確率で、ノイズで縁がギザギザの丸い欠け
nc = fbm(T * 4, 51, 3)
for k, (cx, cy) in enumerate([(fx, fy), (1 - fx, fy), (fx, 1 - fy), (1 - fx, 1 - fy)]):
    on = R(100 + k) < CHIP_RATE * clean
    size = 0.12 + 0.25 * R(110 + k)
    d = np.hypot(cx, cy) + 0.08 * (nc - 0.5)
    m = on & (d < size)
    h = np.where(m, np.minimum(h, 0.3 + 0.4 * (d / size) ** 2), h)
    damage = np.maximum(damage, m * 0.8)

# ひび：タイルを横切るくねった細い線
def tile_line(seed, wobble):
    th = R(seed) * np.pi; off = (R(seed + 1) - 0.5) * 0.5
    return (fx - 0.5) * np.cos(th) + (fy - 0.5) * np.sin(th) - off + wobble
wob = 0.06 * (fbm(T * 2, 61, 3) - 0.5)
cl = np.abs(tile_line(200, wob))
has_crack = R(210) < CRACK_RATE * clean
cr = has_crack * np.clip(1 - cl / 0.012, 0, 1)
h -= 0.5 * cr; crack = np.maximum(crack, cr)

# 割れたタイル：片側が沈んで、割れ目に土
bl = tile_line(300, wob * 1.5)
broken = R(310) < BROKEN_RATE * clean
gap = broken * np.clip(1 - np.abs(bl) / 0.03, 0, 1)
sunk = broken & (bl > 0)
h = np.where(sunk, h - 0.18, h); h -= 0.6 * gap
crack = np.maximum(crack, gap); damage = np.maximum(damage, sunk * 0.4)

# 同心円の溝（ところどころ途切れる）
ringbreak = np.clip((fbm(12, 71, 2) - 0.25) * 8, 0, 1)
ringm = np.zeros_like(h)
for r0, w in [(0.09, 0.004), (0.16, 0.006), (0.175, 0.003), (0.30, 0.006), (0.315, 0.003), (0.44, 0.008)]:
    ringm = np.maximum(ringm, np.clip(1 - np.abs(r - r0) / w, 0, 1))
ringm *= ringbreak
tick = (r > 0.285) & (r < 0.298) & (((ang / (2 * np.pi)) * 48) % 1 < 0.5)
ringm = np.maximum(ringm, tick * 0.6 * ringbreak)
h -= 0.35 * ringm

# 石の面の細かい凹凸と、すり減り（中央は少し平らに）
h += 0.08 * fbm(40, 81, 3) * (edge > GROUT)

# 苔（外周と目地）
moss = fbm(10, 21)
mm = np.clip((r - 0.33) / 0.12, 0, 1) * np.clip((moss - 0.45) * 4, 0, 1)
grout = edge < GROUT
mm = np.maximum(mm, grout * np.clip((moss - 0.6) * 5, 0, 1) * 0.6 * np.clip((r - 0.25) / 0.1, 0, 1))
h += 0.1 * mm * fbm(60, 61, 2)

# ---- 色 ----
col = np.zeros((N, N, 3)) + np.array([0.84, 0.84, 0.80])
tint = np.dstack([1 + 0.03 * (R(9) - 0.5), np.ones_like(h), 1 - 0.04 * (R(9) - 0.5)])   # タイルごとの色味
col *= (0.92 + 0.10 * R(8))[..., None] * tint
col *= (0.88 + 0.2 * fbm(6, 11))[..., None]                                       # 大きなムラ
dirt = np.array([0.42, 0.37, 0.31])
# シミ（茶色のまだら）
stain = np.clip(np.clip((fbm(14, 91) - 0.5) * 3, 0, 1) * 0.6 * DIRT * clean, 0, 0.9)
col = col * (1 - stain[..., None]) + dirt * 1.3 * stain[..., None]
# 目地の黒ずみ（縁に近いほど汚い）
gdirt = np.clip(np.clip(1 - edge / (GROUT + 0.04), 0, 1) * (0.5 + 0.5 * fbm(30, 95, 2)) * DIRT, 0, 1)
col = col * (1 - 0.7 * gdirt[..., None]) + dirt * 0.45 * 0.7 * gdirt[..., None]
# 欠けたところ（中の石が見える：少し暗く、茶色っぽく）
col = col * (1 - 0.4 * damage[..., None]) + dirt * 0.55 * 0.4 * damage[..., None]
# ひび・割れ目
col = col * (1 - 0.65 * crack[..., None]) + dirt * 0.4 * 0.65 * crack[..., None]
# 同心円
col *= (1 - 0.5 * ringm)[..., None]
col[r < 0.16] *= 1.04
# 細かい汚れの粒と、すすけたくすみ
grime = np.clip((fbm(80, 97, 3) - 0.45) * 2.5, 0, 1) * 0.25 * DIRT * clean
col = col * (1 - grime[..., None]) + dirt * 0.6 * grime[..., None]
col *= (1 - 0.08 * DIRT * clean * fbm(3, 99, 2))[..., None]
# 苔
mosscol = np.array([0.36, 0.50, 0.30]) * (0.8 + 0.4 * fbm(30, 31))[..., None]
col = col * (1 - mm[..., None]) + mosscol * mm[..., None]
# 外周の縁
col[(r > 0.47) & (r < 0.5)] *= 0.82

Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8)).save('StageFloor.png')

# ---- 法線マップ（OpenGL 式。StagePS の NORMAL_Y_SIGN で向きを合わせる） ----
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * NORMAL_S * N / 1024
gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * NORMAL_S * N / 1024
n = np.dstack([-gx, gy, np.ones_like(h)]); n /= np.linalg.norm(n, axis=2, keepdims=True)
Image.fromarray(((n * 0.5 + 0.5) * 255).astype(np.uint8)).save('StageFloor_n.png')
print('done')
