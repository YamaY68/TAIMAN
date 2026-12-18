#include "EffectManager.h"
#include<cmath>
#include<algorithm>
#include"../../Object/Actor/IActorWorld.h"
#include"../../Object/Actor/ActorBase.h"

EffectManager* EffectManager::instance_ = nullptr;

namespace
{
	// FxPS の cbMaterial と同じ並び（16バイト）
	struct FxParams
	{
		sk::Float4 color;	// rgb：色、a：光る強さ
		sk::Float4 option;	// x：1 なら明るさを不透明度にする
		sk::Float4 color2;	// MiasmaPS 用：rgb 内側の色、a 一番濃い時の不透明度（FxPS は読まない）
	};

	// DistortPS の cbDistort と同じ並び（16バイト）
	struct DistortParams
	{
		float strength;
		float time;
		float waveScale;
		float pad;
	};
	constexpr int DISTORT_MASK_SLOT = 1;		// マスクを渡すテクスチャの番号（DistortPS の t1）
	constexpr int DISTORT_CB_SLOT = 7;			// 定数バッファの番号（DistortPS の b7 = SK_CB_MATERIAL）
	constexpr float DISTORT_STRENGTH = 0.015f;	// 一番強い所のずらし量（画面の幅に対する割合）
	constexpr float DISTORT_WAVE_SCALE = 40.0f;	// 揺らぎの細かさ

	// GradeScreenPS の cbGrade と同じ並び（16バイト）
	struct GradeParams
	{
		float desat;
		float darken;
		float amount;
		float flash;
	};
	constexpr float GRADE_DESAT = 0.5f;		// 彩度を落とす量（0：そのまま、1：白黒）
	constexpr float GRADE_DARKEN = 0.2f;	// 暗くする量（0：そのまま、1：真っ黒）
	constexpr float GRADE_FADE_IN = 4.0f;	// かかるまで（フレーム）
	constexpr float GRADE_FADE_OUT = 12.0f;	// 戻るまで（フレーム）
	constexpr float FLASH_STRENGTH = 0.6f;	// 光った瞬間の白さ（0～1）

	// GhostPS の cbMaterial と同じ並び
	struct GhostParams
	{
		sk::Float4 color;
	};
	constexpr float GHOST_INTERVAL = 3.0f;	// 残像を残す間隔（フレーム）
	constexpr float GHOST_LIFE = 18.0f;		// 1つの残像が消えるまで（フレーム）
	constexpr float GHOST_ALPHA = 0.6f;		// 出た時の不透明度
	const sk::Float4 GHOST_COLOR = { 0.75f, 0.75f, 0.75f, 0.0f };	// rgb：色（白～グレー）、a：光る強さ（0＝光らない）

	// 子の出し方
	enum class CHILD_SPAWN
	{
		ONCE,	// 親が出た時に count 個出す（その場に残る）
		FOLLOW,	// 親が出た時に count 個出し、親に付いていく（周りの光など）
		TRAIL,	// interval フレームごとに count 個、親の位置に置いていく（通った跡の粒など）
	};

	// 子の設定
	struct ChildDef
	{
		EFFECT type = EFFECT::NONE;			// NONE なら使わない
		CHILD_SPAWN spawn = CHILD_SPAWN::ONCE;
		float interval = 1.0f;				// TRAIL の間隔（フレーム）
		int count = 1;						// 1回に出す数
		VECTOR offset = { 0.0f, 0.0f, 0.0f };	// 親からのずらし（ワールド）
		float offsetRandom = 0.0f;			// ずらしのばらつき（この半径の中でランダム）
		unsigned int tint = 0;				// 子の色（FxTint。0：親の色を受け継ぐ）
	};
	constexpr int MAX_CHILDREN = 3;

	// 種類ごとの設定（並びは EFFECT と同じ順。書かなかった項目は右の値）
	struct EffectDef
	{
		const char* path = nullptr;			// モデル
		int blendMode = DX_BLENDMODE_ADD;	// DX_BLENDMODE_ADD（光る）/ DX_BLENDMODE_ALPHA（煙など）
		sk::Float4 color = { 1.0f, 1.0f, 1.0f, 1.0f };	// rgb：色、a：光る強さ
		float lifeFrame = 30.0f;			// 出ているフレーム数
		float startScale = 1.0f;			// 拡大率（出た時）
		float endScale = 1.0f;				// 拡大率（消える時）
		float fadeStart = 0.5f;				// 消え始める割合（0～1）
		float uvSpeedU = 0.0f;				// UV が流れる速さ（1フレームあたり）
		float uvSpeedV = 0.0f;
		bool billboard = false;				// カメラを向くか
		bool billboardY = false;			// 縦は立てたまま、横だけカメラを向くか（立ち上る物用）
		bool randomRoll = false;			// 出るたびに面の中の角度を変えるか
		bool randomUV = false;				// 出るたびに UV の横のずれをランダムにするか（1本ごとに形を変える）
		bool stopWithTarget = false;		// 付いていく相手が消えたら一緒に消えるか（false ならその場に残る）
		float toCamera = 0.0f;				// 描く時にカメラの方へ寄せる距離（体に埋もれないように）
		bool alphaFromBrightness = false;	// テクスチャの明るさを不透明度にするか（黒い背景の絵を ALPHA で描く時）
		float followFrame = 0.0f;			// 付いていくフレーム数（過ぎたらその場に残る。0：ずっと）
		float distort = 0.0f;				// 後ろを歪ませる強さ（0：歪ませない）
		const char* ps = "FxPS.cso";		// 使うシェーダー
		sk::Float4 color2 = { 0.0f, 0.0f, 0.0f, 1.0f };	// 内側の色（MiasmaPS。a：一番濃い時の不透明度）
		float fadeIn = 0.0f;				// 出始めに濃くなっていく割合（0～1。0：すぐ濃い）
		float stretchMin = 1.0f;			// 縦の長さの倍率（出るたびに min～max でランダム）
		float stretchMax = 1.0f;
		float randomGap = 0.0f;				// 途切れの多さの最大（出るたびに 0～この値。0：途切れない）
		bool distortOnly = false;			// 歪みのマスクにだけ描く（見た目には描かない）
		bool realTime = false;				// スローの影響を受けない（ブレイク攻撃の当たりなど）
		// 動き（付いていかない時）
		float speed = 0.0f;					// 向きの方へ進む速さ（1フレームあたり）
		float speedRandom = 0.0f;			// 速さのばらつき（0～この値を足す）
		float dirRandom = 0.0f;				// 向きのばらつき（0：まっすぐ、1：大きく散る）
		float gravity = 0.0f;				// 1フレームごとに下へ足す速さ
		// 子
		ChildDef children[MAX_CHILDREN] = {};
	};
	const EffectDef TABLE[(int)EFFECT::MAX] =
	{
		// HIT
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 0.9f, 0.6f, 1.5f },
		  .lifeFrame = 9.0f, .startScale = 0.3f, .endScale = 1.2f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 40.0f, .alphaFromBrightness = true },
		// HIT_HEAVY
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 0.6f, 0.25f, 2.5f },
		  .lifeFrame = 14.0f, .startScale = 0.5f, .endScale = 2.0f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 50.0f, .alphaFromBrightness = true },
		// HIT_BREAK
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 1.0f, 1.0f, 4.0f },
		  .lifeFrame = 20.0f, .startScale = 0.8f, .endScale = 3.0f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 60.0f, .alphaFromBrightness = true, .realTime = true },
		// HIT_DAMAGE
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.1f, 0.01f, 0.01f, 20.0f },
		  .lifeFrame = 12.0f, .startScale = 0.4f, .endScale = 1.5f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 40.0f, .alphaFromBrightness = true },
		// PARRY
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.1f, 0.1f, 0.2f, 20.0f },
		  .lifeFrame = 16.0f, .startScale = 0.6f, .endScale = 2.5f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 50.0f, .alphaFromBrightness = true,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::ONCE, .count = 12, .offsetRandom = 20.0f, .tint = FxTint(200, 230, 255) } } },
		  // GUARD
		  {.path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.4f, 0.2f, 0.01f, 15.0f },		 
		  .lifeFrame = 8.0f, .startScale = 0.3f, .endScale = 1.0f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .toCamera = 40.0f, .alphaFromBrightness = true },
		// SLASH
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.8f, 0.92f, 1.0f, 3.0f },
		  .lifeFrame = 10.0f, .startScale = 0.9f, .endScale = 1.15f, .fadeStart = 0.2f,
		  .alphaFromBrightness = true, .followFrame = 4.0f,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::ONCE, .count = 5, .offsetRandom = 40.0f, .tint = FxTint(200, 230, 255) } } },
		// SLASH_HEAVY（青白）
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.65f, 0.85f, 1.0f, 5.0f },
		  .lifeFrame = 14.0f, .startScale = 1.0f, .endScale = 1.3f, .fadeStart = 0.2f,
		  .alphaFromBrightness = true, .followFrame = 6.0f,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::ONCE, .count = 8, .offsetRandom = 40.0f, .tint = FxTint(165, 215, 255) } } },
		// SLASH_WAVE（青白）
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.65f, 0.85f, 1.0f, 5.0f },
		  .lifeFrame = 120.0f, .startScale = 1.0f, .endScale = 1.0f, .fadeStart = 0.9f,
		  .stopWithTarget = true, .alphaFromBrightness = true, .distort = 1.0f,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::TRAIL, .interval = 2.0f, .count = 2,
		                  .offsetRandom = 30.0f, .tint = FxTint(165, 215, 255) } } },
		// MIASMA
		{ .path = "Data/Model/Effect/Miasma/Miasma.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.8f, 0.05f, 0.02f, 1.5f },
		  .lifeFrame = 120.0f, .startScale = 0.6f, .endScale = 1.2f, .fadeStart = 0.5f, .uvSpeedV = 0.004f,
		  .billboardY = true, .randomUV = true, .ps = "MiasmaPS.cso", .color2 = { 0.01f, 0.0f, 0.0f, 0.9f }, .fadeIn = 0.25f,
		  .stretchMin = 0.6f, .stretchMax = 1.8f, .randomGap = 0.5f,
		  .speed = 0.3f },
		// SHOCKWAVE（Hit の絵を歪みのマスクにだけ使う）
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA,
		  .lifeFrame = 18.0f, .startScale = 0.5f, .endScale = 6.0f, .fadeStart = 0.2f,
		  .billboard = true, .alphaFromBrightness = true, .distort = 2.0f, .distortOnly = true, .realTime = true },
		// SLASH_BREAK（巨大な青い斬撃。粒と衝撃波も出す。ブレイク攻撃中は周りがスローなので等速で消す）
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.4f, 0.75f, 1.0f, 8.0f },
		  .lifeFrame = 24.0f, .startScale = 3.5f, .endScale = 4.5f, .fadeStart = 0.2f,
		  .alphaFromBrightness = true, .followFrame = 6.0f, .distort = 1.5f, .realTime = true,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::ONCE, .count = 30, .offsetRandom = 150.0f, .tint = FxTint(150, 205, 255) },
		                { .type = EFFECT::SHOCKWAVE, .spawn = CHILD_SPAWN::ONCE, .count = 1 } } },
		// CHARGE_MOTE（出た所から dir の方へ進み、lifeFrame で中心に着く）
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.4f, 0.7f, 1.0f, 4.0f },
		  .lifeFrame = 20.0f, .startScale = 0.15f, .endScale = 0.04f, .fadeStart = 0.8f,
		  .billboard = true, .randomRoll = true, .alphaFromBrightness = true, .fadeIn = 0.3f, .realTime = true,
		  .speed = 3.0f },
		// MOTE（外へ飛び散って、少し落ちながら消える。色は tint で変える）
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 1.0f, 1.0f, 4.0f },
		  .lifeFrame = 18.0f, .startScale = 0.12f, .endScale = 0.02f, .fadeStart = 0.5f,
		  .billboard = true, .randomRoll = true, .alphaFromBrightness = true,
		  .speed = 1.5f, .speedRandom = 2.0f, .dirRandom = 1.5f, .gravity = 0.03f },
		// DUST（地面を這うように外へ広がり、少し上がりながら消える）
		{ .path = "Data/Model/Effect/Hit/Hit.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.55f, 0.45f, 0.35f, 1.0f },
		  .lifeFrame = 30.0f, .startScale = 0.3f, .endScale = 1.0f, .fadeStart = 0.3f,
		  .billboard = true, .randomRoll = true, .alphaFromBrightness = true,
		  .speed = 3.0f, .speedRandom = 2.0f, .dirRandom = 0.2f, .gravity = -0.02f },
		// CLAW_AURA（MIASMA を小さくした物。外は赤、内は黒。出した所から上へ昇って消える）
		{ .path = "Data/Model/Effect/Miasma/Miasma.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 0.08f, 0.04f, 6.0f },
		  .lifeFrame = 24.0f, .startScale = 0.12f, .endScale = 0.3f, .fadeStart = 0.3f, .uvSpeedV = 0.01f,
		  .billboardY = true, .randomUV = true, .ps = "MiasmaPS.cso", .color2 = { 0.02f, 0.0f, 0.0f, 0.85f }, .fadeIn = 0.2f,
		  .stretchMin = 0.6f, .stretchMax = 1.4f, .randomGap = 0.3f,
		  .speed = 1.0f, .speedRandom = 0.5f, .dirRandom = 0.3f },
		// SLASH_WAVE_DARK（SLASH_WAVE の赤版。芯が強く光る）
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 1.0f, 0.12f, 0.06f, 6.0f },
		  .lifeFrame = 120.0f, .startScale = 1.0f, .endScale = 1.0f, .fadeStart = 0.9f,
		  .stopWithTarget = true, .alphaFromBrightness = true, .distort = 1.0f,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::TRAIL, .interval = 2.0f, .count = 2,
		                  .offsetRandom = 30.0f, .tint = FxTint(255, 40, 20) } } },
		// SLASH_WAVE_BREAK（SLASH_WAVE の大きく青い版。ブレイク攻撃中は周りがスローなので等速）
		{ .path = "Data/Model/Effect/Slash/Slash.mv1", .blendMode = DX_BLENDMODE_ALPHA, .color = { 0.3f, 0.6f, 1.0f, 3.0f },	// 白飛びしないように控えめ
		  .lifeFrame = 120.0f, .startScale = 3.0f, .endScale = 3.0f, .fadeStart = 0.9f,
		  .stopWithTarget = true, .alphaFromBrightness = true, .distort = 1.5f, .realTime = true,
		  .children = { { .type = EFFECT::MOTE, .spawn = CHILD_SPAWN::TRAIL, .interval = 2.0f, .count = 3,
		                  .offsetRandom = 60.0f, .tint = FxTint(150, 205, 255) } } },
	};

	// -1～1 の乱数
	float RandSigned(void)
	{
		return GetRand(20000) / 10000.0f - 1.0f;
	}

	// 半径 r の中のランダムなずれ
	VECTOR RandOffset(float r)
	{
		if (r <= 0.0f) return VGet(0.0f, 0.0f, 0.0f);
		return VGet(RandSigned() * r, RandSigned() * r, RandSigned() * r);
	}
}

void EffectManager::CreateInstance(sk::Renderer& renderer)
{
	if (instance_ == nullptr) instance_ = new EffectManager(renderer);
}

EffectManager& EffectManager::GetInstance(void)
{
	return *instance_;
}

void EffectManager::DeleteInstance(void)
{
	delete instance_;
	instance_ = nullptr;
}

EffectManager::EffectManager(sk::Renderer& renderer)
	: renderer_(renderer)
{
	instances_.resize(MAX_INSTANCES);
	for (int i = 0; i < (int)EFFECT::MAX; i++)
	{
		const EffectDef& d = TABLE[i];
		baseModels_[i] = MV1LoadModel(d.path);	// 無ければ -1（そのエフェクトは出ないだけ）
		sk::Material& m = renderer.CreateMaterial("StdModelVS", d.ps, sk::RenderPass::Transparent);
		m.SetBlendMode(d.blendMode);
		m.SetCastShadow(false);
		m.SetPSParams(FxParams{ d.color, { d.alphaFromBrightness ? 1.0f : 0.0f, 0.0f, 0.0f, 0.0f }, d.color2 });
		materials_[i] = &m;
	}

	// 後ろを歪ませる（マスクの画面と、それを読むポストエフェクト）
	GetDrawScreenSize(&distortW_, &distortH_);
	distortMask_ = MakeScreen(distortW_, distortH_, FALSE);
	distortCopy_ = MakeScreen(distortW_, distortH_, FALSE);
	distortPS_ = LoadPixelShader("Data/Shader/DistortPS.cso");
	distortCB_ = CreateShaderConstantBuffer(sizeof(DistortParams));
	gradePS_ = LoadPixelShader("Data/Shader/GradeScreenPS.cso");
	gradeCB_ = CreateShaderConstantBuffer(sizeof(GradeParams));

	// 残像（半透明で重ねる）
	sk::Material& gm = renderer.CreateMaterial("StdModelVS", "GhostPS.cso", sk::RenderPass::Transparent);
	gm.SetBlendMode(DX_BLENDMODE_ALPHA);
	gm.SetCastShadow(false);
	gm.SetPSParams(GhostParams{ GHOST_COLOR });
	ghostMat_ = &gm;
}

EffectManager::~EffectManager(void)
{
	Clear();
	for (int i = 0; i < (int)EFFECT::MAX; i++)
	{
		for (int model : freeModels_[i]) MV1DeleteModel(model);
		if (baseModels_[i] != -1) MV1DeleteModel(baseModels_[i]);
	}
	if (distortMask_ != -1) DeleteGraph(distortMask_);
	if (distortCopy_ != -1) DeleteGraph(distortCopy_);
	if (distortPS_ != -1) DeleteShader(distortPS_);
	if (distortCB_ != -1) DeleteShaderConstantBuffer(distortCB_);
	if (gradePS_ != -1) DeleteShader(gradePS_);
	if (gradeCB_ != -1) DeleteShaderConstantBuffer(gradeCB_);
	for (auto& g : ghosts_) if (g.model != -1) MV1DeleteModel(g.model);
}

EffectID EffectManager::Play(EFFECT type, const VECTOR& pos, float scale, const VECTOR& dir, float rollDeg, unsigned int tint)
{
	Instance* e = Spawn(type, pos, scale, dir, rollDeg);
	if (!e) return INVALID_EFFECT_ID;
	e->tint = tint;
	EffectID id = e->id;
	SpawnChildren(*e);
	return id;
}

EffectID EffectManager::PlayFollow(EFFECT type, EntityID target, const VECTOR& offset, float scale, const std::string& frameName, float rollDeg, unsigned int tint)
{
	Instance* e = Spawn(type, VGet(0.0f, 0.0f, 0.0f), scale, VGet(0.0f, 0.0f, 1.0f), rollDeg);
	if (!e) return INVALID_EFFECT_ID;
	e->follow = FOLLOW::ACTOR;
	e->target = target;
	e->offset = offset;
	e->frameName = frameName;
	e->frameIndex = frameName.empty() ? -1 : -2;
	e->velocity = VGet(0.0f, 0.0f, 0.0f);
	e->tint = tint;
	e->childrenPending = true;	// 子は、最初の Update で付いていって位置が決まってから出す（今出すと原点に出る）
	EffectID id = e->id;
	return id;
}

void EffectManager::Detach(EffectID id)
{
	if (Instance* e = Find(id)) e->follow = FOLLOW::NONE;
}

void EffectManager::Stop(EffectID id)
{
	if (Instance* e = Find(id)) Deactivate(*e);
}

void EffectManager::Clear(void)
{
	for (auto& e : instances_)
	{
		if (e.active) Deactivate(e);
	}
	afterImageRemain_ = 0.0f;
	for (auto& g : ghosts_) g.active = false;
	gradeRemain_ = 0.0f;
	flashRemain_ = 0.0f;
}

void EffectManager::StartScreenFlash(float frames)
{
	flashTotal_ = frames;
	flashRemain_ = frames;
}

void EffectManager::StartScreenGrade(float frames)
{
	gradeTotal_ = frames;
	gradeRemain_ = frames;
}

void EffectManager::StartAfterImage(EntityID target, float frames)
{
	afterImageTarget_ = target;
	afterImageRemain_ = frames;
	afterImageTimer_ = 0.0f;	// すぐ1つ目を出す
}

void EffectManager::Update(float timeScale, IActorWorld* world)
{
	distortTime_ += timeScale;

	// 周りに出し続ける（中心から半径の中の、ランダムな床の位置）
	if (ambient_.type != EFFECT::NONE)
	{
		ambient_.timer += ambient_.perFrame * timeScale;
		while (ambient_.timer >= 1.0f)
		{
			ambient_.timer -= 1.0f;
			float ang = GetRand(3599) * 0.1f * DX_PI_F / 180.0f;
			float r = ambient_.radius * sqrtf(GetRand(1000) / 1000.0f);	// 円の中に均等に
			VECTOR pos = VGet(ambientCenter_.x + cosf(ang) * r, ambient_.groundY, ambientCenter_.z + sinf(ang) * r);
			float scale = 1.0f + GetRand(60) / 100.0f;	// 1.0～1.6 倍
			if (Instance* e = Spawn(ambient_.type, pos, scale, VGet(0.0f, 1.0f, 0.0f))) SpawnChildren(*e);
		}
	}
	for (auto& e : instances_)
	{
		if (!e.active) continue;
		const EffectDef& d = TABLE[(int)e.type];

		const float dt = d.realTime ? 1.0f : timeScale;	// スローを受けない物は等速
		e.frame += dt;
		if (e.frame >= d.lifeFrame)
		{
			Deactivate(e);
			continue;
		}

		if (e.follow != FOLLOW::NONE)
		{
			UpdateFollow(e, world);
			if (!e.active) continue;
			if (e.childrenPending)
			{
				e.childrenPending = false;
				SpawnChildren(e);
			}
		}
		else
		{
			// 自分で飛ぶ
			e.velocity.y -= d.gravity * dt;
			e.pos = VAdd(e.pos, VScale(e.velocity, dt));
		}

		// 通った跡に子を置いていく
		const EffectID selfId = e.id;
		for (int i = 0; i < MAX_CHILDREN && e.id == selfId; i++)
		{
			const ChildDef& c = d.children[i];
			if (c.type == EFFECT::NONE || c.spawn != CHILD_SPAWN::TRAIL) continue;
			e.trailTimer[i] += dt;
			while (e.id == selfId && e.trailTimer[i] >= c.interval)
			{
				e.trailTimer[i] -= c.interval;
				for (int n = 0; n < c.count; n++)
				{
					VECTOR pos = VAdd(VAdd(e.pos, c.offset), RandOffset(c.offsetRandom));
					const unsigned int tint = c.tint ? c.tint : e.tint;
					if (Instance* child = Spawn(c.type, pos, e.scale, e.dir)) child->tint = tint;
				}
			}
		}
	}

	// 残像（実際のフレームで数える。バレットタイムでも同じ間隔）
	for (auto& g : ghosts_)
	{
		if (g.active && (g.frame += 1.0f) >= GHOST_LIFE) g.active = false;
	}
	if (afterImageRemain_ > 0.0f)
	{
		afterImageRemain_ -= 1.0f;
		ActorBase* actor = world ? world->GetActor(afterImageTarget_) : nullptr;
		if (!actor || actor->GetTransform().modelId == -1)
		{
			afterImageRemain_ = 0.0f;
		}
		else if ((afterImageTimer_ -= 1.0f) <= 0.0f)
		{
			afterImageTimer_ = GHOST_INTERVAL;
			SpawnGhost(actor->GetTransform().modelId);
		}
	}
	if (gradeRemain_ > 0.0f) gradeRemain_ -= 1.0f;
	if (flashRemain_ > 0.0f) flashRemain_ -= 1.0f;
}

void EffectManager::SpawnGhost(int srcModel)
{
	// 空き（無ければ一番古いもの）
	Ghost* slot = nullptr;
	for (auto& g : ghosts_)
	{
		if (!g.active) { slot = &g; break; }
		if (!slot || g.frame > slot->frame) slot = &g;
	}

	// 複製（元のモデルが違えば作り直す）
	if (slot->model == -1 || slot->srcModel != srcModel)
	{
		if (slot->model != -1) MV1DeleteModel(slot->model);
		slot->model = MV1DuplicateModel(srcModel);
		slot->srcModel = srcModel;
		if (slot->model == -1) return;
		MV1SetWriteZBuffer(slot->model, FALSE);
		for (int i = 0; i < MV1GetMaterialNum(slot->model); i++)
		{
			MV1SetMaterialDrawBlendMode(slot->model, i, DX_BLENDMODE_ADD);
			MV1SetMaterialDrawBlendParam(slot->model, i, 255);
		}
	}

	// ポーズを写す：骨ごとのワールド行列を、親との差（ローカル行列）にして設定する
	MV1SetMatrix(slot->model, MGetIdent());
	int num = MV1GetFrameNum(srcModel);
	for (int i = 0; i < num; i++)
	{
		MATRIX world = MV1GetFrameLocalWorldMatrix(srcModel, i);
		int parent = MV1GetFrameParent(srcModel, i);
		MATRIX local = (parent >= 0)
			? MMult(world, MInverse(MV1GetFrameLocalWorldMatrix(srcModel, parent)))
			: world;
		MV1SetFrameUserLocalMatrix(slot->model, i, local);
	}

	slot->active = true;
	slot->frame = 0.0f;
}

void EffectManager::Draw3D(void)
{
	for (auto& e : instances_)
	{
		if (!e.active) continue;
		const EffectDef& d = TABLE[(int)e.type];

		float rate = e.frame / d.lifeFrame;
		float scale = e.scale * (d.startScale + (d.endScale - d.startScale) * rate);
		float alpha = 1.0f;
		if (rate > d.fadeStart && d.fadeStart < 1.0f)
		{
			alpha = 1.0f - (rate - d.fadeStart) / (1.0f - d.fadeStart);
		}
		if (d.fadeIn > 0.0f && rate < d.fadeIn) alpha *= rate / d.fadeIn;	// 出始めは薄くから
		e.alpha = alpha;

		// 描く位置（カメラの方へ寄せる）
		VECTOR toCam = VSub(GetCameraPosition(), e.pos);
		VECTOR drawPos = e.pos;
		if (d.toCamera > 0.0f && VSize(toCam) > d.toCamera)
		{
			drawPos = VAdd(e.pos, VScale(VNorm(toCam), d.toCamera));
		}

		// 向き（板の面の向き＝モデルの Z 軸。両面を描くので表裏は気にしない）
		if (d.billboard)
		{
			// 画面と平行に向ける。上方向は面と直角に直す（斜めのままだと縦につぶれて見える）
			VECTOR z = VScale(GetCameraFrontVector(), -1.0f);
			VECTOR up = GetCameraUpVector();
			VECTOR x = VCross(up, z);
			if (VSize(x) > 0.0001f)
			{
				up = VNorm(VCross(z, VNorm(x)));
				MV1SetRotationZYAxis(e.model, z, up, e.roll);
			}
		}
		else if (d.billboardY)
		{
			// 縦は立てたまま、横だけカメラを向ける
			VECTOR flat = VGet(toCam.x, 0.0f, toCam.z);
			if (VSize(flat) > 0.0001f)
			{
				MV1SetRotationZYAxis(e.model, VNorm(flat), VGet(0.0f, 1.0f, 0.0f), 0.0f);
			}
		}
		else if (VSize(e.dir) > 0.0001f)
		{
			MV1SetRotationZYAxis(e.model, VNorm(e.dir), VGet(0.0f, 1.0f, 0.0f), e.roll);
		}
		MV1SetScale(e.model, VGet(scale, scale * e.stretchY, scale));
		MV1SetPosition(e.model, drawPos);

		sk::Float4 inst = { d.uvSpeedU * e.frame + e.uvOffset, d.uvSpeedV * e.frame, alpha, e.tint ? (float)e.tint : e.gap };	// w：色（無ければ Miasma の途切れ）
		if (d.distortOnly) continue;	// 歪みのマスクにだけ描く（DrawDistort で使う）
		renderer_.Submit(e.model, *materials_[(int)e.type], inst);
	}

	// 残像
	for (const auto& g : ghosts_)
	{
		if (!g.active) continue;
		float alpha = GHOST_ALPHA * (1.0f - g.frame / GHOST_LIFE);
		renderer_.Submit(g.model, *ghostMat_, { 0.0f, 0.0f, alpha, 0.0f });
	}
}

void EffectManager::StartAmbient(EFFECT type, float perSecond, float radius, float groundY)
{
	ambient_ = { type, perSecond / 60.0f, radius, groundY, 0.0f };
}

void EffectManager::SetAmbientRate(float perSecond)
{
	ambient_.perFrame = perSecond / 60.0f;
}

void EffectManager::StopAmbient(void)
{
	ambient_.type = EFFECT::NONE;
}

void EffectManager::SetAmbientCenter(const VECTOR& center)
{
	ambientCenter_ = center;
}

void EffectManager::DrawDistort(void)
{
	bool any = false;
	for (const auto& e : instances_)
	{
		if (e.active && TABLE[(int)e.type].distort > 0.0f) { any = true; break; }
	}
	if (!any || distortMask_ == -1 || distortCopy_ == -1 || distortPS_ == -1 || distortCB_ == -1) return;

	int prevScreen = GetDrawScreen();
	MATRIX view = GetCameraViewMatrix();
	MATRIX proj = GetCameraProjectionMatrix();
	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);

	// ① マスク：絵の明るさを、そのまま歪ませる強さとして加算で描く（位置・向き・大きさは Draw3D で決めたもの）
	SetDrawScreen(distortMask_);
	SetCameraViewMatrix(view);
	SetupCamera_ProjectionMatrix(proj);
	ClearDrawScreen();
	SetUseLighting(FALSE);
	for (const auto& e : instances_)
	{
		if (!e.active) continue;
		const EffectDef& d = TABLE[(int)e.type];
		if (d.distort <= 0.0f) continue;
		int num = MV1GetMaterialNum(e.model);
		for (int i = 0; i < num; i++) MV1SetMaterialDrawBlendMode(e.model, i, DX_BLENDMODE_ADD);
		MV1SetOpacityRate(e.model, e.alpha * d.distort);
		MV1DrawModel(e.model);
		MV1SetOpacityRate(e.model, 1.0f);
		for (int i = 0; i < num; i++) MV1SetMaterialDrawBlendMode(e.model, i, d.blendMode);
	}
	SetUseLighting(TRUE);

	// ② 今の絵を写し取る
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	SetDrawScreen(distortCopy_);
	DrawGraph(0, 0, prevScreen, FALSE);

	// ③ 写した絵を、マスクの所だけずらして元の画面に描く
	SetDrawScreen(prevScreen);
	SetCameraViewMatrix(view);
	SetupCamera_ProjectionMatrix(proj);

	DistortParams* p = static_cast<DistortParams*>(GetBufferShaderConstantBuffer(distortCB_));
	*p = { DISTORT_STRENGTH, distortTime_, DISTORT_WAVE_SCALE, 0.0f };
	UpdateShaderConstantBuffer(distortCB_);
	SetShaderConstantBuffer(distortCB_, DX_SHADERTYPE_PIXEL, DISTORT_CB_SLOT);

	SetUsePixelShader(distortPS_);
	SetUseTextureToShader(0, distortCopy_);
	SetUseTextureToShader(DISTORT_MASK_SLOT, distortMask_);

	DrawFullscreen();

	// ④ 付けたものを全部外す（ShaderKit の後の処理に残さない）
	SetUseTextureToShader(0, -1);
	SetUseTextureToShader(DISTORT_MASK_SLOT, -1);
	SetUsePixelShader(-1);
	SetDrawBlendMode(prevBlend, prevParam);
}

void EffectManager::DrawScreenGrade(void)
{
	if ((gradeRemain_ <= 0.0f && flashRemain_ <= 0.0f) || distortCopy_ == -1 || gradePS_ == -1 || gradeCB_ == -1) return;

	float amount = 0.0f;
	if (gradeRemain_ > 0.0f)
	{
		float elapsed = gradeTotal_ - gradeRemain_;
		amount = (std::min)(elapsed / GRADE_FADE_IN, 1.0f) * (std::min)(gradeRemain_ / GRADE_FADE_OUT, 1.0f);
	}
	const float flash = (flashRemain_ > 0.0f && flashTotal_ > 0.0f) ? FLASH_STRENGTH * flashRemain_ / flashTotal_ : 0.0f;

	int prevScreen = GetDrawScreen();
	MATRIX view = GetCameraViewMatrix();
	MATRIX proj = GetCameraProjectionMatrix();
	int prevBlend, prevParam;
	GetDrawBlendMode(&prevBlend, &prevParam);

	// ① 今の絵を写し取る
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 255);
	SetDrawScreen(distortCopy_);
	DrawGraph(0, 0, prevScreen, FALSE);

	// ② 色を変えて元の画面に描く
	SetDrawScreen(prevScreen);
	SetCameraViewMatrix(view);
	SetupCamera_ProjectionMatrix(proj);

	GradeParams* p = static_cast<GradeParams*>(GetBufferShaderConstantBuffer(gradeCB_));
	*p = { GRADE_DESAT, GRADE_DARKEN, amount, flash };
	UpdateShaderConstantBuffer(gradeCB_);
	SetShaderConstantBuffer(gradeCB_, DX_SHADERTYPE_PIXEL, DISTORT_CB_SLOT);
	SetUsePixelShader(gradePS_);
	SetUseTextureToShader(0, distortCopy_);
	DrawFullscreen();

	// ③ 全部外す
	SetUseTextureToShader(0, -1);
	SetUsePixelShader(-1);
	SetDrawBlendMode(prevBlend, prevParam);
}

void EffectManager::DrawFullscreen(void)
{
	float w = (float)distortW_, h = (float)distortH_;
	VERTEX2DSHADER v[4];
	const float pos[4][4] = { { 0, 0, 0, 0 }, { w, 0, 1, 0 }, { w, h, 1, 1 }, { 0, h, 0, 1 } };	// x, y, u, v
	for (int i = 0; i < 4; i++)
	{
		v[i].pos = VGet(pos[i][0], pos[i][1], 0.0f);
		v[i].rhw = 1.0f;
		v[i].dif = GetColorU8(255, 255, 255, 255);
		v[i].spc = GetColorU8(255, 255, 255, 255);
		v[i].u = pos[i][2];
		v[i].v = pos[i][3];
		v[i].su = 0.0f;
		v[i].sv = 0.0f;
	}
	const unsigned short idx[6] = { 0, 1, 3, 1, 2, 3 };
	DrawPolygonIndexed2DToShader(v, 4, idx, 2);
}

EffectManager::Instance* EffectManager::Spawn(EFFECT type, const VECTOR& pos, float scale, const VECTOR& dir, float rollDeg)
{
	if (type == EFFECT::NONE) return nullptr;
	int t = (int)type;
	if (baseModels_[t] == -1) return nullptr;

	// 空きを探す（無ければ一番古いものを消して使う）
	Instance* slot = nullptr;
	for (auto& e : instances_)
	{
		if (!e.active) { slot = &e; break; }
		if (!slot || e.id < slot->id) slot = &e;
	}
	if (slot->active) Deactivate(*slot);

	// モデル（使い終わった複製があれば使い回す）
	int model = -1;
	if (!freeModels_[t].empty())
	{
		model = freeModels_[t].back();
		freeModels_[t].pop_back();
	}
	else
	{
		model = MV1DuplicateModel(baseModels_[t]);
		if (model == -1) return nullptr;
		// エフェクトは両面を描き、奥行きには書かない（重なっても欠けないように）
		for (int i = 0; i < MV1GetMeshNum(model); i++)
		{
			MV1SetMeshBackCulling(model, i, DX_CULLING_NONE);
		}
		MV1SetWriteZBuffer(model, FALSE);
		// 混ぜ方をモデルのマテリアルにも設定する（DxLib のモデルは、マテリアルの混ぜ方で描かれるため）
		for (int i = 0; i < MV1GetMaterialNum(model); i++)
		{
			MV1SetMaterialDrawBlendMode(model, i, TABLE[t].blendMode);
			MV1SetMaterialDrawBlendParam(model, i, 255);
		}
	}

	const EffectDef& d = TABLE[t];
	*slot = Instance{};
	slot->active = true;
	slot->id = nextId_++;
	slot->type = type;
	slot->model = model;
	slot->pos = pos;
	slot->scale = scale;
	// 面の中の角度（ランダムでなければ指定の傾き）
	slot->roll = d.randomRoll ? GetRand(359) * DX_PI_F / 180.0f : rollDeg * DX_PI_F / 180.0f;
	slot->uvOffset = d.randomUV ? GetRand(1000) / 1000.0f : 0.0f;	// 1本ごとに形を変える
	slot->stretchY = d.stretchMin + (d.stretchMax - d.stretchMin) * GetRand(1000) / 1000.0f;
	slot->gap = d.randomGap * GetRand(1000) / 1000.0f;
	slot->tint = 0;
	slot->childrenPending = false;

	// 向きと速さ（ばらつきを足す）
	VECTOR v = (VSize(dir) > 0.0001f) ? VNorm(dir) : VGet(0.0f, 0.0f, 1.0f);
	if (d.dirRandom > 0.0f)
	{
		VECTOR r = VAdd(v, RandOffset(d.dirRandom));
		if (VSize(r) > 0.0001f) v = VNorm(r);
	}
	slot->dir = v;
	float speed = d.speed + d.speedRandom * (RandSigned() * 0.5f + 0.5f);
	slot->velocity = VScale(v, speed);
	return slot;
}

void EffectManager::SpawnChildren(const Instance& parent)
{
	const EffectDef& d = TABLE[(int)parent.type];
	EffectID parentId = parent.id;
	VECTOR parentPos = parent.pos;
	VECTOR parentDir = parent.dir;
	float parentScale = parent.scale;
	unsigned int parentTint = parent.tint;

	for (int i = 0; i < MAX_CHILDREN; i++)
	{
		const ChildDef& c = d.children[i];
		if (c.type == EFFECT::NONE || c.spawn == CHILD_SPAWN::TRAIL) continue;
		for (int n = 0; n < c.count; n++)
		{
			VECTOR ofs = VAdd(c.offset, RandOffset(c.offsetRandom));
			Instance* child = Spawn(c.type, VAdd(parentPos, ofs), parentScale, parentDir);
			if (!child) continue;
			child->tint = c.tint ? c.tint : parentTint;	// 指定が無ければ親の色を受け継ぐ
			if (c.spawn == CHILD_SPAWN::FOLLOW)
			{
				child->follow = FOLLOW::EFFECT;
				child->parent = parentId;
				child->offset = ofs;
				child->velocity = VGet(0.0f, 0.0f, 0.0f);
			}
		}
	}
}

void EffectManager::UpdateFollow(Instance& e, IActorWorld* world)
{
	const EffectDef& d = TABLE[(int)e.type];

	if (e.follow == FOLLOW::EFFECT)
	{
		// 親のエフェクトに付いていく（ずらしはワールドのまま）
		Instance* parent = Find(e.parent);
		if (!parent)
		{
			if (d.stopWithTarget) Deactivate(e);
			else e.follow = FOLLOW::NONE;
			return;
		}
		e.pos = VAdd(parent->pos, e.offset);
		e.dir = parent->dir;
		return;
	}

	// 決めたフレームを過ぎたら、その場に残す
	if (d.followFrame > 0.0f && e.frame >= d.followFrame)
	{
		e.follow = FOLLOW::NONE;
		return;
	}

	// アクターに付いていく（相手はアクターが動いた後の位置）
	ActorBase* actor = world ? world->GetActor(e.target) : nullptr;
	if (!actor)
	{
		if (d.stopWithTarget) Deactivate(e);
		else e.follow = FOLLOW::NONE;	// その場に残す
		return;
	}
	const Transform& t = actor->GetTransform();
	if (e.frameIndex == -2)
	{
		e.frameIndex = (t.modelId != -1) ? MV1SearchFrame(t.modelId, e.frameName.c_str()) : -1;
		if (e.frameIndex < 0) e.frameIndex = -1;	// 見つからなければ相手の位置
	}
	VECTOR base = (e.frameIndex >= 0) ? MV1GetFramePosition(t.modelId, e.frameIndex) : t.pos;
	VECTOR ofs = VAdd(VAdd(VScale(t.GetRight(), e.offset.x), VScale(t.GetUp(), e.offset.y)), VScale(t.GetForward(), e.offset.z));
	e.pos = VAdd(base, ofs);
	e.dir = t.GetForward();
}

EffectManager::Instance* EffectManager::Find(EffectID id)
{
	if (id == INVALID_EFFECT_ID) return nullptr;
	for (auto& e : instances_)
	{
		if (e.active && e.id == id) return &e;
	}
	return nullptr;
}

void EffectManager::Deactivate(Instance& e)
{
	if (e.model != -1) freeModels_[(int)e.type].push_back(e.model);	// 消さずに取っておく
	e = Instance{};
}
