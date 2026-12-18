#include "SceneTIile.h"
#include<DxLib.h>
#include<algorithm>
#include<cmath>
#include<cstring>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"

namespace
{
	const char* TITLE_IMAGE = "Data/Image/Title.png";
	const char* TITLE_PS = "Data/Shader/TitlePS.cso";
	const char* PRESS_TEXT = "PRESS SPACE";
	constexpr int PRESS_Y = Application::SCREEN_HEIGHT * 3 / 4;	// 文字の下あたり
	constexpr float BLINK_SEC = 1.0f;							// 点滅の周期（秒）

	constexpr float INTRO_SEC = 1.2f;		// モザイクからくっきりするまで
	constexpr float DISSOLVE_SEC = 1.0f;	// 崩れて消えるまで

	constexpr bool GLITCH_ENABLE = true;	// 動画で目立ちすぎるなら false
	constexpr float GLITCH_MIN_SEC = 2.0f;	// グリッチの間隔（最短）
	constexpr float GLITCH_MAX_SEC = 4.0f;	// グリッチの間隔（最長）
	constexpr float GLITCH_SEC = 0.15f;		// グリッチが続く時間

	constexpr int CB_SLOT = 7;				// TitlePS の b7（SK_CB_MATERIAL）

	// TitlePS の cbTitle と同じ並び（32バイト）
	struct TitleParams
	{
		float time;
		float intro;
		float dissolve;
		float glitch;
		float screen[2];
		float seed;
		float pad;
	};

	float RandRange(float minV, float maxV)
	{
		return minV + (maxV - minV) * static_cast<float>(GetRand(1000)) / 1000.0f;
	}
}

SceneTitle::SceneTitle(void)
	: titleImage_(-1)
	, ps_(-1)
	, cb_(-1)
	, state_(STATE::INTRO)
	, time_(0.0f)
	, intro_(0.0f)
	, dissolve_(0.0f)
	, glitchWait_(0.0f)
	, glitchLeft_(0.0f)
	, glitchSeed_(0.0f)
{
}

SceneTitle::~SceneTitle(void)
{
}

void SceneTitle::SubLoad(void)
{
	titleImage_ = LoadGraph(TITLE_IMAGE);
	ps_ = LoadPixelShader(TITLE_PS);
	cb_ = CreateShaderConstantBuffer(sizeof(TitleParams));
}

void SceneTitle::SubInit(void)
{
	time_ = 0.0f;
	intro_ = 0.0f;
	dissolve_ = 0.0f;
	glitchWait_ = RandRange(GLITCH_MIN_SEC, GLITCH_MAX_SEC);
	glitchLeft_ = 0.0f;

	// シェーダーが無いときは演出なしで SPACE 待ちから
	const bool useShader = (titleImage_ != -1 && ps_ != -1 && cb_ != -1);
	state_ = useShader ? STATE::INTRO : STATE::WAIT;
}

void SceneTitle::SubUpdate(void)
{
	const float dt = SceneManager::GetInstance().GetDeltaTime();
	const bool push = KeyManager::GetInstance().GetInfo(KEY_TYPE::SPACE).down;
	time_ += dt;

	switch (state_)
	{
	case STATE::INTRO:
		intro_ += dt / INTRO_SEC;
		if (push || intro_ >= 1.0f)		// 押したら演出を飛ばす
		{
			intro_ = 1.0f;
			state_ = STATE::WAIT;
		}
		break;

	case STATE::WAIT:
		if (push)
		{
			if (ps_ == -1 || cb_ == -1 || titleImage_ == -1)
			{
				SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT);
				return;
			}
			state_ = STATE::DISSOLVE;
			glitchLeft_ = 0.0f;
		}
		break;

	case STATE::DISSOLVE:
		dissolve_ += dt / DISSOLVE_SEC;
		if (dissolve_ >= 1.0f)
		{
			SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT);
			return;
		}
		break;
	}

	// ---- グリッチ（SPACE 待ちの間だけ） ----
	if (GLITCH_ENABLE && state_ == STATE::WAIT)
	{
		glitchWait_ -= dt;
		if (glitchWait_ <= 0.0f)
		{
			glitchLeft_ = GLITCH_SEC;
			glitchWait_ = RandRange(GLITCH_MIN_SEC, GLITCH_MAX_SEC);
		}
	}
	if (glitchLeft_ > 0.0f)
	{
		glitchLeft_ -= dt;
		glitchSeed_ = static_cast<float>(GetRand(1000));	// 毎フレームずれ方を変える
	}
}

void SceneTitle::SubDraw(void)
{
	if (titleImage_ != -1 && ps_ != -1 && cb_ != -1)
	{
		DrawWithShader();
	}
	else
	{
		DrawPlain();
	}

	// 「PRESS SPACE」は SPACE 待ちの間だけ点滅させる
	if (state_ == STATE::WAIT && std::fmod(time_, BLINK_SEC) < BLINK_SEC * 0.5f)
	{
		const int tw = GetDrawStringWidth(PRESS_TEXT, static_cast<int>(strlen(PRESS_TEXT)));
		DrawString((Application::SCREEN_WIDTH - tw) / 2, PRESS_Y, PRESS_TEXT, 0xffffff);
	}
}

void SceneTitle::DrawWithShader(void)
{
	const float sw = static_cast<float>(Application::SCREEN_WIDTH);
	const float sh = static_cast<float>(Application::SCREEN_HEIGHT);

	TitleParams* p = static_cast<TitleParams*>(GetBufferShaderConstantBuffer(cb_));
	*p = {
		time_, intro_, dissolve_, (glitchLeft_ > 0.0f) ? 1.0f : 0.0f,
		{ sw, sh }, glitchSeed_, 0.0f,
	};
	UpdateShaderConstantBuffer(cb_);
	SetShaderConstantBuffer(cb_, DX_SHADERTYPE_PIXEL, CB_SLOT);

	// 画像（2688x1512）を縮めて描くので線形補間にする
	const int prevMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);
	SetUseTextureToShader(0, titleImage_);
	SetUsePixelShader(ps_);

	VERTEX2DSHADER v[4];
	const float pos[4][4] = { { 0, 0, 0, 0 }, { sw, 0, 1, 0 }, { sw, sh, 1, 1 }, { 0, sh, 0, 1 } };	// x, y, u, v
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
	SetUseTextureToShader(0, -1);
	SetDrawMode(prevMode);
}

void SceneTitle::DrawPlain(void)
{
	const int sw = Application::SCREEN_WIDTH;
	const int sh = Application::SCREEN_HEIGHT;

	if (titleImage_ == -1)
	{
		DrawString(0, 0, "title", 0xffffff);
		return;
	}

	// 縦横比を保ったまま画面に収まる最大サイズで中央に描く
	int w = 0, h = 0;
	GetGraphSize(titleImage_, &w, &h);
	const float scale = (std::min)(static_cast<float>(sw) / w, static_cast<float>(sh) / h);
	const int dw = static_cast<int>(w * scale);
	const int dh = static_cast<int>(h * scale);
	const int x = (sw - dw) / 2;
	const int y = (sh - dh) / 2;
	DrawExtendGraph(x, y, x + dw, y + dh, titleImage_, FALSE);
}

void SceneTitle::SubRelease(void)
{
	if (titleImage_ != -1) DeleteGraph(titleImage_);
	if (ps_ != -1) DeleteShader(ps_);
	if (cb_ != -1) DeleteShaderConstantBuffer(cb_);
	titleImage_ = -1;
	ps_ = -1;
	cb_ = -1;
}
