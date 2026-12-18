#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// タイトル画面（SceneTitle が画面全体を1枚の四角で描く。t0 にタイトル画像）
// ・登場：粗いモザイクからくっきりした絵になる（g_intro）
// ・ときどきグリッチ：横の帯がずれ、赤と青が分かれる（g_glitch）
// ・文字（特に赤い所）だけゆっくり明るさが脈打つ（g_time）
// ・SPACE で 8px のマスごとに赤橙に光り、浮きながら消える（g_dissolve）

cbuffer cbTitle : register(SK_B(SK_CB_MATERIAL))
{
    float g_time;       // 経過秒
    float g_intro;      // 登場の進み（0～1）
    float g_dissolve;   // 崩れる進み（0～1）
    float g_glitch;     // グリッチの強さ（0 か 1）
    float2 g_screen;    // 画面の大きさ（ピクセル）
    float g_seed;       // グリッチの乱数の種（毎フレーム変わる）
    float g_pad;
}

static const float MOSAIC_START = 64.0f;    // 登場直後のマスの大きさ（ピクセル）
static const float GLITCH_BANDS = 24.0f;    // グリッチの帯の数（縦方向）
static const float GLITCH_SHIFT = 0.02f;    // 帯のずれ（画面幅に対する割合）
static const float RGB_SPLIT = 0.006f;      // 赤と青のずれ（画面幅に対する割合）
static const float PULSE_SPEED = 2.1f;      // 脈打つ速さ（約3秒で1周）
static const float PULSE_BOOST = 0.35f;     // 脈打つ明るさ（+35%）
static const float DISSOLVE_CELL = 8.0f;    // 崩れるマスの大きさ（ピクセル）
static const float DISSOLVE_RISE = 60.0f;   // 消えるまでに浮く高さ（ピクセル）
static const float3 EMBER = float3(1.0f, 0.35f, 0.08f);    // 崩れるときの赤橙

float Hash(float2 p)
{
    return frac(sin(dot(p, float2(12.9898f, 78.233f))) * 43758.5453f);
}

float3 Sample(float2 uv)
{
    return tex.Sample(texSampler, saturate(uv)).rgb;
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float2 px = PSInput.uv * g_screen;

    // ---- 崩れる：マスごとに始まりをずらし、上に浮かせる ----
    float2 dcell = floor(px / DISSOLVE_CELL);
    float n = Hash(dcell + 3.1f);
    float k = saturate((g_dissolve - n * 0.6f) / 0.4f);    // このマスの進み（0～1）
    px.y += k * DISSOLVE_RISE;

    // ---- 登場：マスを大きい所から小さくしていく ----
    float e = 1.0f - pow(1.0f - g_intro, 3.0f);
    float cell = lerp(MOSAIC_START, 1.0f, e);
    if (cell > 1.01f)
    {
        px = (floor(px / cell) + 0.5f) * cell;
    }

    // ---- グリッチ：横の帯をランダムにずらす ----
    float2 uv = px / g_screen;
    float band = floor(PSInput.uv.y * GLITCH_BANDS);
    float use = step(0.55f, Hash(float2(band, g_seed + 1.0f)));
    uv.x += (Hash(float2(band, g_seed)) - 0.5f) * 2.0f * GLITCH_SHIFT * use * g_glitch;

    float2 split = float2(RGB_SPLIT * g_glitch, 0.0f);
    float3 col;
    col.r = Sample(uv + split).r;
    col.g = Sample(uv).g;
    col.b = Sample(uv - split).b;

    // ---- 文字（特に赤い所）だけ脈打つ ----
    float red = saturate((col.r - max(col.g, col.b)) * 2.5f - 1.0f);
    float pulse = 0.5f + 0.5f * sin(g_time * PULSE_SPEED);
    col *= 1.0f + red * pulse * PULSE_BOOST;

    // ---- 崩れる：赤橙に光ってから消える（背景の黒はほとんど光らない） ----
    float lit = saturate(max(col.r, max(col.g, col.b)) * 3.0f);
    col = lerp(col, EMBER * 2.0f * lit, smoothstep(0.0f, 0.5f, k));
    col *= 1.0f - smoothstep(0.5f, 1.0f, k);

    // 登場の最初は黒から
    col *= saturate(g_intro * 3.0f);

    return float4(saturate(col), 1.0f);
}
