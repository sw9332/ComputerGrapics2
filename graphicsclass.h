#ifndef _GRAPHICSCLASS_H_
#define _GRAPHICSCLASS_H_

#include "d3dclass.h"
#include "cameraclass.h"
#include "modelclass.h"
#include "colorshaderclass.h"
#include "lightshaderclass.h"
#include "lightclass.h"
#include "inputclass.h"
#include <vector>
#include <string>
#include "PlayerClass.h"
#include "SceneObjectInfo.h"
#include "Inventory.h"
#include "EnemyClass.h"
#include "Skybox.h"
#include "BumpMapShaderClass.h"
#include "GroundMultiTextureShaderClass.h"
#include "SkinModel.h"
#include "SkinShaderClass.h"
#include "textclass.h"
#include "HpBarClass.h"
#include "textureshaderclass.h"

const bool FULL_SCREEN = false;
const bool VSYNC_ENABLED = true;
const float SCREEN_DEPTH = 1000.0f;
const float SCREEN_NEAR = 0.1f;
const int OBJECTCOUNT = 24;

struct Bullet
{
	DirectX::XMFLOAT3 position;
	DirectX::XMFLOAT3 direction;
	float speed;
	float lifeTime;
	bool active;
};

struct SkyPet
{
	DirectX::XMFLOAT3 position;
	float yaw;
	float pitch;
	float roll;
	float orbitCenterX;
	float orbitCenterZ;
	float orbitRadiusX;
	float orbitRadiusZ;
	float orbitSpeed;
	float orbitAngle;
	float baseAltitude;
	float bobTimer;
	float bobFrequency;
	float bobAmplitude;
};

class GraphicsClass
{
public:
	GraphicsClass();
	GraphicsClass(const GraphicsClass&);
	~GraphicsClass();

	bool Initialize(int, int, HWND);
	void Shutdown();
	bool Frame(InputClass*);
	bool SpawnEnemy(DirectX::XMFLOAT3 spawnPos);
	void ResetEnemies();

	void OnResize(int width, int height, bool fullscreen, HWND hwnd);

private:
	bool InitializeTitleScreen(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, int screenWidth, int screenHeight);
	bool UpdateTitleQuad(ID3D11DeviceContext* deviceContext, int screenWidth, int screenHeight);
	bool Render(float);

private:
	D3DClass* m_D3D;
	CameraClass* m_Camera;

	std::vector<ModelClass*> m_objects;
	std::vector<ModelClass*> m_uniqueModels;

	struct InstancedBatch
	{
		ModelClass* model = nullptr;
		ID3D11Buffer* instanceBuffer = nullptr;
		UINT instanceCount = 0;
	};
	std::vector<InstancedBatch> m_instancedBatches;
	
	ColorShaderClass* m_ColorShader;

	LightShaderClass* m_LightShader;
	LightClass* m_Light;

	bool m_ambientOn;
	bool m_diffuseOn;
	bool m_specularOn;
	float m_intensity;

	Skybox* m_Skybox;

	PlayerClass* m_Player;
	EnemyClass* m_Enemy;
	std::vector<EnemyClass*> m_Enemies;
	Inventory* m_Inventory;

	std::vector<SceneObjectInfo> m_sceneInfo;

private:
	ModelClass* m_BumpModel;
	BumpMapShaderClass* m_BumpMapShader;
	GroundMultiTextureShaderClass* m_GroundMultiTextureShader;
	SkinModel* m_PlayerModel;
	SkinModel* m_EnemyModel;
	SkinModel* m_EnemyTemplateModel;
	std::vector<SkinModel*> m_EnemyModels;
	SkinShaderClass* m_SkinShader;
	ModelClass* m_SwordModel;
	ModelClass* m_PetModel;
	ModelClass* m_PurplePetModel;
	std::vector<SkyPet> m_skyPets;
	ModelClass* m_BulletModel;
	std::vector<Bullet> m_bullets;
	DirectX::XMFLOAT3 m_petPosition;
	float m_petBobTimer;
	float m_petYaw;
	float m_petOrbitAngle;

	TextClass* m_Text;
	int m_screenWidth;
	int m_screenHeight;
	int m_skeletonKills;

	HpBarClass* m_HpBar;
	bool m_isGameOver;

	ID3D11Texture2D* m_TitleTexture;
	ID3D11ShaderResourceView* m_TitleTextureSRV;
	ID3D11Buffer* m_TitleVertexBuffer;
	ID3D11Buffer* m_TitleIndexBuffer;
	TextureShaderClass* m_TextureShader;
	bool m_isTitleScreen;
};
#endif
