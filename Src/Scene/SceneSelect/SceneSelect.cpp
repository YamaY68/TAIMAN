#include "SceneSelect.h"
#include<DxLib.h>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"
#include"../../Common/GameFont.h"

namespace
{
	// 並びは DIFFICULTY と同じ順
	struct DifficultyItem
	{
		const char* label;
		const char* desc;
	};
	const DifficultyItem ITEMS[(int)DIFFICULTY::MAX] =
	{
		{ "かんたん", "ずっと青空" },
		{ "ふつう",   "ボスのHPが半分で夕方に" },
		{ "むずかしい", "最初から夕方、ボスのHPが半分で夜に" },
	};
}

SceneSelect::SceneSelect(void)
{
}

SceneSelect::~SceneSelect(void)
{
}

void SceneSelect::SubLoad(void)
{
}

void SceneSelect::SubInit(void)
{
	// 前に選んだ難易度から始める
	selectedIndex_ = (int)GameSettings::GetDifficulty();
}

void SceneSelect::SubUpdate(void)
{
	using KEY_TYPE = KEY::KEY_TYPE;
	KEY& key = KEY::GetInstance();
	const int n = (int)DIFFICULTY::MAX;

	if (key.GetInfo(KEY_TYPE::UP).down)   selectedIndex_ = (selectedIndex_ + n - 1) % n;
	if (key.GetInfo(KEY_TYPE::DOWN).down) selectedIndex_ = (selectedIndex_ + 1) % n;

	if (key.GetInfo(KEY_TYPE::ENTER).down || key.GetInfo(KEY_TYPE::SPACE).down)
	{
		GameSettings::SetDifficulty((DIFFICULTY)selectedIndex_);
		SceneManager::GetInstance().ChangeScene(SCENE_ID::GAME);
	}
}

void SceneSelect::SubDraw(void)
{
	constexpr int ITEM_HEIGHT = 80;
	constexpr int INDENT = 60;		// 矢印（LARGE）が入る幅
	constexpr unsigned int ITEM_COLOR = 0xffffff;
	constexpr unsigned int SELECTED_COLOR = 0xff6600;
	constexpr unsigned int INDICATOR_COLOR = 0xff0000;
	constexpr unsigned int DESC_COLOR = 0xaaaaaa;

	const int n = (int)DIFFICULTY::MAX;
	const int left = Application::SCREEN_WIDTH / 2 - 100;
	int y = Application::SCREEN_HEIGHT / 2 - (n * ITEM_HEIGHT) / 2;

	GameFont::Draw(left, y - ITEM_HEIGHT, "難易度を選んでください", ITEM_COLOR, FONT_SIZE::MEDIUM);

	for (int i = 0; i < n; i++)
	{
		int x = left;
		unsigned int color = ITEM_COLOR;
		if (i == selectedIndex_)
		{
			GameFont::Draw(x - INDENT, y, "→", INDICATOR_COLOR, FONT_SIZE::LARGE);
			x += INDENT;
			color = SELECTED_COLOR;
		}
		GameFont::Draw(x, y, ITEMS[i].label, color, FONT_SIZE::LARGE);
		y += ITEM_HEIGHT;
	}

	// 選んでいる難易度の説明
	GameFont::Draw(left, y, ITEMS[selectedIndex_].desc, DESC_COLOR, FONT_SIZE::SMALL);
	GameFont::Draw(left, y + 40, "上下：選ぶ　Enter / Space：決定", DESC_COLOR, FONT_SIZE::SMALL);
}

void SceneSelect::SubRelease(void)
{
}
