#pragma once
#include<DxLib.h>
#include<chrono>
#include<memory>
#include<list>
#include<map>
#include<functional>

#include"../../Application.h"
#include"../../Scene/SceneID.h"

#include"../../Object/Actor/Camera/CameraManager.h"
#include<ShaderKit/ShaderKit.h>

class SceneBase;
class Fader;
class Camera;

class SceneManager
{
public:
	//シーン生成用の関数オブジェクト
	using SceneFactory = std::function<std::shared_ptr<SceneBase>(void)>;
	//シングルトン(生成、取得、破棄)
	static void CreateInstance(void);
	static SceneManager& GetInstance(void);
	static void DeleteInstance(void);

	//外部からシーンの生成レシピを登録するための関数
	void SetSceneFactory(SCENE_ID sceneID, SceneFactory factory);

	// 初期化
	void Init(void);

	// 更新
	void Update(void);

	// 描画
	void Draw(void);

	// リソースの破棄
	void Destroy(void);

	// 状態遷移
	void ChangeScene(std::shared_ptr<SceneBase>scene);
	void ChangeScene(SCENE_ID scene);
	template<typename SceneType, typename...Args>
	void ChangeScene(Args&&...args);

	// シーンを新しく積む
	void PushScene(std::shared_ptr<SceneBase>scene);
	void PushScene(SCENE_ID scene);

	// 最後に追加したシーンを削除する。
	void PopScene(void);
	//void ResetScene(std::shared_ptr<SceneBase>scene);

	//// 強制的に特定のシーンに飛ぶ。リセットをかけ特定のシーンのみにする。
	//void JumpScene(std::shared_ptr<SceneBase>scene);
	//void JumpScene(SCENE_ID scene);

	// デルタタイムの取得
	float GetDeltaTime(void) const { return deltaTime_; }
	// ゲーム時間の取得
	float GetTotalGameTime(void);
	// ゲーム時間の設定
	void SetTotalGameTime(float time);
	// ゲーム時間の進行
	void ForwardGameTime(void);

	// シーンIDの取得
	SCENE_ID GetSceneID(void) { return sceneID_; }
	//ポーズ等で積まれたシーンの1つ下のシーンID（なければIDLE）
	SCENE_ID GetUnderSceneID(void)const;

	//ゲームの決着（ポーズ画面のリザルト表示用）
	enum class GameResult { NONE, CLEAR, FAILED };
	void SetGameResult(GameResult result) { gameResult_ = result; }
	GameResult GetGameResult(void)const { return gameResult_; }

	// ShaderKit の描画の窓口（アクターの Submit などで使う）
	sk::Renderer& GetRenderer(void) { return renderer_; }
	// 画面全体の色味（ゲームシーンで使う。最初は止めてある）
	sk::PostEffect& GetGradeEffect(void) { return *gradeEffect_; }

private:
	// 静的インスタンス
	static SceneManager* instance_;
	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	SceneManager(void);
	// コピーコンストラクタも同様
	SceneManager(const SceneManager& instance) = default;
	// デストラクタも同様
	~SceneManager(void) = default;

	//シーンのレシピを管理するマップ
	//シーンのレシピを管理するマップ
	std::map<SCENE_ID, SceneFactory>sceneFactories_;
	//現在のシーンの実体を管理するリスト
	std::list<std::shared_ptr<SceneBase>> scenes_;
	SCENE_ID nextSceneID_ = SCENE_ID::IDLE;
	bool isChangeRequested_ = false;
	//PopSceneの予約（実行中のシーン自身から呼ばれるため次フレーム頭で適用）
	bool isPopRequested_ = false;
	//ゲームの決着
	GameResult gameResult_ = GameResult::NONE;
	SCENE_ID sceneID_ = SCENE_ID::IDLE;
	//ゲームの総時間
	float totalGameTime_ = 0.0f;
	//デルタタイム
	std::chrono::system_clock::time_point preTime_;
	float deltaTime_ = 0.0f;

	// ShaderKit（ゲーム全体で1つ）
	sk::Renderer renderer_;
	sk::PostEffect* gradeEffect_ = nullptr;	// 画面全体の色味（GradePS）

	// デルタタイムをリセットする
	void ResetDeltaTime(void);
	//３Dの初期化処理
	void Init3D(void);

	void ApplyChangeScene();
};

/// <summary>
/// 無限引数によるシーンの生成と遷移
/// </summary>
/// <typeparam name="SceneType">変更したいシーン</typeparam>
/// <typeparam name="...Args"></typeparam>
/// <param name="...args">引き数</param>
template <typename SceneType, typename ...Args>
inline void SceneManager::ChangeScene(Args&&...args)
{
	auto nextScene = std::make_shared<SceneType>(std::forward<Args>(args)...);
	ChangeScene(nextScene);
}


