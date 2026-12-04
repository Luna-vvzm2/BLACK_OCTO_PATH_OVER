#pragma once
#include "Scene.h"
#include "Vector2d.h"
#include "Camera.h"
#include "Checkpoint.h"
#include "MapData.h"
#include "ShurikenUI.h"
#include "MoneyUI.h"

#include "Menu.h"
#include "SaveData.h"

#include "ScreenMenus.h"
#include "NewsViewer.h"

#include <memory>
#include <unordered_map>
#include <vector>
#include <string>

class PlayerEntity;
class EnemyEntity;
class SmokeActor;
class HPBarUI;
class BossHPBarUI;
class EnemyHPBar;
class JutsuChargeUI;
class PlayerStatusUI;

//イベントのため追加
class EventTexture;
class EventManager;

class PlayScene : public Scene
{
public:
	//	コンストラクタ
	PlayScene(class Game* game);
	//	デストラクタ
	~PlayScene() override;

	bool Init() override;
	bool StageInit(int stageNo);

	void ChangeStage(int index, int spawnIndex);
	void ClearStageActors();
	void RequestStageChange(int stage, int spawnIndex);

	//	更新
	void Update(float deltaTime) override;
	void Draw() override;

	// 攻撃命中時の演出
	void RequestHitEffect(
		float hitStopTime,
		float shakeTime,
		float shakeStrength
	);

	PlayerEntity* GetPlayer() const { return m_player; }
	int GetStageIndex() const { return m_stageIndex; }

	// 衝突イベント時に呼ぶ
	//void SpawnHitEffect(const Vector2d& pos);

	bool IsActorAlive(Actor* actor) const;

	void AddCombo();

	int GetCombo() const { return m_comboCount; }

	bool IsResult() const { return m_resultShown; }
	Camera& GetCamera() { return m_camera; }
	const Camera& GetCamera() const { return m_camera; }
	Game* GetGame() const { return m_game; }

	// 最初の地面のY座標を取得
	float GetInitialGroundY() const { return m_initialGroundY; }

	//クリアシーンのため追加　クリアタイムのゲッター関数
	float GetPlayTime() const { return m_playTimer; }

	// プレイヤーをリスポーン位置に戻す
	void RespawnPlayer();
	void SetRespawnPosition(const Vector2d& position) { m_respawnPos = position; }
	bool IsRespawnPosition(const Vector2d& position) const { return m_respawnPos.x == position.x && m_respawnPos.y == position.y; }

	//敵HPバー処理に使用
	void AddUIActorFromExternal(UIActor* uiActor) { AddUIActor(uiActor); }
	void RegisterEnemyHPBar(EnemyEntity* enemy, EnemyHPBar* hpBar);

	// ゲームオーバー時の処理
	void ShowGameOverMenu();
	void OnResume() override;
	void ReturnToPauseMenu() { m_returnToPauseMenu = true; }

	// 宝箱から呼ぶ: 新聞を入手して表示する
	void ShowNews(int id);
	bool IsNewsOpen() const { return m_newsViewer.IsOpen(); }
	void CloseNews() { m_newsViewer.Close(); }
	void SaveCurrentSettings();

	// イベントのセーブ
	void SaveEvent(int eventId);
	int GetNextEventId() const { return m_saveData.nextEventId; }

	void SetStartStage(int stageIndex, int spawnIndex = 0);

	int m_bgHandle;
	int m_bgMtHandle;
	int m_bgCloudHandle;
	int m_bgGroundHandle;
	int m_bgObjHandle;
	int m_fgHandle;

	void SpawnSmoke(const Vector2d& position, const Vector2d& size);
	void OnSmokeExpired(SmokeActor* smoke);

private:
    void PlayStageBgm();

	
	PlayerEntity* m_player;
	MapData m_mapData;
	std::vector<Vector2d> m_playerSpawnPoints;
	std::vector<EnemyEntity*> m_metsuEnemies;
	bool m_requestStageChange = false;
	int m_nextStage = 0;
	int m_nextSpawnIndex = 0;

	Menu m_menu;
	PauseMenu m_pauseMenu;
	bool m_returnToPauseMenu = false;

	Camera m_camera;

// =====================================
// ヒットストップ
// =====================================
	float m_hitStopTimer = 0.0f;

	// =====================================
	// 画面揺れ
	// =====================================
	float m_shakeTimer = 0.0f;
	float m_shakeDuration = 0.0f;
	float m_shakeStrength = 0.0f;
	float m_shakeClock = 0.0f;

	// 前フレームでカメラに加えた揺れ
	Vector2d m_appliedShakeOffset = { 0.0f, 0.0f };

	// 画面揺れの更新
	void UpdateCameraShake(float deltaTime);

	int m_stageIndex;
	int m_comboCount = 0;
	float m_comboTimer = 0.0f; // コンボ表示の残り時間（秒）
	const float COMBO_DISPLAY_TIME = 2.0f; // コンボ表示時間（秒）
	int m_currentStage;
	bool m_resultShown = false;

	HPBarUI* m_hpBarUI = nullptr;
	BossHPBarUI* m_bossHPBarUI = nullptr;
	ShurikenUI* m_shurikenUI = nullptr;
	MoneyUI* m_moneyUI = nullptr;

	JutsuChargeUI* m_jutsuChargeUI = nullptr;

	PlayerStatusUI* m_playerStatusUI = nullptr;

	std::unordered_map<EnemyEntity*, EnemyHPBar*> m_enemyToHPBarMap;
	
	//イベントのため変更
	std::unique_ptr<EventTexture> m_eventTexture;
	std::unique_ptr<EventManager> m_eventManager;
	float m_playTimer{ 0.0f }; //クリアタイムのためのカウンタ変数

	int m_startStageIndex = -1;
	int m_startSpawnIndex = 0;

	// 追加のスポナー
	std::unique_ptr<class AddEnemySpawner> m_addEnemySpawner = nullptr;

	// セーブデータ
	SaveData m_saveData;

	// 自動セーブ用タイマー
	float m_autoSaveTimer{ 0.0f };

	void AutoSave();

	// リスポーン位置（初期位置）
	Vector2d m_respawnPos;

	// 最初に配置された地面のY座標
	float m_initialGroundY = 0.0f;

	// ====== フェード遷移用 ======
	enum class FadeState {
		None,       // 通常プレイ中
		FadeOut,    // 暗転中（次ステージへ）
		Loading, //ロード中
		Hold,       // 完全な黒画面のホールド
		FadeIn,     // 明転中（新ステージ開始）
		PauseFadeOut,
		PauseFadeIn
	};

	FadeState m_fadeState = FadeState::None;
	float     m_fadeTimer = 0.0f;   // 現在のフェード状態の経過時間
	int       m_pendingStageIndex = -1; // フェードアウト後に切り替えるステージ番号

	// 各フェーズの秒数（動画に合わせて調整）
	static constexpr float FADE_OUT_DURATION = 0.35f;
	static constexpr float FADE_HOLD_DURATION = 0.10f;
	static constexpr float FADE_IN_DURATION = 0.35f;

	// フェード遷移を開始する（次ステージへ） 
	void StartFadeToStage(int idx, int spawnIndex);
	void StartFadeToPause(bool opening);

	// フェード状態を更新 
	void UpdateFade(float deltaTime);

	// フェードのオーバーレイを描画 
	void DrawFadeOverlay();

	// ====== リソースロード ======
	enum class TextureSlot
	{
		Background,
		Mountain,
		Cloud,
		Ground,
		Object,
		Foreground
	};

	struct TextureLoadTask
	{
		enum class Type { Graph, Enemy };

		Type type = Type::Graph;
		TextureSlot slot = TextureSlot::Background;
		std::string path;
		int enemyObjectId = 0;
	};

	std::vector<TextureLoadTask> m_loadingTasks;
	int m_loadingStep = 0;
	int m_loadingTotal = 0;

	// ステージのリソースロードを開始
	void StartStageLoading(int stageIndex);

	// ロードを1つ進める
	bool UpdateStageLoading();

	// ロード画面を描画
	void DrawLoadingScreen();

	// 煙幕
	bool IsCoveredBySmoke(const EnemyEntity* enemy, const SmokeActor* excludedSmoke) const;

	NewsViewer m_newsViewer;

	// アニメーション用タイマー
	float m_cloudTimer = 0.0f;
};