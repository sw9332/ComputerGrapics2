#pragma once

#ifndef NUM_LIGHTS
#define NUM_LIGHTS 16
#endif

class BumpMapShaderClass
{
private:
	struct MatrixBufferType
	{
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
	};

	struct LightBufferType
	{
		XMFLOAT4 diffuseColor;
		XMFLOAT3 lightDirection;
		float padding;

		float diffuseStrength;
		float specularStrength;
		XMFLOAT2 padding2;

		XMFLOAT4 lightControls;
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
	BumpMapShaderClass();
	BumpMapShaderClass(const BumpMapShaderClass&);
	~BumpMapShaderClass();

	bool Initialize(ID3D11Device*, HWND);
	void Shutdown();
	bool Render(ID3D11DeviceContext*, int, XMMATRIX, XMMATRIX, XMMATRIX, ID3D11ShaderResourceView**, XMFLOAT3, XMFLOAT4, float, float, XMFLOAT4, XMFLOAT4 diffuseColors[] = nullptr, XMFLOAT4 lightPositions[] = nullptr);
	bool RenderInstanced(ID3D11DeviceContext*, int, int, ID3D11Buffer*, UINT, XMMATRIX, XMMATRIX, ID3D11ShaderResourceView**, XMFLOAT3, XMFLOAT4, float, float, XMFLOAT4, XMFLOAT4 diffuseColors[] = nullptr, XMFLOAT4 lightPositions[] = nullptr);

private:
	bool InitializeShader(ID3D11Device*, HWND, const WCHAR*);
	void ShutdownShader();
	void OutputShaderErrorMessage(ID3D10Blob*, HWND, const WCHAR*);

	bool SetShaderParameters(ID3D11DeviceContext*, XMMATRIX, XMMATRIX, XMMATRIX, ID3D11ShaderResourceView**, XMFLOAT3, XMFLOAT4, float, float, XMFLOAT4, XMFLOAT4 diffuseColors[], XMFLOAT4 lightPositions[]);
	void RenderShader(ID3D11DeviceContext*, int);
	void RenderInstancedShader(ID3D11DeviceContext*, int, int, ID3D11Buffer*, UINT);

private:
	ID3D11VertexShader* m_vertexShader = nullptr;
	ID3D11VertexShader* m_instancedVertexShader = nullptr;
	ID3D11PixelShader* m_pixelShader = nullptr;
	ID3D11InputLayout* m_layout = nullptr;
	ID3D11InputLayout* m_instancedLayout = nullptr;
	ID3D11Buffer* m_matrixBuffer = nullptr;
	ID3D11SamplerState* m_sampleState = nullptr;
	ID3D11Buffer* m_lightBuffer = nullptr;
	ID3D11Buffer* m_lightPositionBuffer = nullptr;
	ID3D11Buffer* m_lightColorBuffer = nullptr;
};
