#pragma once
#include<DxLib.h>
#include<memory>
#include<vector>
#include<map>

#include"../Common/Movement.h"
#include"../Common/Transform.h"
#include"Collider/Collider.h"
#include"Collider/HitContext.h"
#include"EntityKind.h"
#include"Common/StateMachine.h"
#include"AttackObject/AttackParam.h"
#include"IActorWorld.h"
#include"Common/AnimNotify.h"
#include"../../Manager/Material/MaterialManager.h"

using EntityID = uint32_t;
class AnimationController;


class ActorBase
{
public:
	enum class BodyType
	{
		STATIC,
		DYNAMIC,
	};
	//コンストラクタ
	ActorBase(void);
	//デストラクタ
	virtual ~ActorBase(void);

	//読み込み
	void Load(void);
	//初期化
	void Init(void);
	//更新
	void Update(float timeScale=1);
	//更新後処理
	void PostUpdate(void);
	//3Dの描画（段階4で ShaderKit への登録になる。特別な見た目は派生で上書き）
	virtual void Draw3D(void);
	//UIの描画（SubDraw：HPバーやデバッグ文字）
	void DrawUI(void) { SubDraw(); }
#ifdef _DEBUG
	//デバッグ用の3D表示（当たり判定）
	void DrawDebug3D(void);
#endif
	//解放
	void Release(void);
	//トランスフォームの取得
	Transform& GetTransform(void) { return transform_; }
	//ボディタイプの取得
	BodyType GetBodyType(void) { return bodyType_; }
	//移動処理クラスの取得
	Movement& GetMoveMent(void) { return movement_; }

	//コライダー群の取得
	std::vector<Collider>& GetColliders(void) { return colliders_; }
	//エンティティ種類の取得
	ENTITY_KIND GetEntityKind(void) { return kind_; }
	//アニメーションコントローラーの取得
	AnimationController* GetAnimationController(void)const { return animationController_.get(); }
	/// <summary>
	/// オブジェクト間の衝突処理
	/// </summary>
	/// <param name="context"></param>
	void OnCollision(const HitContext& context);
	/// <summary>
	/// ステートの登録
	/// </summary>
	/// <typeparam name="S">型名</typeparam>
	/// <typeparam name="...Args">引数型</typeparam>
	/// <param name="...args">引き数</param>
	template <typename S, typename... Args>
	void RegisterState(Args&&... args)
	{
		stateMachine_.RegisterState<S>(std::forward<Args>(args)...);
	}
	//ステートの遷移
	template <typename S>
	void ChangeState()
	{
		stateMachine_.ChangeState<S>();
	}
	//現在ステートの取得
	IState<ActorBase>* GetCurrentState() const { return stateMachine_.GetCurrentState(); }
	//現在ステート名の取得
	const char* GetCurrentStateName() const { return stateMachine_.GetCurrentStateName(); }
	/// <summary>
	/// ステートの取得
	/// </summary>
	/// <typeparam name="S">型名</typeparam>
	/// <param name=""></param>
	/// <returns></returns>
	template<typename S>
	S* GetState(void)const { return stateMachine_.GetState<S>(); }
	bool IsActive(void)const { return isActive_; }
	//時間倍率（バレットタイムなど）を無視して等速で動くか
	void SetIgnoreTimeScale(bool flag) { ignoreTimeScale_ = flag; }
	bool IsIgnoreTimeScale(void)const { return ignoreTimeScale_; }
	//今フレームの時間倍率が1未満か（バレットタイム中。時間倍率を無視中は常にfalse）
	bool IsBulletTime(void)const { return slowTime_ < 1.0f; }
	//デバッグ：アニメ番号・進行率・今の区間にいるNotify名を描画
	void DrawNotifyDebug(int x, int y, unsigned int color = 0xffffff) const;
	bool CanLockOn(void)const { return canLockOn_; }
	ENTITY_KIND GetKind(void)const { return kind_; }
	int GetEntityID(void)const { return entityID_; }
	void SetEntityID(EntityID id) { entityID_ = id; }
	virtual bool IsDead(void)const { return false; }
	void SetWorld(IActorWorld* world) { world_ = world; }
	void SpawnAttack(const AttackParam& param, ColliderLayer layer);
protected:
	/// <summary>
/// コライダー登録
/// </summary>
/// <param name="collider">登録するコライダー</param>
	void AddCollider(Collider collider);

	virtual void SubLoad(void) {};
	virtual void SubInit(void) {};
	virtual void SubUpdate(void) {};
	virtual void SubDraw(void) {};
	virtual void SubRelease(void) {};

	virtual void CreateState(void) {};
	virtual void LoadAnimation(void) {};
	virtual void InitCollider(void) {};
	virtual void InitAnimation(void) {};
	virtual void OnHit(const HitContext& context) {};
	// アニメーションのルートモーション移動量を座標に反映
	void ApplyRootMotion(void);

	// 使うマテリアルの種類（特別な物は派生で上書き）
	virtual MATERIAL GetMaterialType(void) const { return MATERIAL::STANDARD; }
	// MaterialManager から受け取ったマテリアル（作らない・消さない）
	const sk::Material* material_ = nullptr;

	BodyType bodyType_ = BodyType::STATIC;
	Movement movement_;
	Transform transform_;
	std::vector<Collider> colliders_;

	std::unique_ptr<AnimationController> animationController_ = nullptr;
	StateMachine<ActorBase> stateMachine_{ this };
	EntityID entityID_ = 0xffffffff;
	ENTITY_KIND kind_ = ENTITY_KIND::NONE;
	bool isDraw_ = true;
	bool isActive_ = true;
	float slowTime_ = 1.0f;
	bool ignoreTimeScale_ = false;
	bool canLockOn_ = false;
	VECTOR lockOnPos_ = { 0.0f,0.0f,0.0f };
	IActorWorld* world_ = nullptr;

	//通知の登録
	void AddNotifies(int animType, const std::string& jsonPath);
	//通知が発生したとき
	virtual void OnNotify(const AnimNotify& n) {};
	bool IsInNotify(const std::string& name)const;
	//今のアニメで指定名のNotify区間を取得（なければfalse）
	bool GetNotifyRange(const std::string& name, float& startRate, float& endRate)const;
	//ルートモーションのXZを座標に反映しない（補間移動中など）。見た目のアニメはそのまま
	bool ignoreRootMotionXZ_ = false;
	private:
		void UpdateNotifies(void);
		std::map<int, std::vector<AnimNotify>>notifies_;
		int prevAnimType_ = -1;
		float prevAnimRate_ = 0.0f;
};