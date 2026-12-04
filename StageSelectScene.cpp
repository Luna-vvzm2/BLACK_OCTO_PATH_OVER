#include "StageSelectScene.h"

#include "Game.h"
#include "PlayScene.h"
#include "TitleScene.h"
#include "SaveManager.h"
#include "Input.h"
#include "Renderer.h"
#include "Color.h"
#include "ScreenMenus.h"

#include <DxLib.h>
#include <memory>

StageSelectScene::StageSelectScene(Game* game, PlayScene* previousPlayScene)
    : Scene(game)
    , m_previousPlayScene(previousPlayScene) {}

bool StageSelectScene::Init()
{
    m_type = Type::StageSelect;
    m_isRunning = true;
    m_selectedIndex = 0;
    m_lockedMessageTimer = 0.0f;

    // セーブデータからクリア状況をロード
    SaveManager::Load(m_saveData);

    m_stageUnlocked[0] = true;
    m_stageUnlocked[1] = m_saveData.stageClear[0];
    m_stageUnlocked[2] = m_saveData.stageClear[1];

    for (int i = STAGE_COUNT - 1; i >= 0; --i)
    {
        if (m_stageUnlocked[i])
        {
            m_selectedIndex = i;
            break;
        }
    }

    return true;
}

void StageSelectScene::Update(float deltaTime)
{
    if (m_lockedMessageTimer > 0.0f)
    {
        m_lockedMessageTimer -= deltaTime;
        if (m_lockedMessageTimer < 0.0f)
            m_lockedMessageTimer = 0.0f;
    }

    const Input& input = m_game->GetInput();

    if (input.IsTrigger(Action::ESCAPE))
    {
        if (m_game->CanPopScene())
        {
            if (m_previousPlayScene)
                m_previousPlayScene->ReturnToPauseMenu();
            m_game->PopScene();
        }
        else
        {
            m_game->ChangeScene(std::make_unique<TitleScene>(m_game));
        }
        return;
    }

    if (input.IsTrigger(Action::UP))
    {
        MoveSelection(-1);
    }
    else if (input.IsTrigger(Action::DOWN))
    {
        MoveSelection(1);
    }

    if (input.IsTrigger(Action::ENTER))
    {
        ConfirmSelection();
    }
}

void StageSelectScene::Draw()
{
    Renderer* renderer = m_game->GetRenderer();
    const auto& font = m_game->GatDebugFont();
    const float width = static_cast<float>(m_game->GetWidth());
    const float height = static_cast<float>(m_game->GetHeight());

    DrawBox(0, 0, m_game->GetWidth(), m_game->GetHeight(), GetColor(210, 210, 208), TRUE);
    renderer->DrawTextL(
        Vector2d(width * 0.13f, height * 0.10f),
        "ステージ選択",
        Color(8, 8, 8),
        font,
        56,
        false
    );

    const char* baseNames[STAGE_COUNT] = {
        "ステージ1",
        "ステージ2",
        "ステージ3"
    };

    for (int i = 0; i < STAGE_COUNT; ++i)
    {
        const bool unlocked = IsStageUnlocked(i);
        const bool cleared = m_saveData.stageClear[i];
        const bool isSelected = (i == m_selectedIndex);

        const float optionX = width * 0.18f;
        const float optionY = height * (0.34f + i * 0.16f);

        // 文字の左側にガイドを表示
        std::string leftGuide;
        Color guideColor(80, 80, 80);

        if (!unlocked)
        {
            leftGuide = " [未開放] ";
            guideColor = isSelected ? Color(180, 30, 30) : Color(110, 110, 110);
        }

        if (!leftGuide.empty())
        {
            renderer->DrawTextL(
                Vector2d(optionX - 150.0f, optionY + 8.0f),
                leftGuide.c_str(),
                guideColor,
                font,
                28,
                false
            );
        }

        std::string label = baseNames[i];
        if (!unlocked)
        {
            label += "  未開放";
        }
        else if (cleared)
        {
            label += "  クリア済 / 開始";
        }
        else
        {
            label += "  開始";
        }

        MenuVisual::DrawOption(
            m_game,
            label.c_str(),
            optionX,
            optionY,
            46,
            isSelected,
            unlocked
        );
    }
}

bool StageSelectScene::IsStageUnlocked(int stageIndex) const
{
    if (stageIndex < 0 || stageIndex >= STAGE_COUNT)
        return false;

    return m_stageUnlocked[stageIndex];
}

void StageSelectScene::MoveSelection(int delta)
{
    m_selectedIndex = (m_selectedIndex + delta + STAGE_COUNT) % STAGE_COUNT;
}

void StageSelectScene::ConfirmSelection()
{
    if (!IsStageUnlocked(m_selectedIndex))
    {
        // 未開放ステージが選ばれた場合は短い案内を表示
        m_lockedMessageTimer = 1.5f;
        return;
    }

    //m_game->GetSoundManager().Play("select_game_start");

    // ポーズ中から開いた場合
    if (m_game->CanPopScene() && m_previousPlayScene)
    {
        m_previousPlayScene->ReturnToPauseMenu();
        m_previousPlayScene->RequestStageChange(m_selectedIndex, 0);
        m_game->PopScene();
        return;
    }

    // タイトル等から新規に PlayScene を開始する場合
    auto nextPlayScene = std::make_unique<PlayScene>(m_game);
    nextPlayScene->SetStartStage(m_selectedIndex, 0);
    m_game->ChangeScene(std::move(nextPlayScene));
}