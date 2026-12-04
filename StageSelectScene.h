#pragma once

#include "Scene.h"
#include "SaveData.h"

#include "Scene.h"

class PlayScene;

class StageSelectScene : public Scene
{
public:
    static constexpr int STAGE_COUNT = 3;

    explicit StageSelectScene(Game* game, PlayScene* previousPlayScene = nullptr);

    bool Init() override;
    void Update(float deltaTime) override;
    void Draw() override;

private:
    bool IsStageUnlocked(int stageIndex) const;
    void MoveSelection(int delta);
    void ConfirmSelection();

    PlayScene* m_previousPlayScene = nullptr;
    SaveData m_saveData{};
    std::array<bool, STAGE_COUNT> m_stageUnlocked{ true, false, false };
    int m_selectedIndex = 0;
    float m_lockedMessageTimer = 0.0f;
};
