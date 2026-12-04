#pragma once
#include "EntityActor.h"
#include "BlockActor.h"
#include "SpriteComponent.h"
#include "TransformComponent.h"
#include <functional>
#include"SoundComponent.h"

struct AttackHitbox
{
    Vector2d offset;
    float width = 0;
    float height = 0;
    int damage = 0;
    int metsu = 0;
};

struct SensorData
{
    BlockActor* front = nullptr;
    BlockActor* frontUpper = nullptr;
    BlockActor* frontBottom = nullptr;
    BlockActor* frontGround = nullptr;
    BlockActor* frontNearGround = nullptr;

    BlockActor* frontWall = nullptr;
    BlockActor* upperArea = nullptr;
};

class EnemyEntity;
class VelocityComponent;
class GravityComponent;
class CollisionComponent;
class AnimationComponent;
class HPComponent;
class Input;

class PlayerEntity : public EntityActor {
public:
    enum class PlayerState {
        IDLE,

        RUN_START,
        RUN,
        STOP_SHORT,
        STOP_LONG,

        CHANGE_DIR,
        CHANGE_DIR_RUN,

        SQUAT_START,
        SQUAT,
        SQUAT_IDLE,
        SQUAT_WALK,

        JUMP_START,
        JUMP,
        JUMP_SECOND,
        FALL,
        JUMP_LANDING,

        ATTACK,
        WEAK_ATTACK1,
        WEAK_ATTACK2,
        WEAK_ATTACK3,
        ATTACK_END,

        WEAK_AIR_ATTACK1,

        SQUAT_ATTACK,
        WALL_ATTACK,

        KUNAI,
        KUNAI_AIR,
        KUNAI_SQUAT,
        KUNAI_WALL,

        HIT,
        HIT_GROUND,
        HIT_AIR,
        HIT_AIR_LANDING,
        HIT_TRAP,

        ROLL,
        HIEN,
        SENTEN,
        ROLL_LANDING,

        WALL_HOLD,
        WALL_JUMP,
        WALL_CLIMB,
        WALL_CLIMB_UP,
        PLATFORM_CLIMB,
        CLIMB_END,

        KAMAE,
        KAMAE_END,
        AIR_KAMAE,
        AIR_KAMAE_END,

        JUTSU_KAMAE,
        JUTSU_KAMAE_END,

        EXECUTION_START,
        EXECUTION_HORIZON,
        EXECUTION_VERTICAL,
        EXECUTION_END,

        KARYU_START,
        KARYU_MID,
        KARYU_END,

        OCTO_START,
        OCTO_AUTO,
        OCTO_END,
        OCTO_AUTO_END,
        TIGER,
        ORCA,

        DEAD,
    };

    explicit PlayerEntity(Scene* scene, const Vector2d& pos = Vector2d::Zero(), const Vector2d& size = { 32,32 });
    ~PlayerEntity() override = default;

    bool Init() override;
    void Update(float deltaTime) override;
    void Draw() override;

    void UpdateIgnorePlatform();
    void UpdateInvincible(float deltaTime);
    void UpdateSensor();

    /*void UpdateJutsuKamae(float deltaTime);
    void UpdateKaryu(float deltaTime);*/
    bool GetIsKaryu() { return m_isKaryu; }
    float GetKaryuTimer() { return m_KaryuTimer; }

    /*void UpdateKamae(float deltaTime);
    void UpdateExecution(float deltaTime);*/
    void CollectExecutionTargets();
    std::vector<EnemyEntity*> CollectEnemiesInScreen();
    void CollectNearEnemies(int width, int height);

    void UpdateScale();
    void UpdateGravity(float deltaTime);
    void UpdateState(float deltaTime);

    void ChangeState(PlayerState newState);
    void UpdateMove();
    void UpdateShadowGauge(float deltaTime);
    void UpdateJutsuInterval(float deltaTime);
    void UpdateOcto(float deltaTime);
    void UpdateTiger(float deltaTime);
    void UpdateWallSensor();
    void UpdateKunai(float deltaTime);
    void UpdateDir(const Input& input);
    void UpdateDash(float deltaTime);
    void StartAttack(int attackNum);
    void UpdateDead(float deltaTime); // 死亡時の専用アップデート

    ActorType GetType() const override { return ActorType::Player; }
    CollisionComponent* GetCollision() const { return m_collision; }
    CollisionComponent* GetAttackCol() const { return m_attackCol; }


    // 影ゲージの値取得
    int GetShadowGauge() { return m_shadowGauge; }     
    int GetShadowGaugeMax() { return m_shadowGaugeMax; }

    bool GetJutsuCharge() { return m_jutsuCharge; }
    int GetJutsuGaugeAmount() const { return m_jutsuGauge; }

    bool GetOwnJutsu(int idx);      // 忍術の獲得状況フラグ。　蛸 = 0、虎 = 1、蛙 = 2、鯱 = 3
    bool GetCanJutsu(int idx) { return m_ownJutsu[idx] && m_shadowGauge >= m_jutsuCost[idx] && m_jutsuInterval[idx] <= 0.0f; }
    float GetJutsuInterval(int idx) { return m_jutsuInterval[idx]; }

    // 忍術が使用中かを取得する
    bool GetIsJutsu(int idx) const
    {
        if (idx < 0 || idx >= 4)
            return false;

        return m_isJutsu[idx];
    }

    // 忍術の獲得状況を切り替える
    void ToggleJutsu(int idx) {
        if (idx >= 0 && idx < 4) {
            m_ownJutsu[idx] = !m_ownJutsu[idx];
        }
    }

    void SetOwnJutsu(int idx, bool owned)
    {
        if (idx >= 0 && idx < 4)
        {
            m_ownJutsu[idx] = owned;
        }
    }

    // 忍術の最大クールタイムを取得する
    float GetJutsuMaxInterval(int idx) const
    {
        if (idx < 0 || idx >= 4)
            return 0.0f;

        return m_jutsuMaxInterval[idx];
    }

    bool OnGround() const { return m_isGround; }
    bool GetCanMove() { return m_canMove; }
    void SetCanMove(bool canMove) { m_canMove = canMove; }
    void SetPosition(Vector2d pos) { m_transform->SetPosition(pos); }

    HPComponent* GetHP() const { return m_hp; }
    bool GetDir() const { return m_dir; }
    int GetCombo() const { return m_combo; }

    bool IgnorePlatform() const override { return m_ignorePlatform; }
    void SetIgnorePlatform(BlockActor* block)
    {
        m_ignorePlatform = true;
        m_ignorePlatformBlock = block;
    }

    void CheckAttackHit(const AttackHitbox& hitbox);
    void TakeDamage(int damage, const Vector2d& knockback);
    //スリップダメージ用
    void TakeSlipDamage(int damage);
    void HitTrap();

    void CheckCanStand();
    BlockActor* CheckSensor(const Vector2d& offset, const Vector2d& size = { 4.0f, 4.0f });

    void EnterSquat();
    void ExitSquat();

    void SpawnKunai();

    bool GetIsOcto() const { return m_isJutsu[0]; }
    void SetIsHide(bool flag) { m_isHide = flag; }
    bool GetIsHide() const { return m_isHide && GetIsOcto(); }
    void SetBuffRatio(float buffRatio) { m_buffRatio = buffRatio; } // 移動速度の倍率変更。基本1.0f

    void AddShadowGauge(int amount);
    void SubShadowGauge(int amount);
    void AddShadowGaugeMax();   // 忍術を新しく使えるようになった時に1回呼ぶ

    Vector2d GetDrawOffset() const { return m_sprite->GetDrawOffset(); }
    // ★追加: 手裏剣の数を返す関数
    int GetShurikenCount() const { return m_kunai; }

    std::function<void(int newMoney, int oldMoney)> OnMoneyChanged; // コールバック
    int GetMoney() const { return m_money; }
    void SetMoney(int amount);
    void AddMoney(int delta);

    void ResetStageState();

    //ステータス増減
        // ステータスダウン(攻撃力・防御力半減)
    void ApplyStatusDown(float duration) { m_statusDownTimer = duration; }
    bool IsStatusDown() const { return m_statusDownTimer > 0.0f; }
    float GetStatusDownTimer() const { return m_statusDownTimer; }
    void UpdateStatusDown(float deltaTime)
    {
        if (m_statusDownTimer > 0.0f)
        {
            m_statusDownTimer -= deltaTime;
            if (m_statusDownTimer < 0.0f) m_statusDownTimer = 0.0f;
        }
    }
    int ApplyAttackRatio(int damage) const    // 与えるダメージ ×0.5(端数切り捨て、最低1)
    {
        if (!IsStatusDown() || damage <= 0) return damage;
        int d = static_cast<int>(damage * 0.5f);
        return d < 1 ? 1 : d;
    }
    int ApplyDefenseRatio(int damage) const   // 受けるダメージ ×2(防御力半減の扱い)
    {
        return IsStatusDown() ? damage * 2 : damage;
    }

    //忍術封印（使用不可の状態）
    void ApplyNinjutsuSeal(float duration) 
    { 
        m_ninjutsuSealTimer = duration;
        std::cout << "[Player] 忍術封印  for " << duration << " sec\n";
    }
    bool IsNinjutsuSealed() const { return m_ninjutsuSealTimer > 0.0f; }
    float GetNinjustuSealTimer() const { return m_ninjutsuSealTimer; }
    void UpdateNinjutsuSeal(float deltaTime)
    {
        if (m_ninjutsuSealTimer > 0.0f)
        {
            m_ninjutsuSealTimer -= deltaTime;
            if (m_ninjutsuSealTimer <= 0.0f)
            {
                m_ninjutsuSealTimer = 0.0f;
                std::cout << "[Player] 忍術封印 END\n";
            }
        }
    }

    // ===== ドロップアイテム用 =====
    void AddCoin(int value);
    void AddKunai(int value);
    void AddHaku(int value);
    void GetHeal(int value);
    void HealHP(int value);

    int GetCoin() const { return m_coin; }
    int GetKunai() const { return m_kunai; }
    float GetKunaiTimer() const { return m_kunaiTimer; }    // クナイの回復までの時間
    int GetHealItem() const { return m_healItem; }  // 回復アイテム所持数

private:
    BlockActor* FindGroundBelow() const;
    void UpdateFootsteps(float deltaTime);
    HPComponent* m_hp;
    int m_hpMax;
    GravityComponent* m_gravity;
    //SpriteComponent* m_sprite;
    AnimationComponent* m_anim;

    int m_combo;
    int m_kunai;
    int m_healItem;

    float m_kunaiTimer; // クナイの所有数回復用タイマー

    PlayerState m_state;

    float m_kunaiSpawnTimer;
    bool m_kunaiPending;

    bool m_dir;
    bool m_prevDir;
    float m_jumpSpeed;    // ジャンプ速度
    float m_moveSpeed;    // 移動速度
    float m_moveBaseSpeed;    // 移動速度
    float m_dashSpeed;
    float m_dashAirSpeed;
    float m_dashTimer;
    bool m_HienCount;
    bool m_isSenten;

    // EntityActor.bool m_isGround;          // 接地フラグ
    bool m_jumpCount;
    float m_jumpTime;
    float m_maxJumpTime;

    bool m_attack;
    bool m_hit;           // 自身の攻撃が当たったかどうか
    bool m_HayabusaHit;
    CollisionComponent* m_attackCol;

    int m_weakAttackIdx;

    float m_attackTimer;
    float m_jutsuTimer; // 忍術蛸の発動モーションタイマー（仮）

    bool m_canAttack;
    float m_attackLockTimer;

    bool m_ownJutsu[4] = { true, false, false, false }; // 忍術獲得済フラグ。　蛸、虎、蛙、鯱
    bool m_isJutsu[4] = { false , false, false, false };    // 忍術使用中フラグ
    int m_jutsuCost[4] = { 5, 60, 10, 60 }; // 忍術消費影ゲージ量
    float m_jutsuInterval[4] = {};
    float m_jutsuMaxInterval[4] = { 1.0f, 30.0f, 100.0f, 30.0f };
    bool m_isOcto;
    bool m_isAutoOcto;
    float m_octoRatio;
    float m_octoTimer;
    bool m_endOcto;
    bool m_isHide;
    float m_ninjutsuSealTimer = 0.0f; //忍術封印トラップ

    float m_tigerTimer;
    bool m_tigerFirstAttack;
    bool m_tigerSecondAttack;

    float m_statusDownTimer = 0.0f;

    bool m_getHit;
    float m_getHitTimer;
    float m_invincibleTime;
    float m_buffRatio;

    bool m_canMove;       // 移動可否
    bool m_squat;         // しゃがみ
    bool m_canStand;      // しゃがみ可否

    int m_shadowGauge;
    int m_shadowGaugeMax;
    float m_shadowGaugeTimer;

    int m_jutsuGauge;
    bool m_jutsuCharge;

    bool m_isJutsuKamae;
    bool m_isKaryu;
    float m_KaryuTimer;

    bool m_isKamae;
    bool m_isExecution;
    std::vector<EnemyEntity*> m_executionTargets;
    EnemyEntity* m_nearTargets[5] = {};
    float m_executionTimer;

    bool m_ignorePlatform;
    BlockActor* m_ignorePlatformBlock = nullptr;

    SensorData m_sensor;
    float m_footstepTimer = 0.0f;
    float m_lastFootstepX = 0.0f;

    bool m_isDeadTriggered = false; // 死亡時の初回処理用フラグ

    // ===== ドロップアイテム用の所持値 =====
    int m_money = 0;
    int m_coin;
    int m_haku;
    int m_maxHaku;
    int m_maxHeal = 4;
    std::string GetTexturePath() const override;

    //サウンド関係

    SoundComponent* m_excusionSound;
    SoundComponent* m_kamaeSound;
    SoundComponent* m_karyuSound;
    SoundComponent* m_weakAttackSound2;
    SoundComponent* m_weakAttackSound3;
    SoundComponent* m_weakAttackSound4;

    SoundComponent* m_strongAttackSound1;
    SoundComponent* m_strongAttackSound2;


    SoundComponent* m_hayabusaAttackSound;

    SoundComponent* m_karaburiSound;

};



