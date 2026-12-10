#include "Inventory.h"

using namespace DirectX;

Inventory::Inventory()
{
    m_device = nullptr;
    m_deviceContext = nullptr;
    m_bitmap = nullptr;
    m_textureShader = nullptr;
    m_isVisible = true;
    m_screenWidth = 0;
    m_screenHeight = 0;
}

Inventory::~Inventory()
{
    Shutdown();
}

bool Inventory::Initialize(
    ID3D11Device* device,
    ID3D11DeviceContext* deviceContext,
    HWND hwnd,
    int screenWidth,
    int screenHeight)
{
    m_device = device;
    m_deviceContext = deviceContext;
    m_screenWidth = screenWidth;
    m_screenHeight = screenHeight;

    // 인벤토리 이미지 초기화
    m_bitmap = new BitmapClass();

    if (!m_bitmap->Initialize(
        device,
        screenWidth,
        screenHeight,
        L"data/UI/Inventory/InventoryUI.dds", 350, 120))
    {
        Shutdown();
        return false;
    }

    // 텍스처 셰이더 초기화
    m_textureShader = new TextureShaderClass();

    if (!m_textureShader->Initialize(device, hwnd))
    {
        Shutdown();
        return false;
    }

    return true;
}

void Inventory::Shutdown()
{
    if (m_textureShader)
    {
        m_textureShader->Shutdown();
        delete m_textureShader;
        m_textureShader = nullptr;
    }

    if (m_bitmap)
    {
        m_bitmap->Shutdown();
        delete m_bitmap;
        m_bitmap = nullptr;
    }
}

void Inventory::Toggle()
{
    m_isVisible = !m_isVisible;
}

bool Inventory::IsVisible() const
{
    return m_isVisible;
}


void Inventory::Render(
    XMMATRIX viewMatrix,
    XMMATRIX projectionMatrix)
{
    if (!m_isVisible || !m_bitmap || !m_textureShader)
        return;

    int x = (m_screenWidth - 350) / 2;
    int y = (m_screenHeight - 110);

    if (!m_bitmap->Render(m_deviceContext, x, y))
    {
        OutputDebugStringA("Inventory: Bitmap Render failed\n");
        return;
    }

    XMMATRIX worldMatrix = XMMatrixIdentity();
    XMMATRIX uiViewMatrix = XMMatrixIdentity();

    XMMATRIX uiProjectionMatrix = XMMatrixOrthographicLH(
        (float)m_screenWidth,
        (float)m_screenHeight,
        0.0f,
        100.0f
    );

    if (!m_textureShader->Render(
        m_deviceContext,
        m_bitmap->GetIndexCount(),
        worldMatrix,
        uiViewMatrix,
        uiProjectionMatrix,
        m_bitmap->GetTexture()))
    {
        OutputDebugStringA("Inventory: Texture Shader Render failed\n");
    }
}
