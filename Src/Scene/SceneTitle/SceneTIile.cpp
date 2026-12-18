#include "SceneTIile.h"
#include<DxLib.h>
#include<algorithm>
#include<cstring>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"

namespace
{
	const char* TITLE_IMAGE = "Data/Image/Title.png";
	const char* PRESS_TEXT = "PRESS SPACE";
	constexpr int PRESS_Y = Application::SCREEN_HEIGHT * 3 / 4;	// 文字の下あたり
	constexpr int BLINK_FRAME = 60;								// 点滅の周期
}

SceneTitle::SceneTitle(void)
	: titleImage_(-1)
	, frame_(0)
{
}

SceneTitle::~SceneTitle(void)
{
}

void SceneTitle::SubLoad(void)
{
	titleImage_ = LoadGraph(TITLE_IMAGE);
}

void SceneTitle::SubInit(void)
{
	frame_ = 0;
}

void SceneTitle::SubUpdate(void)
{
	frame_++;
	if (KeyManager::GetInstance().GetInfo(KEY_TYPE::SPACE).down)
	{
		SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT);
		return;
	}
}

void SceneTitle::SubDraw(void)
{
	const int sw = Application::SCREEN_WIDTH;
	const int sh = Application::SCREEN_HEIGHT;

	if (titleImage_ != -1)
	{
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
	else
	{
		DrawString(0, 0, "title", 0xffffff);
	}

	// 「PRESS SPACE」を中央にゆっくり点滅させる
	if ((frame_ / (BLINK_FRAME / 2)) % 2 == 0)
	{
		const int tw = GetDrawStringWidth(PRESS_TEXT, static_cast<int>(strlen(PRESS_TEXT)));
		DrawString((sw - tw) / 2, PRESS_Y, PRESS_TEXT, 0xffffff);
	}
}

void SceneTitle::SubRelease(void)
{
	if (titleImage_ != -1)
	{
		DeleteGraph(titleImage_);
		titleImage_ = -1;
	}
}
