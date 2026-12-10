#pragma once

#include <DirectXMath.h>

using namespace DirectX;

class SkinModel;

enum class EnemyState
{
    Idle,   // Stopped / waiting
    Walk,   // Walk (Wander or Chase)
    Attack, // Attacking
    Death   // Dead (non-repeating death animation)
};

class EnemyClass
{
public:
    EnemyClass();
    ~EnemyClass();

    void Initialize(XMFLOAT3 spawnPosition);
    void SetSkinModel(SkinModel* skinModel);

    void Frame(float deltaTime, XMFLOAT3 playerPosition);

    XMFLOAT3 GetPosition() const;
    float GetCurrentYaw() const;
    EnemyState GetState() const;
    const char* GetStateString() const;
    bool IsChasing() const { return m_isChasing; }
    bool IsDead() const { return m_state == EnemyState::Death; }
    void TakeDamage(float damage = 100.0f);
    bool PopAttackHit();

    void SetDetectRange(float range) { m_detectRange = range; }
    void SetAttackRange(float range) { m_attackRange = range; }
    void SetMoveSpeed(float speed)   { m_moveSpeed = speed; }
    void SetTurnSpeed(float speed)   { m_turnSpeed = speed; }

private:
    void UpdateIdle(float deltaTime, float distToPlayer);
    void UpdateWalk(float deltaTime, XMFLOAT3 playerPosition, float distToPlayer);
    void UpdateAttack(float deltaTime, XMFLOAT3 playerPosition, float distToPlayer);

    void ChangeState(EnemyState newState);
    void PickNewWanderTarget();

private:
    XMFLOAT3 m_position;
    XMFLOAT3 m_spawnPosition;
    XMFLOAT3 m_wanderTarget;

    EnemyState m_state;
    SkinModel* m_skinModel;

    float m_currentYaw;
    float m_targetYaw;

    float m_moveSpeed;
    float m_turnSpeed;

    float m_detectRange;
    float m_attackRange;

    float m_wanderTimer;
    float m_wanderDuration;
    float m_idleTimer;
    float m_idleDuration;

    bool m_isChasing;

    float m_attackTimer;
    bool m_attackHitDealt;
    bool m_attackHitPending;

    float m_currentHp;
    float m_maxHp;
};
