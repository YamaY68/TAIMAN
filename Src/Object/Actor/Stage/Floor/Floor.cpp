#include "Floor.h"
#include<DxLib.h>
#include<cstdio>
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

	// 一時的：床の形式と法線マップを出力（確認用）
	{
		const int id = transform_.modelId;
		char buf[256];
		sprintf_s(buf, "[Floor] Mat0 NormalMapTex=%d  TListNum=%d\n",
			MV1GetMaterialNormalMapTexture(id, 0), MV1GetTriangleListNum(id));
		OutputDebugStringA(buf);
		for (int t = 0; t < MV1GetTriangleListNum(id); t++)
		{
			sprintf_s(buf, "[Floor] TList%d VertexType=%d (1FRAME=%d NMAP_1FRAME=%d)\n", t,
				MV1GetTriangleListVertexType(id, t), DX_MV1_VERTEX_TYPE_1FRAME, DX_MV1_VERTEX_TYPE_NMAP_1FRAME);
			OutputDebugStringA(buf);
		}
	}
}

void Floor::SubInit(void)
{
	transform_.scl = VGet(2,0.5f, 2);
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
	collider.box.halfSize = VGet(1000.0f, 10.0f, 1000.0f);
	// 当たり判定の上面を見た目の地面に合わせる（上面 = offset.y + halfSize.y）
	collider.offset = VGet(0.0f, 20.0f, 0.0f);
	AddCollider(collider);
}
