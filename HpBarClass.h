#pragma once

#include <d3d11.h>
#include <directxmath.h>
#include <vector>
#include "textureshaderclass.h"

using namespace DirectX;

class HpBarClass
{
private:
    struct VertexType
    {
        XMFLOAT3 position;
        XMFLOAT2 texture;
    };

public:
    HpBarClass();
    ~HpBarClass();

    bool Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, int screenWidth, int screenHeight);
    void Shutdown();

    void Update(float currentHp, float maxHp, ID3D11DeviceContext* deviceContext);
    void OnResize(int screenWidth, int screenHeight, ID3D11DeviceContext* deviceContext);
    bool Render(ID3D11DeviceContext* deviceContext, XMMATRIX worldMatrix, XMMATRIX orthoMatrix, bool isGameOver, int killCount);

private:
    bool InitializeBuffers(ID3D11Device* device);
    bool LoadHpUiTexture(ID3D11Device* device, ID3D11DeviceContext* deviceContext);
    void CreateGameOverTexture(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int killCount, bool isTimeOut);
    bool UpdateQuad(ID3D11Buffer* vertexBuffer, int posX, int posY, float width, float height, ID3D11DeviceContext* deviceContext);

private:
    int m_screenWidth;
    int m_screenHeight;

    TextureShaderClass* m_textureShader;

    // HP Bar resources
    ID3D11Texture2D* m_hpTexture;
    ID3D11ShaderResourceView* m_hpTextureSRV;
    ID3D11Buffer* m_hpVertexBuffer;
    ID3D11Buffer* m_hpIndexBuffer;

    // Game Over resources
    ID3D11Texture2D* m_gameOverTexture;
    ID3D11ShaderResourceView* m_gameOverTextureSRV;
    ID3D11Buffer* m_gameOverVertexBuffer;
    ID3D11Buffer* m_gameOverIndexBuffer;
    int m_cachedKillCount;
    bool m_cachedIsTimeOut;

    // Render states
    ID3D11DepthStencilState* m_depthDisabledStencilState;
    ID3D11BlendState* m_alphaBlendState;
    ID3D11RasterizerState* m_rasterState;

    // Cached raw HP UI pixel data
    std::vector<BYTE> m_rawHpData;
    std::vector<bool> m_rawIsBg;
    int m_srcW, m_srcH;
    int m_cropX, m_cropY, m_cropW, m_cropH;

    float m_cachedHp;
};
