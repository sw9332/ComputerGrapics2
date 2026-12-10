///////////////////////////////////////////////////////////////////////////////
// Filename: textclass.cpp
///////////////////////////////////////////////////////////////////////////////
#include "textclass.h"
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

namespace
{
	void EnsureGdiplusStarted()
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

	void AddRoundedRectPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h, float r)
	{
		float d = r * 2.0f;
		path.AddArc(x, y, d, d, 180.0f, 90.0f);
		path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
		path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
		path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
		path.CloseFigure();
	}
}

TextClass::TextClass()
{
	m_Font = nullptr;
	m_FontShader = nullptr;
	m_screenWidth = 0;
	m_screenHeight = 0;
	m_baseViewMatrix = XMMatrixIdentity();

	for (int i = 0; i < NUM_SENTENCES; ++i)
	{
		m_sentences[i] = nullptr;
		m_shadowSentences[i] = nullptr;
	}

	m_depthDisabledStencilState = nullptr;
	m_alphaEnableBlendingState = nullptr;
	m_rasterState = nullptr;

	m_textureShader = nullptr;
	m_sceneInfoTexture = nullptr;
	m_sceneInfoSRV = nullptr;
	m_sceneInfoVertexBuffer = nullptr;
	m_sceneInfoIndexBuffer = nullptr;
	m_cachedFps = -1;
	m_cachedCpu = -1.0f;
	m_cachedPolygons = -1;
	m_cachedObjects = -1;
	m_cachedWidth = -1;
	m_cachedHeight = -1;
}

TextClass::TextClass(const TextClass& other)
{
}

TextClass::~TextClass()
{
}

bool TextClass::Initialize(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, 
	int screenWidth, int screenHeight, XMMATRIX baseViewMatrix)
{
	bool result;

	m_screenWidth = screenWidth;
	m_screenHeight = screenHeight;
	m_baseViewMatrix = baseViewMatrix;

	// Create and initialize FontClass
	m_Font = new FontClass;
	if (!m_Font)
	{
		return false;
	}

	result = m_Font->Initialize(device, L"./data/fontdata.txt", L"./data/font.dds");
	if (!result)
	{
		MessageBox(hwnd, L"Could not initialize the font object.", L"Error", MB_OK);
		return false;
	}

	// Create and initialize FontShaderClass
	m_FontShader = new FontShaderClass;
	if (!m_FontShader)
	{
		return false;
	}

	result = m_FontShader->Initialize(device, hwnd);
	if (!result)
	{
		MessageBox(hwnd, L"Could not initialize the font shader object.", L"Error", MB_OK);
		return false;
	}

	// Create depth-disabled stencil state for 2D UI rendering
	D3D11_DEPTH_STENCIL_DESC depthDisabledDesc = {};
	depthDisabledDesc.DepthEnable = false;
	depthDisabledDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	depthDisabledDesc.DepthFunc = D3D11_COMPARISON_ALWAYS;
	depthDisabledDesc.StencilEnable = false;

	HRESULT hr = device->CreateDepthStencilState(&depthDisabledDesc, &m_depthDisabledStencilState);
	if (FAILED(hr))
	{
		return false;
	}

	// Create alpha blending state for font transparency
	D3D11_BLEND_DESC blendDesc = {};
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	hr = device->CreateBlendState(&blendDesc, &m_alphaEnableBlendingState);
	if (FAILED(hr))
	{
		return false;
	}

	// Create rasterizer state with CULL_NONE for 2D UI
	D3D11_RASTERIZER_DESC rasterDesc = {};
	rasterDesc.AntialiasedLineEnable = false;
	rasterDesc.CullMode = D3D11_CULL_NONE;
	rasterDesc.DepthBias = 0;
	rasterDesc.DepthBiasClamp = 0.0f;
	rasterDesc.DepthClipEnable = false;
	rasterDesc.FillMode = D3D11_FILL_SOLID;
	rasterDesc.FrontCounterClockwise = false;
	rasterDesc.MultisampleEnable = false;
	rasterDesc.ScissorEnable = false;
	rasterDesc.SlopeScaledDepthBias = 0.0f;

	hr = device->CreateRasterizerState(&rasterDesc, &m_rasterState);
	if (FAILED(hr))
	{
		return false;
	}

	// Initialize both foreground and shadow sentences
	for (int i = 0; i < NUM_SENTENCES; ++i)
	{
		result = InitializeSentence(&m_sentences[i], 64, device);
		if (!result)
		{
			return false;
		}

		result = InitializeSentence(&m_shadowSentences[i], 64, device);
		if (!result)
		{
			return false;
		}
	}

	// Initialize TextureShaderClass for Scene Info Box
	m_textureShader = new TextureShaderClass;
	if (!m_textureShader)
	{
		return false;
	}
	result = m_textureShader->Initialize(device, hwnd);
	if (!result)
	{
		return false;
	}

	// Create Scene Info Box Texture (264 x 180)
	const int boxW = 264;
	const int boxH = 180;
	D3D11_TEXTURE2D_DESC sceneTexDesc = {};
	sceneTexDesc.Width = boxW;
	sceneTexDesc.Height = boxH;
	sceneTexDesc.MipLevels = 1;
	sceneTexDesc.ArraySize = 1;
	sceneTexDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	sceneTexDesc.SampleDesc.Count = 1;
	sceneTexDesc.Usage = D3D11_USAGE_DEFAULT;
	sceneTexDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

	HRESULT hrScene = device->CreateTexture2D(&sceneTexDesc, nullptr, &m_sceneInfoTexture);
	if (SUCCEEDED(hrScene))
	{
		D3D11_SHADER_RESOURCE_VIEW_DESC sceneSrvDesc = {};
		sceneSrvDesc.Format = sceneTexDesc.Format;
		sceneSrvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		sceneSrvDesc.Texture2D.MipLevels = 1;
		device->CreateShaderResourceView(m_sceneInfoTexture, &sceneSrvDesc, &m_sceneInfoSRV);
	}

	D3D11_BUFFER_DESC sceneVbDesc = {};
	sceneVbDesc.Usage = D3D11_USAGE_DYNAMIC;
	sceneVbDesc.ByteWidth = sizeof(VertexType) * 6;
	sceneVbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	sceneVbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	device->CreateBuffer(&sceneVbDesc, nullptr, &m_sceneInfoVertexBuffer);

	unsigned long sceneIndices[6] = { 0, 1, 2, 3, 4, 5 };
	D3D11_BUFFER_DESC sceneIbDesc = {};
	sceneIbDesc.Usage = D3D11_USAGE_DEFAULT;
	sceneIbDesc.ByteWidth = sizeof(unsigned long) * 6;
	sceneIbDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	D3D11_SUBRESOURCE_DATA sceneIndexData = {};
	sceneIndexData.pSysMem = sceneIndices;
	device->CreateBuffer(&sceneIbDesc, &sceneIndexData, &m_sceneInfoIndexBuffer);

	UpdateSceneInfoQuad(deviceContext);

	// Initialize default text labels
	SetFps(60, deviceContext);
	SetCpu(0.0f, deviceContext);
	SetPolygons(0, deviceContext);
	SetObjects(0, deviceContext);
	SetScreenSize(screenWidth, screenHeight, deviceContext);

	return true;
}

void TextClass::Shutdown()
{
	if (m_sceneInfoIndexBuffer)
	{
		m_sceneInfoIndexBuffer->Release();
		m_sceneInfoIndexBuffer = nullptr;
	}

	if (m_sceneInfoVertexBuffer)
	{
		m_sceneInfoVertexBuffer->Release();
		m_sceneInfoVertexBuffer = nullptr;
	}

	if (m_sceneInfoSRV)
	{
		m_sceneInfoSRV->Release();
		m_sceneInfoSRV = nullptr;
	}

	if (m_sceneInfoTexture)
	{
		m_sceneInfoTexture->Release();
		m_sceneInfoTexture = nullptr;
	}

	if (m_textureShader)
	{
		m_textureShader->Shutdown();
		delete m_textureShader;
		m_textureShader = nullptr;
	}

	for (int i = 0; i < NUM_SENTENCES; ++i)
	{
		ReleaseSentence(&m_sentences[i]);
		ReleaseSentence(&m_shadowSentences[i]);
	}

	if (m_rasterState)
	{
		m_rasterState->Release();
		m_rasterState = nullptr;
	}

	if (m_depthDisabledStencilState)
	{
		m_depthDisabledStencilState->Release();
		m_depthDisabledStencilState = nullptr;
	}

	if (m_alphaEnableBlendingState)
	{
		m_alphaEnableBlendingState->Release();
		m_alphaEnableBlendingState = nullptr;
	}

	if (m_FontShader)
	{
		m_FontShader->Shutdown();
		delete m_FontShader;
		m_FontShader = nullptr;
	}

	if (m_Font)
	{
		m_Font->Shutdown();
		delete m_Font;
		m_Font = nullptr;
	}
}

bool TextClass::Render(ID3D11DeviceContext* deviceContext, XMMATRIX worldMatrix, XMMATRIX orthoMatrix)
{
	if (!deviceContext)
		return false;

	// Save previous Direct3D states
	ID3D11DepthStencilState* prevDepthState = nullptr;
	UINT prevStencilRef = 0;
	deviceContext->OMGetDepthStencilState(&prevDepthState, &prevStencilRef);

	ID3D11BlendState* prevBlendState = nullptr;
	float prevBlendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	UINT prevSampleMask = 0;
	deviceContext->OMGetBlendState(&prevBlendState, prevBlendFactor, &prevSampleMask);

	ID3D11RasterizerState* prevRasterState = nullptr;
	deviceContext->RSGetState(&prevRasterState);

	// Apply 2D UI states
	float blendFactor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	if (m_alphaEnableBlendingState)
	{
		deviceContext->OMSetBlendState(m_alphaEnableBlendingState, blendFactor, 0xffffffff);
	}
	if (m_depthDisabledStencilState)
	{
		deviceContext->OMSetDepthStencilState(m_depthDisabledStencilState, 1);
	}
	if (m_rasterState)
	{
		deviceContext->RSSetState(m_rasterState);
	}

	bool result = true;

	// 1. Render Scene Info Box at Top-Left via TextureShaderClass
	if (m_sceneInfoSRV && m_textureShader)
	{
		unsigned int stride = sizeof(VertexType);
		unsigned int offset = 0;
		deviceContext->IASetVertexBuffers(0, 1, &m_sceneInfoVertexBuffer, &stride, &offset);
		deviceContext->IASetIndexBuffer(m_sceneInfoIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
		deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

		m_textureShader->Render(
			deviceContext,
			6,
			worldMatrix,
			m_baseViewMatrix,
			orthoMatrix,
			m_sceneInfoSRV
		);
	}

	// Restore previous Direct3D states
	deviceContext->RSSetState(prevRasterState);
	if (prevRasterState)
	{
		prevRasterState->Release();
	}

	deviceContext->OMSetDepthStencilState(prevDepthState, prevStencilRef);
	if (prevDepthState)
	{
		prevDepthState->Release();
	}

	deviceContext->OMSetBlendState(prevBlendState, prevBlendFactor, prevSampleMask);
	if (prevBlendState)
	{
		prevBlendState->Release();
	}

	return result;
}

void TextClass::UpdateSceneInfoQuad(ID3D11DeviceContext* deviceContext)
{
	if (!m_sceneInfoVertexBuffer || !deviceContext)
		return;

	const float boxW = 264.0f;
	const float boxH = 180.0f;
	const int posX = 20;
	const int posY = 20;

	float drawX = (float)(((m_screenWidth / 2) * -1) + posX);
	float drawY = (float)((m_screenHeight / 2) - posY);

	VertexType vertices[6];
	vertices[0].position = XMFLOAT3(drawX, drawY, 0.0f);
	vertices[0].texture = XMFLOAT2(0.0f, 0.0f);
	vertices[1].position = XMFLOAT3(drawX + boxW, drawY - boxH, 0.0f);
	vertices[1].texture = XMFLOAT2(1.0f, 1.0f);
	vertices[2].position = XMFLOAT3(drawX, drawY - boxH, 0.0f);
	vertices[2].texture = XMFLOAT2(0.0f, 1.0f);

	vertices[3].position = XMFLOAT3(drawX, drawY, 0.0f);
	vertices[3].texture = XMFLOAT2(0.0f, 0.0f);
	vertices[4].position = XMFLOAT3(drawX + boxW, drawY, 0.0f);
	vertices[4].texture = XMFLOAT2(1.0f, 0.0f);
	vertices[5].position = XMFLOAT3(drawX + boxW, drawY - boxH, 0.0f);
	vertices[5].texture = XMFLOAT2(1.0f, 1.0f);

	D3D11_MAPPED_SUBRESOURCE mapped;
	HRESULT hr = deviceContext->Map(m_sceneInfoVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped);
	if (SUCCEEDED(hr))
	{
		memcpy(mapped.pData, vertices, sizeof(VertexType) * 6);
		deviceContext->Unmap(m_sceneInfoVertexBuffer, 0);
	}
}

void TextClass::CreateSceneInfoBoxTexture(ID3D11DeviceContext* deviceContext)
{
	if (!m_sceneInfoTexture || !deviceContext)
		return;

	EnsureGdiplusStarted();

	const int W = 264;
	const int H = 180;

	Gdiplus::Bitmap bmp(W, H, PixelFormat32bppARGB);
	Gdiplus::Graphics g(&bmp);
	g.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
	g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
	g.Clear(Gdiplus::Color(0, 0, 0, 0));

	Gdiplus::GraphicsPath outerPath;
	AddRoundedRectPath(outerPath, 2.0f, 2.0f, (float)(W - 4), (float)(H - 4), 10.0f);
	Gdiplus::SolidBrush bgBrush(Gdiplus::Color(220, 14, 14, 20));
	g.FillPath(&bgBrush, &outerPath);

	Gdiplus::Pen goldPen(Gdiplus::Color(245, 200, 160, 60), 1.8f);
	g.DrawPath(&goldPen, &outerPath);

	Gdiplus::GraphicsPath innerPath;
	AddRoundedRectPath(innerPath, 5.5f, 5.5f, (float)(W - 11), (float)(H - 11), 7.5f);
	Gdiplus::Pen darkGoldPen(Gdiplus::Color(180, 110, 85, 30), 1.0f);
	g.DrawPath(&darkGoldPen, &innerPath);

	Gdiplus::FontFamily uiFamily(L"Segoe UI");
	Gdiplus::Font hdrFont(&uiFamily, 16.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
	Gdiplus::Font statFont(&uiFamily, 15.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

	Gdiplus::StringFormat centerFmt(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
	centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);
	centerFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

	Gdiplus::StringFormat leftFmt(Gdiplus::StringFormatFlagsNoWrap | Gdiplus::StringFormatFlagsNoClip);
	leftFmt.SetAlignment(Gdiplus::StringAlignmentNear);
	leftFmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);

	Gdiplus::SolidBrush shadowBrush(Gdiplus::Color(220, 0, 0, 0));
	Gdiplus::SolidBrush goldBrush(Gdiplus::Color(255, 248, 214, 100));
	Gdiplus::SolidBrush textBrush(Gdiplus::Color(255, 240, 238, 232));

	const wchar_t wHdr[] = L"[ Scene Info ]";
	Gdiplus::RectF rcHdrShadow(1.0f, 8.0f, (float)W, 26.0f);
	Gdiplus::RectF rcHdr(0.0f, 7.0f, (float)W, 26.0f);
	g.DrawString(wHdr, -1, &hdrFont, rcHdrShadow, &centerFmt, &shadowBrush);
	g.DrawString(wHdr, -1, &hdrFont, rcHdr, &centerFmt, &goldBrush);

	Gdiplus::Pen sepPen(Gdiplus::Color(200, 130, 100, 40), 1.0f);
	g.DrawLine(&sepPen, 16.0f, 36.0f, (float)(W - 16), 36.0f);

	wchar_t lines[5][64];
	swprintf_s(lines[0], L"FPS : %d", m_cachedFps);
	swprintf_s(lines[1], L"CPU : %.1f %%", m_cachedCpu);
	swprintf_s(lines[2], L"Polygons : %d", m_cachedPolygons);
	swprintf_s(lines[3], L"Objects : %d", m_cachedObjects);
	swprintf_s(lines[4], L"Screen : %d x %d", m_cachedWidth, m_cachedHeight);

	const float yOffsets[5] = { 42.0f, 67.0f, 92.0f, 117.0f, 142.0f };
	for (int i = 0; i < 5; ++i)
	{
		Gdiplus::RectF rcShadow(21.0f, yOffsets[i] + 1.0f, (float)(W - 32), 26.0f);
		Gdiplus::RectF rcText(20.0f, yOffsets[i], (float)(W - 32), 26.0f);
		g.DrawString(lines[i], -1, &statFont, rcShadow, &leftFmt, &shadowBrush);
		g.DrawString(lines[i], -1, &statFont, rcText, &leftFmt, &textBrush);
	}

	Gdiplus::Rect lockRect(0, 0, W, H);
	Gdiplus::BitmapData bmpData;
	if (bmp.LockBits(&lockRect, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bmpData) == Gdiplus::Ok)
	{
		deviceContext->UpdateSubresource(m_sceneInfoTexture, 0, nullptr, bmpData.Scan0, bmpData.Stride, 0);
		bmp.UnlockBits(&bmpData);
	}
}

bool TextClass::SetFps(int fps, ID3D11DeviceContext* deviceContext)
{
	if (m_cachedFps != fps)
	{
		m_cachedFps = fps;
		CreateSceneInfoBoxTexture(deviceContext);
	}
	return true;
}

bool TextClass::SetCpu(float cpu, ID3D11DeviceContext* deviceContext)
{
	if (m_cachedCpu != cpu)
	{
		m_cachedCpu = cpu;
		CreateSceneInfoBoxTexture(deviceContext);
	}
	return true;
}

bool TextClass::SetPolygons(int count, ID3D11DeviceContext* deviceContext)
{
	if (m_cachedPolygons != count)
	{
		m_cachedPolygons = count;
		CreateSceneInfoBoxTexture(deviceContext);
	}
	return true;
}

bool TextClass::SetObjects(int count, ID3D11DeviceContext* deviceContext)
{
	if (m_cachedObjects != count)
	{
		m_cachedObjects = count;
		CreateSceneInfoBoxTexture(deviceContext);
	}
	return true;
}

bool TextClass::SetScreenSize(int width, int height, ID3D11DeviceContext* deviceContext)
{
	bool changed = false;
	if (m_cachedWidth != width || m_cachedHeight != height)
	{
		m_cachedWidth = width;
		m_cachedHeight = height;
		changed = true;
	}
	if (m_screenWidth != width || m_screenHeight != height)
	{
		m_screenWidth = width;
		m_screenHeight = height;
		UpdateSceneInfoQuad(deviceContext);
	}
	if (changed)
	{
		CreateSceneInfoBoxTexture(deviceContext);
	}
	return true;
}

bool TextClass::UpdateSceneInfo(int fps, float cpu, int polygons, int objects, int width, int height, ID3D11DeviceContext* deviceContext)
{
	bool changed = false;
	if (m_cachedFps != fps) { m_cachedFps = fps; changed = true; }
	if (m_cachedCpu != cpu) { m_cachedCpu = cpu; changed = true; }
	if (m_cachedPolygons != polygons) { m_cachedPolygons = polygons; changed = true; }
	if (m_cachedObjects != objects) { m_cachedObjects = objects; changed = true; }
	if (m_cachedWidth != width || m_cachedHeight != height)
	{
		m_cachedWidth = width;
		m_cachedHeight = height;
		changed = true;
	}

	if (m_screenWidth != width || m_screenHeight != height)
	{
		m_screenWidth = width;
		m_screenHeight = height;
		UpdateSceneInfoQuad(deviceContext);
	}

	if (changed)
	{
		CreateSceneInfoBoxTexture(deviceContext);
	}

	return true;
}

bool TextClass::InitializeSentence(SentenceType** sentence, int maxLength, ID3D11Device* device)
{
	VertexType* vertices;
	unsigned long* indices;
	D3D11_BUFFER_DESC vertexBufferDesc, indexBufferDesc;
	D3D11_SUBRESOURCE_DATA vertexData, indexData;
	HRESULT result;
	int i;

	*sentence = new SentenceType;
	if (!*sentence)
	{
		return false;
	}

	(*sentence)->vertexBuffer = nullptr;
	(*sentence)->indexBuffer = nullptr;
	(*sentence)->maxLength = maxLength;
	(*sentence)->vertexCount = 6 * maxLength;
	(*sentence)->indexCount = (*sentence)->vertexCount;
	(*sentence)->customTexture = nullptr;

	vertices = new VertexType[(*sentence)->vertexCount];
	if (!vertices)
	{
		return false;
	}

	indices = new unsigned long[(*sentence)->indexCount];
	if (!indices)
	{
		delete[] vertices;
		return false;
	}

	memset(vertices, 0, (sizeof(VertexType) * (*sentence)->vertexCount));

	for (i = 0; i < (*sentence)->indexCount; i++)
	{
		indices[i] = i;
	}

	vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * (*sentence)->vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	vertexBufferDesc.MiscFlags = 0;
	vertexBufferDesc.StructureByteStride = 0;

	vertexData.pSysMem = vertices;
	vertexData.SysMemPitch = 0;
	vertexData.SysMemSlicePitch = 0;

	result = device->CreateBuffer(&vertexBufferDesc, &vertexData, &(*sentence)->vertexBuffer);
	if (FAILED(result))
	{
		delete[] vertices;
		delete[] indices;
		return false;
	}

	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * (*sentence)->indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	indexBufferDesc.CPUAccessFlags = 0;
	indexBufferDesc.MiscFlags = 0;
	indexBufferDesc.StructureByteStride = 0;

	indexData.pSysMem = indices;
	indexData.SysMemPitch = 0;
	indexData.SysMemSlicePitch = 0;

	result = device->CreateBuffer(&indexBufferDesc, &indexData, &(*sentence)->indexBuffer);
	if (FAILED(result))
	{
		delete[] vertices;
		delete[] indices;
		return false;
	}

	delete[] vertices;
	delete[] indices;

	return true;
}

bool TextClass::UpdateSentence(SentenceType* sentence, const char* text, int positionX, int positionY, 
	float red, float green, float blue, ID3D11DeviceContext* deviceContext)
{
	int numLetters;
	VertexType* vertices;
	float drawX, drawY;
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	VertexType* verticesPtr;

	if (!sentence || !text || !deviceContext)
	{
		return false;
	}

	sentence->red = red;
	sentence->green = green;
	sentence->blue = blue;

	numLetters = (int)strlen(text);
	if (numLetters > sentence->maxLength)
	{
		return false;
	}

	vertices = new VertexType[sentence->vertexCount];
	if (!vertices)
	{
		return false;
	}

	memset(vertices, 0, (sizeof(VertexType) * sentence->vertexCount));

	drawX = (float)(((m_screenWidth / 2) * -1) + positionX);
	drawY = (float)((m_screenHeight / 2) - positionY);

	m_Font->BuildVertexArray((void*)vertices, text, drawX, drawY);

	result = deviceContext->Map(sentence->vertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result))
	{
		delete[] vertices;
		return false;
	}

	verticesPtr = (VertexType*)mappedResource.pData;
	memcpy(verticesPtr, (void*)vertices, (sizeof(VertexType) * sentence->vertexCount));

	deviceContext->Unmap(sentence->vertexBuffer, 0);

	delete[] vertices;
	return true;
}

void TextClass::ReleaseSentence(SentenceType** sentence)
{
	if (*sentence)
	{
		if ((*sentence)->vertexBuffer)
		{
			(*sentence)->vertexBuffer->Release();
			(*sentence)->vertexBuffer = nullptr;
		}

		if ((*sentence)->indexBuffer)
		{
			(*sentence)->indexBuffer->Release();
			(*sentence)->indexBuffer = nullptr;
		}

		delete *sentence;
		*sentence = nullptr;
	}
}

bool TextClass::RenderSentence(ID3D11DeviceContext* deviceContext, SentenceType* sentence, 
	XMMATRIX worldMatrix, XMMATRIX orthoMatrix)
{
	unsigned int stride, offset;
	XMFLOAT4 pixelColor;
	bool result;

	if (!sentence || !deviceContext || !m_FontShader || !m_Font)
	{
		return false;
	}

	stride = sizeof(VertexType); 
	offset = 0;

	deviceContext->IASetVertexBuffers(0, 1, &sentence->vertexBuffer, &stride, &offset);
	deviceContext->IASetIndexBuffer(sentence->indexBuffer, DXGI_FORMAT_R32_UINT, 0);
	deviceContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	pixelColor = XMFLOAT4(sentence->red, sentence->green, sentence->blue, 1.0f);

	ID3D11ShaderResourceView* tex = sentence->customTexture ? sentence->customTexture : m_Font->GetTexture();

	result = m_FontShader->Render(
		deviceContext,
		sentence->indexCount,
		worldMatrix,
		m_baseViewMatrix, 
		orthoMatrix,
		tex,
		pixelColor
	);

	return result;
}
