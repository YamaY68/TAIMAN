#include "Floor.h"
#include"../../../../Manager/Resource/ResourceManager.h"

Floor::Floor(void)
{
}

Floor::~Floor(void)
{
}

void Floor::SubLoad(void)
{
	transform_.modelId = ResourceManager::GetInstance().LoadModelDuplicate(SRC::STAGE);
}

void Floor::SubInit(void)
{
	transform_.scl = VGet(SCALE_XZ, 0.5f, SCALE_XZ);	// îºåa = 500 Å~ SCALE_XZ
	transform_.pos = VGet(0, 0, 0);
	bodyType_ = BodyType::STATIC;
}

void Floor::SubDraw(void)
{
}

void Floor::SubRelease(void)
{
}

void Floor::InitCollider(void)
{
	Collider collider;
	collider.shape = CollisionShape::CUBE;
	collider.layer = ColliderLayer::STAGE;
	collider.mask = ColliderFilter::MakeMask({ ColliderLayer::ACTOR,ColliderLayer::PLAYER,ColliderLayer::ENEMY });
	collider.isTrigger = false;
	collider.isActive = true;
	collider.box.halfSize = VGet(500.0f * SCALE_XZ, 10.0f, 500.0f * SCALE_XZ);
	// ìñÇΩÇËîªíËÇÃè„ñ Çå©ÇΩñ⁄ÇÃínñ Ç…çáÇÌÇπÇÈÅiè„ñ  = offset.y + halfSize.yÅj
	collider.offset = VGet(0.0f, 20.0f, 0.0f);
	AddCollider(collider);
}
