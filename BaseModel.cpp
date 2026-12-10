#include "stdafx.h"
#include "BaseModel.h"
#include <algorithm>
#include <cmath>

BaseModel::BaseModel()
{
	_vertexCount = 0;
	_indexCount = 0;
	_indexBuffer = nullptr;
	_isNormalize = false;
	_name = L"";
	_primitiveType = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;

	_rotate = XMFLOAT3(0.f, 0.f, 0.f);
	_center = XMFLOAT3(0.f, 0.f, 0.f);
	_size   = XMFLOAT3(1.f, 1.f, 1.f);
	_scaleFactor = 1.f;
}

BaseModel::~BaseModel()
{
}

void BaseModel::Release()
{
	if (_indexBuffer) { _indexBuffer->Release(); _indexBuffer = nullptr; }

	if (_vertexDataBuffer.positionBuffer)  { _vertexDataBuffer.positionBuffer->Release();  _vertexDataBuffer.positionBuffer = nullptr; }
	if (_vertexDataBuffer.texcoordBuffer)  { _vertexDataBuffer.texcoordBuffer->Release();  _vertexDataBuffer.texcoordBuffer = nullptr; }
	if (_vertexDataBuffer.normalBuffer)    { _vertexDataBuffer.normalBuffer->Release();    _vertexDataBuffer.normalBuffer = nullptr; }
	if (_vertexDataBuffer.tangentBuffer)   { _vertexDataBuffer.tangentBuffer->Release();   _vertexDataBuffer.tangentBuffer = nullptr; }
	if (_vertexDataBuffer.bitangentBuffer) { _vertexDataBuffer.bitangentBuffer->Release(); _vertexDataBuffer.bitangentBuffer = nullptr; }
	if (_vertexDataBuffer.boneIdBuffer)    { _vertexDataBuffer.boneIdBuffer->Release();    _vertexDataBuffer.boneIdBuffer = nullptr; }
	if (_vertexDataBuffer.weightBuffer)    { _vertexDataBuffer.weightBuffer->Release();    _vertexDataBuffer.weightBuffer = nullptr; }

	_vertexBuffer.clear();
	_vertexStride.clear();
}

bool BaseModel::CreateModel(
	ID3D11Device* device,
	Vertex& vertices,
	std::vector<unsigned long>& indices,
	D3D11_PRIMITIVE_TOPOLOGY type)
{
	if (vertices.position.empty())
		return false;

	_primitiveType = type;

	float maxSize = 0.f;
	for (const auto& vertex : vertices.position)
	{
		maxSize = (std::max)(maxSize, fabsf(vertex.x));
		maxSize = (std::max)(maxSize, fabsf(vertex.y));
		maxSize = (std::max)(maxSize, fabsf(vertex.z));
	}
	if (maxSize > 0.0001f)
		_scaleFactor = 1.f / maxSize;

	if (!InitVertextBuffers(device, vertices))
	{
		_vertexCount = 0;
		return false;
	}

	if (!indices.empty())
	{
		if (!InitIndexBuffers(device, indices))
		{
			_indexCount = 0;
			return false;
		}
	}

	return true;
}

bool BaseModel::InitVertextBuffers(ID3D11Device* device, Vertex& vertices, bool dynamicBuffer)
{
	_vertexCount = static_cast<UINT>(vertices.position.size());
	if (_vertexCount == 0)
		return false;

	if (!CreateBuffer(device, &_vertexDataBuffer.positionBuffer, vertices.position, dynamicBuffer))
	{
		_vertexCount = 0;
		return false;
	}

	CreateBuffer(device, &_vertexDataBuffer.texcoordBuffer,  vertices.uv,       dynamicBuffer);
	CreateBuffer(device, &_vertexDataBuffer.normalBuffer,    vertices.normal,   dynamicBuffer);
	CreateBuffer(device, &_vertexDataBuffer.tangentBuffer,   vertices.tangent,  dynamicBuffer);
	CreateBuffer(device, &_vertexDataBuffer.bitangentBuffer, vertices.binormal, dynamicBuffer);
	CreateBuffer(device, &_vertexDataBuffer.boneIdBuffer,    vertices.boneidx,  dynamicBuffer);
	CreateBuffer(device, &_vertexDataBuffer.weightBuffer,    vertices.weight,   dynamicBuffer);

	// Bind slots 0..6 matching SkinShaderClass input layout
	_vertexBuffer.clear();
	_vertexStride.clear();

	_vertexBuffer.push_back(&_vertexDataBuffer.positionBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT3));

	_vertexBuffer.push_back(&_vertexDataBuffer.texcoordBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT2));

	_vertexBuffer.push_back(&_vertexDataBuffer.normalBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT3));

	_vertexBuffer.push_back(&_vertexDataBuffer.tangentBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT3));

	_vertexBuffer.push_back(&_vertexDataBuffer.bitangentBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT3));

	_vertexBuffer.push_back(&_vertexDataBuffer.boneIdBuffer);
	_vertexStride.push_back(sizeof(XMUINT4));

	_vertexBuffer.push_back(&_vertexDataBuffer.weightBuffer);
	_vertexStride.push_back(sizeof(XMFLOAT4));

	return true;
}

bool BaseModel::InitIndexBuffers(ID3D11Device* device, const std::vector<unsigned long>& indices)
{
	if (indices.empty())
		return false;

	_indexCount = static_cast<UINT>(indices.size());

	D3D11_BUFFER_DESC indexBufferDesc = {};
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * _indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

	D3D11_SUBRESOURCE_DATA indexData = {};
	indexData.pSysMem = indices.data();

	if (FAILED(device->CreateBuffer(&indexBufferDesc, &indexData, &_indexBuffer)))
		return false;

	return true;
}

void BaseModel::SetRenderBuffers(ID3D11DeviceContext* dc)
{
	unsigned int offset = 0;

	for (unsigned int i = 0; i < _vertexBuffer.size(); ++i)
	{
		dc->IASetVertexBuffers(i, 1, _vertexBuffer[i], &_vertexStride[i], &offset);
	}

	if (_indexBuffer)
	{
		dc->IASetIndexBuffer(_indexBuffer, DXGI_FORMAT_R32_UINT, 0);
	}

	dc->IASetPrimitiveTopology(_primitiveType);
}

XMMATRIX BaseModel::UpdateModelMatrix()
{
	XMMATRIX tm;
	if (_isNormalize)
		tm = XMMatrixScaling(_size.x * _scaleFactor, _size.y * _scaleFactor, _size.z * _scaleFactor);
	else
		tm = XMMatrixScaling(_size.x, _size.y, _size.z);

	tm = XMMatrixMultiply(tm, XMMatrixRotationX(_rotate.x));
	tm = XMMatrixMultiply(tm, XMMatrixRotationY(_rotate.y));
	tm = XMMatrixMultiply(tm, XMMatrixRotationZ(_rotate.z));
	tm = XMMatrixMultiply(tm, XMMatrixTranslation(_center.x, _center.y, _center.z));

	XMStoreFloat4x4(&_tmModel, tm);
	return tm;
}

template<typename T>
bool BaseModel::CreateBuffer(ID3D11Device* device, ID3D11Buffer** buffer, const std::vector<T>& data, bool dynamicBuffer)
{
	if (data.empty())
		return false;

	D3D11_BUFFER_DESC bufferDesc = {};
	bufferDesc.Usage = dynamicBuffer ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT;
	bufferDesc.ByteWidth = static_cast<UINT>(sizeof(T) * data.size());
	bufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	bufferDesc.CPUAccessFlags = dynamicBuffer ? D3D11_CPU_ACCESS_WRITE : 0;

	D3D11_SUBRESOURCE_DATA bufferData = {};
	bufferData.pSysMem = data.data();

	if (FAILED(device->CreateBuffer(&bufferDesc, &bufferData, buffer)))
		return false;

	return true;
}
