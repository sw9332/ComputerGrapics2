#include "stdafx.h"
#include "textureclass.h"
#include "DDSTextureLoader.h"

using namespace DirectX;

TextureClass::TextureClass()
{
	m_texture = nullptr;
}

TextureClass::TextureClass(const TextureClass& other)
{
	(void)other;
	m_texture = nullptr;
}

TextureClass::~TextureClass()
{
	Shutdown();
}

bool TextureClass::Initialize(ID3D11Device* device, const WCHAR* filename)
{
	ID3D11DeviceContext* deviceContext = nullptr;
	if (device)
	{
		device->GetImmediateContext(&deviceContext);
	}

	HRESULT result = CreateDDSTextureFromFile(device, deviceContext, filename, nullptr, &m_texture);
	if (FAILED(result))
	{
		result = CreateDDSTextureFromFile(device, filename, nullptr, &m_texture);
		if (FAILED(result))
		{
			if (deviceContext) deviceContext->Release();
			return false;
		}
	}

	if (deviceContext)
	{
		deviceContext->Release();
		deviceContext = nullptr;
	}

	return true;
}

void TextureClass::Shutdown()
{
	if (m_texture)
	{
		m_texture->Release();
		m_texture = nullptr;
	}
}

ID3D11ShaderResourceView* TextureClass::GetTexture()
{
	return m_texture;
}
