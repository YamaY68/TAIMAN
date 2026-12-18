#include "SceneManager.h"
#include<EffekseerForDXLib.h>

#include"../Loading/Loading.h"
#include"../Resource/ResourceManager.h"
#include"../Input/KeyManager.h"
#include"../Event/EventManager.h"
#include"../Material/MaterialManager.h"
#include"../Effect/EffectManager.h"

#include"../../Scene/SceneBase.h"
#include<iterator>

SceneManager* SceneManager::instance_ = nullptr;

void SceneManager::CreateInstance(void)
{
	if (instance_ == nullptr)
	{
		instance_ = new SceneManager();
	}
}

SceneManager&SceneManager::GetInstance(void)
{
	return *instance_;
}

void SceneManager::DeleteInstance(void)
{
	if(instance_ != nullptr)
	{
		instance_->Destroy();
		delete instance_;
		instance_ = nullptr;
	}
}

SceneManager::SceneManager(void)
{
}


void SceneManager::SetSceneFactory(SCENE_ID sceneID, SceneFactory factory)
{
	sceneFactories_[sceneID] = factory;
}

void SceneManager::Init(void)
{
	//ロード画面
	Loading::CreateInstance();
	Loading::GetInstance()->Load();
	Loading::GetInstance()->Init();

	//リソースマネージャー
	ResourceManager::CreateInstance();

	//UIマネージャー

	//イベントマネージャー
	EventManager::CreateInstance();

	//３Dの設定
	Init3D();

	// ShaderKit の初期化（DxLib_Init の後）
	sk::RendererDesc desc;
	desc.screenWidth = Application::SCREEN_WIDTH;
	desc.screenHeight = Application::SCREEN_HEIGHT;
	desc.shaderDir = "Data/Shader/";
	renderer_.Init(desc);

	// ライト（明るさの調整はここで）
	renderer_.Light().direction = { 0.5f, -1.0f, 0.5f };	// 斜め上からの光
	renderer_.Light().color = { 1.25f, 0.95f, 0.8f };		// 太陽の光（夕日のオレンジ寄り）
	renderer_.Light().ambient = { 0.45f, 0.38f, 0.5f };	// 環境光（光が当たらない面の明るさ。夕方の空で少し紫）
	renderer_.Shadow().size = 1200.0f;		// 影を作る範囲の広さ（中心は毎フレームプレイヤーに合わせる。小さいほどくっきり）
	renderer_.Shadow().bias = 0.0005f;		// 手前にずらす量（範囲×2 の割合。大きいと足元の影が消える）

	// マテリアル（全種類をここで作る）
	MaterialManager::CreateInstance(renderer_);
	// エフェクト（モデルと種類ごとのマテリアルをここで作る）
	EffectManager::CreateInstance(renderer_);

	// 半透明の直後に呼ぶ（ShaderKit を通さない3D：Effekseer、デバッグ用の3D表示）
	renderer_.SetAfterTransparent([this]()
		{
			DrawEffekseer3D();
#ifdef _DEBUG
			for (auto& scene : scenes_) {
				scene->DrawDebug3D();
			}
#endif
			// 後ろを歪ませるエフェクト（描き先を替えるので最後に）
			EffectManager::GetInstance().DrawDistort();
			EffectManager::GetInstance().DrawScreenGrade();	// 画面全体の色（ゆがみの後）
		});

	//デルタタイム
	preTime_ = std::chrono::system_clock::now();

	//シーンの初期化
	ChangeScene(SCENE_ID::TITLE);

}

// ChangeScene は即座に実体化せず「予約」だけにする
void SceneManager::ChangeScene(SCENE_ID scene)
{
	nextSceneID_ = scene;
	isChangeRequested_ = true;
}

// （shared_ptr を直接受ける版も予約にするか、SCENE_ID 版に統一する）
void SceneManager::ChangeScene(std::shared_ptr<SceneBase> scene)
{
	if (!scene) return;
	// 直接 shared_ptr で受ける場合も予約パターンにするか、基本は SCENE_ID 経由に寄せる
	nextSceneID_ = scene->GetSceneID();
	isChangeRequested_ = true;
}

void SceneManager::Update(void)
{
	// 予約されたPopを適用
	if (isPopRequested_)
	{
		isPopRequested_ = false;
		if (scenes_.size() > 1)
		{
			scenes_.back()->Release();
			scenes_.pop_back();
			sceneID_ = scenes_.back()->GetSceneID();
		}
		ResetDeltaTime();
	}

	if (isChangeRequested_)
	{
		// 1フレーム目：ロード画面だけを出す（このフレームの Draw でロード画面を描いてから、次のフレームで読み込む）
		if (!Loading::GetInstance()->IsLoading())
		{
			Loading::GetInstance()->Begin();
			return;
		}

		auto it = sceneFactories_.find(nextSceneID_);
		if (it != sceneFactories_.end())
		{
			// 積まれているシーンを全て解放（ポーズ中からの遷移に対応）
			for (auto& s : scenes_) { s->Release(); }
			scenes_.clear();
			isPopRequested_ = false;

			// 新シーンの実体化と初期化
			auto newScene = it->second();
			scenes_.push_back(newScene);
			scenes_.back()->Load();
			scenes_.back()->Init();

			sceneID_ = nextSceneID_;
		}
		isChangeRequested_ = false;
		ResetDeltaTime(); // ロード時間でデルタタイムが跳ねるのを防止
	}

	// シーンがなければ終了
	if (scenes_.empty()) { return; }

	// デルタタイム計算
	auto nowTime = std::chrono::system_clock::now();
	deltaTime_ = static_cast<float>(
		std::chrono::duration_cast<std::chrono::nanoseconds>(nowTime - preTime_).count() / 1000000000.0);
	preTime_ = nowTime;

	if (Loading::GetInstance()->IsLoading())
	{
		Loading::GetInstance()->Update();
		if (Loading::GetInstance()->IsLoading() == false)
		{
			// ロード画面を閉じた（シーンの Init は読み込みの直後に済んでいる）
			ResetDeltaTime();
		}
	}
	else
	{
		scenes_.back()->Update();
	}
}

void SceneManager::Draw(void)
{
	// 描き先をバックバッファにして消す（EndFrame がバックバッファに直接書くので、別スクリーンは使わない）
	SetDrawScreen(DX_SCREEN_BACK);
	ClearDrawScreen();

	//エフェクシアの更新
	// ポーズ中はエフェクトを止める
	if (sceneID_ != SCENE_ID::PAUSE)
	{
		UpdateEffekseer3D();
	}

#ifdef _DEBUG
	// F1：ShaderKit の確認用の表示を切り替える（通常 → 色 → 法線 → 影 → 通常）
	{
		static bool prev = false;
		const bool now = CheckHitKey(KEY_INPUT_F1) != 0;
		if (now && !prev)
		{
			using DV = sk::DebugView;
			static const DV ORDER[] = { DV::None, DV::Albedo, DV::Normal, DV::ShadowMap };
			static int idx = 0;
			idx = (idx + 1) % (int)std::size(ORDER);
			renderer_.SetDebugView(ORDER[idx]);
		}
		prev = now;
	}
#endif

	if (Loading::GetInstance()->IsLoading()) {
		Loading::GetInstance()->Draw();
		return;
	}

	// 3Dの準備（カメラ反映）。3Dのあるシーンが無ければ ShaderKit は使わない
	VECTOR camPos = { 0.0f, 0.0f, 0.0f };
	bool has3D = false;
	for (auto& scene : scenes_) {
		if (scene->Prepare3D(camPos)) has3D = true;
	}

	if (has3D) {
		// 影の範囲の中心を、追う物（プレイヤー）に合わせる
		for (auto& scene : scenes_) {
			VECTOR center;
			if (scene->GetShadowCenter(center)) {
				renderer_.Shadow().center = { center.x, center.y, center.z };
			}
		}
		renderer_.BeginFrame({ camPos.x, camPos.y, camPos.z });
		for (auto& scene : scenes_) {
			scene->Draw3D();
		}
		// 影・ライティング・半透明・登録した関数（Effekseer等）・ブルーム・ポストエフェクトまで描いてバックバッファへ
		renderer_.EndFrame();
	}

	// UI（EndFrame の後）
	for (auto& scene : scenes_) {
		scene->DrawUI();
	}
}

void SceneManager::Destroy(void)
{
	//シーンの開放
	for (auto& scene : scenes_) { scene->Release(); }
	scenes_.clear();

	// マテリアル → ShaderKit の順に終わる（DxLib_End より前）
	EffectManager::DeleteInstance();
	MaterialManager::DeleteInstance();
	renderer_.SetAfterTransparent(nullptr);
	renderer_.Shutdown();

	//ロード画面の削除
	Loading::GetInstance()->Release();
	Loading::GetInstance()->DeleteInstance();
	EventManager::DeleteInstance();
	//リソースの完全破棄
	ResourceManager::DeleteInstance();


	//インスタンスメモリの解放
	delete instance_;
	instance_ = nullptr;
}

void SceneManager::PushScene(std::shared_ptr<SceneBase>scene)
{
	//新しく積むのでもともと入っている奴はまだ削除されない
	scenes_.push_back(scene);
	scenes_.back()->Load();
	scenes_.back()->Init();
	//UIManager::GetInstance().Init();
	sceneID_ = scenes_.back()->GetSceneID();
}

void SceneManager::PushScene(SCENE_ID scene)
{
	auto it = sceneFactories_.find(scene);
	//登録されているシーンのレシピがあれば、シーンを切り替える
	if (it != sceneFactories_.end()){
		sceneID_ = scene;
		//登録されたラムダ式を実行して実体を生成
		PushScene(it->second());
	}
}

void SceneManager::PopScene(void)
{
	//シーンが一つしかない場合は削除しない
	if (scenes_.size() <= 1) { return; }
	//実行中のシーン自身から呼ばれるため予約のみ（次フレームのUpdate頭で適用）
	isPopRequested_ = true;
}

SCENE_ID SceneManager::GetUnderSceneID(void)const
{
	if (scenes_.size() < 2) { return SCENE_ID::IDLE; }
	return (*std::prev(scenes_.end(), 2))->GetSceneID();
}

//void SceneManager::ResetScene(std::shared_ptr<SceneBase> scene)
//{
//	// 全て解放
//	for (auto& scene : scenes_) { scene->Release(); }
//	scenes_.clear();
//	scenes_.push_back(scene);
//
//	// 新しく積む
//	ChangeScene(scene);
//}
//
//void SceneManager::JumpScene(std::shared_ptr<SceneBase>scene)
//{
//}
//
//void SceneManager::JumpScene(SCENE_ID scene)
//{
//}

float SceneManager::GetTotalGameTime(void)
{
	return totalGameTime_;
}

void SceneManager::SetTotalGameTime(float time)
{
	totalGameTime_ = time;
}

void SceneManager::ForwardGameTime(void)
{
	totalGameTime_ += GetDeltaTime();
}

void SceneManager::ResetDeltaTime(void)
{
	deltaTime_ = 0.016f;
	preTime_ = std::chrono::system_clock::now();
}

void SceneManager::Init3D(void)
{
	// 背景色設定
	SetBackgroundColor(0, 139, 139);
	// Zバッファを有効にする
	SetUseZBuffer3D(true);
	// Zバッファへの書き込みを有効にする
	SetWriteZBuffer3D(true);
	// バックカリングを有効にする
	SetUseBackCulling(true);
	// ライトを有効にする
	SetUseLighting(true);
	// ディレクショナルライト方向の設定(正規化されていなくても良い)
	// 正面から斜め下に向かったライト
	ChangeLightTypeDir({ 0.00f, -1.00f, 1.00f });

	//// フォグ設定
	//SetFogEnable(true);
	//// フォグの色
	//SetFogColor(100, 100, 100);
	//// フォグを発生させる奥行きの最小、最大距離
	//SetFogStartEnd(500 , 5000 );

}

void SceneManager::ApplyChangeScene()
{
}
