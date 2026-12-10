
////////////////////////////////////////////////////////////////////////////////
// Filename: modelclass.cpp
////////////////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "modelclass.h"
#include "TextureClass.h"
#include "TextureArrayClass.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include <atlconv.h>
#include <cmath>
#include <vector>

ModelClass::ModelClass()
{
    m_vertexBuffer = nullptr;
    m_indexBuffer = nullptr;
    m_vertices = nullptr;
    m_indices = nullptr;

    m_vertexCount = 0;
    m_indexCount = 0;
    m_faceCount = 0;

    m_Texture = nullptr;
    m_TextureArray = nullptr;
}

ModelClass::ModelClass(const ModelClass& other)
{
}

ModelClass::~ModelClass()
{
}

bool ModelClass::Initialize(
    ID3D11Device* device,
    const WCHAR* modelFilename,
    const WCHAR* textureFilename)
{
    // 모델 로드
    if (!LoadModel(
        modelFilename,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded))
    {
        return false;
    }

    // 버퍼 생성
    if (!InitializeBuffers(device))
        return false;

    // 단일 텍스처 로드
    m_Texture = new TextureClass();

    if (!m_Texture)
        return false;

    if (!m_Texture->Initialize(device, (WCHAR*)textureFilename))
    {
        delete m_Texture;
        m_Texture = nullptr;
        return false;
    }

    return true;
}


bool ModelClass::Initialize(
    ID3D11Device* device,
    const WCHAR* modelFilename,
    const WCHAR* textureFilename1,
    const WCHAR* textureFilename2)
{
    // 모델 로드
    if (!LoadModel(
        modelFilename,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded))
    {
        return false;
    }

    // 범프 매핑용 탄젠트 및 바이탄젠트 계산
    CalculateTangentBinormal();

    // 버퍼 생성
    if (!InitializeBuffers(device))
        return false;

    // 기본 텍스처와 노멀맵 로드
    if (!LoadTextures(device, textureFilename1, textureFilename2))
        return false;

    return true;
}

bool ModelClass::Initialize(
    ID3D11Device* device,
    const WCHAR* modelFilename,
    const WCHAR* textureFilename1,
    const WCHAR* textureFilename2,
    const WCHAR* textureFilename3)
{
    if (!LoadModel(
        modelFilename,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded))
    {
        return false;
    }

    CalculateTangentBinormal();

    if (!InitializeBuffers(device))
        return false;

    if (!LoadTextures(device, textureFilename1, textureFilename2, textureFilename3))
        return false;

    return true;
}

bool ModelClass::Initialize(
    ID3D11Device* device,
    const WCHAR* modelFilename,
    const WCHAR* textureFilename1,
    const WCHAR* textureFilename2,
    const WCHAR* textureFilename3,
    const WCHAR* textureFilename4)
{
    if (!LoadModel(
        modelFilename,
        aiProcess_Triangulate | aiProcess_ConvertToLeftHanded))
    {
        return false;
    }

    CalculateTangentBinormal();

    if (!InitializeBuffers(device))
        return false;

    if (!LoadTextures(device, textureFilename1, textureFilename2, textureFilename3, textureFilename4))
        return false;

    return true;
}

void ModelClass::Shutdown()
{
    ReleaseTexture();
    ReleaseTextures();

    ShutdownBuffers();
    ReleaseModel();
}

void ModelClass::Render(ID3D11DeviceContext* deviceContext)
{
    RenderBuffers(deviceContext);
}

int ModelClass::GetIndexCount()
{
    return m_indexCount;
}

ID3D11ShaderResourceView* ModelClass::GetTexture()
{
    if (m_Texture)
        return m_Texture->GetTexture();

    return nullptr;
}

ID3D11ShaderResourceView** ModelClass::GetTextureArray()
{
    if (m_TextureArray)
        return m_TextureArray->GetTextureArray();

    return nullptr;
}

bool ModelClass::InitializeBuffers(ID3D11Device* device)
{
    if (!m_vertices || !m_indices ||
        m_vertexCount == 0 || m_indexCount == 0)
    {
        return false;
    }

    D3D11_BUFFER_DESC vertexBufferDesc = {};
    D3D11_SUBRESOURCE_DATA vertexData = {};

    vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    vertexBufferDesc.ByteWidth =
        sizeof(VertexType) * m_vertexCount;
    vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    vertexData.pSysMem = m_vertices;

    HRESULT result = device->CreateBuffer(
        &vertexBufferDesc,
        &vertexData,
        &m_vertexBuffer);

    if (FAILED(result))
        return false;

    D3D11_BUFFER_DESC indexBufferDesc = {};
    D3D11_SUBRESOURCE_DATA indexData = {};

    indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
    indexBufferDesc.ByteWidth =
        sizeof(unsigned long) * m_indexCount;
    indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    indexData.pSysMem = m_indices;

    result = device->CreateBuffer(
        &indexBufferDesc,
        &indexData,
        &m_indexBuffer);

    if (FAILED(result))
        return false;

    return true;
}

void ModelClass::ShutdownBuffers()
{
    if (m_indexBuffer)
    {
        m_indexBuffer->Release();
        m_indexBuffer = nullptr;
    }

    if (m_vertexBuffer)
    {
        m_vertexBuffer->Release();
        m_vertexBuffer = nullptr;
    }
}

void ModelClass::RenderBuffers(ID3D11DeviceContext* deviceContext)
{
    UINT stride = sizeof(VertexType);
    UINT offset = 0;

    deviceContext->IASetVertexBuffers(
        0, 1, &m_vertexBuffer, &stride, &offset);

    deviceContext->IASetIndexBuffer(
        m_indexBuffer, DXGI_FORMAT_R32_UINT, 0);

    deviceContext->IASetPrimitiveTopology(
        D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
}

bool ModelClass::LoadModel(const WCHAR* filename, UINT flag)
{
    Assimp::Importer importer;

    if (filename == nullptr)
        return false;

    // WCHAR 경로를 UTF-8 문자열로 변환
    std::wstring widePath(filename);

    std::wstring_convert<
        std::codecvt_utf8<wchar_t>
    > converter;

    std::string strPath;

    try
    {
        strPath = converter.to_bytes(widePath);
    }
    catch (...)
    {
        return false;
    }

    const aiScene* pScene = importer.ReadFile(strPath, flag);

    if (!pScene || !pScene->HasMeshes() || pScene->mNumMeshes == 0)
        return false;

    const aiMesh* pMesh = pScene->mMeshes[0];

    if (!pMesh || !pMesh->HasFaces())
        return false;

    m_vertexCount = pMesh->mNumVertices;
    m_faceCount = pMesh->mNumFaces;
    m_indexCount = m_faceCount * 3;

    if (m_vertexCount == 0 || m_indexCount == 0)
        return false;

    m_vertices = new VertexType[m_vertexCount]();

    for (unsigned int i = 0; i < m_vertexCount; ++i)
    {
        m_vertices[i].position = XMFLOAT3(
            pMesh->mVertices[i].x,
            pMesh->mVertices[i].y,
            pMesh->mVertices[i].z
        );

        if (pMesh->HasTextureCoords(0))
        {
            m_vertices[i].texture = XMFLOAT2(
                pMesh->mTextureCoords[0][i].x,
                pMesh->mTextureCoords[0][i].y
            );
        }

        if (pMesh->HasNormals())
        {
            m_vertices[i].normal = XMFLOAT3(
                pMesh->mNormals[i].x,
                pMesh->mNormals[i].y,
                pMesh->mNormals[i].z
            );
        }
    }

    m_indices = new unsigned long[m_indexCount]();

    unsigned int outIndex = 0;

    for (unsigned int i = 0; i < m_faceCount; ++i)
    {
        const aiFace& face = pMesh->mFaces[i];

        if (face.mNumIndices != 3 || !face.mIndices)
            continue;

        m_indices[outIndex++] = face.mIndices[0];
        m_indices[outIndex++] = face.mIndices[1];
        m_indices[outIndex++] = face.mIndices[2];
    }

    m_indexCount = outIndex;

    return m_indexCount > 0;
}

void ModelClass::ReleaseModel()
{
    if (m_vertices)
    {
        delete[] m_vertices;
        m_vertices = nullptr;
    }

    if (m_indices)
    {
        delete[] m_indices;
        m_indices = nullptr;
    }

    m_vertexCount = 0;
    m_indexCount = 0;
    m_faceCount = 0;
}

bool ModelClass::LoadTexture(
    ID3D11Device* device,
    const WCHAR* filename)
{
    m_Texture = new TextureClass();

    if (!m_Texture)
        return false;

    if (!m_Texture->Initialize(device, (WCHAR*)filename))
    {
        delete m_Texture;
        m_Texture = nullptr;
        return false;
    }

    return true;
}

void ModelClass::ReleaseTexture()
{
    if (m_Texture)
    {
        m_Texture->Shutdown();
        delete m_Texture;
        m_Texture = nullptr;
    }
}

bool ModelClass::LoadTextures(
    ID3D11Device* device,
    const WCHAR* filename1,
    const WCHAR* filename2)
{
    m_TextureArray = new TextureArrayClass();

    if (!m_TextureArray)
        return false;

    if (!m_TextureArray->Initialize(
        device, filename1, filename2))
    {
        delete m_TextureArray;
        m_TextureArray = nullptr;
        return false;
    }

    return true;
}

bool ModelClass::LoadTextures(
    ID3D11Device* device,
    const WCHAR* filename1,
    const WCHAR* filename2,
    const WCHAR* filename3)
{
    m_TextureArray = new TextureArrayClass();

    if (!m_TextureArray)
        return false;

    if (!m_TextureArray->Initialize(
        device, filename1, filename2, filename3))
    {
        delete m_TextureArray;
        m_TextureArray = nullptr;
        return false;
    }

    return true;
}

bool ModelClass::LoadTextures(
    ID3D11Device* device,
    const WCHAR* filename1,
    const WCHAR* filename2,
    const WCHAR* filename3,
    const WCHAR* filename4)
{
    m_TextureArray = new TextureArrayClass();

    if (!m_TextureArray)
        return false;

    if (!m_TextureArray->Initialize(
        device, filename1, filename2, filename3, filename4))
    {
        delete m_TextureArray;
        m_TextureArray = nullptr;
        return false;
    }

    return true;
}

void ModelClass::ReleaseTextures()
{
    if (m_TextureArray)
    {
        m_TextureArray->Shutdown();
        delete m_TextureArray;
        m_TextureArray = nullptr;
    }
}

void ModelClass::CalculateTangentBinormal()
{
    if (!m_vertices || !m_indices)
        return;

    for (unsigned int i = 0; i + 2 < m_indexCount; i += 3)
    {
        const unsigned long i0 = m_indices[i];
        const unsigned long i1 = m_indices[i + 1];
        const unsigned long i2 = m_indices[i + 2];

        if (i0 >= m_vertexCount ||
            i1 >= m_vertexCount ||
            i2 >= m_vertexCount)
        {
            continue;
        }

        VertexType& v0 = m_vertices[i0];
        VertexType& v1 = m_vertices[i1];
        VertexType& v2 = m_vertices[i2];

        XMFLOAT3 edge1(
            v1.position.x - v0.position.x,
            v1.position.y - v0.position.y,
            v1.position.z - v0.position.z);

        XMFLOAT3 edge2(
            v2.position.x - v0.position.x,
            v2.position.y - v0.position.y,
            v2.position.z - v0.position.z);

        float du1 = v1.texture.x - v0.texture.x;
        float dv1 = v1.texture.y - v0.texture.y;
        float du2 = v2.texture.x - v0.texture.x;
        float dv2 = v2.texture.y - v0.texture.y;

        float determinant = du1 * dv2 - du2 * dv1;

        if (fabsf(determinant) < 1e-8f)
            continue;

        float invDet = 1.0f / determinant;

        XMFLOAT3 tangent(
            (edge1.x * dv2 - edge2.x * dv1) * invDet,
            (edge1.y * dv2 - edge2.y * dv1) * invDet,
            (edge1.z * dv2 - edge2.z * dv1) * invDet);

        XMFLOAT3 binormal(
            (edge2.x * du1 - edge1.x * du2) * invDet,
            (edge2.y * du1 - edge1.y * du2) * invDet,
            (edge2.z * du1 - edge1.z * du2) * invDet);

        XMVECTOR t = XMVector3Normalize(
            XMLoadFloat3(&tangent));

        XMVECTOR b = XMVector3Normalize(
            XMLoadFloat3(&binormal));

        XMStoreFloat3(&tangent, t);
        XMStoreFloat3(&binormal, b);

        v0.tangent = v1.tangent = v2.tangent = tangent;
        v0.binormal = v1.binormal = v2.binormal = binormal;
    }
}
