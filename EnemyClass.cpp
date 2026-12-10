#define NOMINMAX
#include "EnemyClass.h"
#include "SkinModel.h"
#include <cmath>
#include <cstdlib>
#include <algorithm>

EnemyClass::EnemyClass()
{
    m_position = XMFLOAT3(0.0f, -1.05f, 6.0f);
    m_spawnPosition = XMFLOAT3(0.0f, -1.05f, 6.0f);
    m_wanderTarget = XMFLOAT3(0.0f, -1.05f, 6.0f);

    m_state = EnemyState::Walk;
    m_skinModel = nullptr;

    m_currentYaw = 0.0f;
    m_targetYaw = 0.0f;

    m_moveSpeed = 2.0f;       // Slightly reduced walking speed
    m_turnSpeed = 4.5f;       // Smooth rotation speed

    m_detectRange = 7.5f;     // Tighter player detection range (reduced from 14.0f)
    m_attackRange = 1.75f;    // Closer melee attack range (reduced from 2.2f)

    m_wanderTimer = 0.0f;
    m_wanderDuration = 3.5f;
    m_idleTimer = 0.0f;
    m_idleDuration = 1.5f;

    m_isChasing = false;

    m_attackTimer = 0.0f;
    m_attackHitDealt = false;
    m_attackHitPending = false;

    m_currentHp = 100.0f;
    m_maxHp = 100.0f;
}

EnemyClass::~EnemyClass()
{
}

void EnemyClass::Initialize(XMFLOAT3 spawnPosition)
{
    m_spawnPosition = spawnPosition;
    m_position = spawnPosition;
    m_wanderTarget = spawnPosition;

    m_currentYaw = 0.0f;
    m_targetYaw = 0.0f;

    m_wanderTimer = 0.0f;
    m_wanderDuration = 3.5f;
    m_idleTimer = 0.0f;
    m_idleDuration = 1.5f;
    m_isChasing = false;

    m_attackTimer = 0.0f;
    m_attackHitDealt = false;
    m_attackHitPending = false;

    m_state = EnemyState::Walk;

    PickNewWanderTarget();

    if (m_skinModel)
    {
        // Anim 1: Walk (looping)
        m_skinModel->PlayAni(1, true);
        m_skinModel->Update(0.0f);
    }
}

void EnemyClass::SetSkinModel(SkinModel* skinModel)
{
    m_skinModel = skinModel;
    if (m_skinModel)
    {
        int animIdx = 0;
        if (m_state == EnemyState::Walk) animIdx = 1;
        else if (m_state == EnemyState::Attack) animIdx = 2;
        else if (m_state == EnemyState::Death) animIdx = 3;
        m_skinModel->PlayAni(animIdx, true);
        m_skinModel->Update(0.0f);
    }
}

void EnemyClass::Frame(float deltaTime, XMFLOAT3 playerPosition)
{
    if (m_state == EnemyState::Death)
    {
        // Dead: do not update AI or movement, only update bone death animation
        if (m_skinModel)
        {
            m_skinModel->Update(deltaTime);
        }
        return;
    }

    float dx = playerPosition.x - m_position.x;
    float dz = playerPosition.z - m_position.z;
    float distToPlayer = sqrtf(dx * dx + dz * dz);

    switch (m_state)
    {
    case EnemyState::Idle:
        UpdateIdle(deltaTime, distToPlayer);
        break;

    case EnemyState::Walk:
        UpdateWalk(deltaTime, playerPosition, distToPlayer);
        break;

    case EnemyState::Attack:
        UpdateAttack(deltaTime, playerPosition, distToPlayer);
        break;
    }

    // Restrict within map borders
    const float mapBound = 31.0f;
    m_position.x = std::max(-mapBound, std::min(mapBound, m_position.x));
    m_position.z = std::max(-mapBound, std::min(mapBound, m_position.z));
    m_position.y = -1.05f;

    // Update skeletal bone animations
    if (m_skinModel)
    {
        m_skinModel->Update(deltaTime);
    }
}

void EnemyClass::UpdateIdle(float deltaTime, float distToPlayer)
{
    // 1. If player is very close -> Attack state
    if (distToPlayer <= m_attackRange)
    {
        ChangeState(EnemyState::Attack);
        return;
    }

    // 2. If player is within detection range -> Chase walk state
    if (distToPlayer <= m_detectRange)
    {
        m_isChasing = true;
        ChangeState(EnemyState::Walk);
        return;
    }

    // 3. Wander idle timer expires -> return to Walk (Wander)
    m_idleTimer += deltaTime;
    if (m_idleTimer >= m_idleDuration)
    {
        PickNewWanderTarget();
        ChangeState(EnemyState::Walk);
    }
}

void EnemyClass::UpdateWalk(float deltaTime, XMFLOAT3 playerPosition, float distToPlayer)
{
    // Condition 3: Player is very close -> stop and Attack state
    if (distToPlayer <= m_attackRange)
    {
        ChangeState(EnemyState::Attack);
        return;
    }

    // Condition 2: Player is within detection range -> walk towards player (Chase)
    if (distToPlayer <= m_detectRange)
    {
        m_isChasing = true;

        float dx = playerPosition.x - m_position.x;
        float dz = playerPosition.z - m_position.z;
        float dist = sqrtf(dx * dx + dz * dz);

        if (dist > 0.0001f)
        {
            dx /= dist;
            dz /= dist;

            // Mixamo forward angle (+PI to align local -Z to +Z)
            m_targetYaw = atan2f(dx, dz) + XM_PI;

            // Smooth rotation interpolation
            float diff = m_targetYaw - m_currentYaw;
            while (diff > XM_PI)  diff -= XM_2PI;
            while (diff < -XM_PI) diff += XM_2PI;

            float rotateT = 1.0f - expf(-m_turnSpeed * deltaTime);
            m_currentYaw += diff * rotateT;

            if (m_currentYaw > XM_2PI)  m_currentYaw -= XM_2PI;
            if (m_currentYaw < -XM_2PI) m_currentYaw += XM_2PI;

            // Move towards player
            m_position.x += dx * m_moveSpeed * deltaTime;
            m_position.z += dz * m_moveSpeed * deltaTime;
        }
        return;
    }

    // Condition 1: Player is outside detection range -> Wander (Walk) state
    m_isChasing = false;
    m_wanderTimer += deltaTime;

    float wx = m_wanderTarget.x - m_position.x;
    float wz = m_wanderTarget.z - m_position.z;
    float wDist = sqrtf(wx * wx + wz * wz);

    // If reached wander target or wander timer expired, pick new target
    if (wDist < 1.0f || m_wanderTimer >= m_wanderDuration)
    {
        PickNewWanderTarget();

        // Occasionally pause for 1.2~2.2s in Idle
        if ((rand() % 4) == 0)
        {
            m_idleDuration = 1.2f + (static_cast<float>(rand() % 10) * 0.1f);
            ChangeState(EnemyState::Idle);
            return;
        }
    }
    else
    {
        wx /= wDist;
        wz /= wDist;

        m_targetYaw = atan2f(wx, wz) + XM_PI;

        float diff = m_targetYaw - m_currentYaw;
        while (diff > XM_PI)  diff -= XM_2PI;
        while (diff < -XM_PI) diff += XM_2PI;

        float rotateT = 1.0f - expf(-m_turnSpeed * deltaTime);
        m_currentYaw += diff * rotateT;

        if (m_currentYaw > XM_2PI)  m_currentYaw -= XM_2PI;
        if (m_currentYaw < -XM_2PI) m_currentYaw += XM_2PI;

        // Wander at a relaxed speed
        const float wanderSpeed = m_moveSpeed * 0.75f;
        m_position.x += wx * wanderSpeed * deltaTime;
        m_position.z += wz * wanderSpeed * deltaTime;
    }
}

void EnemyClass::UpdateAttack(float deltaTime, XMFLOAT3 playerPosition, float distToPlayer)
{
    // Stop moving and face player during attack
    float dx = playerPosition.x - m_position.x;
    float dz = playerPosition.z - m_position.z;
    float dist = sqrtf(dx * dx + dz * dz);

    if (dist > 0.0001f)
    {
        m_targetYaw = atan2f(dx, dz) + XM_PI;

        float diff = m_targetYaw - m_currentYaw;
        while (diff > XM_PI)  diff -= XM_2PI;
        while (diff < -XM_PI) diff += XM_2PI;

        float rotateT = 1.0f - expf(-m_turnSpeed * deltaTime);
        m_currentYaw += diff * rotateT;

        if (m_currentYaw > XM_2PI)  m_currentYaw -= XM_2PI;
        if (m_currentYaw < -XM_2PI) m_currentYaw += XM_2PI;
    }

    // Accumulate attack timer and trigger hit
    m_attackTimer += deltaTime;
    if (!m_attackHitDealt && m_attackTimer >= 0.5f)
    {
        m_attackHitDealt = true;
        if (distToPlayer <= m_attackRange + 0.35f)
        {
            m_attackHitPending = true;
        }
    }

    // Check if attack animation completed
    if (!m_skinModel || m_skinModel->IsCurrentAniFinished())
    {
        if (distToPlayer <= m_attackRange)
        {
            // Player still in range: attack again
            m_attackTimer = 0.0f;
            m_attackHitDealt = false;
            if (m_skinModel)
            {
                m_skinModel->PlayAni(2, true);
            }
        }
        else if (distToPlayer <= m_detectRange)
        {
            // Player stepped back: transition to Walk (Chase)
            m_isChasing = true;
            ChangeState(EnemyState::Walk);
        }
        else
        {
            // Player fled far away: transition to Walk (Wander)
            m_isChasing = false;
            ChangeState(EnemyState::Walk);
        }
    }
}

void EnemyClass::ChangeState(EnemyState newState)
{
    if (m_state == newState)
        return;

    m_state = newState;

    if (!m_skinModel)
        return;

    switch (m_state)
    {
    case EnemyState::Idle:
        m_idleTimer = 0.0f;
        m_skinModel->PlayAni(0, true); // 0: Idle (looping)
        break;

    case EnemyState::Walk:
        m_skinModel->PlayAni(1, true); // 1: Walk (looping)
        break;

    case EnemyState::Attack:
        m_attackTimer = 0.0f;
        m_attackHitDealt = false;
        m_attackHitPending = false;
        m_skinModel->PlayAni(2, true); // 2: Attack (single play)
        break;

    case EnemyState::Death:
        m_isChasing = false;
        m_skinModel->PlayAni(3, true); // 3: Death (no repeat)
        break;
    }
}

void EnemyClass::TakeDamage(float damage)
{
    if (m_state == EnemyState::Death)
        return;

    m_currentHp -= damage;
    if (m_currentHp <= 0.0f)
    {
        m_currentHp = 0.0f;
        m_attackHitPending = false;
        ChangeState(EnemyState::Death);
    }
}

void EnemyClass::PickNewWanderTarget()
{
    m_wanderTimer = 0.0f;
    m_wanderDuration = 3.0f + (static_cast<float>(rand() % 20) * 0.1f); // 3.0 ~ 5.0s

    // Random target within 4.2m radius of spawn point (reduced from 7m)
    float angle = static_cast<float>(rand() % 360) * (XM_PI / 180.0f);
    float dist = 1.2f + static_cast<float>(rand() % 30) * 0.1f;         // 1.2 ~ 4.2m

    m_wanderTarget.x = m_spawnPosition.x + cosf(angle) * dist;
    m_wanderTarget.z = m_spawnPosition.z + sinf(angle) * dist;
    m_wanderTarget.y = -1.05f;
}

XMFLOAT3 EnemyClass::GetPosition() const
{
    return m_position;
}

float EnemyClass::GetCurrentYaw() const
{
    return m_currentYaw;
}

EnemyState EnemyClass::GetState() const
{
    return m_state;
}

const char* EnemyClass::GetStateString() const
{
    switch (m_state)
    {
    case EnemyState::Idle:
        return "Idle (Stop)";
    case EnemyState::Walk:
        return m_isChasing ? "Walk (Chase Player)" : "Walk (Wander)";
    case EnemyState::Attack:
        return "Attack";
    case EnemyState::Death:
        return "Death";
    default:
        return "Unknown";
    }
}

bool EnemyClass::PopAttackHit()
{
    if (m_state == EnemyState::Death)
        return false;

    if (m_attackHitPending)
    {
        m_attackHitPending = false;
        return true;
    }
    return false;
}
