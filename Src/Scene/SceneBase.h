#pragma once
#include<DxLib.h>
#include"SceneID.h"

class ResourceManager;
class SceneManager;

class SceneBase
{
public:
	//コンストラクタ
	SceneBase(void);
	//デストラクタ
	virtual ~SceneBase(void) = default;

	//読み込み
	void Load(void);
	//初期化処理
	void Init(void);
	// 更新
	void Update(void);
	// 3Dの準備（カメラ反映）。3Dのあるシーンは camPos に位置を入れて true を返す
	bool Prepare3D(VECTOR& camPos) { return SubPrepare3D(camPos); }
	// 3Dの描画（段階4で ShaderKit への登録になる）
	void Draw3D(void) { SubDraw3D(); }
#ifdef _DEBUG
	// デバッグ用の3D表示（当たり判定など）
	void DrawDebug3D(void) { SubDrawDebug3D(); }
#endif
	// UIの描画（3Dの後に描く）
	void DrawUI(void);
	// 影の範囲の中心（3Dのあるシーンで、追う物がいるとき true）
	bool GetShadowCenter(VECTOR& center) { return SubGetShadowCenter(center); }
	// 解放処理
	void Release(void);

	/// <summary>
	///	シーンIDを取得する
	/// それぞれのシーンでオーバーライドして、シーンIDを返すようにする
	/// </summary>
	/// <param name=""></param>
	/// <returns></returns>
	virtual SCENE_ID GetSceneID(void)const = 0;

	void SetDebugDraw(bool isDebug) { isDebugDraw_ = isDebug; }
protected:
	//読み込み処理
	virtual void SubLoad(void) = 0;
	//初期化処理
	virtual void SubInit(void) = 0;
	//更新処理
	virtual void SubUpdate(void) = 0;
	//3Dの準備（3Dのあるシーンだけ上書き）
	virtual bool SubPrepare3D(VECTOR& camPos) { return false; }
	//3Dの描画処理
	virtual void SubDraw3D(void) {}
	//影の範囲の中心
	virtual bool SubGetShadowCenter(VECTOR& center) { return false; }
#ifdef _DEBUG
	//デバッグ用の3D表示
	virtual void SubDrawDebug3D(void) {}
#endif
	//UIの描画処理
	virtual void SubDraw(void) = 0;
	//解放処理
	virtual void SubRelease(void) = 0;

	//UI
	virtual void InitUI(void) {};
	//SE
	virtual void InitSE(void) {};

	//デバッグ用
	virtual void DebugDraw(void) {};

	bool isDebugDraw_ = false;

	//リソース管理
	ResourceManager& resMng_;
	//シーン管理
	SceneManager& sceneMng_;
};

