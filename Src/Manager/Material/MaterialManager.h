#pragma once
#include<ShaderKit/ShaderKit.h>

// マテリアルの種類（増やすときは、ここに1つと、cpp の表に1行）
enum class MATERIAL
{
	STANDARD,	// 通常（光が当たり、影も落とす）：キャラクター、敵など
	STAGE,		// 床・ステージ（影は受けるだけで落とさない）
	SKYDOME,	// 空（SkyPS。色は SkyEventHandler が空の種類ごとに書き込む）
	PLAYER,		// プレイヤー（通常と同じで、色だけ明るくする）
	PLAYER_SWORD,	// プレイヤーの剣（光る量を Submit ごとに渡す）
	CLOUD,		// 雲のドーム（半透明。後ろの空と太陽を透かす。値は SKYDOME と同じ）
	BOSS,		// ボス（通常と同じで、刃だけ光らせられる。光る量は Submit で渡す）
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

	// 書き換え用（空と雲だけ。1つしかない物なので、全体の値として書き換えてよい：SkyEventHandler）
	sk::Material& GetEditable(MATERIAL type);

private:
	static MaterialManager* instance_;
	explicit MaterialManager(sk::Renderer& renderer);
	~MaterialManager(void) = default;

	sk::Material* materials_[(int)MATERIAL::MAX] = {};
};
