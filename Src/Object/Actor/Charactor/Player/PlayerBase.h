#pragma once
#include "../CharactorBase.h"
#include"../../Camera/PlayerFollowVirtualCamera.h"
#include"../../Camera/LockOnVirtualCamera.h"
#include"../../../UI/HpBar.h"
#include"../../../UI/ComboGuide.h"
class CameraManager;
class EnemyBase;
class PlayerBase :
	public CharactorBase
{
public:
    enum class ANIMATION_TYPE
    {
		NONE = -1,
		IDLE,
		WALK,
		RUN,
		GUARD,
		DIVE,
		EVADE,
		PARRY,

		RIGHT_WALK,
		LEFT_WALK,

		LIGHT_ATTACK_1,
		LIGHT_ATTACK_2,
		LIGHT_ATTACK_3,
		LIGHT_ATTACK_4,

		HEAVY_ATTACK_1,
		HEAVY_ATTACK_2,
		HEAVY_ATTACK_3,
		HEAVY_ATTACK_4,

		FINISH,

		HIT,
		DEATH,

		BREAK_ATTACK,	// ブレイク攻撃（後から足したので最後）
    };

	enum class ATTACK_TYPE
	{
		NONE=-1,

		LIGHT_ATTACK_1,
		LIGHT_ATTACK_2,
		LIGHT_ATTACK_3,
		LIGHT_ATTACK_4,

		HEAVY_ATTACK_1,
		HEAVY_ATTACK_2,
		HEAVY_ATTACK_3,
		HEAVY_ATTACK_4,

		FINISH,
	};

	//コンストラクタ
    PlayerBase(CameraManager*cameraManager);
	//デストラクタ
    virtual ~PlayerBase(void)override;
	//初期化
	void SubInit(void)override;
	//更新
    void SubUpdate(void)final;
	//描画
    void SubDraw(void)override;
	//解放
	void SubRelease(void)override;
	//攻撃リクエスト処理
	virtual void RequestAttack(void) = 0;
	/// <summary>
	/// 次回攻撃設定
	/// </summary>
	/// <param name="lightType">弱攻撃遷移先</param>
	/// <param name="heavyType">強攻撃遷移先</param>
	void SetNextComboChoices(ATTACK_TYPE lightType, ATTACK_TYPE heavyType);
	/// <summary>
	/// コンボ受付バッファ時間の設定
	/// </summary>
	/// <param name="frames"></param>
	void SetComboBuffer(float frames);
	//コンボ情報のクリア
	void ClearCombo(void);
	/// <summary>
	/// 攻撃種別の設定
	/// </summary>
	/// <param name="isLight"></param>
	void SetAttackType(bool isLight);
	//意図移動方向ベクトルの取得
	VECTOR GetIntendInputMoveDir(void) { return intendInputMoveDir_; }
	//カメラマネージャーの取得
	CameraManager* GetCameraManager(void) { return cameraManager_; }
	//カメラ向きを反映した入力方向ベクトルを取得
	VECTOR CalculateCameraRelativeMoveDir(void)const;
	// 移動入力（左スティック優先、無ければWASD）。カメラ基準変換前のローカル方向
	static VECTOR GetMoveInput(void);
	//入力方向へアクターを即座に向ける
	void RotateTowardsIntendInput(void);

	void SetLockonFlag(bool flag) { isLockon_ = flag; }
	//操作できなくする（登場演出中など。待機・移動の入力とロックオンを受け付けない）
	void SetInputLocked(bool flag) { isInputLocked_ = flag; }
	bool IsInputLocked(void)const { return isInputLocked_; }
	bool IsLockon(void) { return isLockon_; }
	DamageResult TakeDamage(const DamageInfo& info)override;
	//怯み（被弾ステートへの移行）
	void ApplyHitReaction(const DamageInfo& info, bool isGuardHit = false);
	//ノックバック方向（被弾時の攻撃の向き）
	VECTOR GetKnockbackDir(void)const { return knockbackDir_; }
	//被弾後の無敵を開始（HitState終了時）
	void StartPostHitInvincible(void) { postHitInvincibleTimer_ = POST_HIT_INVINCIBLE_FRAMES; }
	//演出中などで強制的に無敵にする
	void SetForceInvincible(bool flag) { forceInvincible_ = flag; }
	//カウンターセンサー（ジャスト回避・パリィ）の判定
	CounterResult OnCounterSensor(void)override;
	void OnParrySucceeded(void)override;
	void OnAttackSpawned(const AttackParam& param)override;
	//ラッシュ・ブレイク攻撃の対象（range以内で一番近い敵）。いなければnullptr
	EnemyBase* FindRushTarget(float range);
	//ブレイク中の敵のうち range 以内で一番近いもの。いなければnullptr
	EnemyBase* FindBreakTarget(float range);
	//IDからアクターを取得
	ActorBase* GetActorById(EntityID id) { return world_ ? world_->GetActor(id) : nullptr; }
protected:
	bool isInputLocked_ = false;	// 操作できないか（登場演出中など）
	// 描くときのマテリアル（プレイヤーは少し明るくする）
	MATERIAL GetMaterialType(void) const override { return MATERIAL::PLAYER; }
	virtual void ReturnToIdle(void) {};
	//プレイヤーごとの更新（SubUpdate の最後に呼ぶ。SubUpdate は final なので、派生はこちらを使う）
	virtual void UpdateCharacter(void) {};
	//怯まない（スーパーアーマー）か。ダメージは受けるが、被弾ステートに移らない
	virtual bool IsSuperArmor(void) const { return false; }
	virtual void CreateAttack(void) {};
	void IntendInputMoveDir(void);
	//カウンターセンサーの追加（InitColliderで呼ぶこと）
	void AddCounterSensor(float height);
	static constexpr float JUST_EVADE_SENSOR_RADIUS = 60.0f;
	static constexpr float PARRY_SENSOR_RADIUS = 50.0f;
	//自分の攻撃のレイヤー
	ColliderLayer GetAttackLayer(void)const override { return ColliderLayer::PLAYER_ATTACK; }
	CameraManager* cameraManager_ = nullptr;
	std::unique_ptr<PlayerFollowVirtualCamera> followCamera_ = nullptr;
	std::unique_ptr<LockOnVirtualCamera> lockOnCamera_ = nullptr;
	int bufferTimer_ = 0;
	bool isLightAttack_ = true;
	float comboBufferTimer_ = 0.0f;
	ATTACK_TYPE nextLightAttackType_ = ATTACK_TYPE::NONE;
	ATTACK_TYPE nextHeavyAttackType_ = ATTACK_TYPE::NONE;
	VECTOR intendInputMoveDir_ = { 0.0f, 0.0f, 0.0f };
	bool isLockon_ = false;
	int justEvadeDebugTimer_ = 0;	//デバッグ：ジャスト回避成立表示の残りフレーム
	int hitDebugTimer_ = 0;			//デバッグ：被弾表示の残りフレーム
	int lastDamage_ = 0;			//デバッグ：最後に受けたダメージ
	static constexpr int POST_HIT_INVINCIBLE_FRAMES = 15;	//被弾後の無敵フレーム
	int postHitInvincibleTimer_ = 0;
	bool forceInvincible_ = false;	//演出中などの強制無敵
	VECTOR knockbackDir_ = { 0.0f, 0.0f, 0.0f };
	int counterSensorIndex_ = -1;	//カウンターセンサーのコライダー番号
	// サウンド（仮：後でSoundManagerへ移行）
	int attackSe_ = -1;
	int parrySe_ = -1;
	int justEvadeSe_ = -1;
	static void PlaySe(int handle);
	static void ReleaseSe(int& handle);
	int parryDebugTimer_ = 0;		//デバッグ：パリィ成立表示の残りフレーム
	ComboGuide comboGuide_;		// 左上の HP バーの下のコンボ表
	HpBar hpBar_{ GetColorF(0.24f, 0.78f, 0.31f, 1.0f) };	// HPバー（HpBarPS）

};
