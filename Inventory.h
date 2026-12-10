#include "bitmapclass.h"
#include "textureshaderclass.h"

class Inventory
{
public:
    Inventory();
    ~Inventory();

    bool Initialize(
        ID3D11Device* device,
        ID3D11DeviceContext* deviceContext,
        HWND hwnd,
        int screenWidth,
        int screenHeight);

    void Shutdown();
    void Render(
        DirectX::XMMATRIX viewMatrix,
        DirectX::XMMATRIX projectionMatrix);

    void Toggle();
    bool IsVisible() const;

private:
    ID3D11Device* m_device;
    ID3D11DeviceContext* m_deviceContext;

    BitmapClass* m_bitmap;
    TextureShaderClass* m_textureShader;

    bool m_isVisible;
    int m_screenWidth;
    int m_screenHeight;
};