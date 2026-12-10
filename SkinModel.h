//====================================================================================
//		## SkinModel ## (Hardware Skinning Model Class)
//====================================================================================
#pragma once

#include "BaseModel.h"
#include "Animation.h"
#include "textureclass.h"
#include <vector>
#include <string>
#include <unordered_map>

struct aiNode;
struct aiScene;
struct aiTexture;

class SkinModel : public BaseModel
{
public:
	SkinModel();
	virtual ~SkinModel();

	bool Initialize(
		ID3D11Device* device,
		ID3D11DeviceContext* dc,
		const std::wstring& fbxPath,
		const std::wstring& fallbackTexPath = L"./data/Character/Player/Textures/Player.dds",
		const std::wstring& normalTexPath = L"./data/Character/Player/Textures/Player_Nomal.dds");

	bool LoadAnimation(const std::wstring& fbxPath, const std::wstring& animName, bool repeat);
	SkinModel* Clone() const;

	void Release() override;
	void Render(ID3D11DeviceContext* dc) override;

	void Update(float deltaTime);

	// Animation Function
	void PlayAni(int idx, bool restart = false);
	void StopAni();
	void PauseAni();
	bool IsCurrentAniFinished() const;
	int  GetCurrentAniIndex() const { return _playAniIdx; }

	// Get Function
	std::vector<HierarchyMesh*>& GetMeshList()      { return _meshList; }
	std::vector<NodeInfo*>&      GetNodeList()      { return _nodeList; }
	std::vector<Animation>&      GetAnimationList() { return _aniList; }
	const std::vector<XMFLOAT4X4>& GetBoneMatrices() const { return m_boneMatrices; }
	bool GetNodeWorldMatrix(const std::wstring& nodeName, XMMATRIX& outMatrix) const;

	Animation& GetAnimation(int num) { return _aniList[num]; }

	bool LoadTexture(ID3D11Device* device, const WCHAR* filename);
	bool LoadNormalTexture(ID3D11Device* device, const WCHAR* filename);
	ID3D11ShaderResourceView* GetTexture() const;
	ID3D11ShaderResourceView* GetNormalTexture() const;

protected:
	void UpdateNodeTM();

private:
	void BuildNodeHierarchy(const aiNode* node, NodeInfo* parent);
	NodeInfo* FindNodeByName(const std::wstring& name) const;
	bool LoadEmbeddedTexture(ID3D11Device* device, ID3D11DeviceContext* dc, const aiTexture* tex);

protected:
	int _playAniIdx = -1;

	std::vector<Animation>       _aniList;
	std::vector<NodeInfo*>       _nodeList;
	std::vector<HierarchyMesh*>  _meshList;
	std::vector<XMFLOAT4X4>      m_boneMatrices;
	std::unordered_map<std::wstring, NodeInfo*> _nodeMap;

private:
	TextureClass*             m_Texture = nullptr;
	TextureClass*             m_NormalTexture = nullptr;
	ID3D11ShaderResourceView* m_embeddedSRV = nullptr;
	bool                      m_isClone = false;
};
