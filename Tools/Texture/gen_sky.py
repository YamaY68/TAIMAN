"""夕焼けの空のテクスチャ（正距円筒：横＝方位 0～360°、縦＝上（天頂）～下（真下））を作る。
python gen_sky.py   （このフォルダに skyDome.png を書き出す。Data/Model/SkyDome/sky.fbm/ へコピーして使う）
横の左右の端はつながるように作る（継ぎ目が出ない）。
"""
import numpy as np
from PIL import Image

# ---- 調整用 ----
W, H = 4096, 2048
HORIZON_V = 0.5       # 地平線の高さ（縦の割合。0：上端 1：下端）
SUN_U = 0.25          # 夕日の方位（横の割合）
SUN_ELEV = 0.06       # 夕日の高さ（地平線からの角度の割合。0～1）
CLOUD = 1.0           # 雲の量（0 でなし）
# 高さ（0：地平線 1：天頂）ごとの色
GRAD = [
    (0.00, (1.00, 0.55, 0.32)),   # 地平線：オレンジ
    (0.06, (0.98, 0.42, 0.42)),   # ピンク
    (0.18, (0.80, 0.30, 0.52)),   # マゼンタ
    (0.40, (0.45, 0.22, 0.50)),   # 紫
    (1.00, (0.10, 0.08, 0.24)),   # 天頂：紺
]
BELOW = (0.35, 0.18, 0.30)        # 地平線より下（もや）

v, u = np.mgrid[0:H, 0:W] / np.array([H, W])[:, None, None]
elev = (HORIZON_V - v) / HORIZON_V          # 0：地平線 1：天頂（下は負）

def grad(t):
    t = np.clip(t, 0, 1)
    out = np.zeros(t.shape + (3,))
    for (t0, c0), (t1, c1) in zip(GRAD[:-1], GRAD[1:]):
        m = (t >= t0) & (t <= t1)
        k = ((t - t0) / (t1 - t0))[m]
        k = k * k * (3 - 2 * k)
        out[m] = np.array(c0) * (1 - k)[:, None] + np.array(c1) * k[:, None]
    return out

# 横につながるノイズ（横の格子を周期で回す）
def vnoise(fu, fv, seed):
    g = np.random.default_rng(seed).random((fv + 2, fu))
    x = u * fu; y = v * fv; ix = x.astype(int); iy = y.astype(int); tx = x - ix; ty = y - iy
    tx = tx * tx * (3 - 2 * tx); ty = ty * ty * (3 - 2 * ty)
    ix0 = ix % fu; ix1 = (ix + 1) % fu
    a = g[iy, ix0]; b = g[iy, ix1]; c = g[iy + 1, ix0]; d = g[iy + 1, ix1]
    return (a * (1 - tx) + b * tx) * (1 - ty) + (c * (1 - tx) + d * tx) * ty

def fbm(fu, fv, seed, o=5):
    s = 0; a = 0.5; t = 0
    for i in range(o):
        s += a * vnoise(fu * 2 ** i, fv * 2 ** i, seed + i); t += a; a *= 0.5
    return s / t

col = grad(elev)
below = elev < 0
k = np.clip(-elev / 0.15, 0, 1)[..., None]
col = np.where(below[..., None], grad(np.zeros_like(elev)) * (1 - k) + np.array(BELOW) * k, col)

# 夕日の光（横の距離は端でつながるように測る）
du = np.abs(u - SUN_U); du = np.minimum(du, 1 - du) * 2 * np.pi        # 方位の差（ラジアン）
de = (elev - SUN_ELEV) * (np.pi / 2)
dist = np.hypot(du * np.cos(np.clip(elev, -1, 1) * np.pi / 2), de)     # 天球上のおおよその角度
sun_glow = np.exp(-dist / 0.35) * 0.55 + np.exp(-dist / 0.08) * 0.8
sun_disk = np.clip(1 - dist / 0.025, 0, 1) ** 0.5
col += np.array([1.0, 0.65, 0.35]) * sun_glow[..., None]
col = col * (1 - sun_disk[..., None]) + np.array([1.0, 0.92, 0.75]) * 1.2 * sun_disk[..., None]

# 雲：横に長い層。地平線の少し上に多く、天頂は少なく
band = np.clip(elev / 0.03, 0, 1) * np.clip(1 - (elev - 0.25) / 0.5, 0, 1)
n = fbm(6, 12, 11)
n2 = fbm(24, 24, 31, 3)
dens = np.clip((n * 0.7 + n2 * 0.3 - 0.42) * 3.5, 0, 1) * band * CLOUD
# 雲の色：夕日の側は明るいオレンジとピンクの縁、反対側は暗い紫
lit = np.clip(sun_glow * 1.4 + 0.25, 0, 1)
shade = np.clip((n - np.roll(n, 6, axis=0)) * 4 + 0.5, 0, 1)   # 上側を明るく
cloud_dark = np.array([0.28, 0.14, 0.30])
cloud_lit = np.array([1.0, 0.62, 0.50])
ccol = cloud_dark * (1 - lit[..., None]) + cloud_lit * lit[..., None]
ccol *= (0.75 + 0.5 * shade)[..., None]
col = col * (1 - dens[..., None] * 0.85) + ccol * (dens[..., None] * 0.85)

# 高いところの薄い星（天頂付近だけ）
star = (np.random.default_rng(5).random((H, W)) > 0.9993) * np.clip((elev - 0.55) / 0.3, 0, 1)
col += star[..., None] * 0.6

Image.fromarray((np.clip(col, 0, 1) * 255).astype(np.uint8)).save('skyDome.png')
print('done')
