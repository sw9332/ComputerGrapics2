#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <d3dcompiler.h>
#include <vector>
#include "DDSTextureLoader.h"
#include "AlignedAllocationPolicy.h"

using namespace DirectX;

class Skybox : public AlignedAllocationPolicy<16>
{
private:
	struct Vertex
	{
		Vertex() : pos(0, 0, 0), texCoord(0, 0), normal(0, 0, 0) {}
		Vertex(float x, float y, float z, float u, float v, float nx, float ny, float nz)
			: pos(x, y, z), texCoord(u, v), normal(nx, ny, nz) {
		}

		XMFLOAT3 pos;
		XMFLOAT2 texCoord;
		XMFLOAT3 normal;
	};

	struct cbPerObject
	{
		XMMATRIX WVP;
		XMMATRIX World;
	};

public:
	Skybox();
	Skybox(const Skybox& other);
	~Skybox();

	// GraphicsClass::Initialize 에서 호출
	bool Initialize(ID3D11Device* device, const wchar_t* shaderFilename, const wchar_t* textureFilename, int latLines = 10, int longLines = 10);

	// GraphicsClass::Render (또는 Frame) 에서 호출 (위치 갱신 + 렌더링 동시 처리)
	void Render(ID3D11DeviceContext* devCon, CXMMATRIX viewMatrix, CXMMATRIX projMatrix, XMFLOAT3 camPos);
	void Render(ID3D11DeviceContext* devCon, CXMMATRIX viewMatrix, CXMMATRIX projMatrix, FXMVECTOR camPos);

	// GraphicsClass::Shutdown 에서 호출
	void Shutdown();

	int GetFaceCount() const { return NumSphereFaces; }

private:
	void CreateSphere(ID3D11Device* device, int LatLines, int LongLines);

private:
	ID3D11Buffer* sphereIndexBuffer;
	ID3D11Buffer* sphereVertBuffer;
	ID3D11Buffer* cbPerObjectBuffer;

	ID3D11VertexShader* SKYMAP_VS;
	ID3D11PixelShader* SKYMAP_PS;
	ID3D10Blob* SKYMAP_VS_Buffer;
	ID3D10Blob* SKYMAP_PS_Buffer;

	ID3D11InputLayout* vertLayout;
	ID3D11ShaderResourceView* smrv;
	ID3D11SamplerState* samplerState;

	ID3D11DepthStencilState* DSLessEqual;
	ID3D11RasterizerState* RSCullNone;

	int NumSphereVertices;
	int NumSphereFaces;

	XMMATRIX sphereWorld;
};