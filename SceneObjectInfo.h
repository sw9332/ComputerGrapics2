#pragma once

#include <string>
#include <vector>
#include <DirectXMath.h>

struct SceneObjectInfo
{
    std::string name;
    const wchar_t* modelFile;
    const wchar_t* textureFile;

    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT3 scale;
    DirectX::XMFLOAT3 rotation;

    bool followsPlayer = false;
    bool spins = false;

    const wchar_t* normalMapFile = nullptr;
    bool useNormalMap = false;
    bool isInstanced = false;
};