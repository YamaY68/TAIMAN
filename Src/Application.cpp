#include "Application.h"

#include<DxLib.h>
#include<EffekseerForDXLib.h>

#include"Manager/Input/KeyManager.h"
#include"Manager/Scene/SceneManager.h"
#include"Manager/FPS/FPS.h"
#include"Common/GameFont.h"
#include"Manager/Sound/SoundManager.h"

#include"Scene/SceneTitle/SceneTIile.h"
#include"Scene/SceneSelect/SceneSelect.h"
#include"Scene/SceneGame/SceneGame.h"
#include"Scene/ScenePause/ScenePause.h"

Application* Application::instance_ = nullptr;

const std::string Application::PATH_DATA = "Data/";
const std::string Application::PATH_IMAGE = PATH_DATA + "Image/";
const std::string Application::PATH_MODEL = PATH_DATA + "Model/";
const std::string Application::PATH_EFFECT = PATH_DATA + "Effect/";
const std::string Application::PATH_SOUND = PATH_DATA + "Sound/";
const std::string Application::PATH_FONT = PATH_DATA + "Font/";
const std::string Application::PATH_SHADER = PATH_DATA + "Shader/";

void Application::CreateInstance(void)
{
    if (instance_ == nullptr)
    {
        instance_ = new Application();
    }
    instance_->Init();
}

Application& Application::GetInstance(void)
{
    return *instance_;
}

void Application::DeleteInstance(void)
{
    if (instance_ != nullptr)
    {
        instance_->Destroy();
        delete instance_;
        instance_ = nullptr;
    }
}

Application::Application(void)
{
}

void Application::Init(void)
{
    // アプリケーションの初期化設定
    SetWindowText("TAIMAN");

    // ウィンドウモードと画面サイズ
    ChangeWindowMode(TRUE);
    SetGraphMode(SCREEN_WIDTH, SCREEN_HEIGHT, 32);

    // ShaderKit（ディファード描画）は Direct3D 11 が前提
    SetUseDirect3DVersion(DX_DIRECT3D_11);

    // 安定化フラグ
    SetWaitVSyncFlag(FALSE);
    SetAlwaysRunFlag(TRUE);

    // DxLibの初期化
    isInitFail_ = false;
    if (DxLib_Init() == -1)
    {
        isInitFail_ = true;
        return;
    }

    // エフェクシアの初期化
    InitEffekseer();

    // 画面の文字用のフォント
    GameFont::Load();
    SoundManager::Load();	// Data/Sound/ の音を全部読む（無いファイルは鳴らさない）

    // 入力制御初期化
    KeyManager::CreateIns();

    // FPS初期化
    fps_ = std::make_unique<FPS>();
    fps_->Init();

    // シーン管理初期化
    SceneManager::CreateInstance();
    SceneManager::GetInstance().SetSceneFactory(SCENE_ID::TITLE, []() { return std::make_shared<SceneTitle>(); });
    SceneManager::GetInstance().SetSceneFactory(SCENE_ID::SELECT, []() { return std::make_shared<SceneSelect>(); });
    SceneManager::GetInstance().SetSceneFactory(SCENE_ID::GAME, []() { return std::make_shared<SceneGame>(); });
    SceneManager::GetInstance().SetSceneFactory(SCENE_ID::PAUSE, []() { return std::make_shared<ScenePause>(); });
    SceneManager::GetInstance().Init();
}

void Application::Run(void)
{
    while (ProcessMessage() == 0 && !isRequestedExit_)
    {
        if (!fps_->UpdateFrameRate())continue;
        fps_->CalcFrameRate();
        KEY::GetInstance().Update();
        SceneManager::GetInstance().Update();
        SceneManager::GetInstance().Draw();
        fps_->DrawFrameRate();

        ScreenFlip();
    }
}

void Application::Destroy(void)
{
    SceneManager::GetInstance().Destroy();

    KeyManager::GetInstance().DeleteIns();

    GameFont::Release();
    SoundManager::Release();

    Effkseer_End();

    if (DxLib_End() == -1)
    {
        isDestroyFail_;
    }
}

bool Application::IsInitFail(void) const
{
    return isInitFail_;
}

bool Application::IsDestroyFail(void) const
{
    return isDestroyFail_;
}

void Application::RequestExit(void)
{
    isRequestedExit_ = true;
}

void Application::InitEffekseer(void)
{
    if (Effekseer_Init(8000) == -1)
    {
        DxLib_End();
    }
}
