#pragma once
#include<ShaderKit/ShaderKit.h>

// マテリアルの種類（増やすときは、ここに1つと、cpp の表に1行）
enum class MATERIAL
{
	STANDARD,	// 通常（光が当たり、影も落とす）：キャラクター、敵など
	STAGE,		// 床・ステージ（影は受けるだけで落とさない）
	SKYDOME,	// 光を当てず光りもしない（テクスチャそのまま）
	PLAYER,		// プレイヤー（通常と同じで、色だけ明るくする）
	PLAYER_SWORD,	// プレイヤーの剣（光る量を Submit ごとに渡す）
	CLOUD,		// 雲のドーム（半透明。後ろの空と太陽を透かす）
	MAX,
};

// マテリアルだけを受け持つ（作るのは Init で全種類1回だけ。消さずにゲームの終わりまで持つ）
// ※同じ種類は全員で共有しているので、1体のために中身を書き換えないこと（1体ずつ違う値は Submit で渡す）
class MaterialManager
{
public:
	static void CreateInstance(sk::Renderer& renderer);
	static MaterialManager& GetInstance(void);
	static void DeleteInstance(void);

	const sk::Material& Get(MATERIAL type) const;

private:
	static MaterialManager* instance_;
	explicit MaterialManager(sk::Renderer& renderer);
	~MaterialManager(void) = default;

	sk::Material* materials_[(int)MATERIAL::MAX] = {};
};
