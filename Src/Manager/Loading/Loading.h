#pragma once

// ロード画面
// ・シーンを切り替える時に SceneManager が Begin を呼ぶ（そのフレームはロード画面だけを描く）
// ・次のフレームで新しいシーンを読み込み、その後 MIN_LOAD_TIME の間は表示を続けてから新しいシーンへ
// ・画像は使わず、黒い背景に「Now Loading」と回る点の輪を描く
class Loading
{
public:
	// シングルトン（生成・取得・削除）
	static void CreateInstance(void) ;
	static Loading* GetInstance(void) { return instance_; };
	static void DeleteInstance(void) ;

private:
	// デフォルトコンストラクタをprivateにして、
	// 外部から生成できない様にする
	Loading();
	~Loading();

	// コピー・ムーブ操作を禁止
	Loading(const Loading&) = delete;
	Loading& operator=(const Loading&) = delete;
	Loading(Loading&&) = delete;
	Loading& operator=(Loading&&) = delete;

public:

	void Init(void);		// 初期化（ロード画面を閉じる）
	void Load(void);		// 読み込み（画像は使わないので何もしない）
	void Update(void);		// 更新（最低表示時間が過ぎて、非同期の読み込みも無ければ閉じる）
	void Draw(void);		// 描画
	void Release(void);		// 解放

	void Begin(void);			// ロード画面を出す（シーンの切り替え時）
	void StartAsyncLoad(void);	// 非同期ロードの開始
	void EndAsyncLoad(void);	// 非同期ロードの終了

	// ロード中かを返す。
	bool IsLoading(void) { return isLoading_; }

private:

	// 静的インスタンス
	static Loading* instance_;

	// 最低でもロード画面を表示する時間（読み込みが終わってから数える）
	static constexpr int MIN_LOAD_TIME = 30;	// 60fps で 0.5 秒

	// ===== 見た目の調整用 =====
	static constexpr int TEXT_RIGHT = 60;		// 文字の右端の、画面右からの距離
	static constexpr int TEXT_BOTTOM = 60;		// 文字の下端の、画面下からの距離
	static constexpr int DOT_INTERVAL = 20;		// 「.」が1つ増えるフレーム数
	static constexpr int RING_DOTS = 12;		// 輪の点の数
	static constexpr float RING_RADIUS = 16.0f;	// 輪の半径
	static constexpr float RING_DOT_R = 3.0f;	// 点の半径
	static constexpr int RING_GAP = 34;			// 文字の左端から輪の中心までの距離
	static constexpr int RING_STEP_FRAMES = 4;	// 輪が1つ進むフレーム数

	// ロード中の判定用
	bool isLoading_;

	// 最低でもロード画面を表示する時間の範囲
	int loadTimer_;

	// アニメーション用（ロード画面を出してからのフレーム数）
	int frame_;
};
