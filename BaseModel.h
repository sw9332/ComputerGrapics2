//====================================================================================
//		## BaseModel ## (Base vertex/index buffer mesh class)
//====================================================================================
#pragma once

#include "stdafx.h"
#include <d3d11.h>
#include <DirectXMath.h>
#include <vector>
#include <string>

using namespace DirectX;

struct Vertex
{
	std::vector<XMFLOAT3> position;
	std::vector<XMFLOAT2> uv;
	std::vector<XMFLOAT3> normal;
	std::vector<XMFLOAT3> tangent;
	std::vector<XMFLOAT3> binormal;
	std::vector<XMUINT4>  boneidx;
	std::vector<XMFLOAT4> weight;
};

struct VertexDataBuffer
{
	ID3D11Buffer* positionBuffer  = nullptr;
	ID3D11Buffer* texcoordBuffer  = nullptr;
	ID3D11Buffer* normalBuffer    = nullptr;
	ID3D11Buffer* tangentBuffer   = nullptr;
	ID3D11Buffer* bitangentBuffer = nullptr;
	ID3D11Buffer* boneIdBuffer    = nullptr;
	ID3D11Buffer* weightBuffer    = nullptr;
};

struct NodeInfo
{
	std::wstring name;
	XMFLOAT4X4 localTM = XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);
	XMFLOAT4X4 currentLocalTM = XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);
	XMFLOAT4X4 worldTM = XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);
	NodeInfo* parent = nullptr;
};

struct BoneInfo
{
	std::wstring name;
	XMFLOAT4X4 matOffset = XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);
	NodeInfo* linkNode = nullptr;
};

struct HierarchyMesh
{
	std::wstring name;
	UINT start  = 0;
	UINT count  = 0;
	UINT matIdx = 0;
	NodeInfo* linkNode = nullptr;
	std::vector<BoneInfo> boneList;
};

class BaseModel
{
public:
	BaseModel();
	virtual ~BaseModel();

	virtual void Release();
	virtual void Render(ID3D11DeviceContext* dc) = 0;

	bool CreateModel(
		ID3D11Device* device,
		Vertex& vertices,
		std::vector<unsigned long>& indices,
		D3D11_PRIMITIVE_TOPOLOGY type = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	template <typename T>
	bool CreateBuffer(ID3D11Device* device, ID3D11Buffer** buffer, const std::vector<T>& data, bool dynamicBuffer = false);

	bool InitVertextBuffers(ID3D11Device* device, Vertex& vertices, bool dynamicBuffer = false);
	bool InitIndexBuffers(ID3D11Device* device, const std::vector<unsigned long>& indices);

	XMMATRIX UpdateModelMatrix();
	void SetRenderBuffers(ID3D11DeviceContext* dc);

	void SetCenter(XMFLOAT3 center) { _center = center; }
	void SetRotate(XMFLOAT3 rotate) { _rotate = rotate; }
	void SetSize(XMFLOAT3 size)     { _size = size; }

	void SetNormalize(bool isNormalize)                 { _isNormalize = isNormalize; }
	void SetPrimitiveType(D3D11_PRIMITIVE_TOPOLOGY type){ _primitiveType = type; }
	void SetName(const std::wstring& name)              { _name = name; }
	void SetScaleFactor(float scaleFactor)              { _scaleFactor = scaleFactor; }
	void SetIndexCnt(int idxCnt)                        { _indexCount = idxCnt; }

	bool IsNormalize() const             { return _isNormalize; }
	float GetScaleFactor() const         { return _scaleFactor; }
	std::wstring GetName() const         { return _name; }
	XMFLOAT3 GetSize() const             { return _size; }
	XMFLOAT3 GetRotate() const           { return _rotate; }
	XMFLOAT3 GetCenter() const           { return _center; }
	VertexDataBuffer* GetVertexBuffer()  { return &_vertexDataBuffer; }
	int GetIndexCount() const            { return static_cast<int>(_indexCount); }

protected:
	VertexDataBuffer            _vertexDataBuffer;
	std::vector<ID3D11Buffer**> _vertexBuffer;
	std::vector<unsigned int>   _vertexStride;

	ID3D11Buffer*               _indexBuffer = nullptr;
	std::wstring                _name;

	XMFLOAT3 _rotate = XMFLOAT3(0.f, 0.f, 0.f);
	XMFLOAT3 _center = XMFLOAT3(0.f, 0.f, 0.f);
	XMFLOAT3 _size   = XMFLOAT3(1.f, 1.f, 1.f);
	XMFLOAT4X4 _tmModel = XMFLOAT4X4(
		1.f, 0.f, 0.f, 0.f,
		0.f, 1.f, 0.f, 0.f,
		0.f, 0.f, 1.f, 0.f,
		0.f, 0.f, 0.f, 1.f);

	bool  _isNormalize = false;
	float _scaleFactor = 1.f;
	UINT  _vertexCount = 0;
	UINT  _indexCount  = 0;

	D3D11_PRIMITIVE_TOPOLOGY _primitiveType = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
};
