#include <fstream>
#include <sstream>
#include <exception>
#include <algorithm>
#include "EventManager.h"
#include "EventTexture.h"
#include "Scene.h"
#include "Input.h"
#include "PlayScene.h"
#include "ClearScene.h"
#include "ResultScenes.h"
#include "PlayerEntity.h"
#include "Game.h"
#include "Camera.h"
#include "Actor.h"
#include "HPComponent.h"
#include "EnemySpawner.h"
#include "boss_01.h"

//CSVの分割用関数
inline std::vector<std::string> SplitCSV(const std::string& line)
{
	std::vector<std::string> tokens;
	std::stringstream ss(line);
	std::string token;
	while (std::getline(ss, token, ','))
	{
		tokens.push_back(token);
	}
	return tokens;
}

namespace
{
    class NewspaperEvent : public EventBase
    {
    public:
        NewspaperEvent(Scene* scene, const std::vector<std::string>& texts)
            : m_scene(scene) { m_texts = texts; }

        EventType GetType() const override { return EventType::News; }
        void Init() override
        {
            m_playScene = dynamic_cast<PlayScene*>(m_scene);
            m_isEnd = true;
            if (!m_playScene) return;
            for (const auto& text : m_texts)
            {
                const auto tokens = SplitCSV(text);
                if (tokens.size() < 2 || tokens[0] != "NEWS") continue;
                try
                {
                    m_playScene->ShowNews(std::stoi(tokens[1]));
                    m_isEnd = !m_playScene->IsNewsOpen();
                }
                catch (const std::exception&)
                {
                    std::cerr << "Invalid newspaper event ID.`n";
                }
                break;
            }
        }
        void Update(float) override
        {
            if (m_playScene && !m_playScene->IsNewsOpen()) m_isEnd = true;
        }
        void End() override
        {
            if (m_playScene) m_playScene->CloseNews();
        }
        bool IsEnd() const override { return m_isEnd; }
        void Draw() override {}
    private:
        Scene* m_scene = nullptr;
        PlayScene* m_playScene = nullptr;
        bool m_isEnd = false;
    };
}

EventManager::EventManager(Scene* scene, EventTexture* eventTexture)
	: m_scene(scene)
	, m_eventTexture(eventTexture)
{
}

EventManager::~EventManager() = default;

void EventManager::Init(std::unique_ptr<EventBase> event)
{
	
	if (!event) return;
	m_eventQueue.clear();
	m_eventQueue.push_back(std::move(event));
	m_currentEventIndex = 0;

	m_eventQueue[m_currentEventIndex]->Init();
}

void EventManager::Update(float deltaTime)
{
	if (m_currentEventIndex >= m_eventQueue.size()) return;
	m_eventQueue[m_currentEventIndex]->Update(deltaTime);

	if (m_eventQueue[m_currentEventIndex]->IsEnd())
	{
		m_eventQueue[m_currentEventIndex]->End();
		m_currentEventIndex++;

		if(m_currentEventIndex < m_eventQueue.size())
		{
			m_eventQueue[m_currentEventIndex]->Init();
		}
		else
		{
			m_eventQueue.clear();
			m_currentEventIndex = 0;
		}
	}
}

void EventManager::End()
{
	if (m_currentEventIndex < m_eventQueue.size())
	{
		m_eventQueue[m_currentEventIndex]->End();
	}

	m_eventQueue.clear();
	m_currentEventIndex = 0;
}

bool EventManager::IsRunning() const
{
	return m_currentEventIndex < m_eventQueue.size();
}

bool EventManager::IsBattleEvent() const
{
	if (m_currentEventIndex >= m_eventQueue.size()) return false;

	if (m_eventQueue[m_currentEventIndex]->GetType() == EventType::Battle)
	{
		auto battleEvent = static_cast<BattleEvent*>(m_eventQueue[m_currentEventIndex].get());
		return true;
	}

	return false;
}

bool EventManager::IsEventTriggered(int eventId) const
{
	return m_triggeredEvents.find(eventId) != m_triggeredEvents.end();
}

void EventManager::RegisterEvent(int eventId)
{
	m_triggeredEvents.insert(eventId);
}

void EventManager::LoadEventTimeLine(const std::string& filePath, const Vector2d& triggerPos)
{
	m_eventQueue.clear();
	m_currentEventIndex = 0;

	std::ifstream ifs(filePath);
	if (!ifs.is_open()) return;

	std::string text;
	std::string eventType = ""; 
	std::vector<std::string> eventTexts;

	//イベントタイプを読み取りキューに追加するラムダ関数
	auto pushEvent = [&]()
		{
			if (eventTexts.empty()) return;

			if (eventType == "TALK")
			{
				m_eventQueue.push_back(std::make_unique<TalkEvent>(m_scene, eventTexts, this));
			}
			else if (eventType == "BATTLE")
			{
				auto battleEvent = std::make_unique<BattleEvent>(m_scene, eventTexts, this);
				battleEvent->SetTrigger(triggerPos);
				m_eventQueue.push_back(std::move(battleEvent));
			}
			else if (eventType == "CUTIN")
			{
				m_eventQueue.push_back(std::make_unique<CutInEvent>(m_scene, eventTexts, this));
			}
			else if (eventType == "CLEAR")
			{
				m_eventQueue.push_back(std::make_unique<ClearEvent>(m_scene, eventTexts, this));
			}
			else if (eventType == "TUTORIAL")
			{
				m_eventQueue.push_back(std::make_unique<TutorialEvent>(m_scene, eventTexts, this));
			}
			else if (eventType == "GETSKILL")
			{
				m_eventQueue.push_back(std::make_unique<GetSkillEvent>(m_scene, eventTexts, this));
			}
            else if (eventType == "NEWS")
            {
                m_eventQueue.push_back(std::make_unique<NewspaperEvent>(m_scene, eventTexts));
            }
			else if (eventType == "END")
			{
				m_eventQueue.push_back(std::make_unique<EndEvent>(m_scene, eventTexts, this));
			}
			eventTexts.clear();
		};


	while (std::getline(ifs, text))
	{
		if (text.empty() || text.rfind("//", 0) == 0) continue;

		auto tokens = SplitCSV(text);
		if (tokens.empty()) continue;

		if (tokens[0] == "type" || tokens[0] == "enemyType") continue;

		const std::string& typeToken = tokens[0];
		if (typeToken == "TALK" || typeToken == "BATTLE" || typeToken == "CUTIN"
			|| typeToken == "CLEAR" || typeToken == "TUTORIAL" || typeToken == "GETSKILL"
			|| typeToken == "NEWS" || typeToken == "END")
		{
			pushEvent();
			eventType = typeToken;
		}

		eventTexts.push_back(text);
	}

	pushEvent();
	ifs.close();

	if(!m_eventQueue.empty())
	{
		m_eventQueue[0]->Init();
	}
}

Game* EventManager::GetGame() const
{
	if (!m_scene) return nullptr;
	return m_scene->GetGame();
}

void EventManager::Draw()
{
	if (m_currentEventIndex < m_eventQueue.size())
	{
		m_eventQueue[m_currentEventIndex]->Draw();
	}
}

EventTexture* EventManager::GetEventTexture() const
{
	return m_eventTexture;
}

EventBase::EventBase() = default;
EventBase::~EventBase() = default;

void EventBase::LoadTexts(const std::string& filePath)
{
	DeleteTexts();

	std::ifstream ifs(filePath);

	if (!ifs.is_open())
	{
		std::cerr << "テキストファイルを読み込めませんでした\n";
		return;
	}

	std::string line;

	while (std::getline(ifs, line))
	{
		if (line.empty() || line.rfind("//", 0) == 0) continue; //空の行とコメント行を無視
		m_texts.push_back(line);
	}
	ifs.close();
}

void EventBase::DeleteTexts()
{
	m_texts.clear();
	m_texts.shrink_to_fit();
}


TalkEvent::TalkEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

TalkEvent::TalkEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

TalkEvent::~TalkEvent() = default;

void TalkEvent::Init()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Paused);
	}

	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();

		if (texManager)
		{
			for (const std::string& text : m_texts)
			{
				auto tokens = SplitCSV(text);
				if(tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
				{
					texManager->LoadTexture(tokens[3]);
				}
			}
			std::string textBoxPath = "assets\\images\\uies\\textbox_Conversation.png";
			m_textBoxTextureId = texManager->LoadTexture(textBoxPath);
		}

		m_currentLine = 0;
		m_isEnd = false;
		ShowText();
	}

	m_actorLY = static_cast<int>(m_boxPos.y + m_boxSize.y) - 460;
	m_actorRY = static_cast<int>(m_boxPos.y + m_boxSize.y) - 460;
}

void TalkEvent::Update(float deltaTime)
{
	auto* playScene = dynamic_cast<PlayScene*>(m_scene);
	m_isStart = playScene->GetPlayer()->OnGround();

	if (m_isStart)
	{
		if (m_talkStart)
		{
			if (m_talkerPosition == ActorPosition::Left)
			{
				const int targetMinY = static_cast<int>(m_boxPos.y + m_boxSize.y) - 480;
				const int speed = 1;

				if (m_talkStep == 0)
				{
					m_talkStep = 1;
				}

				if (m_talkStep == 1)
				{
					m_actorLY -= speed;

					if (m_actorLY <= targetMinY)
					{
						m_actorLY = targetMinY;
						m_talkStep = 2;
					}
				}

				else if (m_talkStep == 2)
				{
					m_actorLY += speed;

					if (m_actorLY >= targetMinY + 20)
					{
						m_talkStart = false;
						m_talkStep = 0;
					}
				}
			}

			if (m_talkerPosition == ActorPosition::Right)
			{
				const int targetMinY = static_cast<int>(m_boxPos.y + m_boxSize.y) - 480;
				const int speed = 1;

				if (m_talkStep == 0)
				{
					m_talkStep = 1;
				}

				if (m_talkStep == 1)
				{
					m_actorRY -= speed;

					if (m_actorRY <= targetMinY)
					{
						m_actorRY = targetMinY;
						m_talkStep = 2;
					}
				}

				else if (m_talkStep == 2)
				{
					m_actorRY += speed;

					if (m_actorRY >= targetMinY + 20)
					{
						m_talkStart = false;
						m_talkStep = 0;
					}
				}
			}
		}

		const Input& input = m_scene->GetGame()->GetInput();
		if (input.IsTrigger(Action::ENTER))
		{
			NextText();
		}
		if (m_isTextTimerActive)
		{
			m_textTimer -= deltaTime;
			if (m_textTimer <= 0.0f)
			{
				m_isTextTimerActive = false;
				NextText();
			}
		}

		if (input.IsDown(Action::ESCAPE)) //スキップ処理
		{
			if (input.GetPressFrame(Action::ESCAPE) >= m_skipTimer)
			{
				m_isEnd = true;
			}
		}
	}
}

void TalkEvent::End()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Active);
	}
	 
	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();
		if (texManager)
		{
			texManager->Clear();
		}
	}
	DeleteTexts();
}

bool TalkEvent::IsEnd() const
{
	return m_isEnd;
}

void TalkEvent::ShowText()
{
	if (m_currentLine < 0 || m_currentLine >= static_cast<int>(m_texts.size())) return;

	const std::string& text = m_texts[m_currentLine];
	auto tokens = SplitCSV(text);

	if(tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
	{
		m_talkerName = tokens[1];
	}

	if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
	{
		m_textTimer = std::stof(tokens[2]);
		m_isTextTimerActive = true;
	}

	if (tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
	{
		if(tokens[3] == "R") m_talkerPosition = ActorPosition::Right;
		else if (tokens[3] == "L") m_talkerPosition = ActorPosition::Left;
	}

	if(tokens.size() > 4 && !tokens[4].empty() && tokens[4] != "None")
	{
		if (m_eventManager && m_eventManager->GetEventTexture())
		{
			m_actorLTextureId = m_eventManager->GetEventTexture()->LoadTexture(tokens[4]);
		}
	}

	if (tokens.size() > 5 && !tokens[5].empty() && tokens[5] != "None")
	{
		if (m_eventManager && m_eventManager->GetEventTexture())
		{
			m_actorRTextureId = m_eventManager->GetEventTexture()->LoadTexture(tokens[5]);
		}
	}

	if(tokens.size() > 6 && !tokens[6].empty() && tokens[6] != "None")
	{
		m_talkText = tokens[6];
	}

	//改行処理
	std::string target = "<br>";
	size_t pos = m_talkText.find(target);
	while (pos != std::string::npos)
	{
		m_talkText.replace(pos, target.length(), "\n");
		pos = m_talkText.find(target, pos + 1);
	}

	m_talkStart = true;
}

void TalkEvent::NextText()
{
	m_currentLine++;
	if (m_currentLine >= static_cast<int>(m_texts.size()))
	{
		m_isEnd = true;
	}
	else
	{
		ShowText();
	}
}

void TalkEvent::Draw()
{
	if (m_isStart)
	{
		//立ち絵の描画
		if (m_actorLTextureId != -1 || m_actorRTextureId != -1)
		{
			{
				if (m_talkerPosition == ActorPosition::Right)
				{
					SetDrawBright(100, 100, 100);
				}
				int actorX = static_cast<int>(m_boxPos.x) - 220;

				DrawGraph(actorX, m_actorLY + 50,  m_actorLTextureId, TRUE);
				SetDrawBright(255, 255, 255);
			}

			{
				if (m_talkerPosition == ActorPosition::Left)
				{
					SetDrawBright(100, 100, 100);
				}
				int actorX = static_cast<int>(m_boxPos.x + m_boxSize.x) - 200;

				DrawGraph(actorX, m_actorRY + 50, m_actorRTextureId, TRUE);
			}

		}
		SetDrawBright(255, 255, 255);

		//テキストボックス描画
		if (m_textBoxTextureId != -1)
		{
			SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
			DrawGraph(static_cast<int>(m_boxPos.x), static_cast<int>(m_boxPos.y), m_textBoxTextureId, TRUE);
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
		}

		int textX = static_cast<int>(m_boxPos.x) + 30;
		int textY = static_cast<int>(m_boxPos.y) + 30;
		//ChangeFont("HGP 明朝 E");
		SetFontSize(m_fontSize);
		DrawString(textX, textY, m_talkText.c_str(), m_textColor.ToDxColor());

		if (m_talkerName.empty()) return;

		if (m_talkerPosition == ActorPosition::Right)
		{
			m_nameX = static_cast<int>(m_boxPos.x);
		}
		else
		{
			m_nameX = m_nameX2;
		}

		DrawString(m_nameX, m_nameY, m_talkerName.c_str(), m_nameColor.ToDxColor());
	}
}

TutorialEvent::TutorialEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

TutorialEvent::TutorialEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

TutorialEvent::~TutorialEvent() = default;

void TutorialEvent::Init()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Paused);
	}

	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();

		if (texManager)
		{
			for (const std::string& text : m_texts)
			{
				auto tokens = SplitCSV(text);
				if (tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
				{
					texManager->LoadTexture(tokens[3]);
				}
			}
		}

		std::string backGroundPath = ("assets\\images\\uies\\textbox_tutorial.png");
		m_backGroundTextureId = texManager->LoadTexture(backGroundPath);

		m_currentPage = 0;
		m_isEnd = false;
		ShowText();
	}
}

void TutorialEvent::Update(float deltaTime)
{
	auto* playScene = dynamic_cast<PlayScene*>(m_scene);
	m_isStart = playScene->GetPlayer()->OnGround();

	if (m_isStart)
	{
		const Input& input = m_scene->GetGame()->GetInput();
		if (input.IsTrigger(Action::ENTER))
		{
			m_currentPage++;
			if (m_currentPage >= static_cast<int>(m_texts.size()))
			{
				m_isEnd = true;
			}
			else
			{
				ShowText();
			}
		}
		else if (input.IsMenuTrigger(Action::RIGHT))
		{
			if (m_currentPage < static_cast<int>(m_texts.size() - 1))
			{
				m_currentPage++;
				ShowText();
			}
		}
		else if (input.IsMenuTrigger(Action::LEFT))
		{
			if (m_currentPage > 0)
			{
				m_currentPage--;
				ShowText();
			}
		}
	}
}

void TutorialEvent::End()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Active);
	}

	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();
		if (texManager)
		{
			texManager->Clear();
		}
	}
	DeleteTexts();
}

bool TutorialEvent::IsEnd() const
{
	return m_isEnd;
}

void TutorialEvent::ShowText()
{
	if (m_currentPage < 0 || m_currentPage >= static_cast<int>(m_texts.size())) return;

	const std::string& text = m_texts[m_currentPage];
	auto tokens = SplitCSV(text);

	if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
	{
		m_headerText = tokens[1];
	}

	if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
	{
		m_bodyText = tokens[2];
	}

	if (tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
	{
		if (m_eventManager && m_eventManager->GetEventTexture())
		{
			m_explanationImageId = m_eventManager->GetEventTexture()->LoadTexture(tokens[3]);
		}
	}

	//改行処理
	std::string target = "<br>";
	size_t pos = m_bodyText.find(target);
	while (pos != std::string::npos)
	{
		m_bodyText.replace(pos, target.length(), "\n");
		pos = m_bodyText.find(target, pos + 1);
	}
}

void TutorialEvent::Draw()
{
	if (m_isStart)
	{
		//ボックス描画
		if (m_backGroundTextureId != -1)
		{
			DrawExtendGraph(static_cast<int>(m_boxPos.x), static_cast<int>(m_boxPos.y), static_cast<int>(m_boxPos.x + m_boxSize.x), static_cast<int>(m_boxPos.y + m_boxSize.y), m_backGroundTextureId, TRUE);
		}

		//ボックスの枠線描画
		DrawBox(static_cast<int>(m_boxPos.x), static_cast<int>(m_boxPos.y), static_cast<int>(m_boxPos.x + m_boxSize.x), static_cast<int>(m_boxPos.y + m_boxSize.y), m_boxBorderColor.ToDxColor(), FALSE, 5);


		//立ち絵の描画
		static int imgPosX = static_cast<int>((1280.0f - m_imageSize.x) * 0.5f);
		static int imgPosY = static_cast<int>(m_boxPos.y + 100.0f);

		if (m_explanationImageId != -1)
		{
			DrawExtendGraph(imgPosX, imgPosY, static_cast<int>(imgPosX + m_imageSize.x), static_cast<int>(imgPosY + m_imageSize.y), m_explanationImageId, TRUE);
		}

		int textSizeX = 0;
		int textSizeY = 0;
		int lineCount = 0;

		//見出しの描画
		//ChangeFont("HGP 明朝 E");
		SetFontSize(m_headerFontSize);
		GetDrawStringSize(&textSizeX, &textSizeY, &lineCount, m_headerText.c_str(), static_cast<int>(m_headerText.length()));

		static int headerTextX = static_cast<int>((1280.0f - textSizeX) * 0.5f);
		static int headerTextY = static_cast<int>((m_boxPos.y + 30.0f));
		DrawString(headerTextX, headerTextY, m_headerText.c_str(), m_textColor.ToDxColor());

		//説明文の描画
		SetFontSize(m_bodyFontSize);
		static int bodyTextX = imgPosX;
		static int bodyTextY = static_cast<int>(imgPosY + m_imageSize.y + 30.0f);
		DrawString(bodyTextX, bodyTextY, m_bodyText.c_str(), m_textColor.ToDxColor());

		//現在ページを表す円の描画
		int n = static_cast<int>(m_texts.size());
		int width = (n * 10) + ((n - 1) * 50);
		int startX = static_cast<int>((1280.0f - width) * 0.5f);
		int circleY = static_cast<int>(m_boxPos.y + m_boxSize.y + 30);
		for (int i = 0; i < n; ++i)
		{
			int circleX = startX + i * 60;

			SetDrawBlendMode(DX_BLENDMODE_ALPHA, m_boxColor.a);
			DrawCircle(circleX, circleY, 10, m_boxColor.ToDxColor());
			SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
			if (i == m_currentPage)
			{
				DrawCircle(circleX, circleY, 6, m_textColor.ToDxColor());
			}
		}
	}
}

BattleEvent::BattleEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

BattleEvent::BattleEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

BattleEvent::~BattleEvent() = default;

void BattleEvent::Init()
{
	m_areaXMin = -64.0f;
	m_areaXMax = 1016.0f;
	
	for (auto actor : m_scene->GetActors())
	{
		if (actor->GetType() == ActorType::Player)
		{
			Vector2d playerPos = actor->GetComponent<TransformComponent>()->GetPosition();
		}
	}
	if (m_eventManager)
	{
		Vector2d triggerPos = m_eventManager->GetTriggerPosition();

		m_areaXMin += triggerPos.x;
		m_areaXMax += m_areaXMin;

		m_isAreaSet = true;
	}
	m_isPlayerInsideArea = false;
	m_isSpawned = false;
	m_isEnd = false;
	m_isFollowingOtherActor = false;
}

void BattleEvent::Update(float deltaTime)
{
	if (!m_isSpawned)
	{
		Vector2d triggerPos = m_eventManager->GetTriggerPosition();

		for (const std::string& text : m_texts)
		{
			auto tokens = SplitCSV(text);
			if (tokens.empty()) continue;

			if (tokens[0] == "BATTLE")
			{
				if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
				{
					m_areaXMin = triggerPos.x + std::stof(tokens[1]);
				}

				if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
				{
					m_areaXMax = triggerPos.x + std::stof(tokens[2]);
				}
				m_isAreaSet = true;
				continue;
			}

			if (!tokens[0].empty() && tokens[0] != "None")
			{
				m_enemyType = std::stoi(tokens[0]);

				if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
				{
					m_enemyPos.x = std::stof(tokens[1]);
				}

				if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
				{
					m_enemyPos.y = -std::stof(tokens[2]);
				}

				EnemySpawn(); 
			}
		}
		m_isSpawned = true;
		std::cerr << "生成された敵の数: " << m_actors.size() << "\n";
		return;
	}
	
	const auto& sceneActors = m_scene->GetActors();

	auto newEnd = std::remove_if(m_actors.begin(), m_actors.end(), [&](Actor* enemy)
		{
			if (enemy == nullptr) return true;
			auto it = std::find(sceneActors.begin(), sceneActors.end(), enemy);
			if (it == sceneActors.end() || enemy->GetState() == Actor::State::Dead)
			{
				return true;
			}
			else
			{
				Boss_01* sujou = dynamic_cast<Boss_01*>(enemy); // 洲条戦はActorStateがDeadにならないため
				if (sujou->IsBattleFinished())
				{
					return true;
				}
			}
			return false;
		});
	
	m_actors.erase(newEnd, m_actors.end());

	if (m_actors.empty())
	{
		std::cerr << "敵が全滅したためイベントを終了します\n";
		m_isEnd = true; 
		return;
	}

	if (m_isAreaSet)
	{
		auto* playScene = dynamic_cast<PlayScene*>(m_scene);
		if (playScene)
		{
			// カメラ処理
			Camera& camera = playScene->GetCamera();
			float areaCenterX = m_areaXMin + (m_areaXMax - m_areaXMin) * 0.5f;
			float halfRange = 540.0f;

			float maxOutwardShift = 0.0f;
			float otherCamPosX = areaCenterX;
			bool hasOtherActorOut = false;

			for (auto* enemy : m_actors)
			{
				if (!enemy || enemy->GetState() == Actor::State::Dead) continue;

				auto transform = enemy->GetComponent<TransformComponent>();
				if (!transform) continue;

				float ex = transform->GetPosition().x;
				if (ex < areaCenterX - halfRange)
				{
					float outDist = (areaCenterX - halfRange) - ex;
					if (!hasOtherActorOut || outDist > maxOutwardShift)
					{
						maxOutwardShift = outDist;
						otherCamPosX = ex + halfRange;
						hasOtherActorOut = true;
					}
				}
				else if (ex > areaCenterX + halfRange)
				{
					float outDist = ex - (areaCenterX + halfRange);
					if (!hasOtherActorOut || outDist > maxOutwardShift)
					{
						maxOutwardShift = outDist;
						otherCamPosX = ex - halfRange;
						hasOtherActorOut = true;
					}
				}
			}

			m_isFollowingOtherActor = hasOtherActorOut;

			bool isPlayerOut = false;
			float playerCamPosX = areaCenterX;

			for (auto* actor : playScene->GetActors())
			{
				if (!actor || actor->GetType() != ActorType::Player) continue;

				if (actor->GetState() == Actor::State::Dead)
				{
					m_isPlayerInsideArea = false;
					continue;
				}

				auto transform = actor->GetComponent<TransformComponent>();
				if (!transform) continue;

				Vector2d pos = transform->GetPosition();

				if (pos.x < areaCenterX - halfRange)
				{
					playerCamPosX = pos.x + halfRange;
					isPlayerOut = true;
				}
				else if (pos.x > areaCenterX + halfRange)
				{
					playerCamPosX = pos.x - halfRange;
					isPlayerOut = true;
				}

				if (!m_isPlayerInsideArea)
				{
					if (pos.x >= m_areaXMin && pos.x <= m_areaXMax)
					{
						m_isPlayerInsideArea = true;
					}
				}
				else
				{
					if (pos.x < m_areaXMin) pos.x = m_areaXMin;
					if (pos.x > m_areaXMax) pos.x = m_areaXMax;
					transform->SetPosition(pos);
				}
			}

			float camPosX = areaCenterX;
			if (m_isFollowingOtherActor && hasOtherActorOut)
			{
				camPosX = otherCamPosX;
			}
			else if (isPlayerOut)
			{
				camPosX = playerCamPosX;
			}

			camera.SetCenter({ camPosX, camera.GetCenter().y });

			// イベント内の敵を閉じ込める処理
			auto clampInside = [this](Actor* actor)
				{
					if (!actor || actor->GetState() == Actor::State::Dead) return;

					auto transform = actor->GetComponent<TransformComponent>();
					if (!transform) return;

					Vector2d pos = transform->GetPosition();

					if (pos.x < m_areaXMin) pos.x = m_areaXMin;
					if (pos.x > m_areaXMax) pos.x = m_areaXMax;

					transform->SetPosition(pos);
				};

			for (auto enemy : m_actors)
			{
				clampInside(enemy);
			}

			// エリア外部の敵を侵入させない処理
			float areaCenter = (m_areaXMin + m_areaXMax) * 0.5f;

			for (auto actor : playScene->GetActors())
			{
				if (actor->GetType() == ActorType::Enemy && actor->GetState() != Actor::State::Dead)
				{
					if (std::find(m_actors.begin(), m_actors.end(), actor) != m_actors.end())
					{
						continue;
					}

					auto transform = actor->GetComponent<TransformComponent>();
					if (!transform) continue;

					Vector2d pos = transform->GetPosition();

					if (pos.x >= m_areaXMin && pos.x <= m_areaXMax)
					{
						if (pos.x < areaCenter)
						{
							pos.x = m_areaXMin - 1.0f;
						}
						else
						{
							pos.x = m_areaXMax + 1.0f;
						}

						transform->SetPosition(pos);
					}
				}
			}
		}
	}
}


void BattleEvent::End()
{
	DeleteTexts();
}

bool BattleEvent::IsEnd() const
{
	return m_isEnd;
}

void BattleEvent::EnemySpawn()
{
	Vector2d triggerPos{ 0.0f, 0.0f };
	if (m_eventManager)
	{
		triggerPos = m_eventManager->GetTriggerPosition();
	}
	Vector2d spawnPos = m_enemyPos + triggerPos;
	
	auto* playScene = dynamic_cast<PlayScene*>(m_scene);
	if (!playScene)
	{
		std::cerr << "PlayScene 以外のシーンで EnemySpawn が実行されました。\n";
		return;
	}
	Actor* spawnedEnemy = nullptr;

	switch (m_enemyType)
	{
	case 1:
		break;
		
	case 6:
		spawnedEnemy = EnemySpawner::SpawnEnemy<Boss_01>(playScene, spawnPos);
		break;

	default:
		std::cerr << "無効な値のため敵を生成できません。\n";
		break;
	}

	if (spawnedEnemy)
	{
		m_actors.push_back(spawnedEnemy);
	}


}

void BattleEvent::Draw()
{
	return;
}


CutInEvent::CutInEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

CutInEvent::CutInEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

CutInEvent::~CutInEvent() = default;

void CutInEvent::Init()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Paused);
	}

	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();

		if (texManager)
		{
			for (const std::string& text : m_texts)
			{
				auto tokens = SplitCSV(text);

				if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
				{
					m_rBossName = tokens[1];
				}

				if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
				{
					m_jBossName = tokens[2];
				}

				if (tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
				{
					m_displayTime = std::stof(tokens[3]);
				}

				if (tokens.size() > 4 && !tokens[4].empty() && tokens[4] != "None")
				{
					m_bossTextureId = texManager->LoadTexture(tokens[4]);
				}

				if (tokens.size() > 5 && !tokens[5].empty() && tokens[5] != "None")
				{
					m_heroTextureId = texManager->LoadTexture(tokens[5]);
				}

				if (tokens.size() > 6 && !tokens[6].empty() && tokens[6] != "None")
				{
					m_bandTextureId = texManager->LoadTexture(tokens[6]);
				}
			}
		}

		m_isEnd = false;
	}
}

void CutInEvent::Update(float deltaTime)
{
	auto* playScene = dynamic_cast<PlayScene*>(m_scene);
	m_isStart = playScene->GetPlayer()->OnGround();

	if (m_isStart)
	{

		if (m_timer <= m_displayTime)
		{
			if ((m_timer < m_displayTime * 0.1f))
			{
				m_graphSpeed = 100;
			}
			else if ((m_timer >= m_displayTime * 0.1f) && (m_timer <= m_displayTime * 0.75f))
			{
				m_graphSpeed = 1;
				if (m_rBossNamePos.x > 200)
				{
					m_nameSpeed = 100;
				}
				else
				{
					m_nameSpeed = 1;
				}
			}
			else if (m_timer > m_displayTime * 0.7f)
			{
				m_graphSpeed = 100;
				m_nameSpeed = 100;
			}


			m_bossPos.x -= m_graphSpeed;
			m_heroPos.x += m_graphSpeed;

			m_rBossNamePos.x -= m_nameSpeed;
			m_jBossNamePos.x -= m_nameSpeed;

			m_timer++;
		}
		else
		{
			m_isEnd = true;
			return;
		}
	}
}

void CutInEvent::End()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Active);
	}

	if (m_eventManager)
	{
		EventTexture* texManager = m_eventManager->GetEventTexture();
		if (texManager)
		{
			texManager->Clear();
		}
	}
	DeleteTexts();
}

bool CutInEvent::IsEnd() const
{
	return m_isEnd;
}


void CutInEvent::Draw()
{
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	if((m_bossTextureId != -1) && (m_heroTextureId != -1))
	{
		DrawExtendGraph(static_cast<int>(m_bandPos.x), static_cast<int>(m_bandPos.y), static_cast<int>(m_bandPos.x + m_bandSize.x), static_cast<int>(m_bandPos.y + m_bandSize.y), m_bandTextureId, TRUE);
		DrawExtendGraph(static_cast<int>(m_bossPos.x), static_cast<int>(m_bossPos.y), static_cast<int>(m_bossPos.x + m_bossSize.x), static_cast<int>(m_bossPos.y + m_bossSize.y), m_bossTextureId, TRUE);
		DrawExtendGraph(static_cast<int>(m_heroPos.x), static_cast<int>(m_heroPos.y), static_cast<int>(m_heroPos.x + m_heroSize.x), static_cast<int>(m_heroPos.y + m_heroSize.y), m_heroTextureId, TRUE);
	}

	//ChangeFont("Nexus Sans");
	SetFontSize(m_rFontSize);
	DrawString(static_cast<int>(m_rBossNamePos.x), static_cast<int>(m_rBossNamePos.y), m_rBossName.c_str(), m_rBossNameColor.ToDxColor());

	//ChangeFont("HGP 明朝 E");
	SetFontSize(m_jFontSize);
	DrawString(static_cast<int>(m_jBossNamePos.x), static_cast<int>(m_jBossNamePos.y), m_jBossName.c_str(), m_jBossNameColor.ToDxColor());
}

GetSkillEvent::GetSkillEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

GetSkillEvent::GetSkillEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

GetSkillEvent::~GetSkillEvent() = default;

void GetSkillEvent::Init()
{
	if (m_eventManager)
	{

		for (auto actor : m_scene->GetActors())
		{
			actor->SetState(Actor::State::Paused);
		}

		for (const std::string& text : m_texts)
		{
			auto tokens = SplitCSV(text);

			if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
			{
				m_phaze = std::stoi(tokens[1]);
			}

			if (tokens.size() > 2 && !tokens[2].empty() && tokens[2] != "None")
			{
				m_viewTimer = std::stof(tokens[2]);
			}

			if (tokens.size() > 3 && !tokens[3].empty() && tokens[3] != "None")
			{
				m_skillType = static_cast<SkillType>(std::stoi(tokens[3]));
			}

			if (tokens.size() > 4 && !tokens[4].empty() && tokens[4] != "None")
			{
				m_targetPos.x = std::stof(tokens[4]);
			}

			if (tokens.size() > 5 && !tokens[5].empty() && tokens[5] != "None")
			{
				m_targetPos.y = std::stof(tokens[5]);
			}
		}

		auto* playScene = dynamic_cast<PlayScene*>(m_scene);

		if (playScene)
		{
			Camera& camera = playScene->GetCamera();

			if (m_phaze == 1)
			{
				m_targetPos += camera.GetCenter();
				m_isCameraMoving = true;
			}
			else if (m_phaze == 2)
			{
				m_targetPos = camera.GetCenter() - m_targetPos;
				m_isCameraMoving = false;
			}
		}

		m_isMoveEnd = false;
		m_isEnd = false;
	}

}

void GetSkillEvent::Update(float deltaTime)
{
	auto* playScene = dynamic_cast<PlayScene*>(m_scene);
	m_isStart = playScene->GetPlayer()->OnGround();

	if (m_isStart)
	{
		if (!m_isMoveEnd)
		{
			Camera& camera = playScene->GetCamera();
			Vector2d camPos = camera.GetCenter();

			if (camPos != m_targetPos && m_isCameraMoving)
			{
				Vector2d direction = m_targetPos - camPos;
				float distance = direction.length();

				Vector2d moveVector = direction.normalize() * m_moveSpeed * deltaTime;// 正規化し移動速度をかける
				if (moveVector.length() >= distance)
				{
					if (m_viewTimer >= 0.0f)
					{
						m_viewTimer -= deltaTime;
					}
					else
					{
						m_isCameraMoving = false;
						m_isEnd = true;
					}
				}
				else
				{
					camera.SetCenter(camPos + moveVector);
				}
			}
			else
			{
				if (m_viewTimer >= 0.0f)
				{
					m_viewTimer -= deltaTime;
				}
				else 
				{
					if (!m_isCameraMoving)
					{
						Vector2d direction = m_targetPos - camPos;
						float distance = direction.length();

						Vector2d moveVector = direction.normalize() * m_moveSpeed * deltaTime;// 正規化し移動速度をかける
						if (moveVector.length() >= distance)
						{
							m_isMoveEnd = true;
						}
						else
						{
							camera.SetCenter(camPos + moveVector);
						}
					}
				}
			}
		}
		else
		{
			// 入手処理
			PlayerEntity* player = playScene->GetPlayer();
			bool skillType = player->GetCanJutsu(static_cast<int>(m_skillType));
			if (!skillType)
			{
				player->SetOwnJutsu(static_cast<int>(m_skillType), true); // スキルの獲得
				player->AddShadowGaugeMax(); // 影ゲージの増加
			}

			m_isEnd = true;
		}
	}
}

void GetSkillEvent::End()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Active);
	}

	DeleteTexts();
}

bool GetSkillEvent::IsEnd() const
{
	return m_isEnd;
}

ClearEvent::ClearEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

ClearEvent::ClearEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

ClearEvent::~ClearEvent() = default;

void ClearEvent::Init()
{
	if (m_eventManager)
	{
		Game* game = m_eventManager->GetGame();
		PlayScene* playScene = dynamic_cast<PlayScene*>(m_scene);
		if (game && playScene)
		{
			float time = playScene->GetPlayTime();

			game->PushScene(std::make_unique<ClearResultScene>(game, time));
			m_isEnd = true;
		}
	}


}

void ClearEvent::Update(float deltaTime)
{
	
}

void ClearEvent::End()
{
	DeleteTexts();
}

bool ClearEvent::IsEnd() const
{
	return m_isEnd;
}

void ClearEvent::Draw()
{

}

EndEvent::EndEvent(Scene* scene, const std::string& filePath, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	LoadTexts(filePath);
}

EndEvent::EndEvent(Scene* scene, const std::vector<std::string>& texts, EventManager* eventManager)
	: m_scene(scene)
	, m_eventManager(eventManager)
{
	m_texts = texts;
}

void EndEvent::Init()
{
	if (m_eventManager)
	{

		for (auto actor : m_scene->GetActors())
		{
			actor->SetState(Actor::State::Paused);
		}

		for (const std::string& text : m_texts)
		{
			auto tokens = SplitCSV(text);

			if (tokens.size() > 1 && !tokens[1].empty() && tokens[1] != "None")
			{
				m_eventId = std::stoi(tokens[1]);
			}
		}
		m_isEnd = false;
	}
}

void EndEvent::Update(float deltaTime)
{
	if (m_eventManager)
	{
		m_isEnd = true;
	}
}

void EndEvent::End()
{
	for (auto actor : m_scene->GetActors())
	{
		actor->SetState(Actor::State::Active);
	}

	{
		PlayScene* playScene = dynamic_cast<PlayScene*>(m_scene);
		if (playScene == nullptr) return;

		playScene->SaveEvent(m_eventId);
	}

	DeleteTexts();
}

EventTrigger::EventTrigger(Scene* scene, const Vector2d& pos, const Vector2d& size, int eventId, EventManager* eventManager)
	:BlockActor(scene)
	,m_eventId(eventId)
	,m_size(size)
	,m_isTriggered(false)
	,m_eventManager(eventManager)
{
	AddComponent<TransformComponent>();
	GetComponent<TransformComponent>()->SetPosition(pos);
}

void EventTrigger::Update(float deltaTime)
{
	if (m_isTriggered) return;

	PlayScene* playScene = dynamic_cast<PlayScene*>(m_scene);
	if (playScene == nullptr) return;

	PlayerEntity* player = playScene->GetPlayer();
	for (auto actor : m_scene->GetActors())
	if (player == nullptr) return;
	

	Vector2d playerPos = player->GetComponent<TransformComponent>()->GetPosition();
	Vector2d myPos = GetComponent<TransformComponent>()->GetPosition();

	if (playerPos.x >= myPos.x && playerPos.x <= myPos.x + m_size.x && playerPos.y >= myPos.y && playerPos.y <= myPos.y + m_size.y)
	{
		m_isTriggered = true;

		if (m_eventManager)
		{
			if (m_eventId < playScene->GetNextEventId())
			{
				SetState(Actor::State::Dead);
				return;
			}

			if (m_eventManager->IsRunning())
			{
				m_isTriggered = false; 
				return;
			}

			m_eventManager->RegisterEvent(m_eventId); //重複を避ける

			//地面をイベント開始地点とする処理
			float groundY = playerPos.y;  
			float minDistance = 99999.0f; 

			for (auto actor : m_scene->GetActors())
			{
				if (actor->GetType() == ActorType::Block && actor != this)
				{
					if (dynamic_cast<EventTrigger*>(actor) != nullptr)//イベントトリガーのBlockを見ない
					{
						continue;
					}

					auto transform = actor->GetComponent<TransformComponent>();
					if (transform)
					{
						Vector2d blockPos = transform->GetPosition();

						if (playerPos.x >= blockPos.x && playerPos.x <= blockPos.x + 64.0f)
						{
							if (blockPos.y >= playerPos.y)
							{
								float distance = blockPos.y - playerPos.y;
								if (distance < minDistance)
								{
									minDistance = distance;
									groundY = blockPos.y;
								}
							}
						}
					}
				}
			}
			Vector2d adjustedPos = { myPos.x, groundY - 100.0f};
			m_eventManager->SetTriggerPosition(adjustedPos);

			std::string filePath = "assets/events/event_" + std::to_string(m_eventId) + ".csv";
			//playScene->SaveEvent(m_eventId);
			m_eventManager->LoadEventTimeLine(filePath, adjustedPos);
		}

		SetState(Actor::State::Dead);
	}
}

BlockType EventTrigger::GetBlockType() const
{
	return BlockType::Solid;
}