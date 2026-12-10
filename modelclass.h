
#pragma once

#include "stdafx.h"
#include "TextureClass.h"
#include "TextureArrayClass.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <string>
#include <cmath>
#include <locale>
#include <codecvt>

using namespace DirectX;

class TextureClass;
class TextureArrayClass;

class ModelClass
{
private:
    struct VertexType
    {
        XMFLOAT3 position;
        XMFLOAT2 texture;
        XMFLOAT3 normal;
        XMFLOAT3 tangent;
        XMFLOAT3 binormal;
    };

public:
    ModelClass();
    ModelClass(const ModelClass& other);
    ~ModelClass();

    // 기존 맵: 단일 텍스처
    bool Initialize(
        ID3D11Device* device,
        const WCHAR* modelFilename,
        const WCHAR* textureFilename);

    // 범프 매핑: 일반 텍스처 + 노멀맵
    bool Initialize(
        ID3D11Device* device,
        const WCHAR* modelFilename,
        const WCHAR* textureFilename1,
        const WCHAR* textureFilename2);

    // Multi-texture (3+): color + normal + specular
    bool Initialize(
        ID3D11Device* device,
        const WCHAR* modelFilename,
        const WCHAR* textureFilename1,
        const WCHAR* textureFilename2,
        const WCHAR* textureFilename3);

    // Multi-texture (4): color1 + normal + color2 + alpha mask
    bool Initialize(
        ID3D11Device* device,
        const WCHAR* modelFilename,
        const WCHAR* textureFilename1,
        const WCHAR* textureFilename2,
        const WCHAR* textureFilename3,
        const WCHAR* textureFilename4);

    void Shutdown();
    void Render(ID3D11DeviceContext* deviceContext);

    int GetIndexCount();

    // 기존 LightShaderClass용
    ID3D11ShaderResourceView* GetTexture();

    // BumpMapShaderClass용
    ID3D11ShaderResourceView** GetTextureArray();

private:
    bool InitializeBuffers(ID3D11Device* device);
    void ShutdownBuffers();
    void RenderBuffers(ID3D11DeviceContext* deviceContext);

    bool LoadModel(const WCHAR* filename, UINT flag);
    void ReleaseModel();

    void CalculateTangentBinormal();

    bool LoadTexture(
        ID3D11Device* device,
        const WCHAR* filename);

    void ReleaseTexture();

    bool LoadTextures(
        ID3D11Device* device,
        const WCHAR* filename1,
        const WCHAR* filename2);

    bool LoadTextures(
        ID3D11Device* device,
        const WCHAR* filename1,
        const WCHAR* filename2,
        const WCHAR* filename3);

    bool LoadTextures(
        ID3D11Device* device,
        const WCHAR* filename1,
        const WCHAR* filename2,
        const WCHAR* filename3,
        const WCHAR* filename4);

    void ReleaseTextures();

private:
    ID3D11Buffer* m_vertexBuffer = nullptr;
    ID3D11Buffer* m_indexBuffer = nullptr;

    VertexType* m_vertices = nullptr;
    unsigned long* m_indices = nullptr;

    unsigned int m_vertexCount = 0;
    unsigned int m_indexCount = 0;
    unsigned int m_faceCount = 0;

    TextureClass* m_Texture = nullptr;
    TextureArrayClass* m_TextureArray = nullptr;
};
