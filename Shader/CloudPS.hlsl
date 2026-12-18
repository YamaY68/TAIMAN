#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "SkyCommon.hlsli"
#include "Instance.hlsli"

// 雲のドーム（空のドームより少し小さい）：雲を半透明で描き、後ろの空と太陽を透かす
// 太陽に近い向きでは、雲の薄い縁が後ろからの光で明るく光る（シルバーライニング）

// 雲の色・量は SkyCommon.hlsli の cbMaterial（空の種類ごとに SkyEventHandler が書き込む）

// 出力先：0番は色、1番は光る量（半透明は2枚とも必ず出す）
struct FxOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

FxOutput main(PS_INPUT PSInput)
{
    float3 dir = normalize(PSInput.worldPos - g_cameraPos.xyz);
    float e = dir.y;
    if (e <= 0.0f || CLOUD <= 0.0f)
    {
        discard;
    }

    // 雲の模様だけを回す：CloudDome が g_instance.z で渡す角度（ラジアン）で向きを Y 軸まわりに回す
    // （光の当たり方は回さない向きで計算するので、太陽側の縁は太陽側のまま）
    float s, c;
    sincos(g_instance.z, s, c);
    float2 rxz = float2(c * dir.x - s * dir.z, s * dir.x + c * dir.z);

    // 雲の濃さ：空の高いところに平らな層があるとして、向きをその面に写す
    float2 cp = rxz / (e + 0.12f) * CLOUD_SCALE;
    float2 stretch = float2(1.0f, 2.5f);   // 横に長い雲
    float n = SkyFbm(cp * stretch);
    float nUp = SkyFbm((cp + float2(0.0f, 0.05f)) * stretch);
    float band = saturate(e / 0.03f) * saturate(1.0f - (e - 0.25f) / 0.5f);
    float dens = saturate((n - 0.45f) * 3.5f) * band * CLOUD;
    if (dens < 0.01f)
    {
        discard;
    }

    // 太陽との位置関係
    float cosA = dot(dir, SunDir());
    float ang = acos(clamp(cosA, -1.0f, 1.0f));
    float lit = saturate(SunGlow(ang) * 1.4f + 0.25f);
    float shade = saturate((n - nUp) * 4.0f + 0.5f);

    // 後ろからの光：太陽に近いほど、薄い縁（濃さが中くらい）が光る
    float silver = pow(saturate(cosA), 6.0f) * saturate(dens * (1.0f - dens) * 4.0f) * SILVER;

    float3 col = lerp(CLOUD_DARK, CLOUD_LIT, lit) * (0.75f + 0.5f * shade) + SUN_GLOW * silver;
    float alpha = dens * CLOUD_ALPHA;

    FxOutput output;
    output.color = float4(col, alpha);
    output.emissive = float4(SUN_GLOW * silver * 0.6f, alpha);   // 光る縁だけブルーム
    return output;
}
