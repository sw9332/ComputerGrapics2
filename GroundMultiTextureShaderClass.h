#pragma once

#include <d3d11.h>
#include <directxmath.h>
#include <d3dcompiler.h>
#include <fstream>

using namespace DirectX;
using namespace std;

#ifndef NUM_LIGHTS
#define NUM_LIGHTS 16
#endif

class GroundMultiTextureShaderClass
{
private:
    struct MatrixBufferType
    {
        XMMATRIX world;
        XMMATRIX view;
        XMMATRIX projection;
    };

    struct LightPositionBufferType
    {
        XMFLOAT4 lightPosition[NUM_LIGHTS];
    };

    struct LightColorBufferType
    {
        XMFLOAT4 diffuseColor[NUM_LIGHTS];
    };

    struct TilingBufferType
    {
        float uvScale;
        XMFLOAT3 padding;
    };

public:
    GroundMultiTextureShaderClass();
    GroundMultiTextureShaderClass(const GroundMultiTextureShaderClass&);
    ~GroundMultiTextureShaderClass();

    bool Initialize(ID3D11Device*, HWND);
    void Shutdown();

    bool Render(
        ID3D11DeviceContext*,
        int,
        XMMATRIX,
        XMMATRIX,
        XMMATRIX,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        XMFLOAT4 diffuseColor[],
        XMFLOAT4 lightPosition[],
        float uvScale = 16.0f);

private:
    bool InitializeShader(ID3D11Device*, HWND, const WCHAR*);
    void ShutdownShader();

    void OutputShaderErrorMessage(
        ID3D10Blob*,
        HWND,
        const WCHAR*);

    bool SetShaderParameters(
        ID3D11DeviceContext*,
        XMMATRIX,
        XMMATRIX,
        XMMATRIX,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        ID3D11ShaderResourceView*,
        XMFLOAT4 diffuseColor[],
        XMFLOAT4 lightPosition[],
        float uvScale);

    void RenderShader(ID3D11DeviceContext*, int);

private:
    ID3D11VertexShader* m_vertexShader;
    ID3D11PixelShader* m_pixelShader;
    ID3D11InputLayout* m_layout;
    ID3D11Buffer* m_matrixBuffer;
    ID3D11Buffer* m_lightPositionBuffer;
    ID3D11Buffer* m_lightColorBuffer;
    ID3D11Buffer* m_tilingBuffer;
    ID3D11SamplerState* m_sampleState;
};
