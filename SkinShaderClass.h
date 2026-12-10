#pragma once

#include <d3d11.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <fstream>
#include <vector>

using namespace DirectX;

#ifndef NUM_LIGHTS
#define NUM_LIGHTS 16
#endif

#ifndef MAX_SKIN_BONES
#define MAX_SKIN_BONES 64
#endif

class SkinShaderClass
{
private:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
	};

	struct BoneBufferType
	{
		XMFLOAT4X4 boneMatrices[MAX_SKIN_BONES];
	};

	struct LightPositionBufferType
	{
		XMFLOAT4 lightPosition[NUM_LIGHTS];
	};

	struct LightColorBufferType
	{
		XMFLOAT4 diffuseColor[NUM_LIGHTS];
	};

public:
	SkinShaderClass();
	~SkinShaderClass();

	bool Initialize(ID3D11Device* device, HWND hwnd);
	void Shutdown();
	bool Render(
		ID3D11DeviceContext* deviceContext,
		int indexCount,
		XMMATRIX worldMatrix,
		XMMATRIX viewMatrix,
		XMMATRIX projectionMatrix,
		ID3D11ShaderResourceView* diffuseTexture,
		ID3D11ShaderResourceView* normalTexture,
		XMFLOAT4 diffuseColor[],
		XMFLOAT4 lightPosition[],
		const std::vector<XMFLOAT4X4>& boneMatrices);

private:
	bool InitializeShader(ID3D11Device* device, HWND hwnd, const WCHAR* fileName);
	void ShutdownShader();
	void OutputShaderErrorMessage(ID3D10Blob* errorMessage, HWND hwnd, const WCHAR* shaderFilename);

	bool SetShaderParameters(
		ID3D11DeviceContext* deviceContext,
		XMMATRIX worldMatrix,
		XMMATRIX viewMatrix,
		XMMATRIX projectionMatrix,
		ID3D11ShaderResourceView* diffuseTexture,
		ID3D11ShaderResourceView* normalTexture,
		XMFLOAT4 diffuseColor[],
		XMFLOAT4 lightPosition[],
		const std::vector<XMFLOAT4X4>& boneMatrices);

	void RenderShader(ID3D11DeviceContext* deviceContext, int indexCount);

private:
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	ID3D11SamplerState* m_sampleState = nullptr;
	ID3D11Buffer* m_matrixBuffer = nullptr;
	ID3D11Buffer* m_boneBuffer = nullptr;
	ID3D11Buffer* m_lightColorBuffer = nullptr;
	ID3D11Buffer* m_lightPositionBuffer = nullptr;
};
