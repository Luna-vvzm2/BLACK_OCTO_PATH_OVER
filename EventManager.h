#pragma once
#include <string>
#include <memory>
#include <vector>
#include <set>
#include "Color.h"
#include "BlockActor.h"
#include "Vector2d.h"

class Scene;
class Game;
class Input;
class EventBase;
class EventTexture;
class Actor;
class Camera;

class EventManager
{
public:
	EventManager(Scene* scene, EventTexture* eventTexture); //コンストラクタ
	~EventManager(); //デストラクタ

	void Init(std::unique_ptr<EventBase> event); //イベント開始
	void Update(float deltaTIme); //更新
	void End(); //イベント終了

	bool IsRunning() const; //イベントが実行中か
	bool IsBattleEvent() const; //戦闘専用
	bool IsEventTriggered(int eventId) const;
	void RegisterEvent(int eventId);

	void LoadEventTimeLine(const std::string& filePath, const Vector2d& triggerPos); //複数の連続するイベントを読み込む
	void SetTriggerPosition(const Vector2d& pos) { m_triggerPos = pos; }
	const Vector2d& GetTriggerPosition() const { return m_triggerPos; }
	Game* GetGame() const;

	void Draw();

	EventTexture* GetEventTexture() const;

private:
	Scene* m_scene{ nullptr }; //イベントを管理するシーン
	EventTexture* m_eventTexture{ nullptr }; //イベントの画像を管理

	//std::unique_ptr<EventBase> m_currentEvent{ nullptr }; //実行中のイベント
	std::vector<std::unique_ptr<EventBase>> m_eventQueue; //イベントのキュー
	size_t m_currentEventIndex{ 0 };
	std::set<int> m_triggeredEvents;

	Vector2d m_triggerPos{ 0.0f, 0.0f };
};

enum class EventType
{
	Talk,
	Battle,
	Tutorial,
	GetSkill,
	CutIn,
	Clear,
	News,
	End
};

class EventBase
{
public:

	EventBase(); //コンストラクタ
	virtual ~EventBase(); //デストラクタ

	virtual EventType GetType() const = 0;

	virtual void Init() = 0; //イベント開始時の処理
	virtual void Update(float deltaTime) = 0; //更新
	virtual void End() = 0; //終了

	virtual bool IsEnd() const = 0;

	virtual void Draw() = 0;

protected:
	void LoadTexts(const std::string& filePath); //テキストファイルの読み込み
	void DeleteTexts(); //テキストデータの解放
	std::vector<std::string> m_texts; //表示テキスト

	bool m_isStart{ true };
};

class TalkEvent : public EventBase
{
public:
	TalkEvent(Scene* scene, const std::string& filePath, EventManager* eventManager); //コンストラクタ
	TalkEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~TalkEvent() override; //デストラクタ

	EventType GetType() const override { return EventType::Talk; }

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override;

	enum class ActorPosition
	{
		None,
		Left,
		Right
	};

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };
	int m_currentLine{ 0 }; //表示中のテキストインデックス
	int m_skipTimer{ 90 }; //スキップの長押しタイマー
	bool m_isEnd{ false }; //イベント終了確認

	std::string m_talkerName{ "" };
	std::string m_talkText{ "" };
	bool m_isTextTimerActive{ false }; //テキスト表示タイマーが有効か
	float m_textTimer{ 0.0f }; //テキスト表示タイマー
	ActorPosition m_talkerPosition{ ActorPosition::None };
	int m_actorRTextureId{ -1 }; //右立ち絵のid
	int m_actorLTextureId{ -1 }; //左立ち絵のid
	int m_textBoxTextureId{ -1 }; // テキストボックスのid

	//立ち絵の簡易アニメーション
	bool m_talkStart{ false };
	int m_talkStep{ 0 };
	int m_actorLY{ 0 };
	int m_actorRY{ 0 };

	Vector2d m_boxPos{ 280.0f, 510.0f };
	Vector2d m_boxSize{ 720.0f, 160.0f };

	int m_fontSize{ 20 };
	int m_nameX{ 0 };
	int m_nameY{ static_cast<int>(m_boxPos.y) - 30 };
	int m_nameX2{ static_cast<int>(m_boxSize.x) + 230 };

	Color m_textColor{ 255, 255, 255, 255 };
	Color m_boxColor{ 0, 0, 0, 180 };
	Color m_nameColor{ 250, 190, 20, 255 };

	void ShowText(); //テキストを描画
	void NextText(); //次のテキストへ

	void Draw() override;
	
	//void PlayVoice();

}; 


class BattleEvent : public EventBase
{
public:
	BattleEvent(Scene* scene, const std::string& filePath, EventManager* eventManager);
	BattleEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~BattleEvent() override;

	EventType GetType() const override { return EventType::Battle; }

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override;

	void SetTrigger(const Vector2d& pos) { m_triggerPos = pos; }

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

    bool m_isEnd{ false };
	bool m_isSpawned{ false };
	bool m_isAreaSet{ false };

	int m_enemyType{ 0 };
	Vector2d m_enemyPos{ 0.0f, -88.0f };
	Vector2d m_triggerPos{ 0.0f, 0.0f };

	float m_areaXMin{ -64.0f };
	float m_areaXMax{ 1216.0f };

	bool m_isFollowingOtherActor{ false };

	std::vector<Actor*> m_actors;
	bool m_isPlayerInsideArea{ false };

	void EnemySpawn();
	void Draw() override;
};

class TutorialEvent : public EventBase
{
	public:
	TutorialEvent(Scene* scene, const std::string& filePath, EventManager* eventManager); //コンストラクタ
	TutorialEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~TutorialEvent() override;

	EventType GetType() const override { return EventType::Tutorial; }

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override;

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

	int m_currentPage{ 0 }; //表示中のテキストインデックス
	bool m_isEnd{ false }; //イベント終了確認

	std::string m_bodyText{ "" }; //説明文
	std::string m_headerText{ "" }; //見出し文
	int m_explanationImageId{ -1 }; //表示画像
	int m_backGroundTextureId{ -1 }; // 背景画像

	Vector2d m_imageSize{ 480.0f, 270.0f }; //16:9

	Vector2d m_boxSize{ 1000.0f, 524.0f };
	Vector2d m_boxPos{ (1280.0f - m_boxSize.x) * 0.5f, (720.0f - m_boxSize.y) * 0.5f };

	int m_bodyFontSize{ 20 };
	int m_headerFontSize{ 40 };

	Color m_textColor{ 255, 255, 255, 255 };
	Color m_boxColor{ 0, 0, 0, 180 };
	Color m_boxBorderColor{ 100, 80, 10, 180 };

	void ShowText(); //テキストを描画

	void Draw() override;
};

class GetSkillEvent : public EventBase
{
public:
	GetSkillEvent(Scene* scene, const std::string& filePath, EventManager* eventManager);
	GetSkillEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~GetSkillEvent() override; //デストラクタ

	enum class SkillType
	{
		Oct,
		Tiger,
		Frog,
		Orca
	};

	EventType GetType() const override { return EventType::GetSkill; }

	void Init() override; //イベント開始時の処理
	void Update(float deltaTime) override; //更新
	void End() override; //終了

	bool IsEnd() const override;

	void Draw() override {};

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

	SkillType m_skillType{ SkillType::Tiger };

	Vector2d m_initPos{ 0.0f, 0.0f };
	Vector2d m_targetPos{ 500.0f, 0.0f };
	float m_moveSpeed{ 500.0f }; // カメラの移動速度

	float m_viewTimer{ 2.0f };

	int m_phaze{ 1 };
	bool m_isCameraMoving{ false };
	bool m_isMoveEnd{ false };
	bool m_isEnd{ false };
};

class CutInEvent : public EventBase
{
public:
	CutInEvent(Scene* scene, const std::string& filePath, EventManager* eventManager);
	CutInEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~CutInEvent() override;

	EventType GetType() const override { return EventType::CutIn; }

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override;

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

	float m_timer{ 0.0f };
	float m_displayTime{ 180.0f }; //カットインの表示時間
	bool m_isEnd{ false };

	int m_graphSpeed{ 10 }; //画像の移動速度
	int m_nameSpeed{ 0 }; //テキストの移動速度

	std::string m_rBossName{ "" }; //ローマ字名
	std::string m_jBossName{ "" }; //日本語名

	int m_bandTextureId{ -1 };
	int m_bossTextureId{ -1 };
	int m_heroTextureId{ -1 };

	Vector2d m_bandPos{ 0.0f, 0.0f };
	Vector2d m_bandSize{ 1280.0f, 720.0f };	

	Vector2d m_bossPos{ 2300.0f, 0.0f };
	Vector2d m_bossSize{ 362.0f, 720.0f };

	Vector2d m_heroPos{ -1400.0f, 385.0f };
	Vector2d m_heroSize{ 378.0f, 335.0f };

	Vector2d m_rBossNamePos{ 1280.0f, 320.0f };

	Vector2d m_jBossNamePos{ 1430.0f, 380.0f };

	int m_rFontSize{ 96 };
	int m_jFontSize{ 60 };

	Color m_rBossNameColor{ 255, 255, 255, 255 };
	Color m_jBossNameColor{ 230, 7, 7, 255 };

	void Draw() override;
};

class ClearEvent : public EventBase
{
public:
	ClearEvent(Scene* scene, const std::string& filePath, EventManager* eventManager);
	ClearEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~ClearEvent() override;

	EventType GetType() const override { return EventType::Clear; }

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override;

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

	bool m_isEnd{ false };
	void Draw() override;
};

class EndEvent : public EventBase
{
public:
	EndEvent(Scene* scene, const std::string& filePath, EventManager* eventManager);
	EndEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager);
	~EndEvent() = default; //デストラクタ

	EventType GetType() const override { return EventType::End; };

	void Init() override;
	void Update(float deltaTime) override;
	void End() override;

	bool IsEnd() const override { return m_isEnd; }

private:
	Scene* m_scene{ nullptr };
	EventManager* m_eventManager{ nullptr };

	bool m_isEnd{ false };
	int m_eventId{ 101 };
	void Draw() override {};
};

class EventTrigger : public BlockActor
{
public:
	EventTrigger(Scene* scene, const Vector2d& pos, const Vector2d& size, int eventId, EventManager* eventManager);

	void Update(float deltaTime) override;
	void Draw() override {}

	BlockType GetBlockType() const override;

private:
	int m_eventId;
	Vector2d m_size;
	bool m_isTriggered;
	EventManager* m_eventManager;

protected:
	std::string GetTexturePath() const override { return ""; }

};

