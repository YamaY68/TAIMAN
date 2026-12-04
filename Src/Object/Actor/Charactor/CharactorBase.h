#pragma once
#include<string>
#include<unordered_map>
#include"../ActorBase.h"
#include"../AttackObject/AttackParam.h"
#include"../Damage/IDamageable.h"

/// <summary>
/// 戦うキャラクター（プレイヤー・敵）の共通基底
/// ・HP とダメージ処理
/// ・攻撃の種類の登録と、Notify("Attack") からの攻撃の生成
/// </summary>
class CharactorBase :
	public ActorBase, public IDamageable
{
public:
	CharactorBase(void) = default;
	virtual ~CharactorBase(void) override = default;

	/// <summary>
	/// ダメージを受ける（既定：HP を減らして HIT を返す）
	/// パリィ・無敵などの判定は派生クラスで上書きし、最後に CharactorBase::TakeDamage を呼ぶ
	/// </summary>
	DamageResult TakeDamage(const DamageInfo& info) override;

	//HPの取得
	int GetHp(void)const { return hp_; }
	//最大HPの取得
	int GetMaxHp(void)const { return maxHp_; }
	//HPが0か
	bool IsHpZero(void)const { return hp_ <= 0; }
	//自分の攻撃がパリィされたとき（AttackObjectから呼ばれる）
	virtual void OnAttackParried(void) {}
	//自分の攻撃がダメージを与えたとき（ヒットSE・ヒットストップ等の受け皿）
	virtual void OnAttackHit(void) {}
	//Attack Notifyで攻撃判定を出した直後（攻撃SE等の受け皿）
	virtual void OnAttackSpawned(const AttackParam& param) {}
	//カウンターセンサーの成立種別
	enum class CounterResult { NONE, JUST_EVADE, PARRY };
	//カウンターセンサーに攻撃が触れたとき。成立した種類を返す
	virtual CounterResult OnCounterSensor(void) { return CounterResult::NONE; }
	//本体判定でパリィが成立したときの通知
	virtual void OnParrySucceeded(void) {}

protected:
	/// <summary>
	/// Notify の処理（"Attack" で攻撃を生成）
	/// 派生クラスで上書きする場合は、自分で処理しなかった通知を CharactorBase::OnNotify に渡す
	/// </summary>
	void OnNotify(const AnimNotify& n) override;

	/// <summary>
	/// 攻撃の種類の登録（JSON の arg の名前で引く）
	/// </summary>
	/// <param name="name">攻撃名</param>
	/// <param name="param">攻撃パラメータ</param>
	void RegisterAttack(const std::string& name, const AttackParam& param);

	/// <summary>
	/// Notify から攻撃を生成する直前に呼ばれる（状況に応じてパラメータを上書きする用）
	/// 例：ラッシュ中のフィニッシュは体幹の窓を開かない
	/// </summary>
	virtual void OnBeforeSpawnAttack(AttackParam& param, const AnimNotify& n) {}

	//自分の攻撃のレイヤー（プレイヤー:PLAYER_ATTACK / 敵:ENEMY_ATTACK）
	virtual ColliderLayer GetAttackLayer(void)const = 0;

	//HPの初期化
	void InitHp(int maxHp) { maxHp_ = maxHp; hp_ = maxHp; }

	int hp_ = 100;
	int maxHp_ = 100;

private:
	//Notify から攻撃を生成
	void SpawnAttackFromNotify(const AnimNotify& n);
	//攻撃名からパラメータを取得
	AttackParam GetAttackParam(const std::string& name)const;

	std::unordered_map<std::string, AttackParam>attackTable_;
};
