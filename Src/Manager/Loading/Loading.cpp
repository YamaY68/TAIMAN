#include "Loading.h"

#include <DxLib.h>
#include <cmath>

#include"../../Application.h"
#include"../../Common/GameFont.h"

Loading* Loading::instance_ = nullptr;

void Loading::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new Loading();
	}
	instance_->Init();
}

void Loading::DeleteInstance(void)
{
	if (instance_ != nullptr)
	{
		instance_->Release();
		delete instance_;
		instance_ = nullptr;
	}
}

// コンストラクタ
Loading::Loading()
	: isLoading_(false)
	, loadTimer_(0)
	, frame_(0)
{
}

// デストラクタ
Loading::~Loading()
{
}

// 初期化（ロード画面を閉じる）
void Loading::Init(void)
{
	loadTimer_ = 0;
	isLoading_ = false;
}

// 読み込み
void Loading::Load(void)
{
}

// 更新
void Loading::Update(void)
{
	frame_++;
	loadTimer_++;

	// 読込中のものがなくなって、最低ロード時間も経ったら終わり
	if (GetASyncLoadNum() == 0 && loadTimer_ >= MIN_LOAD_TIME)
	{
		Init();
	}
}

// 描画
void Loading::Draw(void)
{
	// 黒い背景
	DrawBox(0, 0, Application::SCREEN_WIDTH, Application::SCREEN_HEIGHT, GetColor(0, 0, 0), TRUE);

	// 「Now Loading」＋ 増えていく「.」（右下。点の数が変わっても文字の位置が動かないように、「...」の幅で右寄せ）
	const char* BASE = "Now Loading";
	const int dots = (frame_ / DOT_INTERVAL) % 4;
	const char* DOTS[4] = { "", ".", "..", "..." };
	const int width = GameFont::GetWidth("Now Loading...", FONT_SIZE::MEDIUM);
	const int x = Application::SCREEN_WIDTH - TEXT_RIGHT - width;
	const int y = Application::SCREEN_HEIGHT - TEXT_BOTTOM - 28;	// 28：MEDIUM の文字の高さ
	GameFont::Draw(x, y, BASE, GetColor(255, 255, 255), FONT_SIZE::MEDIUM);
	GameFont::Draw(x + GameFont::GetWidth(BASE, FONT_SIZE::MEDIUM), y, DOTS[dots], GetColor(255, 255, 255), FONT_SIZE::MEDIUM);

	// 回る点の輪（先頭が一番明るく、後ろへだんだん暗く）
	const float cx = (float)(x - RING_GAP);
	const float cy = (float)y + 14.0f;
	const int head = (frame_ / RING_STEP_FRAMES) % RING_DOTS;
	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);
	for (int i = 0; i < RING_DOTS; i++)
	{
		const int age = (head - i + RING_DOTS) % RING_DOTS;	// 0：先頭
		const int alpha = 255 - age * (220 / RING_DOTS);
		const float ang = DX_PI_F * 2.0f * i / RING_DOTS - DX_PI_F * 0.5f;
		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawCircleAA(cx + cosf(ang) * RING_RADIUS, cy + sinf(ang) * RING_RADIUS, RING_DOT_R, 12, GetColor(255, 255, 255), TRUE);
	}
	SetDrawBlendMode(prevBlend, prevParam);
}

// 解放
void Loading::Release(void)
{
}

// ロード画面を出す
void Loading::Begin(void)
{
	isLoading_ = true;
	loadTimer_ = 0;
	frame_ = 0;
}

// 非同期読み込みに切り替える
void Loading::StartAsyncLoad(void)
{
	Begin();
	// 非同期読み込み開始
	SetUseASyncLoadFlag(true);
}

// 同期読み込みに切り替える
void Loading::EndAsyncLoad(void)
{
	// 非同期読み込み終了
	SetUseASyncLoadFlag(false);
}
