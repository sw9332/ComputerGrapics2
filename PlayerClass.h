#pragma once

#include <DirectXMath.h>

using namespace DirectX;

class SkinModel;

enum class PlayerState
{
    Idle,
    Run,
    Attack,
    Death
};

class PlayerClass
{
public:
    PlayerClass();
    ~PlayerClass();

    void Initialize(XMFLOAT3 startPosition);
    void SetSkinModel(SkinModel* skinModel);

    void Frame(
        float deltaTime,
        bool keyW,
        bool keyA,
        bool keyS,
        bool keyD,
        bool leftClickDown,
        float cameraYaw
    );

    XMFLOAT3 GetForwardVector() const;
    XMFLOAT3 GetPosition() const;

    PlayerState GetState() const;
    float GetCurrentYaw() const;

    bool PopBulletSpawn(XMFLOAT3& outPos, XMFLOAT3& outDir);

    float GetCurrentHp() const { return m_currentHp; }
    float GetMaxHp() const { return m_maxHp; }
    bool IsDead() const { return m_state == PlayerState::Death || m_currentHp <= 0.0f; }
    void TakeDamage(float damage);
    void ResetHp();
    void SetPosition(XMFLOAT3 pos) { m_position = pos; }

private:
    void UpdateIdle(float deltaTime);

    void UpdateRun(
        float deltaTime,
        float inputX,
        float inputZ,
        float cameraYaw
    );

    void UpdateAttack(float deltaTime);

    void ChangeState(PlayerState newState);

private:
    XMFLOAT3 m_position;
    XMFLOAT3 m_spawnPosition;

    PlayerState m_state;
    SkinModel* m_skinModel;
    bool m_wasLeftClickDown;

    float m_currentYaw;
    float m_targetYaw;

    float m_moveSpeed;
    float m_turnSpeed;

    float m_currentHp;
    float m_minHp;
    float m_maxHp;

    bool m_bulletPending;
    float m_bulletDelayTimer;
    bool m_spawnBulletNow;
};
