#pragma once
#include "IEventHandler.h"
#include"../../Sky/SkyPreset.h"

// 空の切り替え（SkyChangeEvent）を受けて、今の空から指定の空へ sec 秒かけて移る
// 毎フレーム、空と雲のマテリアル・霧の色・光の色に書き込む
class SkyEventHandler :
	public IEventHandler
{
public:
	SkyEventHandler(void) = default;
	~SkyEventHandler(void)override { Release(); }

	void Init(GameContext* context)override;
	void Update(void)override;
	void Release(void)override;

private:
	static constexpr SKY_TYPE START_SKY = SKY_TYPE::DUSK;	// ボスがいないときの空

	SkyPreset from_ = {};		// 移る前
	SkyPreset to_ = {};			// 移った後
	SkyPreset current_ = {};	// 今
	float timer_ = 0.0f;		// 経過（秒）
	float duration_ = 0.0f;		// かける時間（秒。0 で移り終わっている）

	void Change(SKY_TYPE type, float sec);
	void Apply(const SkyPreset& p);
};
