#define NOMINMAX
#include "stdafx.h"
#include "SkinModel.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <wincodec.h>
#include <algorithm>
#include <cmath>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")

namespace
{
	std::wstring ToWide(const char* str)
	{
		if (!str || str[0] == '\0')
			return L"";
		int len = MultiByteToWideChar(CP_UTF8, 0, str, -1, nullptr, 0);
		if (len <= 0)
			return L"";
		std::wstring wstr(static_cast<size_t>(len - 1), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, str, -1, &wstr[0], len);
		return wstr;
	}

	std::string ToUtf8(const std::wstring& wstr)
	{
		if (wstr.empty())
			return "";
		int len = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
		if (len <= 0)
			return "";
		std::string str(static_cast<size_t>(len - 1), '\0');
		WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &str[0], len, nullptr, nullptr);
		return str;
	}

	XMMATRIX ToXMMatrix(const aiMatrix4x4& m)
	{
		return XMMatrixTranspose(XMMATRIX(
			m.a1, m.a2, m.a3, m.a4,
			m.b1, m.b2, m.b3, m.b4,
			m.c1, m.c2, m.c3, m.c4,
			m.d1, m.d2, m.d3, m.d4
		));
	}

	XMFLOAT3 SampleVecKey(const aiVectorKey* keys, unsigned int count, float timePos, const XMFLOAT3& defVal)
	{
		if (!keys || count == 0)
			return defVal;
		if (count == 1 || timePos <= static_cast<float>(keys[0].mTime))
			return XMFLOAT3(keys[0].mValue.x, keys[0].mValue.y, keys[0].mValue.z);
		if (timePos >= static_cast<float>(keys[count - 1].mTime))
			return XMFLOAT3(keys[count - 1].mValue.x, keys[count - 1].mValue.y, keys[count - 1].mValue.z);

		for (unsigned int i = 0; i + 1 < count; ++i)
		{
			float t0 = static_cast<float>(keys[i].mTime);
			float t1 = static_cast<float>(keys[i + 1].mTime);
			if (timePos >= t0 && timePos <= t1)
			{
				float span = t1 - t0;
				float f = (span > 0.00001f) ? (timePos - t0) / span : 0.0f;
				XMVECTOR v0 = XMVectorSet(keys[i].mValue.x, keys[i].mValue.y, keys[i].mValue.z, 0.f);
				XMVECTOR v1 = XMVectorSet(keys[i + 1].mValue.x, keys[i + 1].mValue.y, keys[i + 1].mValue.z, 0.f);
				XMFLOAT3 out;
				XMStoreFloat3(&out, XMVectorLerp(v0, v1, f));
				return out;
			}
		}
		return defVal;
	}

	XMFLOAT4 SampleQuatKey(const aiQuatKey* keys, unsigned int count, float timePos)
	{
		if (!keys || count == 0)
			return XMFLOAT4(0.f, 0.f, 0.f, 1.f);
		if (count == 1 || timePos <= static_cast<float>(keys[0].mTime))
		{
			const aiQuaternion& q = keys[0].mValue;
			return XMFLOAT4(q.x, q.y, q.z, q.w);
		}
		if (timePos >= static_cast<float>(keys[count - 1].mTime))
		{
			const aiQuaternion& q = keys[count - 1].mValue;
			return XMFLOAT4(q.x, q.y, q.z, q.w);
		}

		for (unsigned int i = 0; i + 1 < count; ++i)
		{
			float t0 = static_cast<float>(keys[i].mTime);
			float t1 = static_cast<float>(keys[i + 1].mTime);
			if (timePos >= t0 && timePos <= t1)
			{
				float span = t1 - t0;
				float f = (span > 0.00001f) ? (timePos - t0) / span : 0.0f;
				XMVECTOR q0 = XMVectorSet(keys[i].mValue.x, keys[i].mValue.y, keys[i].mValue.z, keys[i].mValue.w);
				XMVECTOR q1 = XMVectorSet(keys[i + 1].mValue.x, keys[i + 1].mValue.y, keys[i + 1].mValue.z, keys[i + 1].mValue.w);
				XMFLOAT4 out;
				XMStoreFloat4(&out, XMQuaternionSlerp(q0, q1, f));
				return out;
			}
		}
		return XMFLOAT4(0.f, 0.f, 0.f, 1.f);
	}
}

SkinModel::SkinModel()
{
}

SkinModel::~SkinModel()
{
	Release();
}

void SkinModel::Release()
{
	for (auto item : _meshList)
		delete item;
	_meshList.clear();

	for (auto item : _nodeList)
		delete item;
	_nodeList.clear();
	_nodeMap.clear();
	_aniList.clear();
	m_boneMatrices.clear();

	if (m_embeddedSRV)
	{
		m_embeddedSRV->Release();
		m_embeddedSRV = nullptr;
	}

	if (!m_isClone)
	{
		if (m_NormalTexture)
		{
			m_NormalTexture->Shutdown();
			delete m_NormalTexture;
			m_NormalTexture = nullptr;
		}

		if (m_Texture)
		{
			m_Texture->Shutdown();
			delete m_Texture;
			m_Texture = nullptr;
		}
	}
	else
	{
		m_Texture = nullptr;
		m_NormalTexture = nullptr;
	}

	BaseModel::Release();
}

bool SkinModel::Initialize(
	ID3D11Device* device,
	ID3D11DeviceContext* dc,
	const std::wstring& fbxPath,
	const std::wstring& fallbackTexPath,
	const std::wstring& normalTexPath)
{
	Release();

	Assimp::Importer importer;
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

	std::string utf8Path = ToUtf8(fbxPath);
	const aiScene* scene = importer.ReadFile(
		utf8Path,
		aiProcess_Triangulate |
		aiProcess_ConvertToLeftHanded |
		aiProcess_LimitBoneWeights |
		aiProcess_CalcTangentSpace);

	if (!scene || !scene->mRootNode || scene->mNumMeshes == 0)
		return false;

	BuildNodeHierarchy(scene->mRootNode, nullptr);

	// Load embedded diffuse texture if present (texture[0] is base_color.png in Mixamo FBX)
	bool texLoaded = false;
	if (scene->mNumTextures > 0 && scene->mTextures[0] != nullptr)
	{
		texLoaded = LoadEmbeddedTexture(device, dc, scene->mTextures[0]);
	}
	if (!texLoaded && !fallbackTexPath.empty())
	{
		texLoaded = LoadTexture(device, fallbackTexPath.c_str());
	}
	if (!texLoaded)
		return false;

	// Load player normal map texture
	if (!normalTexPath.empty())
	{
		if (!LoadNormalTexture(device, normalTexPath.c_str()))
			return false;
	}

	Vertex vertices;
	std::vector<unsigned long> indices;

	for (unsigned int mIdx = 0; mIdx < scene->mNumMeshes; ++mIdx)
	{
		aiMesh* mesh = scene->mMeshes[mIdx];
		unsigned int baseVertex = static_cast<unsigned int>(vertices.position.size());
		UINT startIndex = static_cast<UINT>(indices.size());

		const bool hasTangents = mesh->HasTangentsAndBitangents();

		for (unsigned int v = 0; v < mesh->mNumVertices; ++v)
		{
			vertices.position.emplace_back(mesh->mVertices[v].x, mesh->mVertices[v].y, mesh->mVertices[v].z);

			if (mesh->HasTextureCoords(0))
				vertices.uv.emplace_back(mesh->mTextureCoords[0][v].x, mesh->mTextureCoords[0][v].y);
			else
				vertices.uv.emplace_back(0.0f, 0.0f);

			if (mesh->HasNormals())
				vertices.normal.emplace_back(mesh->mNormals[v].x, mesh->mNormals[v].y, mesh->mNormals[v].z);
			else
				vertices.normal.emplace_back(0.0f, 1.0f, 0.0f);

			if (hasTangents)
			{
				vertices.tangent.emplace_back(mesh->mTangents[v].x, mesh->mTangents[v].y, mesh->mTangents[v].z);
				vertices.binormal.emplace_back(mesh->mBitangents[v].x, mesh->mBitangents[v].y, mesh->mBitangents[v].z);
			}
			else
			{
				vertices.tangent.emplace_back(1.0f, 0.0f, 0.0f);
				vertices.binormal.emplace_back(0.0f, 0.0f, 1.0f);
			}

			vertices.boneidx.emplace_back(0, 0, 0, 0);
			vertices.weight.emplace_back(0.0f, 0.0f, 0.0f, 0.0f);
		}

		for (unsigned int f = 0; f < mesh->mNumFaces; ++f)
		{
			const aiFace& face = mesh->mFaces[f];
			for (unsigned int k = 0; k < face.mNumIndices; ++k)
			{
				indices.push_back(baseVertex + face.mIndices[k]);
			}
		}

		HierarchyMesh* hMesh = new HierarchyMesh();
		hMesh->name = ToWide(mesh->mName.C_Str());
		hMesh->start = startIndex;
		hMesh->count = static_cast<UINT>(indices.size()) - startIndex;
		hMesh->matIdx = mesh->mMaterialIndex;
		hMesh->linkNode = FindNodeByName(hMesh->name);

		std::vector<int> weightCounts(mesh->mNumVertices, 0);

		for (unsigned int b = 0; b < mesh->mNumBones; ++b)
		{
			aiBone* bone = mesh->mBones[b];

			BoneInfo bInfo;
			bInfo.name = ToWide(bone->mName.C_Str());
			XMStoreFloat4x4(&bInfo.matOffset, ToXMMatrix(bone->mOffsetMatrix));
			bInfo.linkNode = FindNodeByName(bInfo.name);
			hMesh->boneList.push_back(bInfo);

			for (unsigned int w = 0; w < bone->mNumWeights; ++w)
			{
				unsigned int localVId = bone->mWeights[w].mVertexId;
				float weightVal = bone->mWeights[w].mWeight;
				if (localVId >= mesh->mNumVertices || weightVal <= 0.0f)
					continue;

				unsigned int globalVId = baseVertex + localVId;
				int slot = weightCounts[localVId];
				if (slot < 4)
				{
					UINT* idArr = &vertices.boneidx[globalVId].x;
					float* wArr = &vertices.weight[globalVId].x;
					idArr[slot] = b;
					wArr[slot] = weightVal;
					weightCounts[localVId]++;
				}
			}
		}

		for (unsigned int v = 0; v < mesh->mNumVertices; ++v)
		{
			XMFLOAT4& w = vertices.weight[baseVertex + v];
			float sum = w.x + w.y + w.z + w.w;
			if (sum > 0.0001f)
			{
				w.x /= sum;
				w.y /= sum;
				w.z /= sum;
				w.w /= sum;
			}
		}

		_meshList.push_back(hMesh);
	}

	if (!CreateModel(device, vertices, indices))
		return false;

	XMFLOAT4X4 identityT;
	XMStoreFloat4x4(&identityT, XMMatrixTranspose(XMMatrixIdentity()));

	if (!_meshList.empty() && !_meshList[0]->boneList.empty())
		m_boneMatrices.assign(_meshList[0]->boneList.size(), identityT);
	else
		m_boneMatrices.assign(1, identityT);

	UpdateNodeTM();
	return true;
}

bool SkinModel::LoadAnimation(const std::wstring& fbxPath, const std::wstring& animName, bool repeat)
{
	Assimp::Importer importer;
	importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_PRESERVE_PIVOTS, false);

	const aiScene* scene = importer.ReadFile(
		ToUtf8(fbxPath),
		aiProcess_Triangulate |
		aiProcess_ConvertToLeftHanded |
		aiProcess_LimitBoneWeights);

	if (!scene || scene->mNumAnimations == 0)
		return false;

	aiAnimation* aiAnim = scene->mAnimations[0];

	Animation anim;
	anim.SetName(animName);
	anim.SetTickPerSecond((aiAnim->mTicksPerSecond > 0.0) ? static_cast<float>(aiAnim->mTicksPerSecond) : 60.0f);
	anim.SetDuration(static_cast<float>(aiAnim->mDuration));
	anim.SetLastFrame(static_cast<float>(aiAnim->mDuration));
	anim.SetRepeat(repeat);

	auto& aniNodes = anim.GetAniNodeList();
	aniNodes.reserve(aiAnim->mNumChannels);

	for (unsigned int c = 0; c < aiAnim->mNumChannels; ++c)
	{
		aiNodeAnim* ch = aiAnim->mChannels[c];
		AniNode node;
		node.name = ToWide(ch->mNodeName.C_Str());

		unsigned int maxKeys = (std::max)({ ch->mNumPositionKeys, ch->mNumRotationKeys, ch->mNumScalingKeys });
		node.keyFrame.reserve(maxKeys);

		bool equalCounts = (ch->mNumPositionKeys == ch->mNumRotationKeys &&
							ch->mNumPositionKeys == ch->mNumScalingKeys);

		if (equalCounts && maxKeys > 0)
		{
			for (unsigned int k = 0; k < maxKeys; ++k)
			{
				KeyFrame kf;
				kf.timePos = static_cast<float>(ch->mPositionKeys[k].mTime);
				kf.trans = XMFLOAT3(
					ch->mPositionKeys[k].mValue.x,
					ch->mPositionKeys[k].mValue.y,
					ch->mPositionKeys[k].mValue.z);
				kf.rotation = XMFLOAT4(
					ch->mRotationKeys[k].mValue.x,
					ch->mRotationKeys[k].mValue.y,
					ch->mRotationKeys[k].mValue.z,
					ch->mRotationKeys[k].mValue.w);
				kf.scale = XMFLOAT3(
					ch->mScalingKeys[k].mValue.x,
					ch->mScalingKeys[k].mValue.y,
					ch->mScalingKeys[k].mValue.z);
				node.keyFrame.push_back(kf);
			}
		}
		else if (maxKeys > 0)
		{
			for (unsigned int k = 0; k < maxKeys; ++k)
			{
				float t = 0.0f;
				if (ch->mNumRotationKeys == maxKeys)
					t = static_cast<float>(ch->mRotationKeys[k].mTime);
				else if (ch->mNumPositionKeys == maxKeys)
					t = static_cast<float>(ch->mPositionKeys[k].mTime);
				else
					t = static_cast<float>(ch->mScalingKeys[k].mTime);

				KeyFrame kf;
				kf.timePos = t;
				kf.trans = SampleVecKey(ch->mPositionKeys, ch->mNumPositionKeys, t, XMFLOAT3(0.f, 0.f, 0.f));
				kf.rotation = SampleQuatKey(ch->mRotationKeys, ch->mNumRotationKeys, t);
				kf.scale = SampleVecKey(ch->mScalingKeys, ch->mNumScalingKeys, t, XMFLOAT3(1.f, 1.f, 1.f));
				node.keyFrame.push_back(kf);
			}
		}

		aniNodes.push_back(std::move(node));
	}

	_aniList.push_back(std::move(anim));
	return true;
}

SkinModel* SkinModel::Clone() const
{
	SkinModel* clone = new SkinModel();
	if (!clone) return nullptr;

	clone->m_isClone = true;

	// 1. Copy BaseModel primitives
	clone->_vertexCount = _vertexCount;
	clone->_indexCount = _indexCount;
	clone->_primitiveType = _primitiveType;
	clone->_scaleFactor = _scaleFactor;
	clone->_isNormalize = _isNormalize;
	clone->_name = _name;
	clone->_rotate = _rotate;
	clone->_center = _center;
	clone->_size = _size;
	clone->_tmModel = _tmModel;

	// 2. Share GPU buffers with AddRef
	clone->_vertexDataBuffer = _vertexDataBuffer;
	if (clone->_vertexDataBuffer.positionBuffer)  clone->_vertexDataBuffer.positionBuffer->AddRef();
	if (clone->_vertexDataBuffer.texcoordBuffer)  clone->_vertexDataBuffer.texcoordBuffer->AddRef();
	if (clone->_vertexDataBuffer.normalBuffer)    clone->_vertexDataBuffer.normalBuffer->AddRef();
	if (clone->_vertexDataBuffer.tangentBuffer)   clone->_vertexDataBuffer.tangentBuffer->AddRef();
	if (clone->_vertexDataBuffer.bitangentBuffer) clone->_vertexDataBuffer.bitangentBuffer->AddRef();
	if (clone->_vertexDataBuffer.boneIdBuffer)    clone->_vertexDataBuffer.boneIdBuffer->AddRef();
	if (clone->_vertexDataBuffer.weightBuffer)    clone->_vertexDataBuffer.weightBuffer->AddRef();

	clone->_indexBuffer = _indexBuffer;
	if (clone->_indexBuffer) clone->_indexBuffer->AddRef();

	// Setup vertex buffer binding pointers in BaseModel
	clone->_vertexBuffer.clear();
	clone->_vertexStride.clear();
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.positionBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT3));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.texcoordBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT2));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.normalBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT3));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.tangentBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT3));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.bitangentBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT3));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.boneIdBuffer);
	clone->_vertexStride.push_back(sizeof(XMUINT4));
	clone->_vertexBuffer.push_back(&clone->_vertexDataBuffer.weightBuffer);
	clone->_vertexStride.push_back(sizeof(XMFLOAT4));

	// 3. Deep copy Node Hierarchy
	std::unordered_map<const NodeInfo*, NodeInfo*> oldToNewNode;
	clone->_nodeList.reserve(_nodeList.size());
	for (const auto* oldNode : _nodeList)
	{
		NodeInfo* newNode = new NodeInfo();
		newNode->name = oldNode->name;
		newNode->localTM = oldNode->localTM;
		newNode->currentLocalTM = oldNode->currentLocalTM;
		newNode->worldTM = oldNode->worldTM;
		newNode->parent = nullptr;
		clone->_nodeList.push_back(newNode);
		clone->_nodeMap[newNode->name] = newNode;
		oldToNewNode[oldNode] = newNode;
	}
	for (size_t i = 0; i < _nodeList.size(); ++i)
	{
		if (_nodeList[i]->parent)
		{
			auto it = oldToNewNode.find(_nodeList[i]->parent);
			if (it != oldToNewNode.end())
			{
				clone->_nodeList[i]->parent = it->second;
			}
		}
	}

	// 4. Deep copy Mesh list
	clone->_meshList.reserve(_meshList.size());
	for (const auto* oldMesh : _meshList)
	{
		HierarchyMesh* newMesh = new HierarchyMesh();
		newMesh->name = oldMesh->name;
		newMesh->start = oldMesh->start;
		newMesh->count = oldMesh->count;
		newMesh->matIdx = oldMesh->matIdx;
		if (oldMesh->linkNode)
		{
			auto it = oldToNewNode.find(oldMesh->linkNode);
			if (it != oldToNewNode.end())
				newMesh->linkNode = it->second;
		}
		newMesh->boneList = oldMesh->boneList;
		for (auto& bone : newMesh->boneList)
		{
			if (bone.linkNode)
			{
				auto it = oldToNewNode.find(bone.linkNode);
				if (it != oldToNewNode.end())
					bone.linkNode = it->second;
			}
		}
		clone->_meshList.push_back(newMesh);
	}

	// 5. Copy animations & bone matrices
	clone->_aniList = _aniList;
	clone->m_boneMatrices = m_boneMatrices;

	// 6. Textures
	clone->m_Texture = m_Texture;
	clone->m_NormalTexture = m_NormalTexture;
	clone->m_embeddedSRV = m_embeddedSRV;
	if (clone->m_embeddedSRV)
	{
		clone->m_embeddedSRV->AddRef();
	}

	// 7. Initial update
	clone->UpdateNodeTM();

	return clone;
}

void SkinModel::BuildNodeHierarchy(const aiNode* node, NodeInfo* parent)
{
	if (!node)
		return;

	NodeInfo* info = new NodeInfo();
	info->name = ToWide(node->mName.C_Str());
	XMMATRIX localM = ToXMMatrix(node->mTransformation);
	XMStoreFloat4x4(&info->localTM, localM);
	XMStoreFloat4x4(&info->currentLocalTM, localM);
	XMStoreFloat4x4(&info->worldTM, localM);
	info->parent = parent;

	_nodeList.push_back(info);
	_nodeMap[info->name] = info;

	for (unsigned int i = 0; i < node->mNumChildren; ++i)
	{
		BuildNodeHierarchy(node->mChildren[i], info);
	}
}

NodeInfo* SkinModel::FindNodeByName(const std::wstring& name) const
{
	auto it = _nodeMap.find(name);
	if (it != _nodeMap.end())
		return it->second;
	return nullptr;
}

bool SkinModel::GetNodeWorldMatrix(const std::wstring& nodeName, XMMATRIX& outMatrix) const
{
	NodeInfo* node = FindNodeByName(nodeName);
	if (!node)
		return false;

	outMatrix = XMLoadFloat4x4(&node->worldTM);
	return true;
}

bool SkinModel::LoadEmbeddedTexture(ID3D11Device* device, ID3D11DeviceContext* dc, const aiTexture* tex)
{
	if (!device || !dc || !tex || !tex->pcData)
		return false;

	if (tex->mHeight == 0)
	{
		HRESULT hrCom = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
		bool shouldUninit = (hrCom == S_OK);

		IWICImagingFactory* factory = nullptr;
		IWICStream* stream = nullptr;
		IWICBitmapDecoder* decoder = nullptr;
		IWICBitmapFrameDecode* frame = nullptr;
		IWICFormatConverter* converter = nullptr;

		auto cleanup = [&]()
		{
			if (converter) converter->Release();
			if (frame) frame->Release();
			if (decoder) decoder->Release();
			if (stream) stream->Release();
			if (factory) factory->Release();
			if (shouldUninit) CoUninitialize();
		};

		if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))))
		{
			cleanup();
			return false;
		}
		if (FAILED(factory->CreateStream(&stream)))
		{
			cleanup();
			return false;
		}
		if (FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(tex->pcData), tex->mWidth)))
		{
			cleanup();
			return false;
		}
		if (FAILED(factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder)))
		{
			cleanup();
			return false;
		}
		if (FAILED(decoder->GetFrame(0, &frame)))
		{
			cleanup();
			return false;
		}
		if (FAILED(factory->CreateFormatConverter(&converter)))
		{
			cleanup();
			return false;
		}
		if (FAILED(converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom)))
		{
			cleanup();
			return false;
		}

		UINT width = 0, height = 0;
		if (FAILED(converter->GetSize(&width, &height)) || width == 0 || height == 0)
		{
			cleanup();
			return false;
		}

		std::vector<BYTE> pixels(static_cast<size_t>(width) * height * 4);
		if (FAILED(converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(pixels.size()), pixels.data())))
		{
			cleanup();
			return false;
		}

		cleanup();

		D3D11_TEXTURE2D_DESC desc = {};
		desc.Width = width;
		desc.Height = height;
		desc.MipLevels = 0;
		desc.ArraySize = 1;
		desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		desc.SampleDesc.Count = 1;
		desc.Usage = D3D11_USAGE_DEFAULT;
		desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
		desc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;

		ID3D11Texture2D* tex2D = nullptr;
		if (FAILED(device->CreateTexture2D(&desc, nullptr, &tex2D)))
			return false;

		dc->UpdateSubresource(tex2D, 0, nullptr, pixels.data(), width * 4, 0);

		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Format = desc.Format;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = -1;

		HRESULT hrSrv = device->CreateShaderResourceView(tex2D, &srvDesc, &m_embeddedSRV);
		tex2D->Release();
		if (FAILED(hrSrv))
			return false;

		dc->GenerateMips(m_embeddedSRV);
		return true;
	}

	return false;
}

void SkinModel::PlayAni(int idx, bool restart)
{
	if (idx < 0 || idx >= static_cast<int>(_aniList.size()))
		return;

	if (_playAniIdx == idx && !restart)
		return;

	_playAniIdx = idx;
	_aniList[_playAniIdx].Stop();
	_aniList[_playAniIdx].Play();
}

void SkinModel::StopAni()
{
	if (_playAniIdx >= 0 && _playAniIdx < static_cast<int>(_aniList.size()))
		_aniList[_playAniIdx].Stop();
}

void SkinModel::PauseAni()
{
	if (_playAniIdx >= 0 && _playAniIdx < static_cast<int>(_aniList.size()))
		_aniList[_playAniIdx].Pause();
}

bool SkinModel::IsCurrentAniFinished() const
{
	if (_playAniIdx < 0 || _playAniIdx >= static_cast<int>(_aniList.size()))
		return true;

	return !_aniList[_playAniIdx].IsRepeat() && _aniList[_playAniIdx].isStop();
}

void SkinModel::Update(float deltaTime)
{
	if (!_aniList.empty() && _playAniIdx >= 0 && _playAniIdx < static_cast<int>(_aniList.size()))
	{
		_aniList[_playAniIdx].UpdateAnimation(deltaTime);
	}

	UpdateNodeTM();
}

void SkinModel::UpdateNodeTM()
{
	for (auto* nodeItem : _nodeList)
	{
		XMMATRIX tm = XMLoadFloat4x4(&nodeItem->localTM);

		if (_playAniIdx >= 0 && _playAniIdx < static_cast<int>(_aniList.size()))
			_aniList[_playAniIdx].GetAniTM(nodeItem->name, tm);

		XMStoreFloat4x4(&nodeItem->currentLocalTM, tm);

		XMMATRIX worldM = tm;
		if (nodeItem->parent)
			worldM = tm * XMLoadFloat4x4(&nodeItem->parent->worldTM);

		XMStoreFloat4x4(&nodeItem->worldTM, worldM);
	}

	if (!_meshList.empty() && !_meshList[0]->boneList.empty())
	{
		const auto& bones = _meshList[0]->boneList;
		if (m_boneMatrices.size() != bones.size())
			m_boneMatrices.resize(bones.size());

		for (size_t i = 0; i < bones.size(); ++i)
		{
			XMMATRIX boneM = XMMatrixIdentity();
			if (bones[i].linkNode)
			{
				XMMATRIX offsetM = XMLoadFloat4x4(&bones[i].matOffset);
				XMMATRIX nodeWorldM = XMLoadFloat4x4(&bones[i].linkNode->worldTM);
				boneM = offsetM * nodeWorldM;
			}
			XMStoreFloat4x4(&m_boneMatrices[i], XMMatrixTranspose(boneM));
		}
	}
}

void SkinModel::Render(ID3D11DeviceContext* dc)
{
	if (_meshList.empty())
		return;

	SetRenderBuffers(dc);
}

bool SkinModel::LoadTexture(ID3D11Device* device, const WCHAR* filename)
{
	if (m_Texture)
	{
		m_Texture->Shutdown();
		delete m_Texture;
		m_Texture = nullptr;
	}

	m_Texture = new TextureClass();
	if (!m_Texture)
		return false;

	if (!m_Texture->Initialize(device, const_cast<WCHAR*>(filename)))
	{
		delete m_Texture;
		m_Texture = nullptr;
		return false;
	}

	return true;
}

bool SkinModel::LoadNormalTexture(ID3D11Device* device, const WCHAR* filename)
{
	if (m_NormalTexture)
	{
		m_NormalTexture->Shutdown();
		delete m_NormalTexture;
		m_NormalTexture = nullptr;
	}

	m_NormalTexture = new TextureClass();
	if (!m_NormalTexture)
		return false;

	if (!m_NormalTexture->Initialize(device, const_cast<WCHAR*>(filename)))
	{
		delete m_NormalTexture;
		m_NormalTexture = nullptr;
		return false;
	}

	return true;
}

ID3D11ShaderResourceView* SkinModel::GetTexture() const
{
	if (m_embeddedSRV)
		return m_embeddedSRV;
	if (m_Texture)
		return m_Texture->GetTexture();
	return nullptr;
}

ID3D11ShaderResourceView* SkinModel::GetNormalTexture() const
{
	if (m_NormalTexture)
		return m_NormalTexture->GetTexture();
	return nullptr;
}
