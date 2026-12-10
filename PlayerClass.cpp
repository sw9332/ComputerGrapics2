#define NOMINMAX
#include "PlayerClass.h"
#include "SkinModel.h"
#include <windows.h>
#include <cmath>
#include <algorithm>

PlayerClass::PlayerClass()
{
    m_position = XMFLOAT3(0.0f, -1.05f, 0.0f);
    m_spawnPosition = XMFLOAT3(0.0f, -1.05f, 0.0f);
    m_state = PlayerState::Idle;
    m_skinModel = nullptr;
    m_wasLeftClickDown = false;

    m_currentYaw = XM_PI;
    m_targetYaw = XM_PI;

    m_moveSpeed = 4.5f;
    m_turnSpeed = 6.0f;

    m_currentHp = 100.0f;
    m_minHp = 0.0f;
    m_maxHp = 100.0f;

    m_bulletPending = false;
    m_bulletDelayTimer = 0.0f;
    m_spawnBulletNow = false;
}

PlayerClass::~PlayerClass()
{
}

void PlayerClass::Initialize(XMFLOAT3 startPosition)
{
    m_spawnPosition = startPosition;
    m_position = startPosition;

    m_currentYaw = XM_PI;
    m_targetYaw = XM_PI;

    m_state = PlayerState::Idle;
    m_wasLeftClickDown = false;

    m_bulletPending = false;
    m_bulletDelayTimer = 0.0f;
    m_spawnBulletNow = false;

    if (m_skinModel)
    {
        m_skinModel->PlayAni(0, true);
        m_skinModel->Update(0.0f);
    }
}

void PlayerClass::SetSkinModel(SkinModel* skinModel)
{
    m_skinModel = skinModel;
    if (m_skinModel)
    {
        int animIdx = 0;
        if (m_state == PlayerState::Run) animIdx = 1;
        else if (m_state == PlayerState::Attack) animIdx = 2;
        else if (m_state == PlayerState::Death) animIdx = 3;
        m_skinModel->PlayAni(animIdx, true);
        m_skinModel->Update(0.0f);
    }
}

void PlayerClass::Frame(
    float deltaTime,
    bool keyW,
    bool keyA,
    bool keyS,
    bool keyD,
    bool leftClickDown,
    float cameraYaw)
{
    if (m_state == PlayerState::Death || m_currentHp <= 0.0f)
    {
        if (m_state != PlayerState::Death)
        {
            ChangeState(PlayerState::Death);
        }
        if (m_skinModel)
        {
            m_skinModel->Update(deltaTime);
        }
        return;
    }

    float inputX = 0.0f;
    float inputZ = 0.0f;

    if (keyA) inputX -= 1.0f;
    if (keyD) inputX += 1.0f;

    if (keyW) inputZ += 1.0f;
    if (keyS) inputZ -= 1.0f;

    bool isMoving = (inputX != 0.0f || inputZ != 0.0f);
    bool leftClickTriggered = leftClickDown && !m_wasLeftClickDown;
    m_wasLeftClickDown = leftClickDown;

    switch (m_state)
    {
    case PlayerState::Idle:
        if (leftClickTriggered)
        {
            ChangeState(PlayerState::Attack);
        }
        else if (isMoving)
        {
            ChangeState(PlayerState::Run);
            UpdateRun(deltaTime, inputX, inputZ, cameraYaw);
        }
        else
        {
            UpdateIdle(deltaTime);
        }
        break;

    case PlayerState::Run:
        if (leftClickTriggered)
        {
            ChangeState(PlayerState::Attack);
        }
        else if (!isMoving)
        {
            ChangeState(PlayerState::Idle);
        }
        else
        {
            UpdateRun(deltaTime, inputX, inputZ, cameraYaw);
        }
        break;

    case PlayerState::Attack:
        UpdateAttack(deltaTime);
        if (!m_skinModel || m_skinModel->IsCurrentAniFinished())
        {
            if (isMoving)
            {
                ChangeState(PlayerState::Run);
                UpdateRun(deltaTime, inputX, inputZ, cameraYaw);
            }
            else
            {
                ChangeState(PlayerState::Idle);
            }
        }
        break;
    }

    if (m_bulletPending)
    {
        m_bulletDelayTimer -= deltaTime;
        if (m_bulletDelayTimer <= 0.0f)
        {
            m_bulletPending = false;
            m_spawnBulletNow = true;
        }
    }

    if (m_skinModel)
    {
        m_skinModel->Update(deltaTime);
    }
}

void PlayerClass::ChangeState(PlayerState newState)
{
    if (m_state == newState)
        return;

    m_state = newState;

    if (!m_skinModel)
        return;

    switch (m_state)
    {
    case PlayerState::Idle:
        m_skinModel->PlayAni(0, false);
        break;
    case PlayerState::Run:
        m_skinModel->PlayAni(1, false);
        break;
    case PlayerState::Attack:
        m_bulletPending = true;
        m_bulletDelayTimer = 1.0f;
        m_spawnBulletNow = false;
        m_skinModel->PlayAni(2, true);
        break;
    case PlayerState::Death:
        m_bulletPending = false;
        m_spawnBulletNow = false;
        m_skinModel->PlayAni(3, true);
        break;
    }
}

void PlayerClass::UpdateIdle(float deltaTime)
{
    // Idle: keep current yaw facing, do not rotate
}

void PlayerClass::UpdateRun(
    float deltaTime,
    float inputX,
    float inputZ,
    float cameraYaw)
{
    float inputLen = sqrtf(inputX * inputX + inputZ * inputZ);
    if (inputLen > 0.0001f)
    {
        inputX /= inputLen;
        inputZ /= inputLen;
    }

    float sinYaw = sinf(cameraYaw);
    float cosYaw = cosf(cameraYaw);

    float moveX = inputX * cosYaw + inputZ * sinYaw;
    float moveZ = -inputX * sinYaw + inputZ * cosYaw;

    float moveLen = sqrtf(moveX * moveX + moveZ * moveZ);
    if (moveLen > 0.0001f)
    {
        moveX /= moveLen;
        moveZ /= moveLen;

        m_targetYaw = atan2f(moveX, moveZ) + XM_PI;

        float diff = m_targetYaw - m_currentYaw;
        while (diff > XM_PI)  diff -= XM_2PI;
        while (diff < -XM_PI) diff += XM_2PI;

        float rotateT = 1.0f - expf(-m_turnSpeed * deltaTime);
        m_currentYaw += diff * rotateT;

        if (m_currentYaw > XM_2PI)  m_currentYaw -= XM_2PI;
        if (m_currentYaw < -XM_2PI) m_currentYaw += XM_2PI;
    }

    float currentSpeed = m_moveSpeed;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000)
    {
        currentSpeed = m_moveSpeed * 1.8f;
    }

    m_position.x += moveX * currentSpeed * deltaTime;
    m_position.z += moveZ * currentSpeed * deltaTime;

    const float mapBound = 32.5f;
    if (m_position.x < -mapBound) m_position.x = -mapBound;
    if (m_position.x > mapBound)  m_position.x = mapBound;
    if (m_position.z < -mapBound) m_position.z = -mapBound;
    if (m_position.z > mapBound)  m_position.z = mapBound;
}

void PlayerClass::UpdateAttack(float deltaTime)
{
    // Attack state plays Attack animation until completion
}

XMFLOAT3 PlayerClass::GetForwardVector() const
{
    float forwardX = -sinf(m_currentYaw);
    float forwardZ = -cosf(m_currentYaw);
    return XMFLOAT3(forwardX, 0.0f, forwardZ);
}

bool PlayerClass::PopBulletSpawn(XMFLOAT3& outPos, XMFLOAT3& outDir)
{
    if (m_spawnBulletNow)
    {
        m_spawnBulletNow = false;
        outDir = GetForwardVector();
        outPos = m_position;
        outPos.y += 0.85f; // Chest/sword slash height
        outPos.x += outDir.x * 0.8f;
        outPos.z += outDir.z * 0.8f;
        return true;
    }
    return false;
}

XMFLOAT3 PlayerClass::GetPosition() const
{
    return m_position;
}

PlayerState PlayerClass::GetState() const
{
    return m_state;
}

float PlayerClass::GetCurrentYaw() const
{
    return m_currentYaw;
}

void PlayerClass::TakeDamage(float damage)
{
    if (m_state == PlayerState::Death || m_currentHp <= 0.0f)
        return;

    m_currentHp -= damage;
    if (m_currentHp <= 0.0f)
    {
        m_currentHp = 0.0f;
        ChangeState(PlayerState::Death);
    }
}

void PlayerClass::ResetHp()
{
    m_position = m_spawnPosition;
    m_currentYaw = XM_PI;
    m_targetYaw = XM_PI;
    m_currentHp = m_maxHp;
    m_bulletPending = false;
    m_spawnBulletNow = false;
    ChangeState(PlayerState::Idle);
    if (m_skinModel)
    {
        m_skinModel->PlayAni(0, true);
        m_skinModel->Update(0.0f);
    }
}
