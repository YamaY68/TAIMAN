#pragma once
#include<DxLib.h>
#include<cstdint>
#include<string>
#include<vector>
#include<ShaderKit/ShaderKit.h>
#include"EffectType.h"

class IActorWorld;
using EntityID = uint32_t;

using EffectID = int;
constexpr EffectID INVALID_EFFECT_ID = -1;

// エフェクト（Blender で作ったモデル＋FxPS）を出す・動かす・消す
// ・時間はフレームで数える（60FPS 固定。バレットタイムの速さを掛けて進める）
// ・親のエフェクトが子のエフェクトを出せる（周りの光、通った跡の粒など。設定は cpp の表）
// ※モデルとマテリアルは種類ごとに最初に1回だけ作る（SceneManager が作り、ゲームの終わりまで持つ）
class EffectManager
{
public:
	static void CreateInstance(sk::Renderer& renderer);
	static EffectManager& GetInstance(void);
	static void DeleteInstance(void);

	// その場に出す（dir：向き。飛ぶ向き、カメラを向かない種類の面の向き）
	EffectID Play(EFFECT type, const VECTOR& pos, float scale = 1.0f, const VECTOR& dir = VGet(0.0f, 0.0f, 1.0f), float rollDeg = 0.0f, unsigned int tint = 0);
	// アクターに付いていく（offset：相手から見た 右・上・前 のずらし、frameName：骨の名前。空なら相手の位置）
	EffectID PlayFollow(EFFECT type, EntityID target, const VECTOR& offset, float scale = 1.0f, const std::string& frameName = "", float rollDeg = 0.0f, unsigned int tint = 0);
	// 付いていくのをやめて、その場に残す
	void Detach(EffectID id);
	// 途中で消す
	void Stop(EffectID id);
	// 全部消す（シーンの始めと終わり）
	void Clear(void);

	// 1フレーム進める（timeScale：バレットタイムの速さ、world：付いていく相手を探す）
	void Update(float timeScale, IActorWorld* world);
	// 描く（Renderer に Submit する）
	void Draw3D(void);
	// 後ろを歪ませるエフェクトを描く（半透明の直後に SceneManager から呼ぶ。付けたものは全部外して返る）
	void DrawDistort(void);
	// 画面全体の彩度を落として暗くする（DrawDistort の後に SceneManager から呼ぶ。付けたものは全部外して返る）
	void DrawScreenGrade(void);

	// 周りに出し続ける（もやなど）。中心は毎フレーム SetAmbientCenter で渡す
	void StartAmbient(EFFECT type, float perSecond, float radius, float groundY);
	void StopAmbient(void);
	// 出す量だけ変える（1秒に出す数。0 で止まるが、種類はそのまま）
	void SetAmbientRate(float perSecond);
	void SetAmbientCenter(const VECTOR& center);

	// 残像を出し始める（target のモデルのポーズを、一定の間隔で写して残す。frames：出す間）
	void StartAfterImage(EntityID target, float frames);
	// 画面全体の色を抜き始める（frames：かける長さ）
	void StartScreenGrade(float frames);
	// 画面を一瞬白く光らせる（frames：消えるまで）
	void StartScreenFlash(float frames);

private:
	// 付いていく先
	enum class FOLLOW
	{
		NONE,	// 付いていかない（自分で飛ぶ）
		ACTOR,	// アクター
		EFFECT,	// 親のエフェクト
	};

	struct Instance
	{
		bool active = false;
		EffectID id = INVALID_EFFECT_ID;
		EFFECT type = EFFECT::NONE;
		int model = -1;
		VECTOR pos = {};
		VECTOR dir = {};		// 面の向き
		VECTOR velocity = {};	// 1フレームに進む量
		float scale = 1.0f;
		float roll = 0.0f;		// 板の面の中での回転（ラジアン）
		float frame = 0.0f;		// 出てからのフレーム数
		float trailTimer[3] = {};	// 子を置いていく間隔の計測（子の設定ごと。数は cpp の MAX_CHILDREN と同じ）
		FOLLOW follow = FOLLOW::NONE;
		EntityID target = 0xffffffff;
		EffectID parent = INVALID_EFFECT_ID;
		VECTOR offset = {};
		std::string frameName;
		int frameIndex = -2;	// -2：まだ探していない、-1：骨なし（相手の位置）
		float alpha = 1.0f;		// 今の不透明度（Draw3D で決め、マスクを描く時にも使う）
		float uvOffset = 0.0f;	// UV の横のずれ（randomUV の時）
		float stretchY = 1.0f;	// 縦の長さの倍率
		float gap = 0.0f;		// 途切れの多さ（MiasmaPS の g_instance.w）
		unsigned int tint = 0;	// 色（FxTint。0：変えない。FxPS の g_instance.w）
		bool childrenPending = false;	// 子をまだ出していない（PlayFollow：付いていって位置が決まってから出す）
	};
	static constexpr int MAX_INSTANCES = 512;

	static EffectManager* instance_;
	explicit EffectManager(sk::Renderer& renderer);
	~EffectManager(void);

	Instance* Spawn(EFFECT type, const VECTOR& pos, float scale, const VECTOR& dir, float rollDeg = 0.0f);	// rollDeg：面の中の角度（度）
	void SpawnChildren(const Instance& parent);	// 親が出た時の子（ONCE / FOLLOW）
	void UpdateFollow(Instance& e, IActorWorld* world);
	Instance* Find(EffectID id);
	void Deactivate(Instance& e);
	void SpawnGhost(int srcModel);	// 残像を1つ残す（srcModel の今のポーズを写す）

	sk::Renderer& renderer_;
	int baseModels_[(int)EFFECT::MAX] = {};
	const sk::Material* materials_[(int)EFFECT::MAX] = {};
	std::vector<int> freeModels_[(int)EFFECT::MAX];	// 使い終わった複製（次に出すときに使い回す）
	std::vector<Instance> instances_;
	EffectID nextId_ = 0;

	// 後ろを歪ませる（陽炎）
	int distortMask_ = -1;		// 歪ませる強さを描く画面
	int distortCopy_ = -1;		// 今の絵を写し取る画面（読みながら同じ画面には書けないため）
	int distortPS_ = -1;		// DistortPS
	int distortCB_ = -1;		// DistortPS に送る値
	int distortW_ = 0;
	int distortH_ = 0;
	float distortTime_ = 0.0f;	// 揺らぎを動かす時間（フレーム）
	// 画面いっぱいの四角形を、今のシェーダーで描く
	void DrawFullscreen(void);

	// 画面全体の色（彩度・明るさ）
	int gradePS_ = -1;			// GradeScreenPS
	int gradeCB_ = -1;			// GradeScreenPS に送る値
	float gradeTotal_ = 0.0f;	// かける長さ（フレーム）
	float gradeRemain_ = 0.0f;	// 残りのフレーム
	float flashTotal_ = 0.0f;	// 白い光：消えるまでのフレーム
	float flashRemain_ = 0.0f;	// 白い光：残りのフレーム

	// 周りに出し続ける
	struct Ambient
	{
		EFFECT type = EFFECT::NONE;
		float perFrame = 0.0f;	// 1フレームに出す数（小数は貯めていく）
		float radius = 0.0f;	// 中心からこの半径の中に出す
		float groundY = 0.0f;	// 出す高さ（床の上面）
		float timer = 0.0f;
	};
	Ambient ambient_;
	VECTOR ambientCenter_ = {};

	// 残像
	struct Ghost
	{
		bool active = false;
		int model = -1;		// 写した先（元のモデルの複製）
		int srcModel = -1;	// どのモデルの複製か（違うモデルを写す時は作り直す）
		float frame = 0.0f;	// 出てからのフレーム数
	};
	static constexpr int MAX_GHOSTS = 12;
	Ghost ghosts_[MAX_GHOSTS];
	EntityID afterImageTarget_ = 0xffffffff;
	float afterImageRemain_ = 0.0f;	// 残像を出す残りのフレーム
	float afterImageTimer_ = 0.0f;		// 次の残像までのフレーム
	const sk::Material* ghostMat_ = nullptr;
};
