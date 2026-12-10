#pragma once

#include <DirectXMath.h>
#include "AlignedAllocationPolicy.h"

using namespace DirectX;

class CameraClass : public AlignedAllocationPolicy<16>
{
public:
    CameraClass();
    CameraClass(const CameraClass& other);
    ~CameraClass();

    void SetPosition(float x, float y, float z);
    void SetRotation(float x, float y, float z);

    XMFLOAT3 GetPosition();
    XMFLOAT3 GetRotation();

    void Render();
    void GetViewMatrix(XMMATRIX& viewMatrix);

    // Mouse rotation
    void Rotate(float mouseDeltaX, float mouseDeltaY);

    // Third-person player follow
    void FollowPlayer(XMFLOAT3 playerPos);
    void SetView(XMFLOAT3 eye, XMFLOAT3 target);
    void GetFollowTargetAndEye(XMFLOAT3 playerPos, XMFLOAT3& outEye, XMFLOAT3& outTarget) const;

    // Free camera move (optional)
    void Move(
        float forward,
        float right,
        float up,
        float deltaTime
    );

    float GetYaw() const;

private:
    XMFLOAT3 m_position;
    XMFLOAT3 m_rotation;

    XMMATRIX m_viewMatrix;

    float m_yaw;
    float m_pitch;
    float m_distance;
    float m_targetHeight;
    float m_shoulderOffset;

    float m_moveSpeed;
};
