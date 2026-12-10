////////////////////////////////////////////////////////////////////////////////
// Filename: cameraclass.cpp
////////////////////////////////////////////////////////////////////////////////

#include "cameraclass.h"
#include <cmath>
#include <algorithm>

CameraClass::CameraClass()
{
    m_position = XMFLOAT3(0.0f, 0.0f, 0.0f);
    m_rotation = XMFLOAT3(0.0f, 0.0f, 0.0f);

    m_yaw = 0.0f;
    m_pitch = 0.20f;         // ~11 degrees down angle
    m_distance = 5.2f;       // Slightly further 3rd-person view framed for character scale
    m_targetHeight = 1.05f;  // Targets character's torso/chest center (feet at y = -1.05)
    m_shoulderOffset = 0.0f; // Centered 3rd-person camera (no over-the-shoulder offset)

    m_moveSpeed = 7.0f;

    m_viewMatrix = XMMatrixIdentity();
}

CameraClass::CameraClass(const CameraClass& other)
{
    m_position = other.m_position;
    m_rotation = other.m_rotation;

    m_viewMatrix = other.m_viewMatrix;

    m_yaw = other.m_yaw;
    m_pitch = other.m_pitch;
    m_distance = other.m_distance;
    m_targetHeight = other.m_targetHeight;
    m_shoulderOffset = other.m_shoulderOffset;

    m_moveSpeed = other.m_moveSpeed;
}

CameraClass::~CameraClass()
{
}

void CameraClass::SetPosition(float x, float y, float z)
{
    m_position.x = x;
    m_position.y = y;
    m_position.z = z;
}

void CameraClass::SetRotation(float x, float y, float z)
{
    m_rotation.x = x;
    m_rotation.y = y;
    m_rotation.z = z;

    m_pitch = XMConvertToRadians(x);
    m_yaw = XMConvertToRadians(y);
}

XMFLOAT3 CameraClass::GetPosition()
{
    return m_position;
}

XMFLOAT3 CameraClass::GetRotation()
{
    return m_rotation;
}

void CameraClass::Render()
{
    XMVECTOR position = XMLoadFloat3(&m_position);

    XMVECTOR direction = XMVectorSet(
        sinf(m_yaw) * cosf(m_pitch),
        -sinf(m_pitch),
        cosf(m_yaw) * cosf(m_pitch),
        0.0f
    );

    direction = XMVector3Normalize(direction);

    XMVECTOR lookAt = position + direction;

    XMVECTOR up = XMVectorSet(
        0.0f,
        1.0f,
        0.0f,
        0.0f
    );

    m_viewMatrix = XMMatrixLookAtLH(
        position,
        lookAt,
        up
    );
}

void CameraClass::GetViewMatrix(XMMATRIX& viewMatrix)
{
    viewMatrix = m_viewMatrix;
}

void CameraClass::FollowPlayer(XMFLOAT3 playerPos)
{
    // Shift along the camera's local right axis so the over-the-shoulder offset
    // stays to the character's right from any yaw angle (equals +X when yaw == 0).
    XMVECTOR rightOffset = XMVectorSet(
        cosf(m_yaw) * m_shoulderOffset,
        0.0f,
        -sinf(m_yaw) * m_shoulderOffset,
        0.0f
    );

    XMVECTOR target = XMLoadFloat3(&playerPos)
        + XMVectorSet(0.0f, m_targetHeight, 0.0f, 0.0f)
        + rightOffset;

    float horizontalDistance = cosf(m_pitch) * m_distance;

    XMVECTOR offset = XMVectorSet(
        -sinf(m_yaw) * horizontalDistance,
        sinf(m_pitch) * m_distance,
        -cosf(m_yaw) * horizontalDistance,
        0.0f
    );

    XMVECTOR cameraPosition = target + offset;
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    XMStoreFloat3(&m_position, cameraPosition);

    m_viewMatrix = XMMatrixLookAtLH(
        cameraPosition,
        target,
        up
    );
}

void CameraClass::GetFollowTargetAndEye(XMFLOAT3 playerPos, XMFLOAT3& outEye, XMFLOAT3& outTarget) const
{
    XMVECTOR rightOffset = XMVectorSet(
        cosf(m_yaw) * m_shoulderOffset,
        0.0f,
        -sinf(m_yaw) * m_shoulderOffset,
        0.0f
    );

    XMVECTOR target = XMLoadFloat3(&playerPos)
        + XMVectorSet(0.0f, m_targetHeight, 0.0f, 0.0f)
        + rightOffset;

    float horizontalDistance = cosf(m_pitch) * m_distance;

    XMVECTOR offset = XMVectorSet(
        -sinf(m_yaw) * horizontalDistance,
        sinf(m_pitch) * m_distance,
        -cosf(m_yaw) * horizontalDistance,
        0.0f
    );

    XMVECTOR cameraPosition = target + offset;

    XMStoreFloat3(&outEye, cameraPosition);
    XMStoreFloat3(&outTarget, target);
}

void CameraClass::SetView(XMFLOAT3 eye, XMFLOAT3 target)
{
    m_position = eye;
    XMVECTOR cameraPosition = XMLoadFloat3(&eye);
    XMVECTOR targetVec = XMLoadFloat3(&target);
    XMVECTOR up = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);

    m_viewMatrix = XMMatrixLookAtLH(
        cameraPosition,
        targetVec,
        up
    );
}

void CameraClass::Rotate(
    float mouseDeltaX,
    float mouseDeltaY)
{
    const float sensitivity = 0.0035f;

    m_yaw += mouseDeltaX * sensitivity;
    m_pitch += mouseDeltaY * sensitivity;

    if (m_yaw > XM_2PI)
        m_yaw -= XM_2PI;

    if (m_yaw < -XM_2PI)
        m_yaw += XM_2PI;

    const float minPitch = -1.45f; // Allow looking up at skybox
    const float maxPitch = 1.45f;  // Prevent over-head flipping

    if (m_pitch < minPitch)
        m_pitch = minPitch;

    if (m_pitch > maxPitch)
        m_pitch = maxPitch;
}

void CameraClass::Move(
    float forward,
    float right,
    float up,
    float deltaTime)
{
    float speed = m_moveSpeed * deltaTime;

    float cosPitch = cosf(m_pitch);
    float forwardX = sinf(m_yaw) * cosPitch;
    float forwardY = -sinf(m_pitch);
    float forwardZ = cosf(m_yaw) * cosPitch;

    float rightX = cosf(m_yaw);
    float rightZ = -sinf(m_yaw);

    m_position.x += (forwardX * forward + rightX * right) * speed;
    m_position.y += (forwardY * forward + up) * speed;
    m_position.z += (forwardZ * forward + rightZ * right) * speed;

    Render();
}

float CameraClass::GetYaw() const
{
    return m_yaw;
}
