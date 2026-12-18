#include "ScenePause.h"
#include<DxLib.h>
#include"../../Manager/Input/KeyManager.h"
#include"../../Manager/Scene/SceneManager.h"
#include"../../Application.h"
#include"../../Common/GameFont.h"
#include"../../Manager/Sound/SoundManager.h"

ScenePause::ScenePause(void)
{
}

ScenePause::~ScenePause(void)
{
}

void ScenePause::SubInit(void)
{
	frame_ = 0;
	selectedIndex_ = 0;
	menuItems_.clear();

	const SCENE_ID under = SceneManager::GetInstance().GetUnderSceneID();

	// タイトル：終了確認だけを即表示
	if (under == SCENE_ID::TITLE)
	{
		exitOnly_ = true;
		frame_ = EXPAND_FRAMES;
		OpenYesNo("ゲームを終了しますか？", []() { Application::GetInstance().RequestExit(); });
		return;
	}

	update_ = &ScenePause::AppearUpdate;
	draw_ = &ScenePause::ExpandDraw;

	// 決着後のリザルト：確認なしで即実行
	isResult_ = (under == SCENE_ID::GAME
		&& SceneManager::GetInstance().GetGameResult() != SceneManager::GameResult::NONE);
	if (isResult_)
	{
		menuItems_.push_back({ "リトライ", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::GAME); } });
		menuItems_.push_back({ "セレクトに戻る", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT); } });
		menuItems_.push_back({ "タイトルに戻る", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::TITLE); } });
		return;
	}

	menuItems_.push_back({ under == SCENE_ID::GAME ? "ゲームに戻る" : "戻る", [this]() { Close(); } });
	if (under == SCENE_ID::GAME)
	{
		menuItems_.push_back({ "操作説明", [this]() {
			update_ = &ScenePause::ControlsUpdate;
			draw_ = &ScenePause::ControlsDraw; } });
	}
	if (under == SCENE_ID::GAME)
	{
		menuItems_.push_back({ "リトライ", [this]() {
			OpenYesNo("リトライしますか？", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::GAME); }); } });
	}
	if (under == SCENE_ID::GAME || under == SCENE_ID::GAMEOVER)
	{
		menuItems_.push_back({ "セレクトに戻る", [this]() {
			OpenYesNo("セレクト画面に戻りますか？", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::SELECT); }); } });
	}
	menuItems_.push_back({ "タイトルに戻る", [this]() {
		OpenYesNo("タイトルに戻りますか？", []() { SceneManager::GetInstance().ChangeScene(SCENE_ID::TITLE); }); } });
	// 「終了」はタイトルのみ（上の終了確認）
}

void ScenePause::SubUpdate(void)
{
	(this->*update_)();
}

void ScenePause::SubDraw(void)
{
	(this->*draw_)();
}

void ScenePause::AppearUpdate(void)
{
	// 一定フレームで開き切ったら通常操作へ
	if (++frame_ >= EXPAND_FRAMES)
	{
		frame_ = EXPAND_FRAMES;
		update_ = &ScenePause::NormalUpdate;
		draw_ = &ScenePause::NormalDraw;
	}
}

void ScenePause::NormalUpdate(void)
{
	auto& key = KEY::GetInstance();

	// PAUSEキーで閉じる（リザルトは閉じない）
	if (!isResult_ && key.GetInfo(KEY_TYPE::PAUSE).down)
	{
		SoundManager::PlaySE(SE::UI_CANCEL);
		Close();
		return;
	}

	// 上下で選択
	const int n = (int)menuItems_.size();
	if (n <= 0) return;
	if (key.GetInfo(KEY_TYPE::UP).down)   { selectedIndex_ = (selectedIndex_ + n - 1) % n; SoundManager::PlaySE(SE::UI_CURSOR); }
	if (key.GetInfo(KEY_TYPE::DOWN).down) { selectedIndex_ = (selectedIndex_ + 1) % n; SoundManager::PlaySE(SE::UI_CURSOR); }

	// 決定
	if (key.GetInfo(KEY_TYPE::ENTER).down)
	{
		SoundManager::PlaySE(SE::UI_DECIDE);
		if (isResult_) update_ = &ScenePause::WaitUpdate;	// 遷移予約の二重実行防止
		menuItems_[selectedIndex_].action();
	}
}

void ScenePause::DisappearUpdate(void)
{
	// 閉じ切ったらPop（予約）。以降は何もしない
	if (--frame_ <= 0)
	{
		frame_ = 0;
		SceneManager::GetInstance().PopScene();
		update_ = &ScenePause::WaitUpdate;
	}
}

void ScenePause::YesNoUpdate(void)
{
	auto& key = KEY::GetInstance();

	// 左右でYES/NO切り替え
	if (key.GetInfo(KEY_TYPE::LEFT).down || key.GetInfo(KEY_TYPE::RIGHT).down)
	{
		isYes_ = !isYes_;
		SoundManager::PlaySE(SE::UI_CURSOR);
	}

	bool cancel = key.GetInfo(KEY_TYPE::PAUSE).down;
	if (!cancel && key.GetInfo(KEY_TYPE::ENTER).down)
	{
		if (isYes_)
		{
			SoundManager::PlaySE(SE::UI_DECIDE);
			update_ = &ScenePause::WaitUpdate;
			execYesAction_();
			return;
		}
		cancel = true;
	}
	if (!cancel) return;
	SoundManager::PlaySE(SE::UI_CANCEL);

	// 終了確認のみ（タイトル）なら閉じる、それ以外はメニューへ戻る
	if (exitOnly_)
	{
		SceneManager::GetInstance().PopScene();
		update_ = &ScenePause::WaitUpdate;
	}
	else
	{
		update_ = &ScenePause::NormalUpdate;
		draw_ = &ScenePause::NormalDraw;
	}
}

void ScenePause::ControlsUpdate(void)
{
	auto& key = KEY::GetInstance();
	if (key.GetInfo(KEY_TYPE::ENTER).down || key.GetInfo(KEY_TYPE::PAUSE).down)
	{
		SoundManager::PlaySE(SE::UI_CANCEL);
		update_ = &ScenePause::NormalUpdate;
		draw_ = &ScenePause::NormalDraw;
	}
}

void ScenePause::ExpandDraw(void)
{
	DrawFrame(static_cast<float>(frame_) / static_cast<float>(EXPAND_FRAMES));
}

void ScenePause::NormalDraw(void)
{
	DrawFrame(1.0f);

	// リザルトの見出し
	if (isResult_)
	{
		const bool clear = SceneManager::GetInstance().GetGameResult() == SceneManager::GameResult::CLEAR;
		GameFont::DrawCenter(Application::SCREEN_WIDTH / 2, 150, clear ? "GAME CLEAR" : "GAME OVER",
			clear ? GetColor(255, 220, 0) : GetColor(255, 60, 60), FONT_SIZE::LARGE);
	}
	DrawMenu();
}

void ScenePause::DrawFrame(float rate)
{
	const float centerY = Application::SCREEN_HEIGHT / 2.0f;
	const float height = (Application::SCREEN_HEIGHT - MARGIN_SIZE) / 2.0f * rate;
	const float left = (float)MARGIN_SIZE;
	const float right = (float)(Application::SCREEN_WIDTH - MARGIN_SIZE);

	// 半透明の白い枠
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 168);
	DrawBoxAA(left, centerY - height, right, centerY + height, 0xffffff, true, 1.0f);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// 縁取り
	DrawBoxAA(left, centerY - height, right, centerY + height, 0x000000, false, 5.0f);
}

void ScenePause::DrawMenu(void)
{
	constexpr int ITEM_HEIGHT = 80;
	constexpr int INDENT = 40;		// 矢印（MEDIUM）が入る幅
	constexpr unsigned int ITEM_COLOR = 0x000000;
	constexpr unsigned int SELECTED_COLOR = 0xff6600;
	constexpr unsigned int INDICATOR_COLOR = 0xff0000;

	const int n = (int)menuItems_.size();
	const int left = Application::SCREEN_WIDTH / 2 - 100;
	int y = Application::SCREEN_HEIGHT / 2 - (n * ITEM_HEIGHT) / 2;

	for (int i = 0; i < n; i++)
	{
		int x = left;
		unsigned int color = ITEM_COLOR;
		if (i == selectedIndex_)
		{
			GameFont::Draw(x - INDENT, y, "→", INDICATOR_COLOR, FONT_SIZE::MEDIUM);
			x += INDENT;
			color = SELECTED_COLOR;
		}
		GameFont::Draw(x, y, menuItems_[i].label.c_str(), color, FONT_SIZE::MEDIUM);
		y += ITEM_HEIGHT;
	}
}

void ScenePause::YesNoDraw(void)
{
	// タイトルでは後ろのメニューを描かず確認枠のみ
	if (!exitOnly_) NormalDraw();

	constexpr int WIDTH = 440;		// 一番長い「セレクト画面に戻りますか？」が入る幅
	constexpr int HEIGHT = 150;
	const int centerX = Application::SCREEN_WIDTH / 2;
	const int centerY = Application::SCREEN_HEIGHT / 2;
	const int top = centerY - HEIGHT / 2;
	const int bottom = centerY + HEIGHT / 2;
	const int left = centerX - WIDTH / 2;
	const int right = centerX + WIDTH / 2;

	DrawBox(left, top, right, bottom, 0x000000, true);
	DrawBoxAA((float)left, (float)top, (float)right, (float)bottom, 0xffffff, false, 3.0f);

	int y = top + 24;
	GameFont::DrawCenter(centerX, y, yesNoTitle_.c_str(), 0xffffff, FONT_SIZE::SMALL);
	y += 60;

	// YES と NO を枠の中央に並べる
	constexpr int YESNO_GAP = 160;
	int x = centerX - YESNO_GAP / 2 - GameFont::GetWidth("YES", FONT_SIZE::MEDIUM) / 2;

	const char* items[2] = { "YES", "NO" };
	for (int i = 0; i < 2; i++)
	{
		const bool selected = (i == 0) == isYes_;
		const unsigned int color = selected ? 0xff0000 : 0xffffff;
		if (selected) GameFont::Draw(x - 40, y, "→", 0xff0000, FONT_SIZE::MEDIUM);
		GameFont::Draw(x, y, items[i], color, FONT_SIZE::MEDIUM);
		x += YESNO_GAP;
	}
}

void ScenePause::ControlsDraw(void)
{
	DrawFrame(1.0f);

	// 操作・キーボード・コントローラー
	struct Row { const char* action; const char* keyboard; const char* pad; };
	static const Row ROWS[] =
	{
		{ "移動",         "W A S D",            "左スティック" },
		{ "カメラ",       "← ↑ → ↓",            "右スティック" },
		{ "弱攻撃",       "J",                  "X" },
		{ "強攻撃",       "H",                  "A" },
		{ "回避",         "K",                  "B" },
		{ "ガード",       "L（押し続け）",      "RB（押し続け）" },
		{ "パリィ",       "ガード中に J",       "ガード中に X" },
		{ "ロックオン",   "I",                  "右スティック押し込み" },
		{ "ラッシュ",     "スロー中に J 連打",  "スロー中に X 連打" },
		{ "ブレイク攻撃", "ブレイク中に H",     "ブレイク中に A" },
		{ "ポーズ",       "ESC",                "START" },
	};
	constexpr int ROW_H = 36;
	constexpr int COL_ACTION = 230;		// 各列の左端（x）
	constexpr int COL_KEYBOARD = 470;
	constexpr int COL_PAD = 770;
	constexpr unsigned int TEXT_COLOR = 0x000000;
	constexpr unsigned int HEAD_COLOR = 0xff6600;
	const int count = (int)(sizeof(ROWS) / sizeof(ROWS[0]));

	int y = 110;
	GameFont::DrawCenter(Application::SCREEN_WIDTH / 2, y, "操作説明", TEXT_COLOR, FONT_SIZE::MEDIUM);
	y += 56;
	GameFont::Draw(COL_KEYBOARD, y, "キーボード", HEAD_COLOR, FONT_SIZE::SMALL);
	GameFont::Draw(COL_PAD, y, "コントローラー", HEAD_COLOR, FONT_SIZE::SMALL);
	y += ROW_H;
	for (int i = 0; i < count; i++)
	{
		GameFont::Draw(COL_ACTION, y, ROWS[i].action, TEXT_COLOR, FONT_SIZE::SMALL);
		GameFont::Draw(COL_KEYBOARD, y, ROWS[i].keyboard, TEXT_COLOR, FONT_SIZE::SMALL);
		GameFont::Draw(COL_PAD, y, ROWS[i].pad, TEXT_COLOR, FONT_SIZE::SMALL);
		y += ROW_H;
	}

	GameFont::DrawCenter(Application::SCREEN_WIDTH / 2, y + 14, "決定 / ESC で戻る", TEXT_COLOR, FONT_SIZE::SMALL);
}

void ScenePause::OpenYesNo(const std::string& title, std::function<void(void)> yesAction)
{
	yesNoTitle_ = title;
	execYesAction_ = std::move(yesAction);
	isYes_ = false;	// 誤操作防止で初期選択はNO
	update_ = &ScenePause::YesNoUpdate;
	draw_ = &ScenePause::YesNoDraw;
}

void ScenePause::Close(void)
{
	update_ = &ScenePause::DisappearUpdate;
	draw_ = &ScenePause::ExpandDraw;
}
