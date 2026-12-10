#include "stdafx.h"
#include "TextureArrayClass.h"

TextureArrayClass::TextureArrayClass()
{
	m_textures[0] = nullptr;
	m_textures[1] = nullptr;
	m_textures[2] = nullptr;
	m_textures[3] = nullptr;
}

TextureArrayClass::TextureArrayClass(const TextureArrayClass& other)
{
	(void)other;
	m_textures[0] = nullptr;
	m_textures[1] = nullptr;
	m_textures[2] = nullptr;
	m_textures[3] = nullptr;
}

TextureArrayClass::~TextureArrayClass()
{
	Shutdown();
}

bool TextureArrayClass::Initialize(ID3D11Device* device, const WCHAR* filename1, const WCHAR* filename2)
{
	ID3D11DeviceContext* deviceContext = nullptr;
	if (device)
	{
		device->GetImmediateContext(&deviceContext);
	}

	// Load first texture with auto-gen mipmap support
	HRESULT hr1 = CreateDDSTextureFromFile(device, deviceContext, filename1, nullptr, &m_textures[0]);
	if (FAILED(hr1))
	{
		hr1 = CreateDDSTextureFromFile(device, filename1, nullptr, &m_textures[0]);
		if (FAILED(hr1))
		{
			if (deviceContext) deviceContext->Release();
			return false;
		}
	}

	// Load second texture with auto-gen mipmap support
	HRESULT hr2 = CreateDDSTextureFromFile(device, deviceContext, filename2, nullptr, &m_textures[1]);
	if (FAILED(hr2))
	{
		hr2 = CreateDDSTextureFromFile(device, filename2, nullptr, &m_textures[1]);
		if (FAILED(hr2))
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

bool TextureArrayClass::Initialize(ID3D11Device* device, const WCHAR* filename1, const WCHAR* filename2, const WCHAR* filename3)
{
	if (!Initialize(device, filename1, filename2))
		return false;

	ID3D11DeviceContext* deviceContext = nullptr;
	if (device)
		device->GetImmediateContext(&deviceContext);

	HRESULT hr3 = CreateDDSTextureFromFile(device, deviceContext, filename3, nullptr, &m_textures[2]);
	if (FAILED(hr3))
	{
		hr3 = CreateDDSTextureFromFile(device, filename3, nullptr, &m_textures[2]);
		if (FAILED(hr3))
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

bool TextureArrayClass::Initialize(ID3D11Device* device, const WCHAR* filename1, const WCHAR* filename2, const WCHAR* filename3, const WCHAR* filename4)
{
	if (!Initialize(device, filename1, filename2, filename3))
		return false;

	ID3D11DeviceContext* deviceContext = nullptr;
	if (device)
		device->GetImmediateContext(&deviceContext);

	HRESULT hr4 = CreateDDSTextureFromFile(device, deviceContext, filename4, nullptr, &m_textures[3]);
	if (FAILED(hr4))
	{
		hr4 = CreateDDSTextureFromFile(device, filename4, nullptr, &m_textures[3]);
		if (FAILED(hr4))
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

void TextureArrayClass::Shutdown()
{
	for (int i = 0; i < 4; ++i)
	{
		if (m_textures[i])
		{
			m_textures[i]->Release();
			m_textures[i] = nullptr;
		}
	}
}

ID3D11ShaderResourceView** TextureArrayClass::GetTextureArray()
{
	return m_textures;
}
