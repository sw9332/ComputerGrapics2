#include "stdafx.h"
#include "SkinShaderClass.h"
#include <algorithm>

SkinShaderClass::SkinShaderClass()
{
}

SkinShaderClass::~SkinShaderClass()
{
}

bool SkinShaderClass::Initialize(ID3D11Device* device, HWND hwnd)
{
	return InitializeShader(device, hwnd, L"./data/skinLightShader.hlsl");
}

void SkinShaderClass::Shutdown()
{
	ShutdownShader();
}

bool SkinShaderClass::Render(
	ID3D11DeviceContext* deviceContext,
	int indexCount,
	XMMATRIX worldMatrix,
	XMMATRIX viewMatrix,
	XMMATRIX projectionMatrix,
	ID3D11ShaderResourceView* diffuseTexture,
	ID3D11ShaderResourceView* normalTexture,
	XMFLOAT4 diffuseColor[],
	XMFLOAT4 lightPosition[],
	const std::vector<XMFLOAT4X4>& boneMatrices)
{
	if (!SetShaderParameters(deviceContext, worldMatrix, viewMatrix, projectionMatrix,
		diffuseTexture, normalTexture, diffuseColor, lightPosition, boneMatrices))
	{
		return false;
	}

	RenderShader(deviceContext, indexCount);
	return true;
}

bool SkinShaderClass::InitializeShader(ID3D11Device* device, HWND hwnd, const WCHAR* fileName)
{
	HRESULT result;
	ID3D10Blob* errorMessage = nullptr;
	ID3D10Blob* vertexShaderBuffer = nullptr;
	ID3D10Blob* pixelShaderBuffer = nullptr;

	result = D3DCompileFromFile(fileName, NULL, NULL, "SkinLightVertexShader", "vs_5_0",
		D3D10_SHADER_ENABLE_STRICTNESS, 0, &vertexShaderBuffer, &errorMessage);
	if (FAILED(result))
	{
		if (errorMessage)
			OutputShaderErrorMessage(errorMessage, hwnd, fileName);
		else
			MessageBox(hwnd, fileName, L"Missing Shader File", MB_OK);
		return false;
	}

	result = D3DCompileFromFile(fileName, NULL, NULL, "SkinLightPixelShader", "ps_5_0",
		D3D10_SHADER_ENABLE_STRICTNESS, 0, &pixelShaderBuffer, &errorMessage);
	if (FAILED(result))
	{
		if (errorMessage)
			OutputShaderErrorMessage(errorMessage, hwnd, fileName);
		else
			MessageBox(hwnd, fileName, L"Missing Shader File", MB_OK);
		return false;
	}

	result = device->CreateVertexShader(vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), NULL, &m_vertexShader);
	if (FAILED(result))
		return false;

	result = device->CreatePixelShader(pixelShaderBuffer->GetBufferPointer(), pixelShaderBuffer->GetBufferSize(), NULL, &m_pixelShader);
	if (FAILED(result))
		return false;

	D3D11_INPUT_ELEMENT_DESC polygonLayout[7] = {};

	polygonLayout[0].SemanticName = "POSITION";
	polygonLayout[0].SemanticIndex = 0;
	polygonLayout[0].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygonLayout[0].InputSlot = 0;
	polygonLayout[0].AlignedByteOffset = 0;
	polygonLayout[0].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[0].InstanceDataStepRate = 0;

	polygonLayout[1].SemanticName = "TEXCOORD";
	polygonLayout[1].SemanticIndex = 0;
	polygonLayout[1].Format = DXGI_FORMAT_R32G32_FLOAT;
	polygonLayout[1].InputSlot = 1;
	polygonLayout[1].AlignedByteOffset = 0;
	polygonLayout[1].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[1].InstanceDataStepRate = 0;

	polygonLayout[2].SemanticName = "NORMAL";
	polygonLayout[2].SemanticIndex = 0;
	polygonLayout[2].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygonLayout[2].InputSlot = 2;
	polygonLayout[2].AlignedByteOffset = 0;
	polygonLayout[2].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[2].InstanceDataStepRate = 0;

	polygonLayout[3].SemanticName = "TANGENT";
	polygonLayout[3].SemanticIndex = 0;
	polygonLayout[3].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygonLayout[3].InputSlot = 3;
	polygonLayout[3].AlignedByteOffset = 0;
	polygonLayout[3].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[3].InstanceDataStepRate = 0;

	polygonLayout[4].SemanticName = "BINORMAL";
	polygonLayout[4].SemanticIndex = 0;
	polygonLayout[4].Format = DXGI_FORMAT_R32G32B32_FLOAT;
	polygonLayout[4].InputSlot = 4;
	polygonLayout[4].AlignedByteOffset = 0;
	polygonLayout[4].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[4].InstanceDataStepRate = 0;

	polygonLayout[5].SemanticName = "BONEID";
	polygonLayout[5].SemanticIndex = 0;
	polygonLayout[5].Format = DXGI_FORMAT_R32G32B32A32_UINT;
	polygonLayout[5].InputSlot = 5;
	polygonLayout[5].AlignedByteOffset = 0;
	polygonLayout[5].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[5].InstanceDataStepRate = 0;

	polygonLayout[6].SemanticName = "WEIGHT";
	polygonLayout[6].SemanticIndex = 0;
	polygonLayout[6].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
	polygonLayout[6].InputSlot = 6;
	polygonLayout[6].AlignedByteOffset = 0;
	polygonLayout[6].InputSlotClass = D3D11_INPUT_PER_VERTEX_DATA;
	polygonLayout[6].InstanceDataStepRate = 0;

	result = device->CreateInputLayout(polygonLayout, 7,
		vertexShaderBuffer->GetBufferPointer(), vertexShaderBuffer->GetBufferSize(), &m_layout);
	if (FAILED(result))
		return false;

	vertexShaderBuffer->Release();
	pixelShaderBuffer->Release();

	D3D11_SAMPLER_DESC samplerDesc = {};
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;

	result = device->CreateSamplerState(&samplerDesc, &m_sampleState);
	if (FAILED(result))
		return false;

	D3D11_BUFFER_DESC cbDesc = {};
	cbDesc.Usage = D3D11_USAGE_DYNAMIC;
	cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	cbDesc.ByteWidth = sizeof(MatrixBufferType);
	if (FAILED(device->CreateBuffer(&cbDesc, NULL, &m_matrixBuffer)))
		return false;

	cbDesc.ByteWidth = sizeof(BoneBufferType);
	if (FAILED(device->CreateBuffer(&cbDesc, NULL, &m_boneBuffer)))
		return false;

	cbDesc.ByteWidth = sizeof(LightColorBufferType);
	if (FAILED(device->CreateBuffer(&cbDesc, NULL, &m_lightColorBuffer)))
		return false;

	cbDesc.ByteWidth = sizeof(LightPositionBufferType);
	if (FAILED(device->CreateBuffer(&cbDesc, NULL, &m_lightPositionBuffer)))
		return false;

	return true;
}

void SkinShaderClass::ShutdownShader()
{
	if (m_lightPositionBuffer) { m_lightPositionBuffer->Release(); m_lightPositionBuffer = nullptr; }
	if (m_lightColorBuffer) { m_lightColorBuffer->Release(); m_lightColorBuffer = nullptr; }
	if (m_boneBuffer) { m_boneBuffer->Release(); m_boneBuffer = nullptr; }
	if (m_matrixBuffer) { m_matrixBuffer->Release(); m_matrixBuffer = nullptr; }
	if (m_sampleState) { m_sampleState->Release(); m_sampleState = nullptr; }
	if (m_layout) { m_layout->Release(); m_layout = nullptr; }
	if (m_pixelShader) { m_pixelShader->Release(); m_pixelShader = nullptr; }
	if (m_vertexShader) { m_vertexShader->Release(); m_vertexShader = nullptr; }
}

void SkinShaderClass::OutputShaderErrorMessage(ID3D10Blob* errorMessage, HWND hwnd, const WCHAR* shaderFilename)
{
	char* compileErrors = (char*)(errorMessage->GetBufferPointer());
	unsigned long bufferSize = (unsigned long)errorMessage->GetBufferSize();

	std::ofstream fout("shader-error.txt");
	for (unsigned long i = 0; i < bufferSize; i++)
		fout << compileErrors[i];
	fout.close();

	errorMessage->Release();
	MessageBox(hwnd, L"Error compiling shader. Check shader-error.txt for message.", shaderFilename, MB_OK);
}

bool SkinShaderClass::SetShaderParameters(
	ID3D11DeviceContext* deviceContext,
	XMMATRIX worldMatrix,
	XMMATRIX viewMatrix,
	XMMATRIX projectionMatrix,
	ID3D11ShaderResourceView* diffuseTexture,
	ID3D11ShaderResourceView* normalTexture,
	XMFLOAT4 diffuseColor[],
	XMFLOAT4 lightPosition[],
	const std::vector<XMFLOAT4X4>& boneMatrices)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;

	// VS b0: MatrixBuffer
	result = deviceContext->Map(m_matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result)) return false;
	{
		MatrixBufferType* dataPtr = (MatrixBufferType*)mappedResource.pData;
		dataPtr->world = XMMatrixTranspose(worldMatrix);
		dataPtr->view = XMMatrixTranspose(viewMatrix);
		dataPtr->projection = XMMatrixTranspose(projectionMatrix);
	}
	deviceContext->Unmap(m_matrixBuffer, 0);
	deviceContext->VSSetConstantBuffers(0, 1, &m_matrixBuffer);

	// VS b3: BoneBuffer
	result = deviceContext->Map(m_boneBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result)) return false;
	{
		BoneBufferType* bonePtr = (BoneBufferType*)mappedResource.pData;
		XMFLOAT4X4 identityT;
		XMStoreFloat4x4(&identityT, XMMatrixTranspose(XMMatrixIdentity()));
		size_t count = (std::min)(boneMatrices.size(), static_cast<size_t>(MAX_SKIN_BONES));
		for (size_t i = 0; i < count; ++i)
			bonePtr->boneMatrices[i] = boneMatrices[i];
		for (size_t i = count; i < MAX_SKIN_BONES; ++i)
			bonePtr->boneMatrices[i] = identityT;
	}
	deviceContext->Unmap(m_boneBuffer, 0);
	deviceContext->VSSetConstantBuffers(3, 1, &m_boneBuffer);

	// PS b1: LightPositionBuffer
	result = deviceContext->Map(m_lightPositionBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result)) return false;
	{
		LightPositionBufferType* dataPtr2 = (LightPositionBufferType*)mappedResource.pData;
		for (int i = 0; i < NUM_LIGHTS; ++i)
			dataPtr2->lightPosition[i] = lightPosition[i];
	}
	deviceContext->Unmap(m_lightPositionBuffer, 0);
	deviceContext->PSSetConstantBuffers(1, 1, &m_lightPositionBuffer);

	// PS b2: LightColorBuffer
	result = deviceContext->Map(m_lightColorBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	if (FAILED(result)) return false;
	{
		LightColorBufferType* dataPtr3 = (LightColorBufferType*)mappedResource.pData;
		for (int i = 0; i < NUM_LIGHTS; ++i)
			dataPtr3->diffuseColor[i] = diffuseColor[i];
	}
	deviceContext->Unmap(m_lightColorBuffer, 0);
	deviceContext->PSSetConstantBuffers(2, 1, &m_lightColorBuffer);

	// PS t0..t1: diffuse + normal map
	ID3D11ShaderResourceView* textures[2] = { diffuseTexture, normalTexture ? normalTexture : diffuseTexture };
	deviceContext->PSSetShaderResources(0, 2, textures);
	return true;
}

void SkinShaderClass::RenderShader(ID3D11DeviceContext* deviceContext, int indexCount)
{
	deviceContext->IASetInputLayout(m_layout);
	deviceContext->VSSetShader(m_vertexShader, NULL, 0);
	deviceContext->PSSetShader(m_pixelShader, NULL, 0);
	deviceContext->PSSetSamplers(0, 1, &m_sampleState);
	deviceContext->DrawIndexed(indexCount, 0, 0);
}
