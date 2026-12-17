#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Instance.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_color;  // rgb：外側の色（薄い所）、a：光る強さ（縁だけ）
    float4 g_option; // 予備（FxPS と同じ並び）
    float4 g_color2; // rgb：内側の色（濃い所）、a：一番濃い時の不透明度
}

// 出力先：0番は色、1番は光る量（半透明は2枚とも必ず出す）
struct FxOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// もや：濃い所ほど内側の色、薄い縁ほど外側の色（縁だけ光る）
// テクスチャ：r 細い縦の筋（UV 固定。揺れだけ足す）、g つなぎ目の無いノイズ（流す）
// g_instance：xy ノイズを流す量、z 不透明度
FxOutput main(PS_INPUT PSInput)
{
    // 揺れ：上ほど大きく左右に揺らす（g_instance.x：1本ごとの違い、g_instance.y：時間で進む）
    float height = 1.0f - PSInput.uv.y;   // 0：根元 → 1：先
    float sway = sin(height * 7.0f + g_instance.x * 30.0f + g_instance.y * 40.0f) * 0.12f * height;
    float shape = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv + float2(sway, 0.0f)).r;
    float noise = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv + g_instance.xy).g;
    float density = saturate(shape * (0.4f + noise * 1.2f));

    // 途切れ：縦に流れるノイズで筋を横に切る（g_instance.w：隙間の多さ。0 なら切らない）
    float gapNoise = diffuseMapTexture.Sample(diffuseMapSampler,
        float2(g_instance.x, PSInput.uv.y * 0.5f + g_instance.y * 2.0f)).g;
    density *= smoothstep(g_instance.w, g_instance.w + 0.1f, gapNoise);

    float alpha = density * g_color2.a * g_instance.z;
    if (alpha < 0.01f)
    {
        discard;
    }

    float core = smoothstep(0.35f, 0.75f, density);   // 0：縁 → 1：芯
    float3 color = lerp(g_color.rgb, g_color2.rgb, core);

    FxOutput output;
    output.color = float4(color, alpha);
    output.emissive = float4(g_color.rgb * (1.0f - core) * g_color.a, alpha);  // a は色と同じにする（README 3-2）
    return output;
}
