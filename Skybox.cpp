#include "Skybox.h"

Skybox::Skybox()
	: sphereIndexBuffer(nullptr), sphereVertBuffer(nullptr), cbPerObjectBuffer(nullptr),
	SKYMAP_VS(nullptr), SKYMAP_PS(nullptr), SKYMAP_VS_Buffer(nullptr), SKYMAP_PS_Buffer(nullptr),
	vertLayout(nullptr), smrv(nullptr), samplerState(nullptr),
	DSLessEqual(nullptr), RSCullNone(nullptr),
	NumSphereVertices(0), NumSphereFaces(0)
{
	sphereWorld = XMMatrixIdentity();
}

Skybox::Skybox(const Skybox& other)
{
}

Skybox::~Skybox()
{
}

bool Skybox::Initialize(ID3D11Device* device, const wchar_t* shaderFilename, const wchar_t* textureFilename, int latLines, int longLines)
{
	HRESULT hr;

	// 1. 구(Sphere) 메쉬 생성
	CreateSphere(device, latLines, longLines);

	// 2. 셰이더 컴파일 및 생성
	hr = D3DCompileFromFile(shaderFilename, 0, 0, "SKYMAP_VS", "vs_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &SKYMAP_VS_Buffer, 0);
	if (FAILED(hr)) return false;

	hr = D3DCompileFromFile(shaderFilename, 0, 0, "SKYMAP_PS", "ps_5_0", D3D10_SHADER_ENABLE_STRICTNESS, 0, &SKYMAP_PS_Buffer, 0);
	if (FAILED(hr)) return false;

	hr = device->CreateVertexShader(SKYMAP_VS_Buffer->GetBufferPointer(), SKYMAP_VS_Buffer->GetBufferSize(), NULL, &SKYMAP_VS);
	if (FAILED(hr)) return false;

	hr = device->CreatePixelShader(SKYMAP_PS_Buffer->GetBufferPointer(), SKYMAP_PS_Buffer->GetBufferSize(), NULL, &SKYMAP_PS);
	if (FAILED(hr)) return false;

	// 3. 자체 Input Layout 생성
	D3D11_INPUT_ELEMENT_DESC layout[] =
	{
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 }
	};
	hr = device->CreateInputLayout(layout, ARRAYSIZE(layout), SKYMAP_VS_Buffer->GetBufferPointer(), SKYMAP_VS_Buffer->GetBufferSize(), &vertLayout);
	if (FAILED(hr)) return false;

	// 4. 자체 상수 버퍼(cbPerObject) 생성
	D3D11_BUFFER_DESC cbbd;
	ZeroMemory(&cbbd, sizeof(D3D11_BUFFER_DESC));
	cbbd.Usage = D3D11_USAGE_DEFAULT;
	cbbd.ByteWidth = sizeof(cbPerObject);
	cbbd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cbbd.CPUAccessFlags = 0;
	cbbd.MiscFlags = 0;
	hr = device->CreateBuffer(&cbbd, NULL, &cbPerObjectBuffer);
	if (FAILED(hr)) return false;

	// 5. 큐브맵(DDS) 텍스처 로드 및 SRV 생성
	ID3D11Texture2D* SMTexture = nullptr;
	hr = CreateDDSTextureFromFileEx(device, textureFilename, 0, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE,
		0, D3D11_RESOURCE_MISC_TEXTURECUBE, false, (ID3D11Resource**)&SMTexture, nullptr);
	if (FAILED(hr)) return false;

	D3D11_TEXTURE2D_DESC SMTextureDesc;
	SMTexture->GetDesc(&SMTextureDesc);

	D3D11_SHADER_RESOURCE_VIEW_DESC SMViewDesc;
	ZeroMemory(&SMViewDesc, sizeof(SMViewDesc));
	SMViewDesc.Format = SMTextureDesc.Format;
	SMViewDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
	SMViewDesc.TextureCube.MipLevels = SMTextureDesc.MipLevels;
	SMViewDesc.TextureCube.MostDetailedMip = 0;

	hr = device->CreateShaderResourceView(SMTexture, &SMViewDesc, &smrv);
	SMTexture->Release();
	if (FAILED(hr)) return false;

	// 6. 자체 샘플러 스테이트 생성
	D3D11_SAMPLER_DESC sampDesc;
	ZeroMemory(&sampDesc, sizeof(sampDesc));
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sampDesc.MinLOD = 0;
	sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
	hr = device->CreateSamplerState(&sampDesc, &samplerState);
	if (FAILED(hr)) return false;

	// 7. Rasterizer State 생성 (Cull None)
	D3D11_RASTERIZER_DESC cmdesc;
	ZeroMemory(&cmdesc, sizeof(D3D11_RASTERIZER_DESC));
	cmdesc.FillMode = D3D11_FILL_SOLID;
	cmdesc.CullMode = D3D11_CULL_NONE;
	cmdesc.FrontCounterClockwise = false;
	hr = device->CreateRasterizerState(&cmdesc, &RSCullNone);
	if (FAILED(hr)) return false;

	// 8. Depth/Stencil State 생성 (Less Equal)
	D3D11_DEPTH_STENCIL_DESC dssDesc;
	ZeroMemory(&dssDesc, sizeof(D3D11_DEPTH_STENCIL_DESC));
	dssDesc.DepthEnable = true;
	dssDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	dssDesc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
	hr = device->CreateDepthStencilState(&dssDesc, &DSLessEqual);
	if (FAILED(hr)) return false;

	return true;
}

void Skybox::CreateSphere(ID3D11Device* device, int LatLines, int LongLines)
{
	NumSphereVertices = ((LatLines - 2) * LongLines) + 2;
	NumSphereFaces = ((LatLines - 3) * (LongLines) * 2) + (LongLines * 2);

	float sphereYaw = 0.0f;
	float spherePitch = 0.0f;

	std::vector<Vertex> vertices(NumSphereVertices);
	XMVECTOR currVertPos = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);

	vertices[0].pos.x = 0.0f;
	vertices[0].pos.y = 0.0f;
	vertices[0].pos.z = 1.0f;

	for (DWORD i = 0; i < DWORD(LatLines - 2); ++i)
	{
		spherePitch = (float)(i + 1) * (3.14f / (float)(LatLines - 1));
		XMMATRIX Rotationx = XMMatrixRotationX(spherePitch);
		for (DWORD j = 0; j < DWORD(LongLines); ++j)
		{
			sphereYaw = (float)j * (6.28f / (float)(LongLines));
			XMMATRIX Rotationy = XMMatrixRotationZ(sphereYaw);
			currVertPos = XMVector3TransformNormal(XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f), (Rotationx * Rotationy));
			currVertPos = XMVector3Normalize(currVertPos);
			vertices[i * LongLines + j + 1].pos.x = XMVectorGetX(currVertPos);
			vertices[i * LongLines + j + 1].pos.y = XMVectorGetY(currVertPos);
			vertices[i * LongLines + j + 1].pos.z = XMVectorGetZ(currVertPos);
		}
	}

	vertices[NumSphereVertices - 1].pos.x = 0.0f;
	vertices[NumSphereVertices - 1].pos.y = 0.0f;
	vertices[NumSphereVertices - 1].pos.z = -1.0f;

	D3D11_BUFFER_DESC vertexBufferDesc;
	ZeroMemory(&vertexBufferDesc, sizeof(vertexBufferDesc));
	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(Vertex) * NumSphereVertices;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

	D3D11_SUBRESOURCE_DATA vertexBufferData;
	ZeroMemory(&vertexBufferData, sizeof(vertexBufferData));
	vertexBufferData.pSysMem = &vertices[0];
	device->CreateBuffer(&vertexBufferDesc, &vertexBufferData, &sphereVertBuffer);

	std::vector<DWORD> indices(NumSphereFaces * 3);

	int k = 0;
	for (DWORD l = 0; l < DWORD(LongLines - 1); ++l)
	{
		indices[k] = 0;
		indices[k + 1] = l + 1;
		indices[k + 2] = l + 2;
		k += 3;
	}

	indices[k] = 0;
	indices[k + 1] = LongLines;
	indices[k + 2] = 1;
	k += 3;

	for (DWORD i = 0; i < DWORD(LatLines - 3); ++i)
	{
		for (DWORD j = 0; j < DWORD(LongLines - 1); ++j)
		{
			indices[k] = i * LongLines + j + 1;
			indices[k + 1] = i * LongLines + j + 2;
			indices[k + 2] = (i + 1) * LongLines + j + 1;

			indices[k + 3] = (i + 1) * LongLines + j + 1;
			indices[k + 4] = i * LongLines + j + 2;
			indices[k + 5] = (i + 1) * LongLines + j + 2;

			k += 6;
		}

		indices[k] = (i * LongLines) + LongLines;
		indices[k + 1] = (i * LongLines) + 1;
		indices[k + 2] = ((i + 1) * LongLines) + LongLines;

		indices[k + 3] = ((i + 1) * LongLines) + LongLines;
		indices[k + 4] = (i * LongLines) + 1;
		indices[k + 5] = ((i + 1) * LongLines) + 1;

		k += 6;
	}

	for (DWORD l = 0; l < (DWORD)(LongLines - 1); ++l)
	{
		indices[k] = NumSphereVertices - 1;
		indices[k + 1] = (NumSphereVertices - 1) - (l + 1);
		indices[k + 2] = (NumSphereVertices - 1) - (l + 2);
		k += 3;
	}

	indices[k] = NumSphereVertices - 1;
	indices[k + 1] = (NumSphereVertices - 1) - LongLines;
	indices[k + 2] = NumSphereVertices - 2;

	D3D11_BUFFER_DESC indexBufferDesc;
	ZeroMemory(&indexBufferDesc, sizeof(indexBufferDesc));
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(DWORD) * NumSphereFaces * 3;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

	D3D11_SUBRESOURCE_DATA iinitData;
	ZeroMemory(&iinitData, sizeof(iinitData));
	iinitData.pSysMem = &indices[0];
	device->CreateBuffer(&indexBufferDesc, &iinitData, &sphereIndexBuffer);
}

void Skybox::Render(ID3D11DeviceContext* devCon, CXMMATRIX viewMatrix, CXMMATRIX projMatrix, XMFLOAT3 camPos)
{
	Render(devCon, viewMatrix, projMatrix, XMLoadFloat3(&camPos));
}

void Skybox::Render(ID3D11DeviceContext* devCon, CXMMATRIX viewMatrix, CXMMATRIX projMatrix, FXMVECTOR camPos)
{
	// 1. 스카이박스 월드 행렬 업데이트 (항상 카메라 위치가 중심이 되도록)
	XMMATRIX Scale = XMMatrixScaling(5.0f, 5.0f, 5.0f);
	XMMATRIX Translation = XMMatrixTranslation(XMVectorGetX(camPos), XMVectorGetY(camPos), XMVectorGetZ(camPos));
	sphereWorld = Scale * Translation;

	// 2. 렌더 파이프라인에 정점/인덱스 버퍼 및 InputLayout 세팅
	UINT stride = sizeof(Vertex);
	UINT offset = 0;
	devCon->IASetInputLayout(vertLayout);
	devCon->IASetIndexBuffer(sphereIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
	devCon->IASetVertexBuffers(0, 1, &sphereVertBuffer, &stride, &offset);
	devCon->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	// 3. WVP 행렬 계산 및 상수 버퍼 업데이트
	XMMATRIX WVP = sphereWorld * viewMatrix * projMatrix;
	cbPerObject cbPerObj;
	cbPerObj.WVP = XMMatrixTranspose(WVP);
	cbPerObj.World = XMMatrixTranspose(sphereWorld);
	devCon->UpdateSubresource(cbPerObjectBuffer, 0, NULL, &cbPerObj, 0, 0);
	devCon->VSSetConstantBuffers(0, 1, &cbPerObjectBuffer);

	// 4. 텍스처 및 샘플러 바인딩
	devCon->PSSetShaderResources(0, 1, &smrv);
	devCon->PSSetSamplers(0, 1, &samplerState);

	// 5. 스카이박스 전용 셰이더 및 상태 설정 후 Draw
	devCon->VSSetShader(SKYMAP_VS, 0, 0);
	devCon->PSSetShader(SKYMAP_PS, 0, 0);
	devCon->OMSetDepthStencilState(DSLessEqual, 0);
	devCon->RSSetState(RSCullNone);

	devCon->DrawIndexed(NumSphereFaces * 3, 0, 0);

	// 6. 다른 오브젝트 렌더링에 영향을 주지 않도록 상태 원상복구
	devCon->OMSetDepthStencilState(NULL, 0);
	devCon->RSSetState(NULL);
}

void Skybox::Shutdown()
{
	if (sphereIndexBuffer) { sphereIndexBuffer->Release(); sphereIndexBuffer = nullptr; }
	if (sphereVertBuffer) { sphereVertBuffer->Release(); sphereVertBuffer = nullptr; }
	if (cbPerObjectBuffer) { cbPerObjectBuffer->Release(); cbPerObjectBuffer = nullptr; }
	if (SKYMAP_VS) { SKYMAP_VS->Release(); SKYMAP_VS = nullptr; }
	if (SKYMAP_PS) { SKYMAP_PS->Release(); SKYMAP_PS = nullptr; }
	if (SKYMAP_VS_Buffer) { SKYMAP_VS_Buffer->Release(); SKYMAP_VS_Buffer = nullptr; }
	if (SKYMAP_PS_Buffer) { SKYMAP_PS_Buffer->Release(); SKYMAP_PS_Buffer = nullptr; }
	if (vertLayout) { vertLayout->Release(); vertLayout = nullptr; }
	if (smrv) { smrv->Release(); smrv = nullptr; }
	if (samplerState) { samplerState->Release(); samplerState = nullptr; }
	if (DSLessEqual) { DSLessEqual->Release(); DSLessEqual = nullptr; }
	if (RSCullNone) { RSCullNone->Release(); RSCullNone = nullptr; }
}