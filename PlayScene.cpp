#define NOMINMAX
#include "PlayScene.h"
#include "TitleScene.h"
#include "StageSelectScene.h"
#include "GameOverScene.h"
#include "ResultScenes.h"
#include "TransformComponent.h"
#include "VelocityComponent.h"
#include "HPComponent.h"
#include "Game.h"
#include "Renderer.h"
#include "Input.h"
#include "PlayerEntity.h"
#include "EnemyEntity.h"
#include "AddEnemySpawner.h"
#include "DropItemEntity.h"
#include "KooniEnemyEntity.h"
#include "KasaTenguEnemyEntity.h"
#include "WolfEnemyEntity.h"
#include "EffectActor.h"
#include "SmokeActor.h"
#include "StageBackActor.h"
#include "StageExitActor.h"
#include "GroundBlock.h"
#include "ClearBlock.h"
#include "HouseBlock.h"
#include "YaguraSBlock.h"
#include "YaguraMBlock.h"
#include "YaguraLBlock.h"
#include "YaguraLLBlock.h"
#include "PlatformBlock.h"
#include "StoneSBlock.h"
#include "StoneLBlock.h"
#include "PlatformOboroSBlock.h"
#include "PlatformOboroMBlock.h"
#include "PlatformOboroLBlock.h"
#include "WoodSBlock.h"
#include "WoodLBlock.h"
#include "ClearPlatformBlock.h"
#include "StructureABlock.h"
#include "StructureBBlock.h"
#include "Trap.h"
#include "DamageTrap.h"
#include "StatusDownTrap.h"
#include "NinjutsuSealTrap.h"
#include "EnemySpawnTrap.h"
#include "HPBarUI.h"
#include "BossHPBarUI.h"
#include "BackGroundUI.h"
#include "TreasureBox.h"
#include "NewsBox.h"
#include "JutsuChargeUI.h"
#include "EnemyHPBar.h"
#include "EnemySpawner.h"
#include "SaveManager.h"
#include "Checkpoint.h"
#include "PlayerStatusUI.h"
#include "boss_01.h"

#include "SpiritEnemyEntity.h"
#include "HideBlock.h"
#include "ToraByoubuBlock.h"
#include "RoofTileBlock.h"
#include "WoodBlock.h"


//イベントのため変更
#include "EventManager.h"
#include "EventTexture.h"

#include <DxLib.h>
#include <algorithm>

#include <cmath>

#include <unordered_set>

PlayScene::PlayScene(Game* game)
	: Scene(game),
	m_menu(this),
	m_pauseMenu(game, false),
	m_player(nullptr),
	m_camera(static_cast<float>(game->GetWidth()), static_cast<float>(game->GetHeight())),
	m_stageIndex(0),
	m_comboCount(0),
	m_currentStage(1),
	m_bgHandle(-1),
	m_bgMtHandle(-1),
	m_bgCloudHandle(-1),
	m_bgGroundHandle(-1),
	m_bgObjHandle(-1),
	m_fgHandle(-1),
	m_eventTexture(std::make_unique<EventTexture>()),
	m_eventManager(std::make_unique<EventManager>(this, m_eventTexture.get())), //イベントのため変更
	m_respawnPos(200, 800)
{

}


PlayScene::~PlayScene()
{
    if (m_game)
    {
        m_game->GetSoundManager().Stop("Stage_Common_BGM");
        m_game->GetSoundManager().Stop("Stage3_BGM");
    }
}

void PlayScene::PlayStageBgm()
{
    SoundManager& sound = m_game->GetSoundManager();
    sound.SetScope(m_stageIndex + 2);
    const bool isStage3 = m_stageIndex == 2;
    sound.Stop(isStage3 ? "Stage_Common_BGM" : "Stage3_BGM");
    // Keep the common track continuous between stages 1 and 2.
    sound.Play(isStage3 ? "Stage3_BGM" : "Stage_Common_BGM", false);
}

void PlayScene::RequestHitEffect(
	float hitStopTime,
	float shakeTime,
	float shakeStrength)
{
	if (m_fadeState != FadeState::None)
		return;

	// ヒットストップを設定
	if (hitStopTime > m_hitStopTimer)
	{
		m_hitStopTimer = hitStopTime;
	}

	// 画面揺れを設定
	if (shakeTime > 0.0f && shakeStrength > 0.0f)
	{
		m_shakeTimer = shakeTime;
		m_shakeDuration = shakeTime;
		m_shakeStrength = shakeStrength;
		m_shakeClock = 0.0f;
	}
}

void PlayScene::UpdateCameraShake(float deltaTime)
{
	if (m_shakeTimer <= 0.0f)
		return;

	m_shakeTimer -= deltaTime;

	if (m_shakeTimer < 0.0f)
		m_shakeTimer = 0.0f;

	m_shakeClock += deltaTime;

	// 時間経過とともに揺れを弱める
	float power = 0.0f;

	if (m_shakeDuration > 0.0f)
	{
		power = m_shakeTimer / m_shakeDuration;
	}

	// 横方向と縦方向で異なる揺れを作る
	const float offsetX =
		std::sin(m_shakeClock * 83.0f) *
		m_shakeStrength * power;

	const float offsetY =
		std::cos(m_shakeClock * 117.0f) *
		m_shakeStrength * power;

	m_appliedShakeOffset =
		Vector2d(offsetX, offsetY);

	// カメラに揺れを加える
	m_camera.SetCenter(
		m_camera.GetCenter() + m_appliedShakeOffset
	);

	if (m_shakeTimer <= 0.0f)
	{
		m_shakeStrength = 0.0f;
	}
}


bool PlayScene::Init() {
	m_isRunning = true;
	m_type = Type::Play;
	m_stageIndex = 0;
	m_playTimer = 0.0f;

	// セーブデータ読み込み
	if (SaveManager::Load(m_saveData))
	{
		m_stageIndex = m_saveData.currentStage;
		m_playTimer = m_saveData.playTime;
		for (int i = 0; i < static_cast<int>(m_saveData.newsOwned.size()); ++i)
		{
			m_menu.SetNewsOwned(i, m_saveData.newsOwned[i]);
		}
	}
	// 保存されている操作設定を復元
	Input& input = m_game->GetInput();

	for (std::size_t i = 0; i < SaveData::ActionCount; ++i)
	{
		Action action = static_cast<Action>(i);

		// キー割り当てを復元
		if (m_saveData.hasKeyBinding[i])
		{
			input.SetKeyBindings(
				action,
				m_saveData.keyBindings[i]
			);
		}

	}

	//m_lockedSkillIcon = LoadGraph("assets/images/skills/locked.png");
	m_menu.Initialize();

	// CSV からマップ読み込み
	// ステージ1
	if (!m_mapData.LoadStage("assets/maps/stage1", 1)) {
		std::cerr << "Load error map1" << std::endl;
		return false;
	}

	// ステージ2
	if (!m_mapData.LoadStage("assets/maps/stage2", 2)) {
		std::cerr << "Load error map2" << std::endl;
		return false;
	}

	// ステージ3
	if (!m_mapData.LoadStage("assets/maps/stage3", 3)) {
		std::cerr << "Load error map3" << std::endl;
		return false;
	}

	if (m_startStageIndex >= 0 && m_startStageIndex < static_cast<int>(m_mapData.stages.size()))
	{
		m_stageIndex = m_startStageIndex;
		m_saveData.currentStage = m_stageIndex;
	}

	m_mapData.tileSize = 104;

	StageInit(m_stageIndex);

	PlayStageBgm();

	int initialSpawnIndex = m_startSpawnIndex;
	if (initialSpawnIndex < 0 ||
		initialSpawnIndex >= static_cast<int>(m_playerSpawnPoints.size()))
	{
		initialSpawnIndex = 0;
	}

	const Vector2d initialSpawnPosition = m_playerSpawnPoints[initialSpawnIndex];
	m_respawnPos = initialSpawnPosition;
	m_player = new PlayerEntity(this, initialSpawnPosition, Vector2d({ 152, 64 }));
	AddActor(m_player);

	if (m_player)
	{
		for (int i = 1; i < static_cast<int>(m_saveData.ownJutsu.size()) && i < 4; ++i)
		{
			m_player->SetOwnJutsu(i, m_saveData.ownJutsu[i]);
			if (m_saveData.ownJutsu[i] == true) {
				m_player->AddShadowGaugeMax();
			}
		}
	}


	// ゲーム開始時のカメラ位置をプレイヤーに合わせる
	Vector2d initialCameraPos = initialSpawnPosition;
	initialCameraPos.y -= 150.0f;
	m_camera.SetCenter(initialCameraPos);

	// ---- HP UI 作成 ----
	HPBarUI* hpBar = new HPBarUI(
		this,
		m_player->GetHP()
	);
	AddUIActor(hpBar);
	m_hpBarUI = hpBar;

	m_bossHPBarUI = new BossHPBarUI(this);
	AddUIActor(m_bossHPBarUI);

	ShurikenUI* shuriken = new ShurikenUI(this, 18, 135);
	AddUIActor(shuriken);
	m_shurikenUI = shuriken;

	// プレイヤー状態UI
	m_playerStatusUI = new PlayerStatusUI(
		this,
		m_player,
		18.0f,
		135.0f
	);

	AddUIActor(m_playerStatusUI);

	// プレイヤー所持金 UI（左上に表示）
	m_moneyUI = new MoneyUI(this, m_player, "assets/images/uies/money.png");
	m_moneyUI->SetPosition(20.0f, 110.0f);   // テキスト左上基準（スクリーン座標）
	m_moneyUI->SetImageSize(40.0f, 40.0f);   // 画像を 40x40 px に
	m_moneyUI->SetImageOffset(0.0f, 0.0f);   // 画像の相対オフセット（必要なら微調整）
	m_moneyUI->SetTextOffset(46.0f);         // 画像右側に数字を表示する距離
	m_moneyUI->SetAnchorTopRight(220.0f, 50.0f, -80.0f);// 右上に固定：右端から220px, 上から50px, 画像と数字の間隔を-60px にする
	AddUIActor(m_moneyUI);

	// 忍術チャージUI
	m_jutsuChargeUI = new JutsuChargeUI(this);
	m_jutsuChargeUI->SetNinImagePosition(52.0f, 0.0f);
	m_jutsuChargeUI->SetNinImageScale(0.46f);  // 50%のサイズ（半分）
	AddUIActor(m_jutsuChargeUI);

	// プレイヤー金額変更時に MoneyUI を 3 秒表示（増えたときのみ）
	if (m_player) {
		m_player->OnMoneyChanged = [this](int newMoney, int oldMoney) {
			if (newMoney > oldMoney && m_moneyUI) {
				m_moneyUI->ShowFor(3.0f); // 3秒表示
			}
		};
	}

	EffectActor::LoadEffects();

	// Renderer に Camera をセット
	m_game->GetRenderer()->SetCamera(&m_camera);

	{
		// スポナーの生成
		m_addEnemySpawner = std::make_unique<AddEnemySpawner>(this);
	}

	return true;
}

bool PlayScene::StageInit(int stageNo) {
	StageData& stage = m_mapData.stages[stageNo];
	if (m_player != nullptr) m_player->ResetStageState();

	// マップのタイルを配置する
	const float tileSize = static_cast<float>(m_mapData.tileSize);
	const Layer& mapLayer = stage.layers[0];

	for (int y = 0; y < stage.height; ++y) {
		for (int x = 0; x < stage.width; ++x) {
			int tileID = mapLayer.tiles[static_cast<std::vector<int, std::allocator<int>>::size_type>(y) * stage.width + x];
			if (tileID == 0) continue; // 空タイル

			Vector2d pos(x * tileSize, y * tileSize);

			// ここでタイルIDに応じてブロック生成
			// 例：GrassBlock と IceBlock を仮に切り替え
			switch (tileID) {
			case 1:
				AddActor(new GroundBlock(this, pos, Vector2d(tileSize, tileSize)));
				break;
			case 2:
			 	AddActor(new ClearBlock(this, pos, Vector2d(tileSize, tileSize)));
				break;
			case 3:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new WoodSBlock_01(this, pos, Vector2d(tileSize * 4.0f, tileSize)));
				break;
			case 4:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new WoodSBlock_02(this, pos, Vector2d(tileSize * 2.0f, tileSize * 4.0f)));
				break;
			case 5:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new WoodSBlock_03(this, pos, Vector2d(tileSize * 2.0f, tileSize * 2.0f)));
				break;
			case 6:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new WoodSBlock_04(this, pos, Vector2d(tileSize * 6.0f, tileSize)));
				break;
			case 7:
				AddActor(new ClearBlock(this, pos, Vector2d(tileSize, tileSize)));
				break;
			case 8:
				AddActor(new YaguraSBlock(this, pos, Vector2d(tileSize, tileSize)));
				break;
			case 9:
				pos = Vector2d(x * tileSize + tileSize * 0.5f, y * tileSize - tileSize * 0.5f);
				AddActor(new YaguraMBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize * 2.0f)));
				break;
			case 10:
				pos = Vector2d(x * tileSize + tileSize * 0.5f, y * tileSize - tileSize * 1.0f);
				AddActor(new YaguraLBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize * 3.0f)));
				break;
			case 11:
				pos = Vector2d(x * tileSize + tileSize * 0.5f, y * tileSize - tileSize * 1.2f);
				AddActor(new YaguraLLBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize * 3.25f)));
				break;
			case 14:
				pos = Vector2d(x * tileSize + tileSize * 0.5f, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformBlock(this, pos));
				break;
			case 18:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new StoneSBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize)));
				break;
			case 19:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize - tileSize);
				AddActor(new StoneLBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize * 3.0f)));
				break;
			case 24:
				pos = Vector2d(x * tileSize + tileSize * 3.5f, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroLBlock(this, pos, Vector2d(tileSize * 8.0f, tileSize * 0.20f)));
				break;
			case 27:
				pos = Vector2d(x * tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroSBlock(this, pos, Vector2d(tileSize, tileSize * 0.20f)));
				pos = Vector2d(x * tileSize + tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroSBlock(this, pos, Vector2d(tileSize, tileSize * 0.20f)));
				break;
			case 28:
				pos = Vector2d(x * tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroSBlock(this, pos, Vector2d(tileSize, tileSize * 0.20f)));
				pos = Vector2d(x * tileSize + tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroSBlock(this, pos, Vector2d(tileSize, tileSize * 0.20f)));
				break;
			case 29:
				pos = Vector2d(x * tileSize + tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroMBlock(this, pos, Vector2d(tileSize * 3.0f, tileSize * 0.20f)));
				break;
			case 31:
				AddActor(new WoodSBlock(this, pos, Vector2d(tileSize, tileSize)));
				break;
			case 32:
				pos = Vector2d(x * tileSize + tileSize * 0.5f, y * tileSize);
				AddActor(new WoodLBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize)));
				break;
			case 38:
				pos = Vector2d(x * tileSize + tileSize * 1.0f, y * tileSize - tileSize * 1.5f);
				AddActor(new StructureABlock(this, pos, Vector2d(tileSize * 5.0f, tileSize * 4.0f)));
				pos = Vector2d(x * tileSize + tileSize * 1.0f, y * tileSize - tileSize * 4.5f);
				AddActor(new ClearBlock(this, pos, Vector2d(tileSize * 5.0f, tileSize * 2.0f)));
				break;
			case 39:
				pos = Vector2d(x * tileSize + tileSize * 1.0f, y * tileSize - tileSize * 1.5f);
				AddActor(new StructureBBlock(this, pos, Vector2d(tileSize * 5.0f, tileSize * 4.0f)));
				pos = Vector2d(x * tileSize + tileSize * 1.0f, y * tileSize - tileSize * 4.5f);
				AddActor(new ClearBlock(this, pos, Vector2d(tileSize * 5.0f, tileSize * 2.0f)));
				break;
			case 40:
				pos = Vector2d(x * tileSize + tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new PlatformOboroMBlock(this, pos, Vector2d(tileSize * 3.0f, tileSize * 0.20f)));
				break;
			case 41:
				pos = Vector2d(x * tileSize - tileSize * 0.5f, y * tileSize);
				AddActor(new ClearPlatformBlock(this, pos, Vector2d(tileSize * 2.0f, tileSize * 0.25f)));
				break;
			case 42:
				pos = Vector2d(x * tileSize - tileSize, y * tileSize - tileSize * 0.5f);
				AddActor(new ClearBlock(this, pos, Vector2d(tileSize, tileSize * 2.0f)));
				break;
			case 44:
				pos = Vector2d(x * tileSize, y * tileSize + tileSize * 0.625f);
				AddActor(new ClearPlatformBlock(this, pos, Vector2d(tileSize * 3.0f, tileSize * 0.25f)));
				break;
			}
		}
	}

	const Layer& objLayer = stage.layers[1];

	m_playerSpawnPoints.clear();

	for (int y = 0; y < stage.height; y++)
	{
		for (int x = 0; x < stage.width; x++)
		{
			int objID =
				objLayer.tiles[static_cast<std::vector<int, std::allocator<int>>::size_type>(y) * stage.width + x];


			Vector2d pos(x * tileSize, y * tileSize);

			switch (objID)
			{
			case 1:
				m_playerSpawnPoints.push_back(pos);
				break;

			case 2:
			{
				pos += Vector2d(0.0f, -tileSize * 2.0f);
				AddActor(new StageExitActor(this, pos, m_stageIndex + 1));
			} break;

			case 3:
				m_playerSpawnPoints.push_back(pos);
				AddActor(new Checkpoint(this, pos));
				break;

			case 4:
			{
				pos += Vector2d(-tileSize * 0.5f, 22.0f);
				AddActor(new TreasureBoxEntity(this, pos));
				break;
			}

			// 新聞の宝箱: オブジェクトID 301~306 → 新聞ID 1~6(仮ID: マップエディタに合わせる)
			case 301: case 302: case 303: case 304: case 305: case 306:
			{
				pos += Vector2d(-tileSize * 0.5f, 20.0f);
				const int newsId = objID - 300;

				if (m_menu.IsNewsOwned(newsId - 1))
				{
					break;         // 入手済み
				}
				else
				{
					AddActor(new NewsBoxEntity(this, pos, newsId));     // 未入手
				}
			} break;

			case 5:
				pos += Vector2d(0.0f, -180.0f);
				AddActor(new ToraByoubuBlock(this, pos, Vector2d(tileSize * 7.2f, 450.0f)));
				break;

			case 6:
				pos += Vector2d(0.0f, 27.0f);
				AddActor(new RoofTileBlock_01(this, pos, Vector2d(tileSize * 2.0f, 50.0f)));
				break;

			case 7:
				pos += Vector2d(0.0f, 27.0f);
				AddActor(new RoofTileBlock_02(this, pos, Vector2d(tileSize * 2.0f, 50.0f)));
				break;

			case 8:
				pos += Vector2d(0.0f, -112.0f);
				AddActor(new HouseBlock_Hide_01(this, pos, Vector2d(tileSize * 7.7f, 330.0f)));
				break;

			case 9:
				pos += Vector2d(0.0f, -172.0f);
				AddActor(new HouseBlock_Hide_02(this, pos, Vector2d(tileSize * 4.0f, 530.0f)));
				break;

			case 10:    // 仮ID
				pos += Vector2d(0.0f, 30.0f);
				AddActor(new EnemySpawnTrap(this, pos, Vector2d(tileSize,50.0f)));
				break;

			case 11:   // 仮ID
				pos += Vector2d(0.0f, 30.0f);
				AddActor(new DamageTrap(this, pos, Vector2d(tileSize, 50.0f)));
				break;

			case 12: //仮ID
				pos += Vector2d(0.0f, 30.0f);
				AddActor(new NinjutsuSealTrap(this, pos, Vector2d(tileSize, 50.0f)));
				break;

			case 13: //仮ID
				pos += Vector2d(0.0f, 30.0f);
				AddActor(new StatusDownTrap(this, pos, Vector2d(tileSize, 50.0f)));
				break;

			case 14:
			{
				pos += Vector2d(0.0f, -tileSize * 2.0f);
				switch (m_stageIndex) {
				case 1:
					AddActor(new StageBackActor(this, pos, m_stageIndex - 1, 1));
					break;
				case 2:
					AddActor(new StageBackActor(this, pos, m_stageIndex - 1, 3));
					break;
				}
			}
			break;

			case 201:
			{
				AddActor(new KooniEnemyEntity(this, pos));
			}
			break;

			case 202:
			{
				auto* spiritEnemy = EnemySpawner::SpawnEnemy<SpiritEnemyEntity>(this, pos);
			} break;

			case 203:
			{
				auto* kasaTenguEnemy = EnemySpawner::SpawnEnemy<KasaTenguEnemyEntity>(this, pos);
			} break;

			case 204:
			{
				AddActor(new Boss_01(this, pos));
			} break;

			case 205:
			{
				auto* wolfEnemy = EnemySpawner::SpawnEnemy<WolfEnemyEntity>(this, pos);
			}break;

			default:
				if (objID >= 100)
				{
					AddActor(new EventTrigger(this, pos, Vector2d(tileSize, tileSize), objID, m_eventManager.get()));
				}
				break;
			} // switch
		} // for x
	} // for y

	float halfTile = m_mapData.tileSize * 0.5f;
	m_camera.SetTileHalfSize(Vector2d(halfTile, halfTile));

	// Camera のマップ範囲設定
	float mapW = (float)stage.width * m_mapData.tileSize;
	float mapH = (float)stage.height * m_mapData.tileSize;
	m_camera.SetBounds(Vector2d(0, 0), Vector2d(mapW, mapH));

	const char* bgPath = nullptr;
	const char* bgMtPath = nullptr;
	const char* bgCloudPath = nullptr;
	const char* bgGroundPath = nullptr;
	const char* bgObjPath = nullptr;
	const char* fgPath = nullptr;

	switch (m_stageIndex)
	{
	case 0:
		bgPath = "assets/images/uies/Sky.png";
		bgMtPath = "assets/images/uies/Mountain.png";
		bgCloudPath = "assets/images/uies/Cloud.png";
		bgGroundPath = "assets/images/uies/Ground.png";
		bgObjPath = "assets/images/uies/Object.png";
		fgPath = "assets/images/uies/fg1.png";
		break;

	case 1:
		bgPath = "assets/images/uies/bg2.png";
		fgPath = "assets/images/uies/fg2.png";
		break;

	case 2:
		bgPath = "assets/images/uies/bg3.png";
		fgPath = "assets/images/uies/fg3.png";
		break;
	}

	if (m_bgHandle == -1 && bgPath != nullptr)
	{
		m_bgHandle = SpriteComponent::LoadCachedTexture(bgPath);
	}

	if (m_bgMtHandle == -1 && bgMtPath != nullptr)
	{
		m_bgMtHandle = SpriteComponent::LoadCachedTexture(bgMtPath);
	}

	if (m_bgCloudHandle == -1 && bgCloudPath != nullptr)
	{
		m_bgCloudHandle = SpriteComponent::LoadCachedTexture(bgCloudPath);
	}

	if (m_bgGroundHandle == -1 && bgGroundPath != nullptr)
	{
		m_bgGroundHandle = SpriteComponent::LoadCachedTexture(bgGroundPath);
	}

	if (m_bgObjHandle == -1 && bgObjPath != nullptr)
	{
		m_bgObjHandle = SpriteComponent::LoadCachedTexture(bgObjPath);
	}

	if (m_fgHandle == -1 && fgPath != nullptr)
	{
		m_fgHandle = SpriteComponent::LoadCachedTexture(fgPath);
	}

	return true;
}

void PlayScene::ChangeStage(int index, int spawnIndex)
{
	// ステージを進んだ場合、前のステージをクリア済みにする
	int previousStage = m_stageIndex;

	if (index > previousStage &&
		previousStage >= 0 &&
		previousStage < static_cast<int>(m_saveData.stageClear.size()))
	{
		m_saveData.stageClear[previousStage] = true;
	}

	m_stageIndex = index;

	// ステージに対応するサウンドスコープを設定
	m_game->GetSoundManager().SetScope(index + 2);

	ClearStageActors();
	StageInit(index);

	PlayStageBgm();

	auto it = std::find(m_actors.begin(), m_actors.end(), m_player);
	if (it != m_actors.end())
	{
		m_actors.erase(it);
		m_actors.push_back(m_player);
	}

	if (m_player &&
		spawnIndex >= 0 &&
		spawnIndex < static_cast<int>(m_playerSpawnPoints.size()))
	{
		Vector2d spawnPos = m_playerSpawnPoints[spawnIndex];
		// マップ3から2への戻り位置だけ、1マス上へ移す（番号は維持）。
		if (previousStage == 2 && index == 1 && spawnIndex == 3)
		{
			spawnPos.y -= static_cast<float>(m_mapData.tileSize) + 23.0f;
		}
		m_player->SetPosition(spawnPos);
		m_respawnPos = spawnPos;

		Vector2d playerPos = m_player->GetPos();

		Vector2d camPos = playerPos;
		camPos.y -= 150.0f;

		m_camera.SetCenter(camPos);
	}

	// ステージ進行を自動保存
	AutoSave();
}


void PlayScene::ClearStageActors()
{
	if (m_bossHPBarUI) m_bossHPBarUI->Reset();
	for (Actor* actor : m_actors)
	{
		switch (actor->GetType())
		{
		case ActorType::Block:
		case ActorType::Enemy:
		case ActorType::Effect:
		case ActorType::StageExit:
		case ActorType::StageBack:
		case ActorType::CheckPoint:
		case ActorType::TreasureBox:
			actor->SetState(Actor::State::Dead);
			break;

		default:
			break;
		}
	}

	// 敵HPバーも消す
	for (auto& pair : m_enemyToHPBarMap)
	{
		if (pair.second)
			pair.second->SetState(Actor::State::Dead);
	}

	m_enemyToHPBarMap.clear();
//#ifdef _DEBUG
//	for (Actor* actor : m_actors)
//	{
//		if (actor->GetType() == ActorType::Block)
//			continue;
//
//		printf("%s\n", typeid(*actor).name());
//	}
//#endif
	m_metsuEnemies.clear();
}

void PlayScene::RequestStageChange(int stage, int spawnIndex)
{
	if (m_requestStageChange || m_fadeState != FadeState::None)
		return;
	m_requestStageChange = true;
	m_nextStage = stage;
	m_nextSpawnIndex = spawnIndex;
	printf("Request Stage %d  fade=%d\n",
		stage,
		(int)m_fadeState);
}

void PlayScene::Update(float deltaTime)
{
	const Input& input = m_game->GetInput();

	if (m_newsViewer.IsOpen())
	{
		m_newsViewer.Update(deltaTime, input);
		return;
	}

	// 前フレームのカメラ揺れを取り除く
	// カメラ追従との位置ずれを防止
	if (m_appliedShakeOffset.x != 0.0f ||
		m_appliedShakeOffset.y != 0.0f)
	{
		m_camera.SetCenter(
			m_camera.GetCenter() - m_appliedShakeOffset
		);

		m_appliedShakeOffset = Vector2d(0.0f, 0.0f);
	}

	if (m_requestStageChange && m_fadeState == FadeState::None)
	{
		m_requestStageChange = false;
		if (m_pauseMenu.IsOpen())
		{
			m_pauseMenu.Toggle();
		}
		m_returnToPauseMenu = false;
		StartFadeToStage(m_nextStage, m_nextSpawnIndex);
		return;
	}

	if (m_fadeState != FadeState::None) {
		UpdateFade(deltaTime);
		updateActors(m_UIactors, deltaTime);
		return;
	}

	if (m_pauseMenu.IsOpen()) {
		const PauseMenu::Result result = m_pauseMenu.Update();
		if (result == PauseMenu::Result::Resume) {
			// PauseMenu closes itself on Resume; keep it drawn while fading out.
			m_pauseMenu.Open();
			StartFadeToPause(false);
		}
		if (result == PauseMenu::Result::StageSelect)
		{
			//Game* game = GetGame();
			//m_game->PushScene(std::make_unique<GameOverScene>(game));
			m_game->PushScene(std::make_unique<StageSelectScene>(m_game, this));
		}

		else if (result == PauseMenu::Result::Quit) m_game->RequestQuit();
		return;
	}

	// Events use a held Escape input to skip dialogue; the pause shortcut
	// must not consume that input. Game over also owns its own menu.
	if (m_fadeState == FadeState::None && !m_eventManager->IsRunning()) {
		if (m_menu.IsOpen() && input.IsMenuTrigger(Action::ESCAPE)) {
			m_menu.Toggle();
			return;
		}
		if (!m_menu.IsOpen() && input.IsMenuTrigger(Action::ESCAPE)) {
			StartFadeToPause(true);
			return;
		}
	}

	// 自動セーブ
	m_autoSaveTimer += deltaTime;

	if (m_autoSaveTimer >= 10.0f)
	{
		AutoSave();
		m_autoSaveTimer = 0.0f;
	}

	if (input.IsMenuTrigger(Action::MENU))
	{
		if (m_player->GetState() != Actor::State::Paused)
			m_menu.Toggle();
		return;
	}

	if (m_menu.IsOpen())
	{
		m_menu.Update(deltaTime);
		return;
	}

// =====================================
// ヒットストップ中の処理
// =====================================
	if (m_hitStopTimer > 0.0f)
	{
		m_hitStopTimer -= deltaTime;

		if (m_hitStopTimer < 0.0f)
			m_hitStopTimer = 0.0f;

		// 画面揺れは止めずに更新
		UpdateCameraShake(deltaTime);

		// UIのアニメーションは更新する
		updateActors(m_UIactors, deltaTime);

		// プレイヤー・敵・ゲーム内の更新を停止
		return;
	}

	if (m_shurikenUI && m_player) {
		m_shurikenUI->SetCount(m_player->GetKunai());
	}

#ifdef _DEBUG
	static bool prevN = false;
	const bool nowN = CheckHitKey(KEY_INPUT_N) != 0;
	if (nowN && !prevN) ShowNews(4);
	prevN = nowN;
#endif


	updateActors(m_backactors, deltaTime);
	updateActors(m_actors, deltaTime);
	updateActors(m_UIactors, deltaTime);

	//イベントのため変更
	m_playTimer += deltaTime; //クリアシーンのために追加
	if (m_eventManager->IsRunning())
	{
		m_eventManager->Update(deltaTime);
		if (!m_eventManager->IsBattleEvent())
		{
			return;
		}
	}

	if (m_player)
	{
		TransformComponent* transform =
			m_player->GetComponent<TransformComponent>();

		if (transform)
		{
			Vector2d playerPos = transform->GetPosition();

			// カメラが追従する目標位置
			Vector2d cameraTarget = playerPos;

			// プレイヤーを画面中央より少し下に表示
			cameraTarget.y -= 150.0f;

			// 前期と同じ滑らかな追従
			m_camera.UpdateFollow(cameraTarget, deltaTime);

			// カメラ追従の後に画面揺れを適用
			UpdateCameraShake(deltaTime);

			m_camera.SetZoom(1.0f);
		}
	}

	// 敵ごとのHPバー追従：World -> Screen using m_camera (PlayScene の m_camera)
	const Vector2d baroffset(-90.0f, -250.0f); // 敵の頭上に表示したければ負の Y オフセット。要調整。
	for (auto it = m_enemyToHPBarMap.begin(); it != m_enemyToHPBarMap.end(); ) {
		EnemyEntity* enemy = it->first;
		EnemyHPBar* hpBar = it->second;

		bool enemyStillPresent = std::find(m_actors.begin(), m_actors.end(), enemy) != m_actors.end();
		bool hpBarStillPresent = std::find(m_UIactors.begin(), m_UIactors.end(), hpBar) != m_UIactors.end();

		if (!enemyStillPresent || !hpBarStillPresent) {
			// どちらか存在しなければマップから除去（まれに両方既に削除済みの場合もある）
			it = m_enemyToHPBarMap.erase(it);
			continue;
		}

		// 敵が存在しない、または死亡していれば UI を消して map から削除
		if (!enemy || enemy->IsDead() || enemy->GetComponent<HPComponent>() == nullptr) {
			if (hpBar) { hpBar->SetState(Actor::State::Dead); }
			it = m_enemyToHPBarMap.erase(it);
			continue;
		}

		// 敵位置取得
		if (hpBar && hpBar->GetState() != Actor::State::Dead) {
			hpBar->SetMetsuValue(enemy->GetMetsuGauge(), enemy->GetMetsuMax());

			auto transform = enemy->GetComponent<TransformComponent>();
			if (transform) {
				Vector2d worldPos = transform->GetPosition() + baroffset;
				// PlayScene のカメラでワールド→スクリーン
				Vector2d screenPos = m_camera.WorldToScreen(worldPos);

				const float barWidth = 63.0f; // SetBarSize と合わせる
				hpBar->SetPosition(screenPos.x - barWidth * 0.5f, screenPos.y);

			}
		}

		++it;
	}
	RemoveDeadActors();

	if (m_shurikenUI && m_player)
	{
		m_shurikenUI->SetCount(m_player->GetShurikenCount());
	}

	if (m_addEnemySpawner)
	{
		for (Actor* actor : GetActors())
		{
			if (actor == nullptr || actor->IsDead())
				continue;

			auto* enemy = dynamic_cast<EnemyEntity*>(actor);

			if (enemy == nullptr || enemy->IsDead())
				continue;

			if (enemy->GetEnemyRank() == EnemyEntity::EnemyRank::Boss)
				continue;

			if (enemy->GetChaseFlag())
			{
				m_addEnemySpawner->Update(deltaTime);
				break;
			}
		}
	}

	// ステージ１　雲アニメーション用
	constexpr float CLOUD_SCROLL_SPEED = 20.0f;
	constexpr float CLOUD_IMAGE_WIDTH = 6440.0f;
	constexpr float CLOUD_SCALE = 1.71f;
	constexpr float CLOUD_LOOP_TIME =
		(CLOUD_IMAGE_WIDTH * CLOUD_SCALE) / CLOUD_SCROLL_SPEED;

	m_cloudTimer += deltaTime;
	if (m_cloudTimer >= CLOUD_LOOP_TIME)
	{
		m_cloudTimer -= CLOUD_LOOP_TIME;
	}
}

void PlayScene::Draw()
{
	Renderer* renderer = m_game->GetRenderer();
	if (!renderer) return;

	PlayerEntity* player = m_player;
	if (!player)
		return;

	Vector2d cam = m_camera.GetCenter();

	// =====================================================
	// 描画対象を条件で分けるための共通関数
	// =====================================================
	auto drawActorIf = [&](auto predicate)
		{
			for (Actor* actor : m_actors)
			{
				if (actor == nullptr || actor->IsDead())
					continue;

				if (predicate(actor))
				{
					actor->Draw();
				}
			}
		};


	// =====================================================
	// ① 背景
	// =====================================================

	// 仮背景
	DrawBox(
		0,
		0,
		1280,
		720,
		GetColor(200, 200, 200),
		1
	);

	// ステージ背景
	switch (m_stageIndex)
	{
	case 0:
		// 空
		renderer->DrawSpriteEx(
			Vector2d(
				-650.0f + (cam.x * 0.9f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		// 山
		renderer->DrawSpriteEx(
			Vector2d(
				-450.0f + (cam.x * 0.7f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgMtHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		// 雲
		renderer->DrawSpriteEx(
			Vector2d(
				-350.0f + (cam.x * 0.7f) + m_cloudTimer * 20.0f,
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgCloudHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		renderer->DrawSpriteEx(
			Vector2d(
				-11370.0f + (cam.x * 0.7f) + m_cloudTimer * 20.0f,
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgCloudHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		// 地面
		renderer->DrawSpriteEx(
			Vector2d(
				-330.0f + (cam.x * 0.5f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgGroundHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		// 家
		renderer->DrawSpriteEx(
			Vector2d(
				-330.0f + (cam.x * 0.5f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1100.0f ),
			1.71f, 1.71f,
			0.0f,
			m_bgObjHandle,
			true,
			Vector2d(0, 0),
			255,
			false, false,
			true
		);
		break;

	case 1:
		renderer->DrawSpriteEx(
			Vector2d(
				-350.0f + (cam.x * 0.5f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1760.0f
			),
			1.45f,
			1.45f,
			0.0f,
			m_bgHandle,
			true,
			Vector2d(0, 0),
			255,
			false,
			false,
			true
		);
		break;

	case 2:
		renderer->DrawSpriteEx(
			Vector2d(
				-350.0f + (cam.x * 0.5f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 1600.0f
			),
			1.5f,
			1.5f,
			0.0f,
			m_bgHandle,
			true,
			Vector2d(0, 0),
			255,
			false,
			false,
			true
		);
		break;
	}


	// m_backactors は背景系なのでここで描画
	drawActors(m_backactors);


	// =====================================================
	// ② 壁・床・障害物
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			ActorType type = actor->GetType();

			return
				type == ActorType::Block ||
				type == ActorType::Trap ||
				type == ActorType::CheckPoint ||
				type == ActorType::StageExit ||
				type == ActorType::StageBack ||
				dynamic_cast<DropItemEntity*>(actor) != nullptr;
		});


	// =====================================================
	// ③ TreasureBox
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			return actor->GetType() == ActorType::TreasureBox;
		});


	// =====================================================
	// ④ Enemy Back Effect
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			EffectActor* effect =
				dynamic_cast<EffectActor*>(actor);

			if (!effect)
				return false;

			if (effect->GetRenderLayer() !=
				EffectActor::RenderLayer::Back)
			{
				return false;
			}

			Actor* target = effect->GetFollowTarget();

			if (!target)
				return false;

			if (target->GetType() == ActorType::TreasureBox)
				return false;

			return dynamic_cast<EnemyEntity*>(target) != nullptr;
		});


	// =====================================================
	// ⑤ Enemy
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			if (actor == nullptr)
				return false;

			if (actor->GetType() == ActorType::TreasureBox)
				return false;

			// Enemy本体
			if (dynamic_cast<EnemyEntity*>(actor) != nullptr)
				return true;

			// 敵の弾
			if (actor->GetType() == ActorType::Ball)
				return true;

			// 手裏剣
			if (actor->GetType() == ActorType::Kunai)
				return true;

			return false;
		});

	// =====================================================
	// ⑥ Enemy Front Effect
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			EffectActor* effect =
				dynamic_cast<EffectActor*>(actor);

			if (!effect)
				return false;

			if (effect->GetRenderLayer() !=
				EffectActor::RenderLayer::Front)
			{
				return false;
			}

			Actor* target = effect->GetFollowTarget();

			if (!target)
				return true;

			if (target->GetType() == ActorType::TreasureBox)
				return false;

			return dynamic_cast<EnemyEntity*>(target) != nullptr;
		});


	// =====================================================
	// ⑦ Player Back Effect
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			EffectActor* effect =
				dynamic_cast<EffectActor*>(actor);

			if (!effect)
				return false;

			if (effect->GetRenderLayer() !=
				EffectActor::RenderLayer::Back)
			{
				return false;
			}

			Actor* target = effect->GetFollowTarget();

			if (!target)
				return true;

			return dynamic_cast<PlayerEntity*>(target) != nullptr;
		});


	// =====================================================
	// ⑧ Player
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			return dynamic_cast<PlayerEntity*>(actor) != nullptr;
		});


	// =====================================================
	// ⑨ Player Front Effect
	// =====================================================

	drawActorIf([](Actor* actor)
		{
			EffectActor* effect =
				dynamic_cast<EffectActor*>(actor);

			if (effect)
			{
				if (effect->GetRenderLayer() !=
					EffectActor::RenderLayer::Front)
				{
					return false;
				}

				Actor* target = effect->GetFollowTarget();

				if (!target)
					return false;

				return dynamic_cast<PlayerEntity*>(target) != nullptr;
			}

			if (actor && actor->GetType() == ActorType::Smoke)
			{
				return true;
			}
			return false;
		});


	// =====================================================
	// ⑩ 前景
	// =====================================================

	switch (m_stageIndex)
	{
	case 0:
		for (int i = 0; i < 25; i++)
		{
			renderer->DrawSpriteEx(
				Vector2d(
					-1290.0f +
					i * 1600.0f -
					(cam.x * 0.5f),

					m_mapData.stages[m_stageIndex].height *
					m_mapData.tileSize - 680.0f
				),
				0.8f,
				0.8f,
				0.0f,
				m_fgHandle,
				true,
				Vector2d(0, 0),
				255,
				false,
				false,
				true
			);
		}
		break;

	case 1:
		/*renderer->DrawSpriteEx(
			Vector2d(
				0 - (cam.x * 0.5f),
				m_mapData.stages[m_stageIndex].height *
				m_mapData.tileSize - 4960.0f
			),
			4.3f,
			4.3f,
			0.0f,
			m_fgHandle,
			true,
			Vector2d(0, 0),
			255,
			false,
			false,
			true
		);*/
		break;

	case 2:
		for (int i = 0; i < 19; i++)
		{
			renderer->DrawSpriteEx(
				Vector2d(
					-1290.0f +
					i * 1600.0f -
					(cam.x * 0.5f),

					m_mapData.stages[m_stageIndex].height *
					m_mapData.tileSize - 870.0f
				),
				0.8f,
				0.8f,
				0.0f,
				m_fgHandle,
				true,
				Vector2d(0, 0),
				255,
				false,
				false,
				true
			);
		}
		break;
	}


	// =====================================================
	// ⑪ UI
	// =====================================================

	// 通常UI
	for (Actor* actor : m_UIactors)
	{
		if (actor == nullptr || actor->IsDead())
			continue;
		if (actor == m_moneyUI && m_bossHPBarUI && m_bossHPBarUI->IsVisible())
			continue;

		actor->Draw();
	}

	// 結果表示
	std::vector<NumberInfo> comboInfo =
	{
		{ (float)m_player->GetCombo(), 0 }
	};

	if (m_resultShown)
	{
		const std::string& debugFont =
			m_game->GatDebugFont();

		renderer->DrawNumberFormatW(
			Vector2d(
				static_cast<float>(m_game->GetWidth()) / 2.4f,
				static_cast<float>(m_game->GetHeight()) / 2.2f
			),
			Color(0, 0, 0),
			debugFont,
			32,
			"{0} Hits",
			comboInfo,
			false
		);
	}


	// =====================================================
	// ⑫ イベント
	// =====================================================

	if (m_eventManager->IsRunning())
	{
		m_eventManager->Draw();
	}


	// =====================================================
	// ⑬ メニュー
	// =====================================================

	if (m_menu.IsOpen())
	{
		m_menu.Draw();
	}


	// =====================================================
	// ⑭ 全体エフェクト
	// =====================================================

	// Karyu中の画面全体エフェクト
	if (m_player && m_player->GetIsKaryu())
	{
		float timer = m_player->GetKaryuTimer();

		if (timer > 4.9f)
		{
			SetDrawBlendMode(
				DX_BLENDMODE_ALPHA,
				(int)((5.0f - timer) / 0.1f * 180)
			);
		}
		else if (timer < 0.5f)
		{
			SetDrawBlendMode(
				DX_BLENDMODE_ALPHA,
				(int)(timer / 0.5f * 180)
			);
		}
		else
		{
			SetDrawBlendMode(
				DX_BLENDMODE_ALPHA,
				180
			);
		}

		DrawBox(
			0,
			0,
			1280,
			720,
			GetColor(150, 20, 20),
			1
		);

		SetDrawBlendMode(
			DX_BLENDMODE_NOBLEND,
			0
		);
	}

	// Actorとして登録されている全体エフェクト
	drawActorIf([](Actor* actor)
		{
			EffectActor* effect =
				dynamic_cast<EffectActor*>(actor);

			if (!effect)
				return false;

			return effect->GetRenderLayer() ==
				EffectActor::RenderLayer::Global;
		});

	// =====================================================
	// フェード
	// =====================================================

	if (m_fadeState == FadeState::Loading) DrawLoadingScreen();
	int pauseAlpha = 255;
	if (m_fadeState == FadeState::PauseFadeIn)
		pauseAlpha = static_cast<int>(255.0f * m_fadeTimer / FADE_IN_DURATION);
	else if (m_fadeState == FadeState::PauseFadeOut)
		pauseAlpha = static_cast<int>(255.0f * (1.0f - m_fadeTimer / FADE_OUT_DURATION));
	m_pauseMenu.Draw(pauseAlpha);

	// =====================================================
	// デバッグ
	// =====================================================

#ifdef _DEBUG
	const std::string& debugFont = m_game->GatDebugFont();
	// sensor描画
	if (m_player)
	{
		Vector2d Pos = m_player->GetPos();
		Vector2d offset = { 0.0f, 80.0f };

		if (m_player->GetDir())
		{
			Pos.x += offset.x;
			Pos.y += offset.y;
		}
		else
		{
			Pos.x -= offset.x;
			Pos.y += offset.y;
		}

		renderer->DrawRectCenter(
			Pos,
			600.0f,
			500.0f,
			GetColor(0, 255, 0),
			false,
			true
		);
	}

	renderer->DrawTextL(
		Vector2d(
			static_cast<float>(m_game->GetWidth()) - 150.0f,
			0.0f
		),
		"PlayScene",
		Color(255, 64, 0),
		debugFont,
		24,
		false
	);

#endif
	m_newsViewer.Draw();
	DrawFadeOverlay();
}

bool PlayScene::IsActorAlive(Actor* actor) const
{
	if (actor == nullptr)
		return false;

	return std::find(
		m_actors.begin(),
		m_actors.end(),
		actor
	) != m_actors.end();
}

void PlayScene::AddCombo() {
	m_comboCount++;
	std::cout << "Combo: " << m_comboCount << std::endl;
}

void PlayScene::RespawnPlayer() {
	if (!m_player) return;

	// プレイヤーの位置をリスポーン位置に戻す
	TransformComponent* transform = m_player->GetComponent<TransformComponent>();

	if (transform) {
		transform->SetPosition(m_respawnPos);

		// リスポーンした瞬間にカメラも戻す
		Vector2d cameraPos = m_respawnPos;
		cameraPos.y -= 150.0f;

		m_camera.SetCenter(cameraPos);
	}

	// プレイヤーの速度をリセット
	VelocityComponent* velocity = m_player->GetComponent<VelocityComponent>();
	if (velocity) {
		velocity->Set(Vector2d::Zero());
	}

	// HPを最大値に回復
	HPComponent* hp = m_player->GetHP();
	if (hp) {
		hp->Heal(hp->GetMaxHP());
	}
	m_player->SetState(Actor::State::Active);
	std::cout << "Player respawned at: " << m_respawnPos.x << ", " << m_respawnPos.y << std::endl;
}

void PlayScene::RegisterEnemyHPBar(EnemyEntity* enemy, EnemyHPBar* hpBar)
{
	if (enemy && hpBar)
	{
		m_enemyToHPBarMap[enemy] = hpBar;
	}
}

void PlayScene::ShowGameOverMenu()
{
	Game* game = GetGame();

	game->PushScene(std::make_unique<GameOverResultScene>(game));
}

void PlayScene::OnResume()
{
	PlayStageBgm();
	if (m_returnToPauseMenu)
	{
		m_returnToPauseMenu = false;
		return;
	}

	RespawnPlayer();

	if (m_pauseMenu.IsOpen())
	{
		m_pauseMenu.Toggle();
	}
}

//void PlayScene::SpawnHitEffect(const Vector2d& pos) {
//	m_effect = new HitEffect(this, pos, {32, 32});
//	AddActor(m_effect);
//	std::cout << "Spawned HitEffect at: " << pos.x << ", " << pos.y << std::endl;
//
//}

void PlayScene::SpawnSmoke(
	const Vector2d& position,
	const Vector2d& size)
{
	auto* smoke = new SmokeActor(this, position, size);
	AddActor(smoke);

	// 発生時点で範囲内にいる敵へ適用
	for (Actor* actor : GetActors())
	{
		if (actor == nullptr || actor->IsDead())
			continue;

		auto* enemy = dynamic_cast<EnemyEntity*>(actor);

		if (enemy == nullptr || enemy->IsDead())
			continue;

		if (smoke->IsSmokeActive() && smoke->Contains(enemy->GetPos()))
		{
			enemy->ApplySmoke();
		}
	}
}

void PlayScene::OnSmokeExpired(SmokeActor* smoke)
{
	if (smoke == nullptr)
		return;

	for (Actor* actor : GetActors())
	{
		auto* enemy = dynamic_cast<EnemyEntity*>(actor);

		if (enemy == nullptr || enemy->IsDead())
			continue;

		if (!smoke->Contains(enemy->GetPos()))
			continue;

		if (IsCoveredBySmoke(enemy, smoke))
			continue;

		enemy->EndSmoke();
	}
}

bool PlayScene::IsCoveredBySmoke(
	const EnemyEntity* enemy,
	const SmokeActor* excludedSmoke) const
{
	if (enemy == nullptr)
		return false;

	for (Actor* actor : GetActors())
	{
		auto* smoke = dynamic_cast<SmokeActor*>(actor);

		if (smoke == nullptr || smoke == excludedSmoke)
			continue;

		if (smoke->IsDead() || !smoke->IsSmokeActive())
			continue;

		if (smoke->Contains(enemy->GetPos()))
			return true;
	}

	return false;
}

// ====================================================
// フェード遷移
// ====================================================

void PlayScene::StartFadeToStage(int idx, int spawnIndex)
{
	// すでに遷移中なら無視
	if (m_fadeState != FadeState::None) return;

	m_game->GetSoundManager().Play("select_game_start");
	m_pendingStageIndex = idx;
	m_nextSpawnIndex = spawnIndex;
	m_fadeState = FadeState::FadeOut;
	m_fadeTimer = 0.0f;

	// プレイヤーの動きを止める（暗転中は動かないほうが自然）
	if (m_player) {
		if (auto vel = m_player->GetComponent<VelocityComponent>()) {
			Vector2d v = vel->Get();
			v.x = 0.0f;
			vel->Set(v);
		}
	}
}

void PlayScene::StartFadeToPause(bool opening)
{
	if (m_fadeState != FadeState::None) return;
	if (opening) m_pauseMenu.Open();
	m_fadeState = opening ? FadeState::PauseFadeIn : FadeState::PauseFadeOut;
	m_fadeTimer = 0.0f;
}

void PlayScene::UpdateFade(float deltaTime)
{
	m_fadeTimer += deltaTime;

	switch (m_fadeState)
	{
	case FadeState::PauseFadeOut:
		if (m_fadeTimer >= FADE_OUT_DURATION)
		{
			m_pauseMenu.Toggle();
			m_fadeState = FadeState::None;
			m_fadeTimer = 0.0f;
		}
		break;

	case FadeState::PauseFadeIn:
		if (m_fadeTimer >= FADE_IN_DURATION)
		{
			m_fadeState = FadeState::None;
			m_fadeTimer = 0.0f;
		}
		break;

	case FadeState::FadeOut:
	{
		if (m_fadeTimer >= FADE_OUT_DURATION)
		{
			// 現在のステージ背景を解放
			// Background handles belong to the shared cache, retained until Game::End.
			m_bgHandle = -1;
			m_bgMtHandle = -1;
			m_bgCloudHandle = -1;
			m_bgGroundHandle = -1;
			m_bgObjHandle = -1;
			m_fgHandle = -1;

			// ロード開始
			StartStageLoading(m_pendingStageIndex);

			m_fadeState = FadeState::Loading;
			m_fadeTimer = 0.0f;
		}
	}
	break;

	case FadeState::Loading:
	{
		if (UpdateStageLoading())
		{
			// 全部ロードできたので新ステージ生成
			ChangeStage(
				m_pendingStageIndex,
				m_nextSpawnIndex
			);

			m_pendingStageIndex = -1;

			m_fadeState = FadeState::Hold;
			m_fadeTimer = 0.0f;
		}
	}
	break;

	case FadeState::Hold:
	{
		if (m_fadeTimer >= FADE_HOLD_DURATION)
		{
			m_fadeState = FadeState::FadeIn;
			m_fadeTimer = 0.0f;
		}
	}
	break;

	case FadeState::FadeIn:
	{
		if (m_fadeTimer >= FADE_IN_DURATION)
		{
			m_fadeState = FadeState::None;
			m_fadeTimer = 0.0f;
		}
	}
	break;

	default:
		break;
	}
}

void PlayScene::StartStageLoading(int stageIndex)
{
	m_loadingTasks.clear();
	m_loadingStep = 0;

	if (stageIndex < 0 ||
		stageIndex >= static_cast<int>(m_mapData.stages.size()))
	{
		m_loadingTotal = 0;
		return;
	}

	auto addGraphTask = [&](const char* path, TextureSlot slot)
		{
			TextureLoadTask task;
			task.type = TextureLoadTask::Type::Graph;
			task.slot = slot;
			task.path = path;
			m_loadingTasks.push_back(task);
		};

	switch (stageIndex)
	{
	case 0:
		addGraphTask("assets/images/uies/Sky.png", TextureSlot::Background);
		addGraphTask("assets/images/uies/Mountain.png", TextureSlot::Mountain);
		addGraphTask("assets/images/uies/Cloud.png", TextureSlot::Cloud);
		addGraphTask("assets/images/uies/Ground.png", TextureSlot::Ground);
		addGraphTask("assets/images/uies/Object.png", TextureSlot::Object);
		addGraphTask("assets/images/uies/fg1.png", TextureSlot::Foreground);
		break;

	case 1:
		addGraphTask("assets/images/uies/bg2.png", TextureSlot::Background);
		addGraphTask("assets/images/uies/fg2.png", TextureSlot::Foreground);
		break;

	case 2:
		addGraphTask("assets/images/uies/bg3.png", TextureSlot::Background);
		addGraphTask("assets/images/uies/fg3.png", TextureSlot::Foreground);
		break;
	}

	// このステージに存在する敵種類を調べる
	const StageData& stage = m_mapData.stages[stageIndex];
	const Layer& objLayer = stage.layers[1];

	std::unordered_set<int> enemyTypes;

	for (int y = 0; y < stage.height; ++y)
	{
		for (int x = 0; x < stage.width; ++x)
		{
			int objID =
				objLayer.tiles[
					static_cast<std::vector<int, std::allocator<int>>::size_type>(
						y * stage.width + x
						)
				];

			switch (objID)
			{
			case 201:
			case 202:
			case 203:
				enemyTypes.insert(objID);
				break;

			default:
				break;
			}
		}
	}

	for (int enemyType : enemyTypes)
	{
		TextureLoadTask task;
		task.type = TextureLoadTask::Type::Enemy;
		task.enemyObjectId = enemyType;

		m_loadingTasks.push_back(task);
	}

	m_loadingTotal =
		static_cast<int>(m_loadingTasks.size());

	std::cout
		<< "Stage Loading Start : "
		<< stageIndex
		<< " tasks="
		<< m_loadingTotal
		<< std::endl;
}

bool PlayScene::UpdateStageLoading()
{
	if (m_loadingStep >= m_loadingTotal)
	{
		return true;
	}

	TextureLoadTask& task =
		m_loadingTasks[m_loadingStep];

	bool success = true;

	// 画像1枚
	if (task.type == TextureLoadTask::Type::Graph)
	{
		int handle = SpriteComponent::LoadCachedTexture(task.path);

		if (handle == -1)
		{
			std::cerr
				<< "[ERROR] LoadGraph failed: "
				<< task.path
				<< std::endl;

			success = false;
		}
		else
		{
			switch (task.slot)
			{
			case TextureSlot::Background: m_bgHandle = handle; break;
			case TextureSlot::Mountain:   m_bgMtHandle = handle; break;
			case TextureSlot::Cloud:      m_bgCloudHandle = handle; break;
			case TextureSlot::Ground:     m_bgGroundHandle = handle; break;
			case TextureSlot::Object:     m_bgObjHandle = handle; break;
			case TextureSlot::Foreground: m_fgHandle = handle; break;
			}
		}
	}

	// 敵
	else if (task.type == TextureLoadTask::Type::Enemy)
	{
		switch (task.enemyObjectId)
		{
		case 201:
			success =
				KooniEnemyEntity::PreloadTextures();
			break;

		case 202:
			success =
				SpiritEnemyEntity::PreloadTextures();
			break;

		case 203:
			success =
				KasaTenguEnemyEntity::PreloadTextures();
			break;


		default:
			break;
		}
	}

	if (!success)
	{
		std::cerr
			<< "[ERROR] Stage loading task failed. step="
			<< m_loadingStep
			<< std::endl;
	}

	++m_loadingStep;

	return m_loadingStep >= m_loadingTotal;
}

void PlayScene::DrawLoadingScreen()
{
	const int width = static_cast<int>(m_game->GetWidth());
	const int height = static_cast<int>(m_game->GetHeight());

	// 背景を真っ黒にする
	DrawBox(
		0,
		0,
		width,
		height,
		GetColor(0, 0, 0),
		TRUE
	);

	// Loading文字
	DrawString(
		width / 2 - 50,
		height / 2 - 40,
		"Loading...",
		GetColor(255, 255, 255)
	);

	// プログレスバー
	const int barWidth = 500;
	const int barHeight = 30;

	const int barX = width / 2 - barWidth / 2;
	const int barY = height / 2 + 20;

	DrawBox(
		barX,
		barY,
		barX + barWidth,
		barY + barHeight,
		GetColor(80, 80, 80),
		TRUE
	);

	float progress = 0.0f;

	if (m_loadingTotal > 0)
	{
		progress =
			static_cast<float>(m_loadingStep) /
			static_cast<float>(m_loadingTotal);
	}

	if (progress < 0.0f)
	{
		progress = 0.0f;
	}

	if (progress > 1.0f)
	{
		progress = 1.0f;
	}

	int progressWidth =
		static_cast<int>(barWidth * progress);

	DrawBox(
		barX,
		barY,
		barX + progressWidth,
		barY + barHeight,
		GetColor(255, 255, 255),
		TRUE
	);

	DrawFormatString(
		barX + barWidth / 2 - 20,
		barY + barHeight + 15,
		GetColor(255, 255, 255),
		"%d%%",
		static_cast<int>(progress * 100.0f)
	);
}

void PlayScene::DrawFadeOverlay()
{
	if (m_fadeState == FadeState::None) return;

	Renderer* renderer = m_game->GetRenderer();

	float t = 0.0f;

	switch (m_fadeState)
	{
	case FadeState::FadeOut:
		// 0 → 1
		t = m_fadeTimer / FADE_OUT_DURATION;
		break;

	case FadeState::Hold:
		// 完全に黒
		t = 1.0f;
		break;

	case FadeState::FadeIn:
		// 1 → 0
		t = 1.0f - (m_fadeTimer / FADE_IN_DURATION);
		break;

	default:
		return;
	}

	// クランプ
	if (t < 0.0f) t = 0.0f;
	if (t > 1.0f) t = 1.0f;

	int alpha = static_cast<int>(t * 255.0f);
	renderer->DrawFullScreenFill(Color(0, 0, 0), alpha);
}

void PlayScene::AutoSave()
{
	m_saveData.currentStage = m_stageIndex;
	m_saveData.playTime = m_playTimer;

	if (m_player)
	{
		m_saveData.kunaiCount = m_player->GetKunai();

		for (int i = 1; i < 4; ++i)
		{
			m_saveData.ownJutsu[i] = m_player->GetOwnJutsu(i);
		}
	}

	Input& input = m_game->GetInput();

	for (std::size_t i = 0; i < SaveData::ActionCount; ++i)
	{
		Action action = static_cast<Action>(i);

		m_saveData.keyBindings[i] =
			input.GetKeyBindings(action);

	}

	SaveManager::Save(m_saveData);
}

void PlayScene::ShowNews(int id)
{
	static const std::vector<NewsData> newsList = GetDefaultNewsList();

	for (const NewsData& news : newsList)
	{
		if (news.id != id) continue;

		// 所持品画面の新聞ページに反映する(新聞ID 1~6 は、一覧の順番 0~5 に対応)
		m_menu.SetNewsOwned(id - 1, true);

		// 自動保存(ドキュメント18-1「宝箱開封・回収時」)
		m_saveData.newsOwned[id - 1] = true;
		AutoSave();

		m_newsViewer.Open(news);    // 新聞を表示する(ゲームは Update で止まる)
		return;
	}
}
// 操作設定画面から即時保存するための公開関数
void PlayScene::SaveCurrentSettings()
{
	AutoSave();
}

void PlayScene::SaveEvent(int eventId)
{
	m_saveData.nextEventId = eventId + 1;
	AutoSave();
}

void PlayScene::SetStartStage(int stageIndex, int spawnIndex)
{
	m_startStageIndex = stageIndex;
	m_startSpawnIndex = spawnIndex;
}