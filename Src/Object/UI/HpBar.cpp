#include "HpBar.h"
#include<algorithm>
#include"../../Manager/Scene/SceneManager.h"

int HpBar::ps_ = -1;
int HpBar::cb_ = -1;
int HpBar::users_ = 0;

namespace
{
	constexpr int CB_SLOT = 7;		// HpBarPS の b7（SK_CB_MATERIAL）

	// HpBarPS の cbHpBar と同じ並び（48バイト）
	struct HpBarParams
	{
		float fill[4];
		float rate;
		float trail;
		float flash;
		float time;
		float size[2];
		float border;
		float pad;
	};
}

HpBar::HpBar(COLOR_F fill)
	: fill_(fill)
{
	users_++;
}

HpBar::~HpBar(void)
{
	if (--users_ > 0) return;
	if (ps_ != -1) DeleteShader(ps_);
	if (cb_ != -1) DeleteShaderConstantBuffer(cb_);
	ps_ = -1;
	cb_ = -1;
}

void HpBar::Draw(int x, int y, int w, int h, float rate)
{
	rate = (std::min)((std::max)(rate, 0.0f), 1.0f);

	// ---- 遅れて減る分と白い光（実時間で進める） ----
	const float dt = SceneManager::GetInstance().GetDeltaTime();
	if (rate_ < 0.0f) trail_ = rate;					// 最初のフレーム
	else if (rate < rate_)								// 減った
	{
		holdTimer_ = HOLD_SEC;
		flashTimer_ = FLASH_SEC;
	}
	rate_ = rate;
	if (trail_ < rate) trail_ = rate;					// 回復はすぐ追いつく
	if (holdTimer_ > 0.0f) holdTimer_ -= dt;
	else trail_ = (std::max)(rate, trail_ - TRAIL_SPEED * dt);
	if (flashTimer_ > 0.0f) flashTimer_ -= dt;

	// ---- シェーダー（最初に使うときに読む） ----
	if (ps_ == -1) ps_ = LoadPixelShader("Data/Shader/HpBarPS.cso");
	if (cb_ == -1) cb_ = CreateShaderConstantBuffer(sizeof(HpBarParams));
	if (ps_ == -1 || cb_ == -1)
	{
		DrawFallback(x, y, w, h, rate);
		return;
	}

	const float left = (float)(x - BORDER);
	const float top = (float)(y - BORDER);
	const float ow = (float)(w + BORDER * 2);
	const float oh = (float)(h + BORDER * 2);

	HpBarParams* p = static_cast<HpBarParams*>(GetBufferShaderConstantBuffer(cb_));
	*p = {
		{ fill_.r, fill_.g, fill_.b, BG_ALPHA },
		rate, trail_, (std::max)(flashTimer_, 0.0f) / FLASH_SEC,
		(float)(GetNowCount() % 100000) / 1000.0f,
		{ ow, oh }, (float)BORDER, 0.0f,
	};
	UpdateShaderConstantBuffer(cb_);
	SetShaderConstantBuffer(cb_, DX_SHADERTYPE_PIXEL, CB_SLOT);

	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	SetUsePixelShader(ps_);

	VERTEX2DSHADER v[4];
	const float pos[4][4] = { { left, top, 0, 0 }, { left + ow, top, 1, 0 }, { left + ow, top + oh, 1, 1 }, { left, top + oh, 0, 1 } };	// x, y, u, v
	for (int i = 0; i < 4; i++)
	{
		v[i].pos = VGet(pos[i][0], pos[i][1], 0.0f);
		v[i].rhw = 1.0f;
		v[i].dif = GetColorU8(255, 255, 255, 255);
		v[i].spc = GetColorU8(255, 255, 255, 255);
		v[i].u = pos[i][2];
		v[i].v = pos[i][3];
		v[i].su = 0.0f;
		v[i].sv = 0.0f;
	}
	const unsigned short idx[6] = { 0, 1, 3, 1, 2, 3 };
	DrawPolygonIndexed2DToShader(v, 4, idx, 2);

	SetUsePixelShader(-1);
	SetDrawBlendMode(prevBlend, prevParam);
}

void HpBar::DrawFallback(int x, int y, int w, int h, float rate) const
{
	DrawBox(x - BORDER, y - BORDER, x + w + BORDER, y + h + BORDER, GetColor(20, 20, 20), true);
	DrawBox(x, y, x + (int)(w * rate), y + h,
		GetColor((int)(fill_.r * 255), (int)(fill_.g * 255), (int)(fill_.b * 255)), true);
}
