#pragma once

class ActorManager;

// ステージの見えない円の壁：プレイヤーと敵を、中心から RADIUS の内側に押し戻す（xz だけ）
// 当たり判定の後、PostUpdate（transform_.Update）の前に SceneGame が呼ぶ
class StageBoundary
{
public:
	static void Apply(const ActorManager& actorManager);

private:
	static constexpr float CENTER_X = 0.0f;		// 円の中心（床の位置）
	static constexpr float CENTER_Z = 0.0f;
	static constexpr float RADIUS = 1200.0f;	// 出られる範囲（床の縁は 1400。カメラが後ろ 150 にいても遺跡に届かないように）
};
