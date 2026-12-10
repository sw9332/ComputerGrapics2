#define NOMINMAX
#include "HpBarClass.h"
#include <windows.h>
#include <cstdio>
#include <queue>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

namespace
{
    void EnsureHpGdiplusStarted()
    {
        static bool s_started = false;
        static ULONG_PTR s_token = 0;
        if (!s_started)
        {
            Gdiplus::GdiplusStartupInput input;
            if (Gdiplus::GdiplusStartup(&s_token, &input, nullptr) == Gdiplus::Ok)
                s_started = true;
        }
    }
}

#pragma pack(push, 1)
struct DDS_PIXELFORMAT_HP {
    DWORD dwSize, dwFlags, dwFourCC, dwRGBBitCount, dwRBitMask, dwGBitMask, dwBBitMask, dwABitMask;
};
struct DDS_HEADER_HP {
    DWORD dwSize, dwFlags, dwHeight, dwWidth, dwPitchOrLinearSize, dwDepth, dwMipMapCount;
    DWORD dwReserved1[11];
    DDS_PIXELFORMAT_HP ddspf;
    DWORD dwCaps, dwCaps2, dwCaps3, dwCaps4, dwReserved2;
};
#pragma pack(pop)

HpBarClass::HpBarClass()
{
    m_screenWidth = 0;
    m_screenHeight = 0;
    m_textureShader = nullptr;

    m_hpTexture = nullptr;
    m_hpTextureSRV = nullptr;
    m_hpVertexBuffer = nullptr;
    m_hpIndexBuffer = nullptr;

    m_gameOverTexture = nullptr;
    m_gameOverTextureSRV = nullptr;
    m_gameOverVertexBuffer = nullptr;
    m_gameOverIndexBuffer = nullptr;
    m_cachedKillCount = -1;
    m_cachedIsTimeOut = false;

    m_depthDisabledStencilState = nullptr;
    m_alphaBlendState = nullptr;
    m_rasterState = nullptr;

    m_srcW = 0;
    m_srcH = 0;
    m_cropX = 62;
    m_cropY = 116;
    m_cropW = 1946;
    m_cropH = 460;

    m_cachedHp = -999.0f;
}

HpBarClass::~HpBarClass()
{
}

bool HpBarClass::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, int screenWidth, int screenHeight)
{
    m_screenWidth = screenWidth;
    m_screenHeight = screenHeight;

    // 1. Initialize TextureShader
    m_textureShader = new TextureShaderClass();
    if (!m_textureShader || !m_textureShader->Initialize(device, hwnd))
    {
        return false;
    }

    // 2. Create Render States
    D3D11_DEPTH_STENCIL_DESC depthDesc = {};
    depthDesc.DepthEnable = FALSE;
    depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
    depthDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
    depthDesc.StencilEnable = FALSE;
    if (FAILED(device->CreateDepthStencilState(&depthDesc, &m_depthDisabledStencilState)))
    {
        return false;
    }

    D3D11_BLEND_DESC blendDesc = {};
    blendDesc.RenderTarget[0].BlendEnable = TRUE;
    blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
    blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
    blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(device->CreateBlendState(&blendDesc, &m_alphaBlendState)))
    {
        return false;
    }

    D3D11_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.CullMode = D3D11_CULL_NONE;
    rasterDesc.FillMode = D3D11_FILL_SOLID;
    rasterDesc.DepthClipEnable = FALSE;
    if (FAILED(device->CreateRasterizerState(&rasterDesc, &m_rasterState)))
    {
        return false;
    }

    // 3. Create Textures and Buffers
    if (!InitializeBuffers(device))
    {
        return false;
    }

    // 4. Load and parse raw HpUI.dds
    if (!LoadHpUiTexture(device, deviceContext))
    {
        return false;
    }

    // 5. Create Game Over Texture
    CreateGameOverTexture(device, deviceContext, 0, false);

    // Initial update
    Update(100.0f, 100.0f, deviceContext);

    return true;
}

void HpBarClass::Shutdown()
{
    if (m_rasterState) { m_rasterState->Release(); m_rasterState = nullptr; }
    if (m_alphaBlendState) { m_alphaBlendState->Release(); m_alphaBlendState = nullptr; }
    if (m_depthDisabledStencilState) { m_depthDisabledStencilState->Release(); m_depthDisabledStencilState = nullptr; }

    if (m_hpVertexBuffer) { m_hpVertexBuffer->Release(); m_hpVertexBuffer = nullptr; }
    if (m_hpIndexBuffer) { m_hpIndexBuffer->Release(); m_hpIndexBuffer = nullptr; }
    if (m_hpTextureSRV) { m_hpTextureSRV->Release(); m_hpTextureSRV = nullptr; }
    if (m_hpTexture) { m_hpTexture->Release(); m_hpTexture = nullptr; }

    if (m_gameOverVertexBuffer) { m_gameOverVertexBuffer->Release(); m_gameOverVertexBuffer = nullptr; }
    if (m_gameOverIndexBuffer) { m_gameOverIndexBuffer->Release(); m_gameOverIndexBuffer = nullptr; }
    if (m_gameOverTextureSRV) { m_gameOverTextureSRV->Release(); m_gameOverTextureSRV = nullptr; }
    if (m_gameOverTexture) { m_gameOverTexture->Release(); m_gameOverTexture = nullptr; }

    if (m_textureShader)
    {
        m_textureShader->Shutdown();
        delete m_textureShader;
        m_textureShader = nullptr;
    }
}

bool HpBarClass::InitializeBuffers(ID3D11Device* device)
{
    // Texture 1: HP Bar (340 x 76, 1:1 with rendered quad)
    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = 340;
    texDesc.Height = 76;
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(device->CreateTexture2D(&texDesc, nullptr, &m_hpTexture))) return false;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = texDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;
    if (FAILED(device->CreateShaderResourceView(m_hpTexture, &srvDesc, &m_hpTextureSRV))) return false;

    // Texture 2: Game Over (420 x 170)
    texDesc.Width = 420;
    texDesc.Height = 170;
    if (FAILED(device->CreateTexture2D(&texDesc, nullptr, &m_gameOverTexture))) return false;
    if (FAILED(device->CreateShaderResourceView(m_gameOverTexture, &srvDesc, &m_gameOverTextureSRV))) return false;

    // Vertex / Index Buffers
    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DYNAMIC;
    vbd.ByteWidth = sizeof(VertexType) * 6;
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&vbd, nullptr, &m_hpVertexBuffer))) return false;
    if (FAILED(device->CreateBuffer(&vbd, nullptr, &m_gameOverVertexBuffer))) return false;

    unsigned long indices[6] = { 0, 1, 2, 3, 4, 5 };
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(unsigned long) * 6;
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA idata = {};
    idata.pSysMem = indices;
    if (FAILED(device->CreateBuffer(&ibd, &idata, &m_hpIndexBuffer))) return false;
    if (FAILED(device->CreateBuffer(&ibd, &idata, &m_gameOverIndexBuffer))) return false;

    return true;
}

bool HpBarClass::LoadHpUiTexture(ID3D11Device* device, ID3D11DeviceContext* deviceContext)
{
    const wchar_t* candidates[] = {
        L"./data/UI/HpUI/HpUI.dds",
        L"data/UI/HpUI/HpUI.dds",
        L"Framework/data/UI/HpUI/HpUI.dds",
        L"../data/UI/HpUI/HpUI.dds"
    };

    FILE* fp = nullptr;
    for (const wchar_t* path : candidates)
    {
        _wfopen_s(&fp, path, L"rb");
        if (fp) break;
    }

    if (!fp) return false;

    DWORD magic = 0;
    fread(&magic, 4, 1, fp);
    DDS_HEADER_HP hdr = {};
    fread(&hdr, sizeof(hdr), 1, fp);

    m_srcW = (int)hdr.dwWidth;
    m_srcH = (int)hdr.dwHeight;
    m_rawHpData.resize(m_srcW * m_srcH * 4);
    fread(m_rawHpData.data(), 1, m_rawHpData.size(), fp);
    fclose(fp);

    // Flood fill to mark transparent outer background
    m_rawIsBg.assign(m_srcW * m_srcH, false);
    std::queue<int> q;
    auto pushIfBg = [&](int x, int y) {
        if (x < 0 || x >= m_srcW || y < 0 || y >= m_srcH) return;
        int idx = y * m_srcW + x;
        if (m_rawIsBg[idx]) return;
        BYTE b = m_rawHpData[idx * 4 + 0];
        BYTE g = m_rawHpData[idx * 4 + 1];
        BYTE r = m_rawHpData[idx * 4 + 2];
        if (r > 200 && g > 200 && b > 200)
        {
            m_rawIsBg[idx] = true;
            q.push(idx);
        }
    };

    for (int x = 0; x < m_srcW; ++x) { pushIfBg(x, 0); pushIfBg(x, m_srcH - 1); }
    for (int y = 0; y < m_srcH; ++y) { pushIfBg(0, y); pushIfBg(m_srcW - 1, y); }

    int dx[] = { 1, -1, 0, 0 };
    int dy[] = { 0, 0, 1, -1 };
    while (!q.empty())
    {
        int curr = q.front(); q.pop();
        int cx = curr % m_srcW, cy = curr / m_srcW;
        for (int i = 0; i < 4; ++i) pushIfBg(cx + dx[i], cy + dy[i]);
    }

    return true;
}

void HpBarClass::CreateGameOverTexture(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int killCount, bool isTimeOut)
{
    EnsureHpGdiplusStarted();

    const int W = 420, H = 170;
    Gdiplus::Bitmap bmp(W, H, PixelFormat32bppARGB);
    Gdiplus::Graphics g(&bmp);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));

    Gdiplus::SolidBrush bgBrush(Gdiplus::Color(180, 0, 0, 0));
    g.FillRectangle(&bgBrush, 0, 0, W, H);

    Gdiplus::FontFamily fontFamily(L"Arial");
    Gdiplus::Font titleFont(&fontFamily, 36.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
    Gdiplus::Font textFont(&fontFamily, 20.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);

    Gdiplus::StringFormat centerFmt;
    centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
    centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

    Gdiplus::SolidBrush redBrush(Gdiplus::Color(255, 220, 50, 50));
    Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));

    g.DrawString(L"GAME OVER", -1, &titleFont, Gdiplus::RectF(0.0f, 22.0f, (float)W, 48.0f), &centerFmt, &redBrush);

    wchar_t killBuf[64];
    swprintf_s(killBuf, L"Kills: %d", killCount);
    g.DrawString(killBuf, -1, &textFont, Gdiplus::RectF(0.0f, 80.0f, (float)W, 28.0f), &centerFmt, &whiteBrush);

    g.DrawString(L"Press R to Restart", -1, &textFont, Gdiplus::RectF(0.0f, 118.0f, (float)W, 28.0f), &centerFmt, &whiteBrush);

    Gdiplus::Rect lockRect(0, 0, W, H);
    Gdiplus::BitmapData bmpData;
    if (bmp.LockBits(&lockRect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData) == Gdiplus::Ok)
    {
        deviceContext->UpdateSubresource(m_gameOverTexture, 0, nullptr, bmpData.Scan0, bmpData.Stride, 0);
        bmp.UnlockBits(&bmpData);
    }

    int posX = (m_screenWidth - W) / 2;
    int posY = (m_screenHeight - H) / 2;
    UpdateQuad(m_gameOverVertexBuffer, posX, posY, (float)W, (float)H, deviceContext);

    m_cachedKillCount = killCount;
    m_cachedIsTimeOut = isTimeOut;
}

void HpBarClass::Update(float currentHp, float maxHp, ID3D11DeviceContext* deviceContext)
{
    if (!deviceContext || !m_hpTexture || m_rawHpData.empty()) return;

    if (currentHp != m_cachedHp)
    {
        m_cachedHp = currentHp;
        EnsureHpGdiplusStarted();

        const int dstW = 340, dstH = 76;
        std::vector<BYTE> dst(dstW * dstH * 4, 0);

        float hpRatio = std::max(0.0f, std::min(1.0f, currentHp / maxHp));
        int barStartX = 506, barEndX = 1915;
        int activeCutoffX = barStartX + (int)((barEndX - barStartX) * hpRatio);

        for (int dy = 0; dy < dstH; ++dy)
        {
            int sy = m_cropY + (dy * m_cropH) / dstH;
            for (int dx = 0; dx < dstW; ++dx)
            {
                int sx = m_cropX + (dx * m_cropW) / dstW;
                if (sx > 2008) continue;
                int sIdx = sy * m_srcW + sx;
                if (m_rawIsBg[sIdx]) continue;

                BYTE b = m_rawHpData[sIdx * 4 + 0];
                BYTE g = m_rawHpData[sIdx * 4 + 1];
                BYTE r = m_rawHpData[sIdx * 4 + 2];

                // Depleted bar slot beyond current HP
                if (sx >= barStartX && sx <= barEndX && sy >= 282 && sy <= 458)
                {
                    if (sx > activeCutoffX)
                    {
                        r = 25; g = 18; b = 18;
                    }
                }

                int dIdx = (dy * dstW + dx) * 4;
                dst[dIdx + 0] = b;
                dst[dIdx + 1] = g;
                dst[dIdx + 2] = r;
                dst[dIdx + 3] = 255;
            }
        }

        // Render anti-aliased numeric text "current / max" onto the health bar
        Gdiplus::Bitmap bmp(dstW, dstH, dstW * 4, PixelFormat32bppARGB, dst.data());
        Gdiplus::Graphics graphics(&bmp);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);

        Gdiplus::FontFamily uiFamily(L"Segoe UI");
        Gdiplus::Font hpFont(&uiFamily, 17.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::StringFormat centerFmt(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
        centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

        wchar_t txt[32];
        swprintf_s(txt, L"%d / %d", (int)currentHp, (int)maxHp);

        Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(220, 0, 0, 0));
        Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));

        graphics.DrawString(txt, -1, &hpFont, Gdiplus::RectF(79.0f, 25.0f, 246.0f, 34.0f), &centerFmt, &shadowBrush);
        graphics.DrawString(txt, -1, &hpFont, Gdiplus::RectF(78.0f, 24.0f, 246.0f, 34.0f), &centerFmt, &whiteBrush);

        deviceContext->UpdateSubresource(m_hpTexture, 0, nullptr, dst.data(), dstW * 4, 0);

        // Position HP Bar at bottom-left: posX = 25, posY = m_screenHeight - 95
        float uiW = 340.0f;
        float uiH = 76.0f;
        int posX = 25;
        int posY = m_screenHeight - 95;
        UpdateQuad(m_hpVertexBuffer, posX, posY, uiW, uiH, deviceContext);
    }
}

void HpBarClass::OnResize(int screenWidth, int screenHeight, ID3D11DeviceContext* deviceContext)
{
    m_screenWidth = screenWidth;
    m_screenHeight = screenHeight;

    int posX = (m_screenWidth - 420) / 2;
    int posY = (m_screenHeight - 170) / 2;
    UpdateQuad(m_gameOverVertexBuffer, posX, posY, 420.0f, 170.0f, deviceContext);

    float uiW = 340.0f;
    float uiH = 76.0f;
    int hpX = 25;
    int hpY = m_screenHeight - 95;
    UpdateQuad(m_hpVertexBuffer, hpX, hpY, uiW, uiH, deviceContext);
}

bool HpBarClass::UpdateQuad(ID3D11Buffer* vertexBuffer, int posX, int posY, float width, float height, ID3D11DeviceContext* deviceContext)
{
    float left = (float)(((m_screenWidth / 2) * -1) + posX);
    float right = left + width;
    float top = (float)((m_screenHeight / 2) - posY);
    float bottom = top - height;

    VertexType vertices[6];
    vertices[0].position = XMFLOAT3(left, top, 0.0f);
    vertices[0].texture = XMFLOAT2(0.0f, 0.0f);

    vertices[1].position = XMFLOAT3(right, bottom, 0.0f);
    vertices[1].texture = XMFLOAT2(1.0f, 1.0f);

    vertices[2].position = XMFLOAT3(left, bottom, 0.0f);
    vertices[2].texture = XMFLOAT2(0.0f, 1.0f);

    vertices[3].position = XMFLOAT3(left, top, 0.0f);
    vertices[3].texture = XMFLOAT2(0.0f, 0.0f);

    vertices[4].position = XMFLOAT3(right, top, 0.0f);
    vertices[4].texture = XMFLOAT2(1.0f, 0.0f);

    vertices[5].position = XMFLOAT3(right, bottom, 0.0f);
    vertices[5].texture = XMFLOAT2(1.0f, 1.0f);

    D3D11_MAPPED_SUBRESOURCE mappedResource;
    if (FAILED(deviceContext->Map(vertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource)))
        return false;

    memcpy(mappedResource.pData, vertices, sizeof(VertexType) * 6);
    deviceContext->Unmap(vertexBuffer, 0);
    return true;
}

bool HpBarClass::Render(ID3D11DeviceContext* deviceContext, XMMATRIX worldMatrix, XMMATRIX orthoMatrix, bool isGameOver, int killCount)
{
    if (!deviceContext || !m_textureShader || !m_hpTextureSRV)
        return false;

    // Update Game Over texture if state changed
    if (isGameOver && (m_cachedKillCount != killCount || m_cachedIsTimeOut != false))
    {
        CreateGameOverTexture(nullptr, deviceContext, killCount, false);
    }

    // Save previous Direct3D states
    ID3D11DepthStencilState* prevDepthState = nullptr;
    UINT prevStencilRef = 0;
    deviceContext->OMGetDepthStencilState(&prevDepthState, &prevStencilRef);

    ID3D11BlendState* prevBlendState = nullptr;
    float prevBlendFactor[4] = { 0.0f };
    UINT prevSampleMask = 0;
    deviceContext->OMGetBlendState(&prevBlendState, prevBlendFactor, &prevSampleMask);

    ID3D11RasterizerState* prevRasterState = nullptr;
    deviceContext->RSGetState(&prevRasterState);

    // Apply 2D UI states
    float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    deviceContext->OMSetDepthStencilState(m_depthDisabledStencilState, 1);
    deviceContext->OMSetBlendState(m_alphaBlendState, blendFactor, 0xffffffff);
    deviceContext->RSSetState(m_rasterState);

    unsigned int stride = sizeof(VertexType);
    unsigned int offset = 0;
    XMMATRIX baseViewMatrix = XMMatrixIdentity();

    // 1. Render HP Bar at Bottom-Left
    deviceContext->IASetVertexBuffers(0, 1, &m_hpVertexBuffer, &stride, &offset);
    deviceContext->IASetIndexBuffer(m_hpIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
    deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    m_textureShader->Render(
        deviceContext,
        6,
        worldMatrix,
        baseViewMatrix,
        orthoMatrix,
        m_hpTextureSRV
    );

    // 2. Render Game Over Banner if player is dead
    if (isGameOver && m_gameOverTextureSRV)
    {
        deviceContext->IASetVertexBuffers(0, 1, &m_gameOverVertexBuffer, &stride, &offset);
        deviceContext->IASetIndexBuffer(m_gameOverIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
        deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        m_textureShader->Render(
            deviceContext,
            6,
            worldMatrix,
            baseViewMatrix,
            orthoMatrix,
            m_gameOverTextureSRV
        );
    }

    // Restore previous states
    deviceContext->RSSetState(prevRasterState);
    if (prevRasterState) prevRasterState->Release();

    deviceContext->OMSetBlendState(prevBlendState, prevBlendFactor, prevSampleMask);
    if (prevBlendState) prevBlendState->Release();

    deviceContext->OMSetDepthStencilState(prevDepthState, prevStencilRef);
    if (prevDepthState) prevDepthState->Release();

    return true;
}
