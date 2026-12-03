#pragma once
#include "../../../Common/IState.h"
#include "../EnemyBase.h"

/// <summary>
/// 敵ステートの基底
/// ステートマシンは ActorBase 共通のまま、ここで EnemyBase* に変換して渡す
/// （各ステートでキャストを書かなくて済むように）
/// </summary>
class EnemyStateBase :
	public IState<ActorBase>
{
public:
	void Enter(ActorBase* owner) final
	{
		stateFrame_ = 0;
		OnEnter(static_cast<EnemyBase*>(owner));
	}
	void Update(ActorBase* owner) final { OnUpdate(static_cast<EnemyBase*>(owner)); }
	void Exit(ActorBase* owner) final { OnExit(static_cast<EnemyBase*>(owner)); }

	//このステート中に被弾で怯むか（バレットタイム中は無視して怯む）
	bool CanFlinch(void)const { return canFlinch_; }

protected:
	virtual void OnEnter(EnemyBase* enemy) {}
	virtual void OnUpdate(EnemyBase* enemy) {}
	virtual void OnExit(EnemyBase* enemy) {}

	bool canFlinch_ = true;
};
