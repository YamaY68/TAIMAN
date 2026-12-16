#include "ActorBase.h"
#include"../Common/AnimationController.h"
#include"../Manager/TimeManager/TimeManager.h"
#include "../Manager/ActorManager/ActorManager.h"
#include"Collider/Collider.h"
#include"AttackObject/AttackObject.h"
#include"../../Manager/Scene/SceneManager.h"
ActorBase::ActorBase(void)
{
}

ActorBase::~ActorBase(void)
{
}


void ActorBase::Load(void)
{
	SubLoad();
	LoadAnimation();
	CreateState();
	slowTime_ = 1.0f;
}

//初期化
void ActorBase::Init(void)
{
	material_ = &MaterialManager::GetInstance().Get(GetMaterialType());
	SubInit();
	InitCollider();
	InitAnimation();
}
//更新
void ActorBase::Update(float timeScale)
{
	slowTime_ = timeScale;
	SubUpdate();
	stateMachine_.Update();
	ApplyRootMotion();
	if (bodyType_ == BodyType::DYNAMIC){
		movement_.Update(slowTime_);
		transform_.pos = VAdd(transform_.pos, movement_.GetMovePow());
	}
	transform_.Update();
}
//3Dの描画（ShaderKit に登録するだけ。実際に描くのは EndFrame）
void ActorBase::Draw3D(void)
{
	if (transform_.modelId == -1 || material_ == nullptr) return;	// モデルの無い物（攻撃判定など）
	SceneManager::GetInstance().GetRenderer().Submit(transform_.modelId, *material_);
}
#ifdef _DEBUG
//デバッグ用の3D表示（isDebugが立っているコライダーだけ）
void ActorBase::DrawDebug3D(void)
{
	for (const auto& c : colliders_) c.DrawDebug();
}
#endif
//解放
//解放
void ActorBase::Release(void)
{
	SubRelease();
	if (animationController_)animationController_->Release();
	if (transform_.modelId != -1)
	{
		MV1DeleteModel(transform_.modelId);
		transform_.modelId = -1;
	}
}

void ActorBase::AddCollider(Collider collider)
{
	colliders_.push_back(collider);
	colliders_.back().parentPos_ = &transform_.pos;
}
void ActorBase::OnCollision(const HitContext& context)
{
	if (!context.isTrigger && bodyType_ == BodyType::DYNAMIC)
	{
		movement_.OnCollision(context.normal);
	}
	OnHit(context);
}



void ActorBase::ApplyRootMotion(void)
{
	if (!animationController_)return;

	// モデルのローカル空間での移動量
	VECTOR local = animationController_->ConsumeRootMotionDelta();
	if (ignoreRootMotionXZ_)return;	// 取り出して捨てる（溜まらないように）
	if (local.x == 0.0f && local.z == 0.0f)return;

	// Transform::Update と同じ順番（回転→拡大）でワールド空間に変換
	Quaternion q = transform_.quaRot.Mult(transform_.quaRotLocal);
	VECTOR world = q.PosAxis(local);
	world = VGet(world.x * transform_.scl.x, 0.0f, world.z * transform_.scl.z);
	movement_.AddFrameMovePow(world); 
}

void ActorBase::AddNotifies(int animType, const std::string& jsonPath)
{
	std::vector<AnimNotify>list = LoadNotifes(jsonPath);
	if (!list.empty())notifies_[animType] = std::move(list);
}

bool ActorBase::GetNotifyRange(const std::string& name, float& startRate, float& endRate) const
{
	if (!animationController_)return false;
	auto it = notifies_.find(animationController_->GetPlayType());
	if (it == notifies_.end())return false;
	for (const AnimNotify& n : it->second)
	{
		if (n.name == name)
		{
			startRate = n.startRate;
			endRate = n.endRate;
			return true;
		}
	}
	return false;
}

bool ActorBase::IsInNotify(const std::string& name) const
{
	if (!animationController_)return false;
	auto it = notifies_.find(animationController_->GetPlayType());
	if (it == notifies_.end())return false;

	const float rate = animationController_->GetProgressRate();
	for (const AnimNotify& n : it->second)
	{
		if (n.name == name && n.startRate <= rate && rate < n.endRate)return true;
	}
	return false;
}

void ActorBase::UpdateNotifies(void)
{
	if (!animationController_)return;

	const int type = animationController_->GetPlayType();
	const float rate = animationController_->GetProgressRate();

	if (type != prevAnimType_)
	{
		prevAnimType_ = type;
		prevAnimRate_ = -1.0f;
	}

	auto it = notifies_.find(type);
	if (it != notifies_.end())
	{
		for (const AnimNotify& n : it->second)
		{
			if (prevAnimRate_ < n.startRate && n.startRate <= rate)
			{
				OnNotify(n);
			}
		}
	}
	prevAnimRate_ = rate;
}

void ActorBase::SpawnAttack(const AttackParam& param, ColliderLayer layer)
{
	if (!world_)return;
	world_->Spawn(std::make_unique<AttackObject>(entityID_, world_, param, layer));
}

void ActorBase::PostUpdate(void)
{
	transform_.Update();
	if (animationController_)
	{
		animationController_->Update(slowTime_);
		UpdateNotifies();
	}
}

void ActorBase::DrawNotifyDebug(int x, int y, unsigned int color) const
{
	if (!animationController_) return;
	const int type = animationController_->GetPlayType();
	const float rate = animationController_->GetProgressRate();

	std::string active;
	auto it = notifies_.find(type);
	if (it != notifies_.end())
	{
		for (const AnimNotify& n : it->second)
		{
			if (n.startRate <= rate && rate < n.endRate)
			{
				if (!active.empty()) active += ", ";
				active += n.name;
				if (!n.arg.empty()) active += "(" + n.arg + ")";
			}
		}
	}
	DrawFormatString(x, y, color, "Anim:%d Rate:%.2f Notify:[%s]", type, rate, active.c_str());
}
