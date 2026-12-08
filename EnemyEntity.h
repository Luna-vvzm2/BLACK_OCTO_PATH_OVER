#pragma once
#include "EntityActor.h"
#include "Vector2d.h"
#include "DropData.h"
#include <vector>

class TransformComponent;
class VelocityComponent;
class GravityComponent;
class SpriteComponent;
class CollisionComponent;
class AnimationComponent;
class HPComponent;
class AlertGaugeComponent;


class EnemyEntity : public EntityActor {


public:

    enum class EnemyRank
    {
        Small,  //G‹›“G
        Elite,  //ƒGƒŠ[ƒg“G
        Boss    //ƒ{ƒX“G
    };



    //“G‚Ìí—Ş‚ğİ’è
    void SetEnemyRank(EnemyRank rank);
    EnemyRank GetEnemyRank() const { return m_enemyRank; }

	explicit EnemyEntity(Scene* scene, const Vector2d& pos = Vector2d::Zero(), const Vector2d& size = { 90, 196 });
	~EnemyEntity() override = default;

	virtual bool Init() override;
	virtual void Update(float deltaTime) override;
    virtual void UpdateAI(){}
    virtual void OnDead();
    virtual bool UseAlertGauge() const;
	void UpdateMove(float deltaTime);
	void UpdateGravity(float deltaTime);
	void UpdateAttack(float deltaTime);
	void UpdateState();
    

    ActorType GetType() const override { return ActorType::Enemy; }
    CollisionComponent* GetCollision() const { return m_collision; }

    bool OnGround() const { return m_isGround; }
    virtual void SetHP(){}
    void SetCanMove(bool canMove) { m_canMove = canMove; }
    void SetChaseFlag(bool chasing) { m_chaseFlag = chasing; }
    bool GetChaseFlag() const { return m_chaseFlag; }

    HPComponent* GetHP() const { return m_hp; }
    virtual int GetMaxHP() const { return m_hpMax;  }
    virtual void TakeDamage(int damage, const Vector2d& knockback, bool attackDir = false);
    virtual void TakeMetsu(int metsu);
    bool IsMetsu() { return m_metsu; }
    void MetsuAttacked();
    int GetMetsuGauge() const { return m_metsuGauge; }
    int GetMetsuMax() const { return m_metsuMax; }

    // ‰Œ–‹
    void ApplySmoke();
    void EndSmoke();
    bool IsInSmoke() const { return m_isInSmoke; }

    //ƒoƒt‚ğ•t—^
    void ApplyAttackPowerBuff(float multiplier, float duration);

    //Œ»İ‚ÌUŒ‚”{—¦‚ğæ“¾‚·‚é
    float GetAttackPowerMultiplier() const
    {
        return m_attackPowerMultiplier;
    }

protected:
    // ”í’e‚ÉƒvƒŒƒCƒ„[‘¤‚ÖŒü‚«’¼‚é‹¤’Êˆ—B
    // “Æ©TakeDamage‚ğ‚Â”h¶ƒNƒ‰ƒX‚Å‚ÍA—LŒø‚È”í’e‚É–¾¦“I‚ÉŒÄ‚ÔB
    void FacePlayerOnDamage(const Vector2d& knockback);

    virtual void OnDamaged(int damage, const Vector2d& knockback) {}
    virtual void OnDeadFromDamage(int damage, const Vector2d& knockback);

    

    HPComponent* m_hp;
    int m_hpMax;
    GravityComponent* m_gravity;
    //SpriteComponent* m_sprite;
    //’Ç‰Á
    static constexpr float SEARCH_RANGE_X = 700.0f;
    static constexpr float SEARCH_RANGE_Y = 500.0f;

    AnimationComponent* m_anim;

    bool m_dir;
    float m_changeDirTimer = 0.0f;
    float m_jumpSpeed;
    float m_moveSpeed;

    int  m_guard;
    int  m_guardMax;

    int  m_metsuGauge;
    int  m_metsuMax;
    bool m_metsu;

    bool m_damageCancel;
    bool m_attackActive;

    bool m_findPlayer;

    bool m_attack;
    int m_attackType;
    float m_attackTimer;

    float m_actionTimer;
    float m_cooldownTimer;
    bool m_actionLock;

    bool m_canMove;       // ˆÚ“®‰Â”Û
    //’Ç‰Á
    std::vector<DropData> m_dropTable;
    void SpawnItem(ItemType type);
    virtual std::string GetTexturePath() const override;
    
    void UpdateAlertGauge(float deltaTime);

    virtual bool IsPlayerInSearchRange() const;
    bool IsPlayerInFacingSight(const Vector2d& target, float halfWidth, float halfHeight, bool faceRight) const;
    virtual void Draw() override;

    AlertGaugeComponent* m_alertGauge;
    float m_alertGaugeTimer;
    bool m_wasPlayerInSearchRange = false;
    float m_alertChangeTimer = 0.0f;

    EnemyRank m_enemyRank = EnemyRank::Small;
    float m_defenselessLockTimer = 0.0f;
    //ç•D˜T‚Ì•ûŒü‚É‚æ‚éƒoƒt
    float m_attackPowerMultiplier = 1.0f;
    float m_attackBuffTimer = 0.0f;

    float m_searchRangeGroundY;

    bool m_searchRangeGroundYInitialized;

    // ‰Œ–‹
    bool m_isInSmoke = false;
private:
    bool m_chaseFlag = false;
};


