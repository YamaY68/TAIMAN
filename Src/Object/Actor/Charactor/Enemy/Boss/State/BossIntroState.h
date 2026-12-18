#pragma once
#include "../../CommonState/EnemyStateBase.h"

// ボスの登場：威嚇のアニメを1回流し、終わったら待機アニメで待つ
// GameModeBoss が StartBattle を呼んだら（登場カメラがいつものカメラに戻り切ったら）BossIdleState へ
// ・この間は怯まない（プレイヤーは操作できないので、攻撃は来ない）
class BossIntroState :
	public EnemyStateBase
{
protected:
	void OnEnter(EnemyBase* enemy) override;
	void OnUpdate(EnemyBase* enemy) override;
private:
	bool isIdle_ = false;	// 威嚇が終わって待機アニメにしたか
};
