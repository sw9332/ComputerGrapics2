
#define NOMINMAX
#include "graphicsclass.h"
#include "Map.h"

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdio>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

#pragma comment(lib, "gdiplus.lib")

GraphicsClass::GraphicsClass()
{
    m_D3D = nullptr;
    m_Camera = nullptr;
    m_ColorShader = nullptr;

    m_LightShader = nullptr;
    m_Light = nullptr;

    m_Player = nullptr;
    m_Enemy = nullptr;
    m_Inventory = nullptr;
    m_Skybox = nullptr;

    m_BumpModel = nullptr;
    m_BumpMapShader = nullptr;
    m_GroundMultiTextureShader = nullptr;
    m_PlayerModel = nullptr;
    m_EnemyModel = nullptr;
    m_EnemyTemplateModel = nullptr;
    m_SkinShader = nullptr;
    m_SwordModel = nullptr;
    m_PetModel = nullptr;
    m_PurplePetModel = nullptr;
    m_skyPets.clear();
    m_BulletModel = nullptr;
    m_bullets.clear();
    m_petPosition = XMFLOAT3(0.0f, 3.0f, 0.0f);
    m_petBobTimer = 0.0f;
    m_petYaw = 0.0f;
    m_petOrbitAngle = 0.0f;
    m_Text = nullptr;
    m_screenWidth = 0;
    m_screenHeight = 0;
    m_skeletonKills = 0;

    m_HpBar = nullptr;
    m_isGameOver = false;

    m_TitleTexture = nullptr;
    m_TitleTextureSRV = nullptr;
    m_TitleVertexBuffer = nullptr;
    m_TitleIndexBuffer = nullptr;
    m_TextureShader = nullptr;
    m_isTitleScreen = true;

    m_ambientOn = true;
    m_diffuseOn = true;
    m_specularOn = true;

    m_intensity = 1.0f;
}

GraphicsClass::GraphicsClass(const GraphicsClass& other)
{
}

GraphicsClass::~GraphicsClass()
{
}

#pragma region Shutdown

void GraphicsClass::Shutdown()
{
    for (auto& batch : m_instancedBatches)
    {
        if (batch.instanceBuffer)
        {
            batch.instanceBuffer->Release();
            batch.instanceBuffer = nullptr;
        }
    }
    m_instancedBatches.clear();

    for (ModelClass* model : m_uniqueModels)
    {
        if (model)
        {
            model->Shutdown();
            delete model;
        }
    }

    m_uniqueModels.clear();
    m_objects.clear();
    m_sceneInfo.clear();

    if (m_ColorShader)
    {
        m_ColorShader->Shutdown();
        delete m_ColorShader;
        m_ColorShader = nullptr;
    }

    if (m_Camera)
    {
        delete m_Camera;
        m_Camera = nullptr;
    }

    if (m_LightShader)
    {
        m_LightShader->Shutdown();
        delete m_LightShader;
        m_LightShader = nullptr;
    }

    if (m_Light)
    {
        delete m_Light;
        m_Light = nullptr;
    }

    if (m_Player)
    {
        delete m_Player;
        m_Player = nullptr;
    }

    for (auto* enemy : m_Enemies)
    {
        if (enemy) delete enemy;
    }
    m_Enemies.clear();
    m_Enemy = nullptr;

    if (m_Inventory)
    {
        m_Inventory->Shutdown();
        delete m_Inventory;
        m_Inventory = nullptr;
    }

    if (m_Skybox)
    {
        m_Skybox->Shutdown();
        delete m_Skybox;
        m_Skybox = nullptr;
    }

    if (m_BumpMapShader)
    {
        m_BumpMapShader->Shutdown();
        delete m_BumpMapShader;
        m_BumpMapShader = nullptr;
    }

    if (m_BumpModel)
    {
        m_BumpModel->Shutdown();
        delete m_BumpModel;
        m_BumpModel = nullptr;
    }

    if (m_GroundMultiTextureShader)
    {
        m_GroundMultiTextureShader->Shutdown();
        delete m_GroundMultiTextureShader;
        m_GroundMultiTextureShader = nullptr;
    }

    if (m_SkinShader)
    {
        m_SkinShader->Shutdown();
        delete m_SkinShader;
        m_SkinShader = nullptr;
    }

    if (m_PlayerModel)
    {
        m_PlayerModel->Release();
        delete m_PlayerModel;
        m_PlayerModel = nullptr;
    }

    for (auto* model : m_EnemyModels)
    {
        if (model)
        {
            model->Release();
            delete model;
        }
    }
    m_EnemyModels.clear();
    m_EnemyModel = nullptr;

    if (m_EnemyTemplateModel)
    {
        m_EnemyTemplateModel->Release();
        delete m_EnemyTemplateModel;
        m_EnemyTemplateModel = nullptr;
    }

    if (m_SwordModel)
    {
        m_SwordModel->Shutdown();
        delete m_SwordModel;
        m_SwordModel = nullptr;
    }

    if (m_PetModel)
    {
        m_PetModel->Shutdown();
        delete m_PetModel;
        m_PetModel = nullptr;
    }

    if (m_PurplePetModel)
    {
        m_PurplePetModel->Shutdown();
        delete m_PurplePetModel;
        m_PurplePetModel = nullptr;
    }
    m_skyPets.clear();

    if (m_BulletModel)
    {
        m_BulletModel->Shutdown();
        delete m_BulletModel;
        m_BulletModel = nullptr;
    }
    m_bullets.clear();

    if (m_Text)
    {
        m_Text->Shutdown();
        delete m_Text;
        m_Text = nullptr;
    }

    if (m_HpBar)
    {
        m_HpBar->Shutdown();
        delete m_HpBar;
        m_HpBar = nullptr;
    }

    if (m_TitleTextureSRV)
    {
        m_TitleTextureSRV->Release();
        m_TitleTextureSRV = nullptr;
    }

    if (m_TitleTexture)
    {
        m_TitleTexture->Release();
        m_TitleTexture = nullptr;
    }

    if (m_TitleIndexBuffer)
    {
        m_TitleIndexBuffer->Release();
        m_TitleIndexBuffer = nullptr;
    }

    if (m_TitleVertexBuffer)
    {
        m_TitleVertexBuffer->Release();
        m_TitleVertexBuffer = nullptr;
    }

    if (m_TextureShader)
    {
        m_TextureShader->Shutdown();
        delete m_TextureShader;
        m_TextureShader = nullptr;
    }

    // Release D3D device/swapchain last after all GPU resources are freed
    if (m_D3D)
    {
        m_D3D->Shutdown();
        delete m_D3D;
        m_D3D = nullptr;
    }
}

#pragma endregion

#pragma region Initialize

bool GraphicsClass::Initialize(
    int screenWidth,
    int screenHeight,
    HWND hwnd)
{
    m_screenWidth = screenWidth;
    m_screenHeight = screenHeight;
    bool result;

    // =====================================================
    // 1. Direct3D ????
    // =====================================================

    m_D3D = new D3DClass();

    if (!m_D3D)
        return false;

    result = m_D3D->Initialize(
        screenWidth,
        screenHeight,
        VSYNC_ENABLED,
        hwnd,
        FULL_SCREEN,
        SCREEN_DEPTH,
        SCREEN_NEAR
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize Direct3D.",
            L"Error",
            MB_OK
        );

        return false;
    }

    // =====================================================
    // 2. ??????? ????
    // =====================================================

    m_Skybox = new Skybox();

    if (!m_Skybox)
        return false;

    result = m_Skybox->Initialize(
        m_D3D->GetDevice(),
        L"data/shaders.hlsl",
        L"data/Skybox/skymap.dds"
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize the skybox.",
            L"Error",
            MB_OK
        );

        return false;
    }

    // =====================================================
    // 3. ??????o ??? ????? ????
    // =====================================================

    m_GroundMultiTextureShader =
        new GroundMultiTextureShaderClass();

    if (!m_GroundMultiTextureShader)
        return false;

    result = m_GroundMultiTextureShader->Initialize(
        m_D3D->GetDevice(),
        hwnd
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize the ground multi-texture shader.",
            L"Ground MultiTexture Error",
            MB_OK
        );

        return false;
    }

    // =====================================================
    // 4. ???? ????
    // =====================================================

    m_Camera = new CameraClass();

    if (!m_Camera)
        return false;

    m_Camera->SetPosition(0.0f, 1.8f, -8.5f);
    m_Camera->SetRotation(8.0f, 0.0f, 0.0f);
    m_Camera->Render();


    // =====================================================
    // 5. ???? ???? ????
    // =====================================================

    m_Light = new LightClass();

    if (!m_Light)
        return false;

    m_Light->SetDirection(
        0.0f,
        -0.75f,
        0.5f
    );

    m_Light->SetDiffuseColor(
        1.0f,
        1.0f,
        1.0f,
        1.0f
    );

    // =====================================================
    // 6. ??? ???? ????? ????
    // =====================================================

    m_LightShader = new LightShaderClass();

    if (!m_LightShader)
        return false;

    result = m_LightShader->Initialize(
        m_D3D->GetDevice(),
        hwnd
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize the light shader.",
            L"Error",
            MB_OK
        );

        return false;
    }

    // =====================================================
    // 7. ?????? ????? ????
    // =====================================================

    m_BumpMapShader = new BumpMapShaderClass();

    if (!m_BumpMapShader)
        return false;

    result = m_BumpMapShader->Initialize(
        m_D3D->GetDevice(),
        hwnd
    );

    if (!result)
    {
        MessageBox(
            hwnd,
            L"Could not initialize the bump map shader.",
            L"Error",
            MB_OK
        );

        return false;
    }

    // =====================================================
    // 8. ?? ??????? ???? ????????
    // =====================================================

    m_sceneInfo = Map::CreateSceneInfo();

    m_objects.assign(m_sceneInfo.size(), nullptr);
    m_uniqueModels.clear();

    // =====================================================
    // 9. ???��? ????? ???? ????
    // =====================================================


    // =====================================================
    // 10. ??? ??????? ????
    // =====================================================

    std::unordered_map<std::wstring, ModelClass*> modelCache;
    std::unordered_map<std::wstring, std::vector<DirectX::XMFLOAT4X4>> instancedMatrices;
    std::unordered_map<std::wstring, ModelClass*> instancedModels;

    for (size_t i = 0; i < m_sceneInfo.size(); ++i)
    {
        const auto& info = m_sceneInfo[i];

        // ???��? ??? ????
        if (info.name == "TownGrass")
        {
            ModelClass* groundModel = new ModelClass();
            if (!groundModel)
                return false;

            result = groundModel->Initialize(
                m_D3D->GetDevice(),
                info.modelFile,
                L"./data/Ground/Ground.dds",
                L"./data/Ground/Ground_Normal.dds",
                L"./data/Ground/Ground_Alpha.dds",
                L"./data/Ground/Ground_Lightmap.dds"
            );

            if (!result)
            {
                delete groundModel;
                MessageBox(
                    hwnd,
                    L"Could not initialize the multi-textured ground.",
                    L"Ground MultiTexture Error",
                    MB_OK
                );

                return false;
            }

            m_uniqueModels.push_back(groundModel);
            m_objects[i] = groundModel;
            continue;
        }

        // ???? ???????
        const bool usesNormal = (info.useNormalMap && info.normalMapFile != nullptr);
        std::wstring cacheKey = std::wstring(info.modelFile ? info.modelFile : L"") +
            L"|" + (info.textureFile ? info.textureFile : L"") +
            L"|" + (usesNormal ? info.normalMapFile : L"");

        auto cached = modelCache.find(cacheKey);
        if (cached != modelCache.end())
        {
            m_objects[i] = cached->second;
            if (info.isInstanced)
            {
                XMMATRIX matRot = XMMatrixRotationRollPitchYaw(info.rotation.x, info.rotation.y, info.rotation.z);
                XMMATRIX matScale = XMMatrixScaling(info.scale.x, info.scale.y, info.scale.z);
                XMMATRIX matTrans = XMMatrixTranslation(info.position.x, info.position.y, info.position.z);
                XMFLOAT4X4 worldMat;
                XMStoreFloat4x4(&worldMat, matScale * matRot * matTrans);
                instancedMatrices[cacheKey].push_back(worldMat);
            }
            continue;
        }

        ModelClass* objModel = new ModelClass();
        if (!objModel)
            return false;

        if (usesNormal)
        {
            result = objModel->Initialize(
                m_D3D->GetDevice(),
                info.modelFile,
                info.textureFile,
                info.normalMapFile
            );

            if (!result)
            {
                delete objModel;
                std::wstring errMsg = L"Could not initialize normal mapped object:\n";
                errMsg += L"Name: " + std::wstring(info.name.begin(), info.name.end()) + L"\n";
                errMsg += L"Model: " + std::wstring(info.modelFile ? info.modelFile : L"null") + L"\n";
                errMsg += L"Texture: " + std::wstring(info.textureFile ? info.textureFile : L"null") + L"\n";
                errMsg += L"Normal: " + std::wstring(info.normalMapFile ? info.normalMapFile : L"null");
                MessageBox(
                    hwnd,
                    errMsg.c_str(),
                    L"Normal Map Error",
                    MB_OK
                );

                return false;
            }
        }
        else
        {
            result = objModel->Initialize(
                m_D3D->GetDevice(),
                info.modelFile,
                info.textureFile
            );

            if (!result)
            {
                delete objModel;
                MessageBox(
                    hwnd,
                    L"Could not initialize an object.",
                    L"Error",
                    MB_OK
                );

                return false;
            }
        }

        modelCache[cacheKey] = objModel;
        m_uniqueModels.push_back(objModel);
        m_objects[i] = objModel;

        if (info.isInstanced)
        {
            XMMATRIX matRot = XMMatrixRotationRollPitchYaw(info.rotation.x, info.rotation.y, info.rotation.z);
            XMMATRIX matScale = XMMatrixScaling(info.scale.x, info.scale.y, info.scale.z);
            XMMATRIX matTrans = XMMatrixTranslation(info.position.x, info.position.y, info.position.z);
            XMFLOAT4X4 worldMat;
            XMStoreFloat4x4(&worldMat, matScale * matRot * matTrans);
            instancedModels[cacheKey] = objModel;
            instancedMatrices[cacheKey].push_back(worldMat);
        }
    }

    // Create GPU instance buffers for instanced object batches
    m_instancedBatches.clear();
    for (const auto& kv : instancedMatrices)
    {
        const auto& mats = kv.second;
        if (mats.empty())
            continue;

        D3D11_BUFFER_DESC instDesc = {};
        instDesc.Usage = D3D11_USAGE_IMMUTABLE;
        instDesc.ByteWidth = static_cast<UINT>(sizeof(DirectX::XMFLOAT4X4) * mats.size());
        instDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

        D3D11_SUBRESOURCE_DATA instData = {};
        instData.pSysMem = mats.data();

        ID3D11Buffer* instBuffer = nullptr;
        HRESULT hrInst = m_D3D->GetDevice()->CreateBuffer(&instDesc, &instData, &instBuffer);
        if (FAILED(hrInst) || !instBuffer)
            return false;

        InstancedBatch batch;
        batch.model = instancedModels[kv.first];
        batch.instanceBuffer = instBuffer;
        batch.instanceCount = static_cast<UINT>(mats.size());
        m_instancedBatches.push_back(batch);
    }

    // =====================================================
    // 11. ?��???? ????
    // =====================================================

    m_SkinShader = new SkinShaderClass();

    if (!m_SkinShader)
        return false;

    if (!m_SkinShader->Initialize(m_D3D->GetDevice(), hwnd))
        return false;

    m_PlayerModel = new SkinModel();

    if (!m_PlayerModel)
        return false;

    if (!m_PlayerModel->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        L"./data/Character/Player/Animation/Idle.fbx",
        L"./data/Character/Player/Textures/Player.dds",
        L"./data/Character/Player/Textures/Player_Nomal.dds"))
    {
        return false;
    }

    if (!m_PlayerModel->LoadAnimation(L"./data/Character/Player/Animation/Idle.fbx", L"Idle", true))
        return false;

    if (!m_PlayerModel->LoadAnimation(L"./data/Character/Player/Animation/Run.fbx", L"Run", true))
        return false;

    if (!m_PlayerModel->LoadAnimation(L"./data/Character/Player/Animation/Attack.fbx", L"Attack", false))
        return false;

    if (!m_PlayerModel->LoadAnimation(L"./data/Character/Player/Animation/Death.fbx", L"Death", false))
        return false;

    m_Player = new PlayerClass();

    if (!m_Player)
        return false;

    m_Player->SetSkinModel(m_PlayerModel);
    m_Player->Initialize(
        XMFLOAT3(0.0f, -1.05f, -26.0f)
    );

    // =====================================================
    // Skeleton Monster Template (Loaded once from disk)
    // =====================================================
    m_EnemyTemplateModel = new SkinModel();
    if (!m_EnemyTemplateModel)
        return false;

    if (!m_EnemyTemplateModel->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        L"./data/Character/Enemy/Animation/Idle.fbx",
        L"./data/Character/Enemy/Textures/Skeleton.dds",
        L"./data/Character/Enemy/Textures/Skeleton_Nomal.dds"))
    {
        return false;
    }

    if (!m_EnemyTemplateModel->LoadAnimation(L"./data/Character/Enemy/Animation/Idle.fbx", L"Idle", true) ||
        !m_EnemyTemplateModel->LoadAnimation(L"./data/Character/Enemy/Animation/Walk.fbx", L"Walk", true) ||
        !m_EnemyTemplateModel->LoadAnimation(L"./data/Character/Enemy/Animation/Attack.fbx", L"Attack", false) ||
        !m_EnemyTemplateModel->LoadAnimation(L"./data/Character/Enemy/Animation/Death.fbx", L"Death", false))
    {
        return false;
    }

    // =====================================================
    // Skeleton Monsters (EnemyClass + SkinModel + FSM)
    // Distributed in strategic locations across the village
    // =====================================================
    srand(static_cast<unsigned int>(time(nullptr)));

    const XMFLOAT3 enemySpawns[] = {
        XMFLOAT3(0.0f, -1.05f, -6.0f),    // Village Entrance Road
        XMFLOAT3(3.0f, -1.05f, 6.0f),     // Plaza East
        XMFLOAT3(-4.5f, -1.05f, 5.0f),    // Plaza West
        XMFLOAT3(7.0f, -1.05f, 0.0f),     // Plaza South-East
        XMFLOAT3(-18.0f, -1.05f, 1.0f),   // West Market Street Alley
        XMFLOAT3(-10.0f, -1.05f, 9.0f),   // West Residential Area
        XMFLOAT3(18.0f, -1.05f, -1.0f),   // East Artisan / Blacksmith District
        XMFLOAT3(11.0f, -1.05f, 8.0f),    // East Street Corner
        XMFLOAT3(0.0f, -1.05f, 15.0f),    // North Town Hall Forecourt
    };
    const int numEnemies = sizeof(enemySpawns) / sizeof(enemySpawns[0]);

    for (int i = 0; i < numEnemies; ++i)
    {
        if (!SpawnEnemy(enemySpawns[i]))
            return false;
    }

    // =====================================================
    // Player Attack Bullet Model
    // =====================================================
    m_BulletModel = new ModelClass();
    if (!m_BulletModel)
        return false;

    if (!m_BulletModel->Initialize(
        m_D3D->GetDevice(),
        L"./data/Bullet/Bullet.fbx",
        L"./data/Bullet/Bullet.dds"))
    {
        return false;
    }

    m_SwordModel = new ModelClass();
    if (!m_SwordModel)
        return false;

    if (!m_SwordModel->Initialize(
        m_D3D->GetDevice(),
        L"./data/Sword/Sword.fbx",
        L"./data/Sword/Sword.dds",
        L"./data/Sword/Sword_Nomal.dds"))
    {
        return false;
    }

    m_PetModel = new ModelClass();
    if (!m_PetModel)
        return false;

    if (!m_PetModel->Initialize(
        m_D3D->GetDevice(),
        L"./data/Pet/Pet_Green/Pet.fbx",
        L"./data/Pet/Pet_Green/Pet.dds",
        L"./data/Pet/Pet_Green/Pet_Nomal.dds"))
    {
        delete m_PetModel;
        m_PetModel = nullptr;
        MessageBox(
            hwnd,
            L"Could not initialize Pet model. Check ./data/Pet/Pet_Green/ paths.",
            L"Pet Error",
            MB_OK
        );
        return false;
    }

    m_petOrbitAngle = 0.0f;
    m_petPosition = XMFLOAT3(3.2f, 1.2f, 1.0f);
    m_petBobTimer = 0.0f;
    m_petYaw = XM_PI;

    // =====================================================
    // Sky Flying Purple Pets (Pet_People)
    // =====================================================
    m_PurplePetModel = new ModelClass();
    if (!m_PurplePetModel)
        return false;

    if (!m_PurplePetModel->Initialize(
        m_D3D->GetDevice(),
        L"./data/Pet/Pet_People/Pet_People.fbx",
        L"./data/Pet/Pet_People/Pet_People.dds",
        L"./data/Pet/Pet_People/Pet_People_Nomal.dds"))
    {
        delete m_PurplePetModel;
        m_PurplePetModel = nullptr;
        MessageBox(
            hwnd,
            L"Could not initialize Purple Pet model. Check ./data/Pet/Pet_People/ paths.",
            L"Pet Error",
            MB_OK
        );
        return false;
    }

    m_skyPets.clear();

    // Purple Pet 1: Orbiting Central Town Square & Fountain
    SkyPet skyPet1;
    skyPet1.orbitCenterX = 0.0f;
    skyPet1.orbitCenterZ = 6.0f;
    skyPet1.orbitRadiusX = 14.0f;
    skyPet1.orbitRadiusZ = 12.0f;
    skyPet1.orbitSpeed = 0.35f;
    skyPet1.orbitAngle = 0.0f;
    skyPet1.baseAltitude = 5.0f;
    skyPet1.bobTimer = 0.0f;
    skyPet1.bobFrequency = 1.8f;
    skyPet1.bobAmplitude = 0.40f;
    skyPet1.position = XMFLOAT3(skyPet1.orbitCenterX + skyPet1.orbitRadiusX, skyPet1.baseAltitude, skyPet1.orbitCenterZ);
    skyPet1.yaw = XM_PI;
    skyPet1.pitch = 0.0f;
    skyPet1.roll = 0.0f;
    m_skyPets.push_back(skyPet1);

    // Purple Pet 2: Orbiting Western Market District
    SkyPet skyPet2;
    skyPet2.orbitCenterX = -13.0f;
    skyPet2.orbitCenterZ = -4.0f;
    skyPet2.orbitRadiusX = 13.0f;
    skyPet2.orbitRadiusZ = 15.0f;
    skyPet2.orbitSpeed = 0.30f;
    skyPet2.orbitAngle = XM_PI * 0.7f;
    skyPet2.baseAltitude = 5.6f;
    skyPet2.bobTimer = 1.5f;
    skyPet2.bobFrequency = 1.6f;
    skyPet2.bobAmplitude = 0.45f;
    skyPet2.position = XMFLOAT3(skyPet2.orbitCenterX + cosf(skyPet2.orbitAngle) * skyPet2.orbitRadiusX, skyPet2.baseAltitude, skyPet2.orbitCenterZ + sinf(skyPet2.orbitAngle) * skyPet2.orbitRadiusZ);
    skyPet2.yaw = XM_PI * 1.7f;
    skyPet2.pitch = 0.0f;
    skyPet2.roll = 0.0f;
    m_skyPets.push_back(skyPet2);

    // Purple Pet 3: Orbiting Eastern Artisan Quarter
    SkyPet skyPet3;
    skyPet3.orbitCenterX = 13.0f;
    skyPet3.orbitCenterZ = -2.0f;
    skyPet3.orbitRadiusX = 12.0f;
    skyPet3.orbitRadiusZ = 14.0f;
    skyPet3.orbitSpeed = 0.32f;
    skyPet3.orbitAngle = XM_PI * 1.4f;
    skyPet3.baseAltitude = 5.2f;
    skyPet3.bobTimer = 3.0f;
    skyPet3.bobFrequency = 1.7f;
    skyPet3.bobAmplitude = 0.38f;
    skyPet3.position = XMFLOAT3(skyPet3.orbitCenterX + cosf(skyPet3.orbitAngle) * skyPet3.orbitRadiusX, skyPet3.baseAltitude, skyPet3.orbitCenterZ + sinf(skyPet3.orbitAngle) * skyPet3.orbitRadiusZ);
    skyPet3.yaw = XM_PI * 0.4f;
    skyPet3.pitch = 0.0f;
    skyPet3.roll = 0.0f;
    m_skyPets.push_back(skyPet3);

    m_Camera->FollowPlayer(m_Player->GetPosition());

    // =====================================================
    // 12. ?��??? ????
    // =====================================================

    m_Inventory = new Inventory();

    if (!m_Inventory)
        return false;

    if (!m_Inventory->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        hwnd,
        screenWidth,
        screenHeight))
    {
        delete m_Inventory;
        m_Inventory = nullptr;

        return false;
    }

    // =====================================================
    // 13. Text UI (Scene Info)
    // =====================================================

    m_Text = new TextClass();
    if (!m_Text)
        return false;

    XMMATRIX baseViewMatrix = XMMatrixIdentity();

    result = m_Text->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        hwnd,
        screenWidth,
        screenHeight,
        baseViewMatrix
    );

    if (!result)
    {
        delete m_Text;
        m_Text = nullptr;
        MessageBox(hwnd, L"Could not initialize the text object.", L"Error", MB_OK);
        return false;
    }

    // =====================================================
    // 14. Player HP Bar UI & Game Over Screen
    // =====================================================
    m_HpBar = new HpBarClass();
    if (!m_HpBar)
        return false;

    if (!m_HpBar->Initialize(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        hwnd,
        screenWidth,
        screenHeight))
    {
        delete m_HpBar;
        m_HpBar = nullptr;
        MessageBox(hwnd, L"Could not initialize HP Bar UI.", L"Error", MB_OK);
        return false;
    }
    m_isGameOver = false;

    // =====================================================
    // 15. Title Screen UI (Title.dds + Developer & Controls)
    // =====================================================
    if (!InitializeTitleScreen(
        m_D3D->GetDevice(),
        m_D3D->GetDeviceContext(),
        hwnd,
        screenWidth,
        screenHeight))
    {
        MessageBox(hwnd, L"Could not initialize the title screen.", L"Error", MB_OK);
        return false;
    }
    m_isTitleScreen = true;

    return true;
}

void GraphicsClass::OnResize(int width, int height, bool fullscreen, HWND hwnd)
{
    m_screenWidth = width;
    m_screenHeight = height;

    if (m_D3D)
    {
        m_D3D->Resize(width, height, fullscreen, hwnd, SCREEN_NEAR, SCREEN_DEPTH);
    }

    if (m_HpBar)
    {
        m_HpBar->OnResize(width, height, m_D3D->GetDeviceContext());
    }

    if (m_TitleVertexBuffer)
    {
        UpdateTitleQuad(m_D3D->GetDeviceContext(), width, height);
    }
}

bool GraphicsClass::InitializeTitleScreen(ID3D11Device* device, ID3D11DeviceContext* deviceContext, HWND hwnd, int screenWidth, int screenHeight)
{
    m_TextureShader = new TextureShaderClass();
    if (!m_TextureShader || !m_TextureShader->Initialize(device, hwnd))
    {
        return false;
    }

    const wchar_t* candidates[] = {
        L"./data/UI/Title/Title.dds",
        L"data/UI/Title/Title.dds",
        L"Framework/data/UI/Title/Title.dds",
        L"../data/UI/Title/Title.dds"
    };

    FILE* fp = nullptr;
    for (const wchar_t* path : candidates)
    {
        _wfopen_s(&fp, path, L"rb");
        if (fp) break;
    }
    if (!fp) return false;

    DWORD magic = 0;
    fread(&magic, 4, 1, fp);
    DWORD hdr[31] = {};
    fread(hdr, sizeof(hdr), 1, fp);
    int w = static_cast<int>(hdr[2]); // dwHeight
    int h = static_cast<int>(hdr[1]); // dwWidth
    // DDS_HEADER: [0]=dwSize, [1]=dwFlags, [2]=dwHeight, [3]=dwWidth
    h = static_cast<int>(hdr[2]);
    w = static_cast<int>(hdr[3]);
    if (w <= 0 || h <= 0)
    {
        fclose(fp);
        return false;
    }

    std::vector<BYTE> rawData(static_cast<size_t>(w) * h * 4);
    fread(rawData.data(), 1, rawData.size(), fp);
    fclose(fp);

    for (size_t i = 3; i < rawData.size(); i += 4)
    {
        rawData[i] = 0xFF;
    }

    static bool s_gdiStarted = false;
    static ULONG_PTR s_gdiToken = 0;
    if (!s_gdiStarted)
    {
        Gdiplus::GdiplusStartupInput gdiInput;
        if (Gdiplus::GdiplusStartup(&s_gdiToken, &gdiInput, nullptr) == Gdiplus::Ok)
            s_gdiStarted = true;
    }

    {
        Gdiplus::Bitmap bmp(w, h, w * 4, PixelFormat32bppARGB, rawData.data());
        Gdiplus::Graphics g(&bmp);
        g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);

        Gdiplus::FontFamily fontFamily(L"Malgun Gothic");
        Gdiplus::Font titleFont(&fontFamily, 42.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);
        Gdiplus::Font textFont(&fontFamily, 22.0f, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        Gdiplus::Font startFont(&fontFamily, 24.0f, Gdiplus::FontStyleBold, Gdiplus::UnitPixel);

        Gdiplus::StringFormat centerFmt;
        centerFmt.SetAlignment(Gdiplus::StringAlignmentCenter);

        Gdiplus::StringFormat leftFmt;
        leftFmt.SetAlignment(Gdiplus::StringAlignmentNear);

        Gdiplus::SolidBrush blackBrush(Gdiplus::Color(255, 0, 0, 0));
        Gdiplus::SolidBrush whiteBrush(Gdiplus::Color(255, 255, 255, 255));
        Gdiplus::SolidBrush bgBrush(Gdiplus::Color(140, 0, 0, 0));

        // Simple dark backdrop for readability
        g.FillRectangle(&bgBrush, 40.0f, static_cast<float>(h - 245), 470.0f, 210.0f);

        // Scene Title
        const wchar_t* wTitle = L"A Peaceful Haven: The Village Square";
        g.DrawString(wTitle, -1, &titleFont, Gdiplus::RectF(2.0f, 52.0f, static_cast<float>(w), 60.0f), &centerFmt, &blackBrush);
        g.DrawString(wTitle, -1, &titleFont, Gdiplus::RectF(0.0f, 50.0f, static_cast<float>(w), 60.0f), &centerFmt, &whiteBrush);

        // 개발자: 김선욱
        const wchar_t wDev[] = { 0xAC1C, 0xBC1C, 0xC790, L':', L' ', 0xAE40, 0xC120, 0xC6B1, 0 };
        // 조작키:
        const wchar_t wCtrlTitle[] = { 0xC870, 0xC791, 0xD0A4, L':', 0 };
        // WASD / 방향키 : 이동 (Shift : 달리기)
        const wchar_t wCtrl1[] = {
            L'W', L'A', L'S', L'D', L' ', L'/', L' ', 0xBC29, 0xD5A5, 0xD0A4, L' ', L':', L' ', 0xC774, 0xB3D9,
            L' ', L'(', L'S', L'h', L'i', L'f', L't', L' ', L':', L' ', 0xB2EC, 0xB9AC, 0xAE30, L')', 0
        };
        // 마우스 이동 : 시점 회전
        const wchar_t wCtrl2[] = {
            0xB9C8, 0xC6B0, 0xC2A4, L' ', 0xC774, 0xB3D9, L' ', L':', L' ', 0xC2DC, 0xC810, L' ', 0xD68C, 0xC804, 0
        };
        // 마우스 좌클릭 : 공격
        const wchar_t wCtrl3[] = {
            0xB9C8, 0xC6B0, 0xC2A4, L' ', 0xC88C, 0xD074, 0xB9AD, L' ', L':', L' ', 0xACF5, 0xACA9, 0
        };
        // R : 재시작 / ESC : 종료
        const wchar_t wCtrl4[] = {
            L'R', L' ', L':', L' ', 0xC7AC, 0xC2DC, 0xC791, L' ', L'/', L' ',
            L'E', L'S', L'C', L' ', L':', L' ', 0xC885, 0xB8CC, 0
        };
        // Press SPACE to Start
        const wchar_t* wStart = L"Press SPACE to Start";

        float textX = 60.0f;
        float textY = static_cast<float>(h - 235);
        float textW = 440.0f;

        g.DrawString(wDev, -1, &textFont, Gdiplus::RectF(textX, textY, textW, 30.0f), &leftFmt, &whiteBrush);
        g.DrawString(wCtrlTitle, -1, &textFont, Gdiplus::RectF(textX, textY + 36.0f, textW, 30.0f), &leftFmt, &whiteBrush);
        g.DrawString(wCtrl1, -1, &textFont, Gdiplus::RectF(textX, textY + 68.0f, textW, 30.0f), &leftFmt, &whiteBrush);
        g.DrawString(wCtrl2, -1, &textFont, Gdiplus::RectF(textX, textY + 98.0f, textW, 30.0f), &leftFmt, &whiteBrush);
        g.DrawString(wCtrl3, -1, &textFont, Gdiplus::RectF(textX, textY + 128.0f, textW, 30.0f), &leftFmt, &whiteBrush);
        g.DrawString(wCtrl4, -1, &textFont, Gdiplus::RectF(textX, textY + 158.0f, textW, 30.0f), &leftFmt, &whiteBrush);

        g.DrawString(wStart, -1, &startFont, Gdiplus::RectF(2.0f, static_cast<float>(h - 78), static_cast<float>(w), 40.0f), &centerFmt, &blackBrush);
        g.DrawString(wStart, -1, &startFont, Gdiplus::RectF(0.0f, static_cast<float>(h - 80), static_cast<float>(w), 40.0f), &centerFmt, &whiteBrush);
    }

    D3D11_TEXTURE2D_DESC texDesc = {};
    texDesc.Width = static_cast<UINT>(w);
    texDesc.Height = static_cast<UINT>(h);
    texDesc.MipLevels = 1;
    texDesc.ArraySize = 1;
    texDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    texDesc.SampleDesc.Count = 1;
    texDesc.Usage = D3D11_USAGE_DEFAULT;
    texDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = rawData.data();
    initData.SysMemPitch = static_cast<UINT>(w * 4);

    if (FAILED(device->CreateTexture2D(&texDesc, &initData, &m_TitleTexture)))
        return false;

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
    srvDesc.Format = texDesc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    if (FAILED(device->CreateShaderResourceView(m_TitleTexture, &srvDesc, &m_TitleTextureSRV)))
        return false;

    D3D11_BUFFER_DESC vbd = {};
    vbd.Usage = D3D11_USAGE_DYNAMIC;
    vbd.ByteWidth = sizeof(float) * 5 * 6;
    vbd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    vbd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&vbd, nullptr, &m_TitleVertexBuffer)))
        return false;

    unsigned long indices[6] = { 0, 1, 2, 3, 4, 5 };
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = sizeof(unsigned long) * 6;
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;
    D3D11_SUBRESOURCE_DATA idata = {};
    idata.pSysMem = indices;
    if (FAILED(device->CreateBuffer(&ibd, &idata, &m_TitleIndexBuffer)))
        return false;

    return UpdateTitleQuad(deviceContext, screenWidth, screenHeight);
}

bool GraphicsClass::UpdateTitleQuad(ID3D11DeviceContext* deviceContext, int screenWidth, int screenHeight)
{
    if (!m_TitleVertexBuffer || !deviceContext)
        return false;

    struct TitleVertex
    {
        XMFLOAT3 position;
        XMFLOAT2 texture;
    };

    float left = -static_cast<float>(screenWidth) * 0.5f;
    float right = left + static_cast<float>(screenWidth);
    float top = static_cast<float>(screenHeight) * 0.5f;
    float bottom = top - static_cast<float>(screenHeight);

    TitleVertex vertices[6];
    vertices[0].position = XMFLOAT3(left, top, 0.0f);
    vertices[0].texture = XMFLOAT2(0.0f, 0.0f);
    vertices[1].position = XMFLOAT3(right, bottom, 0.0f);
    vertices[1].texture = XMFLOAT2(1.0f, 1.0f);
    vertices[2].position = XMFLOAT3(left, bottom, 0.0f);
    vertices[2].texture = XMFLOAT2(0.0f, 1.0f);
    vertices[3].position = XMFLOAT3(left, top, 0.0f);
    vertices[3].texture = XMFLOAT2(0.0f, 0.0f);
    vertices[4].position = XMFLOAT3(right, top, 0.0f);
    vertices[4].texture = XMFLOAT2(1.0f, 0.0f);
    vertices[5].position = XMFLOAT3(right, bottom, 0.0f);
    vertices[5].texture = XMFLOAT2(1.0f, 1.0f);

    D3D11_MAPPED_SUBRESOURCE mapped = {};
    if (FAILED(deviceContext->Map(m_TitleVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        return false;

    memcpy(mapped.pData, vertices, sizeof(vertices));
    deviceContext->Unmap(m_TitleVertexBuffer, 0);
    return true;
}

void GraphicsClass::ResetEnemies()
{
    for (auto* enemy : m_Enemies)
    {
        if (enemy) delete enemy;
    }
    m_Enemies.clear();

    for (auto* model : m_EnemyModels)
    {
        if (model)
        {
            model->Release();
            delete model;
        }
    }
    m_EnemyModels.clear();
    m_EnemyModel = nullptr;

    m_bullets.clear();
    m_skeletonKills = 0;

    const XMFLOAT3 enemySpawns[] = {
        XMFLOAT3(0.0f, -1.05f, -6.0f),    // Village Entrance Road
        XMFLOAT3(3.0f, -1.05f, 6.0f),     // Plaza East
        XMFLOAT3(-4.5f, -1.05f, 5.0f),    // Plaza West
        XMFLOAT3(7.0f, -1.05f, 0.0f),     // Plaza South-East
        XMFLOAT3(-18.0f, -1.05f, 1.0f),   // West Market Street Alley
        XMFLOAT3(-10.0f, -1.05f, 9.0f),   // West Residential Area
        XMFLOAT3(18.0f, -1.05f, -1.0f),   // East Artisan / Blacksmith District
        XMFLOAT3(11.0f, -1.05f, 8.0f),    // East Street Corner
        XMFLOAT3(0.0f, -1.05f, 15.0f),    // North Town Hall Forecourt
    };
    const int numEnemies = sizeof(enemySpawns) / sizeof(enemySpawns[0]);

    for (int i = 0; i < numEnemies; ++i)
    {
        SpawnEnemy(enemySpawns[i]);
    }
}

bool GraphicsClass::SpawnEnemy(DirectX::XMFLOAT3 spawnPos)
{
    if (!m_EnemyTemplateModel)
        return false;

    // Fast in-memory clone without disk reads or Assimp parsing (0ms freeze-free!)
    SkinModel* enemyModel = m_EnemyTemplateModel->Clone();
    if (!enemyModel)
        return false;

    EnemyClass* enemy = new EnemyClass();
    if (!enemy)
    {
        delete enemyModel;
        return false;
    }

    enemy->SetSkinModel(enemyModel);
    enemy->Initialize(spawnPos);

    m_EnemyModels.push_back(enemyModel);
    m_Enemies.push_back(enemy);

    if (!m_Enemy)
    {
        m_Enemy = enemy;
        m_EnemyModel = enemyModel;
    }

    return true;
}

#pragma endregion

#pragma region Frame

bool GraphicsClass::Frame(InputClass* Input)
{
    static float rotation = 0.0f;

    static LARGE_INTEGER s_freq = {};
    static LARGE_INTEGER s_prevTime = {};
    static bool s_timerInit = false;

    if (!s_timerInit)
    {
        QueryPerformanceFrequency(&s_freq);
        QueryPerformanceCounter(&s_prevTime);
        s_timerInit = true;
    }

    LARGE_INTEGER currTime;
    QueryPerformanceCounter(&currTime);

    float deltaTime = 0.0f;
    if (s_freq.QuadPart > 0)
    {
        deltaTime = static_cast<float>(currTime.QuadPart - s_prevTime.QuadPart)
                  / static_cast<float>(s_freq.QuadPart);
    }
    s_prevTime = currTime;

    if (deltaTime < 0.0f) deltaTime = 0.0f;
    if (deltaTime > 0.25f) deltaTime = 0.25f;

    // Dynamic Scene Information
    int totalPolygons = 0;
    for (size_t i = 0; i < m_objects.size(); ++i)
    {
        if (m_objects[i])
            totalPolygons += m_objects[i]->GetIndexCount() / 3;
    }
    if (m_PlayerModel) totalPolygons += m_PlayerModel->GetIndexCount() / 3;
    for (size_t i = 0; i < m_EnemyModels.size(); ++i)
    {
        if (m_EnemyModels[i])
            totalPolygons += m_EnemyModels[i]->GetIndexCount() / 3;
    }
    if (m_SwordModel) totalPolygons += m_SwordModel->GetIndexCount() / 3;
    if (m_PetModel) totalPolygons += m_PetModel->GetIndexCount() / 3;
    if (m_PurplePetModel) totalPolygons += (m_PurplePetModel->GetIndexCount() / 3) * static_cast<int>(m_skyPets.size());
    if (m_BulletModel) totalPolygons += (m_BulletModel->GetIndexCount() / 3) * static_cast<int>(m_bullets.size());
    if (m_Skybox) totalPolygons += m_Skybox->GetFaceCount();

    int totalObjects = static_cast<int>(m_sceneInfo.size())
                     + (m_PlayerModel ? 1 : 0)
                     + static_cast<int>(m_Enemies.size())
                     + (m_SwordModel ? 1 : 0)
                     + (m_PetModel ? 1 : 0)
                     + static_cast<int>(m_skyPets.size())
                     + (m_Skybox ? 1 : 0);

    // Dynamic FPS & CPU calculation
    static int s_fpsCount = 0;
    static float s_fpsTimer = 0.0f;
    static int s_currentFps = 60;
    static float s_currentCpu = 0.0f;
    static ULARGE_INTEGER s_lastKernel = { 0 }, s_lastUser = { 0 }, s_lastTime = { 0 };
    static SYSTEM_INFO s_sysInfo = {};
    static bool s_cpuInit = false;

    if (!s_cpuInit)
    {
        GetSystemInfo(&s_sysInfo);
        FILETIME ftCreation, ftExit, ftKernel, ftUser, ftNow;
        GetProcessTimes(GetCurrentProcess(), &ftCreation, &ftExit, &ftKernel, &ftUser);
        GetSystemTimeAsFileTime(&ftNow);
        s_lastKernel.LowPart = ftKernel.dwLowDateTime; s_lastKernel.HighPart = ftKernel.dwHighDateTime;
        s_lastUser.LowPart = ftUser.dwLowDateTime; s_lastUser.HighPart = ftUser.dwHighDateTime;
        s_lastTime.LowPart = ftNow.dwLowDateTime; s_lastTime.HighPart = ftNow.dwHighDateTime;
        s_cpuInit = true;
    }

    s_fpsCount++;
    s_fpsTimer += deltaTime;
    if (s_fpsTimer >= 0.5f)
    {
        s_currentFps = static_cast<int>(s_fpsCount / s_fpsTimer);
        s_fpsCount = 0;
        s_fpsTimer = 0.0f;

        FILETIME ftCreation, ftExit, ftKernel, ftUser, ftNow;
        GetProcessTimes(GetCurrentProcess(), &ftCreation, &ftExit, &ftKernel, &ftUser);
        GetSystemTimeAsFileTime(&ftNow);
        ULARGE_INTEGER k, u, t;
        k.LowPart = ftKernel.dwLowDateTime; k.HighPart = ftKernel.dwHighDateTime;
        u.LowPart = ftUser.dwLowDateTime; u.HighPart = ftUser.dwHighDateTime;
        t.LowPart = ftNow.dwLowDateTime; t.HighPart = ftNow.dwHighDateTime;

        ULONGLONG procDiff = (k.QuadPart - s_lastKernel.QuadPart) + (u.QuadPart - s_lastUser.QuadPart);
        ULONGLONG timeDiff = (t.QuadPart - s_lastTime.QuadPart);
        if (timeDiff > 0 && s_sysInfo.dwNumberOfProcessors > 0)
        {
            s_currentCpu = (float)((double)procDiff / (double)(timeDiff * s_sysInfo.dwNumberOfProcessors) * 100.0);
            if (s_currentCpu > 100.0f) s_currentCpu = 100.0f;
        }
        s_lastKernel = k;
        s_lastUser = u;
        s_lastTime = t;
    }

    if (m_Text)
    {
        m_Text->UpdateSceneInfo(
            s_currentFps,
            s_currentCpu,
            totalPolygons,
            totalObjects,
            m_screenWidth,
            m_screenHeight,
            m_D3D->GetDeviceContext()
        );
    }

    static bool k5_down = false;
    static bool k6_down = false;
    static bool k7_down = false;

    // =====================================================
    // ???? ????
    // =====================================================

    // 5??: Ambient On / Off
    if (Input->IsKeyDown('5'))
    {
        if (!k5_down)
        {
            m_ambientOn = !m_ambientOn;
            k5_down = true;
        }
    }
    else
    {
        k5_down = false;
    }

    // 6??: Diffuse On / Off
    if (Input->IsKeyDown('6'))
    {
        if (!k6_down)
        {
            m_diffuseOn = !m_diffuseOn;
            k6_down = true;
        }
    }
    else
    {
        k6_down = false;
    }

    // 7??: Specular On / Off
    if (Input->IsKeyDown('7'))
    {
        if (!k7_down)
        {
            m_specularOn = !m_specularOn;
            k7_down = true;
        }
    }
    else
    {
        k7_down = false;
    }

    // 8??: ???? ???? ????
    if (Input->IsKeyDown('8'))
    {
        m_intensity += 0.6f * deltaTime;

        if (m_intensity > 3.0f)
            m_intensity = 3.0f;
    }

    // 9??: ???? ???? ????
    if (Input->IsKeyDown('9'))
    {
        m_intensity -= 0.6f * deltaTime;

        if (m_intensity < 0.0f)
            m_intensity = 0.0f;
    }

    // =====================================================
    // ??????? ???
    // =====================================================

    rotation += (XM_PI * 0.3f) * deltaTime;

    if (rotation > XM_2PI)
        rotation -= XM_2PI;

    // =====================================================
    // ???? ???? ????
    // =====================================================

    // deltaTime measured via QueryPerformanceCounter above

    // ???�J ???
    // Title Screen: wait for Spacebar before starting the scene
    if (m_isTitleScreen)
    {
        if (Input->IsKeyDown(VK_SPACE))
        {
            m_isTitleScreen = false;
        }
        return Render(rotation);
    }

    // Check for Restart if Game Over
    if (m_isGameOver)
    {
        if (Input->IsKeyDown('R'))
        {
            m_Player->ResetHp();
            ResetEnemies();
            m_isGameOver = false;
        }
    }

    // 3rd-person camera rotation (DirectInput mouse)
    {
        float mouseDeltaX = Input->GetMouseDeltaX();
        float mouseDeltaY = Input->GetMouseDeltaY();

        m_Camera->Rotate(
            mouseDeltaX,
            mouseDeltaY
        );
    }

    // Player movement, animation (Idle / Run / Attack), and left-click attack
    bool keyW = Input->IsKeyDown('W') || Input->IsKeyDown(VK_UP);
    bool keyA = Input->IsKeyDown('A') || Input->IsKeyDown(VK_LEFT);
    bool keyS = Input->IsKeyDown('S') || Input->IsKeyDown(VK_DOWN);
    bool keyD = Input->IsKeyDown('D') || Input->IsKeyDown(VK_RIGHT);
    bool leftClick = Input->IsLeftMouseDown();

    m_Player->Frame(
        deltaTime,
        keyW,
        keyA,
        keyS,
        keyD,
        leftClick,
        m_Camera->GetYaw()
    );

    // Follow player in 3rd-person view
    m_Camera->FollowPlayer(m_Player->GetPosition());

    for (size_t i = 0; i < m_Enemies.size(); ++i)
    {
        if (m_Enemies[i] && m_Player)
        {
            m_Enemies[i]->Frame(deltaTime, m_Player->GetPosition());
            if (m_Enemies[i]->PopAttackHit())
            {
                m_Player->TakeDamage(15.0f);
                if (m_Player->IsDead())
                {
                    m_isGameOver = true;
                }
            }
        }
    }

    if (m_HpBar && m_Player)
    {
        m_HpBar->Update(
            m_Player->GetCurrentHp(),
            m_Player->GetMaxHp(),
            m_D3D->GetDeviceContext()
        );
    }

    // Check if player shoots a bullet (0.5s after left-click attack)
    XMFLOAT3 bPos, bDir;
    if (m_Player && m_Player->PopBulletSpawn(bPos, bDir))
    {
        Bullet b;
        b.position = bPos;
        b.direction = bDir;
        b.speed = 22.0f;
        b.lifeTime = 3.0f;
        b.active = true;
        m_bullets.push_back(b);
    }

    // Update bullets & check collision with skeletons
    for (size_t b = 0; b < m_bullets.size(); ++b)
    {
        if (!m_bullets[b].active)
            continue;

        m_bullets[b].lifeTime -= deltaTime;
        if (m_bullets[b].lifeTime <= 0.0f)
        {
            m_bullets[b].active = false;
            continue;
        }

        m_bullets[b].position.x += m_bullets[b].direction.x * m_bullets[b].speed * deltaTime;
        m_bullets[b].position.z += m_bullets[b].direction.z * m_bullets[b].speed * deltaTime;

        const float bound = 33.0f;
        if (fabsf(m_bullets[b].position.x) > bound || fabsf(m_bullets[b].position.z) > bound)
        {
            m_bullets[b].active = false;
            continue;
        }

        // Collision check with living skeletons
        for (size_t e = 0; e < m_Enemies.size(); ++e)
        {
            if (!m_Enemies[e] || m_Enemies[e]->IsDead())
                continue;

            XMFLOAT3 ePos = m_Enemies[e]->GetPosition();
            float dx = m_bullets[b].position.x - ePos.x;
            float dz = m_bullets[b].position.z - ePos.z;
            float distSq = dx * dx + dz * dz;

            const float hitRadius = 1.2f;
            if (distSq <= hitRadius * hitRadius)
            {
                m_bullets[b].active = false;
                m_Enemies[e]->TakeDamage(100.0f); // Plays non-repeating Death animation
                m_skeletonKills++;

                // Spawn 1 skeleton randomly around death location
                int spawnCount = 1;
                for (int s = 0; s < spawnCount; ++s)
                {
                    float randAngle = static_cast<float>(rand() % 360) * (XM_PI / 180.0f);
                    float randDist = 4.0f + static_cast<float>(rand() % 50) * 0.1f;
                    float spawnX = std::max(-26.0f, std::min(26.0f, ePos.x + cosf(randAngle) * randDist));
                    float spawnZ = std::max(-24.0f, std::min(24.0f, ePos.z + sinf(randAngle) * randDist));
                    SpawnEnemy(XMFLOAT3(spawnX, -1.05f, spawnZ));
                }
                break;
            }
        }
    }

    m_bullets.erase(
        std::remove_if(m_bullets.begin(), m_bullets.end(), [](const Bullet& b) { return !b.active; }),
        m_bullets.end()
    );

    // Green Pet orbiting around the Village Well (0.0f, 1.0f, 1.0f)
    m_petBobTimer += deltaTime * 2.5f;
    {
        const float wellCenterX = 0.0f;
        const float wellCenterZ = 1.0f;
        const float orbitRadius = 3.2f;
        const float orbitSpeed = 0.8f;
        const float baseAltitude = 1.2f;

        m_petOrbitAngle += orbitSpeed * deltaTime;
        if (m_petOrbitAngle > XM_2PI) m_petOrbitAngle -= XM_2PI;

        float bobbing = sinf(m_petBobTimer) * 0.20f;
        m_petPosition.x = wellCenterX + cosf(m_petOrbitAngle) * orbitRadius;
        m_petPosition.y = baseAltitude + bobbing;
        m_petPosition.z = wellCenterZ + sinf(m_petOrbitAngle) * orbitRadius;

        float vx = -sinf(m_petOrbitAngle) * orbitRadius * orbitSpeed;
        float vz = cosf(m_petOrbitAngle) * orbitRadius * orbitSpeed;
        m_petYaw = atan2f(vx, vz) + XM_PI;
    }

    // Sky Purple Pets smooth orbiting and banking flight simulation
    for (size_t i = 0; i < m_skyPets.size(); ++i)
    {
        SkyPet& pet = m_skyPets[i];
        pet.orbitAngle += pet.orbitSpeed * deltaTime;
        if (pet.orbitAngle > XM_2PI) pet.orbitAngle -= XM_2PI;

        pet.bobTimer += deltaTime * pet.bobFrequency;
        float bobOffset = sinf(pet.bobTimer) * pet.bobAmplitude;

        float targetX = pet.orbitCenterX + cosf(pet.orbitAngle) * pet.orbitRadiusX;
        float targetZ = pet.orbitCenterZ + sinf(pet.orbitAngle) * pet.orbitRadiusZ;
        float targetY = pet.baseAltitude + bobOffset;

        // Tangent velocity vector along orbit ellipse
        float vx = -sinf(pet.orbitAngle) * pet.orbitRadiusX * pet.orbitSpeed;
        float vz = cosf(pet.orbitAngle) * pet.orbitRadiusZ * pet.orbitSpeed;
        float targetYaw = atan2f(vx, vz) + XM_PI;

        float smoothT = 1.0f - expf(-4.0f * deltaTime);
        pet.position.x += (targetX - pet.position.x) * smoothT;
        pet.position.y += (targetY - pet.position.y) * smoothT;
        pet.position.z += (targetZ - pet.position.z) * smoothT;

        float diffYaw = targetYaw - pet.yaw;
        while (diffYaw > XM_PI)  diffYaw -= XM_2PI;
        while (diffYaw < -XM_PI) diffYaw += XM_2PI;
        pet.yaw += diffYaw * (1.0f - expf(-5.0f * deltaTime));

        // Smooth bank tilt (roll) into turns
        pet.roll = -diffYaw * 1.8f;
    }

    return Render(rotation);
}

#pragma endregion

#pragma region Render

bool GraphicsClass::Render(float rotation)
{
    XMMATRIX worldMatrix;
    XMMATRIX viewMatrix;
    XMMATRIX projectionMatrix;

    bool result;

    // ??? ????
    m_D3D->BeginScene(
        0.20f,
        0.05f,
        0.32f,
        1.0f
    );

    if (m_isTitleScreen && m_TitleTextureSRV && m_TitleVertexBuffer && m_TitleIndexBuffer && m_TextureShader)
    {
        XMMATRIX titleWorld = XMMatrixIdentity();
        XMMATRIX titleView = XMMatrixIdentity();
        XMMATRIX titleOrtho = XMMatrixOrthographicLH(
            (float)m_screenWidth,
            (float)m_screenHeight,
            -1.0f,
            1000.0f
        );

        unsigned int stride = sizeof(float) * 5;
        unsigned int offset = 0;
        ID3D11DeviceContext* dc = m_D3D->GetDeviceContext();
        dc->IASetVertexBuffers(0, 1, &m_TitleVertexBuffer, &stride, &offset);
        dc->IASetIndexBuffer(m_TitleIndexBuffer, DXGI_FORMAT_R32_UINT, 0);
        dc->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

        result = m_TextureShader->Render(
            dc,
            6,
            titleWorld,
            titleView,
            titleOrtho,
            m_TitleTextureSRV
        );
        if (!result)
            return false;

        m_D3D->EndScene();
        return true;
    }

    m_Camera->GetViewMatrix(viewMatrix);

    m_D3D->GetWorldMatrix(worldMatrix);
    m_D3D->GetProjectionMatrix(projectionMatrix);

    // =====================================================
    // ??????? ??????
    // =====================================================

    m_Skybox->Render(
        m_D3D->GetDeviceContext(),
        viewMatrix,
        projectionMatrix,
        m_Camera->GetPosition()
    );

    // =====================================================
    // ???��? ????? ????? ????
    // =====================================================

    XMFLOAT4 diffuseColors[NUM_LIGHTS];
    XMFLOAT4 lightPositions[NUM_LIGHTS];

    {

        float ambVal =
            m_ambientOn
            ? (0.25f * m_intensity)
            : 0.0f;

        float diffVal =
            m_diffuseOn
            ? (1.5f * m_intensity)
            : 0.0f;

        float specVal =
            m_specularOn
            ? (3.0f * m_intensity)
            : 0.0f;

        // ?��???? ????? ???? ????
        // Slot 0: Green Pet Point Light orbiting the well
        const float kPetLightRange = 5.0f;
        if (m_PetModel)
        {
            lightPositions[0] = XMFLOAT4(
                m_petPosition.x,
                m_petPosition.y,
                m_petPosition.z,
                kPetLightRange
            );

            diffuseColors[0] = XMFLOAT4(
                ambVal,                    // Base ambient for the scene
                diffVal * 5.5f,            // Intense green diffuse
                specVal,                   // Specular for directional sun
                2.0f                       // 2.0 = Green light color
            );
        }
        else
        {
            lightPositions[0] = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
            diffuseColors[0] = XMFLOAT4(ambVal, 0.0f, specVal, 0.0f);
        }

        // Slots 1..2: Sky Flying Purple Pets Spotlights (downward beam illuminating the ground)
        const size_t numSkyPets = m_skyPets.size();
        for (size_t k = 0; k < 2; ++k)
        {
            size_t slot = 1 + k;
            if (k < numSkyPets)
            {
                lightPositions[slot] = XMFLOAT4(
                    m_skyPets[k].position.x,
                    m_skyPets[k].position.y,
                    m_skyPets[k].position.z,
                    15.0f // Spotlight range reaching down from sky to ground
                );
                diffuseColors[slot] = XMFLOAT4(
                    0.0f,
                    diffVal * 6.5f, // Intense purple illumination
                    0.0f,
                    3.0f            // 3.0 = Purple Spotlight!
                );
            }
            else
            {
                lightPositions[slot] = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
                diffuseColors[slot] = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
            }
        }

        // Slots 3..15: Unused (orange/blue street lamp point lights removed)
        for (int i = 3; i < NUM_LIGHTS; ++i)
        {
            lightPositions[i] = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
            diffuseColors[i] = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    // =====================================================
    // ?????? ???? ????
    // =====================================================

    XMFLOAT4 bumpLightControls(
        m_ambientOn ? 1.0f : 0.0f,
        m_diffuseOn ? 1.0f : 0.0f,
        m_specularOn ? 1.0f : 0.0f,
        m_intensity
    );

    // =====================================================
    // ???? ??? ??????? ??????
    // =====================================================

    for (size_t i = 0; i < m_sceneInfo.size(); ++i)
    {
        const auto& info = m_sceneInfo[i];
        if (info.isInstanced)
            continue;

        // ?? ???
        XMFLOAT3 position = info.position;

        // ???? followsPlayer ????????? ?��???? ????? ???
        // ??, ?��???? ??u?? ??????? ????
        if (info.followsPlayer)
        {
            position = m_Player->GetPosition();
        }

        XMMATRIX matRot = XMMatrixRotationRollPitchYaw(
            info.rotation.x,
            info.rotation.y,
            info.rotation.z
        );


        if (info.followsPlayer)
        {
            XMMATRIX matPlayerYaw =
                XMMatrixRotationY(
                    m_Player->GetCurrentYaw()
                );

            matRot = matRot * matPlayerYaw;
        }
        else if (info.spins)
        {
            XMMATRIX matSpin =
                XMMatrixRotationY(rotation);

            matRot = matRot * matSpin;
        }

        XMMATRIX matScale = XMMatrixScaling(
            info.scale.x,
            info.scale.y,
            info.scale.z
        );

        XMMATRIX matTrans = XMMatrixTranslation(
            position.x,
            position.y,
            position.z
        );

        XMMATRIX modelWorld =
            matScale * matRot * matTrans;

        // ?? ???? ????
        m_objects[i]->Render(
            m_D3D->GetDeviceContext()
        );

        // TownGrass: ??????o ?????
        if (info.name == "TownGrass")
        {
            ID3D11ShaderResourceView** textures =
                m_objects[i]->GetTextureArray();

            if (!textures ||
                !textures[0] ||
                !textures[1] ||
                !textures[2] ||
                !textures[3])
            {
                return false;
            }

            result = m_GroundMultiTextureShader->Render(
                m_D3D->GetDeviceContext(),
                m_objects[i]->GetIndexCount(),
                modelWorld,
                viewMatrix,
                projectionMatrix,
                textures[0],
                textures[1],
                textures[2],
                textures[3],
                diffuseColors,
                lightPositions,
                16.0f
            );
        }

        // ???? ???????
        else if (info.useNormalMap &&
            info.normalMapFile != nullptr)
        {
            result = m_BumpMapShader->Render(
                m_D3D->GetDeviceContext(),
                m_objects[i]->GetIndexCount(),
                modelWorld,
                viewMatrix,
                projectionMatrix,
                m_objects[i]->GetTextureArray(),
                m_Light->GetDirection(),
                m_Light->GetDiffuseColor(),
                1.0f,
                1.0f,
                bumpLightControls,
                diffuseColors,
                lightPositions
            );
        }

        // ??? ???????
        else
        {
            result = m_LightShader->Render(
                m_D3D->GetDeviceContext(),
                m_objects[i]->GetIndexCount(),
                modelWorld,
                viewMatrix,
                projectionMatrix,
                m_objects[i]->GetTexture(),
                diffuseColors,
                lightPositions
            );
        }

        if (!result)
            return false;
    }

    // Instanced Normal-Mapped Objects (e.g., all Trees in 1 draw call)
    for (const auto& batch : m_instancedBatches)
    {
        if (!batch.model || !batch.instanceBuffer || batch.instanceCount == 0)
            continue;

        batch.model->Render(m_D3D->GetDeviceContext());
        result = m_BumpMapShader->RenderInstanced(
            m_D3D->GetDeviceContext(),
            batch.model->GetIndexCount(),
            static_cast<int>(batch.instanceCount),
            batch.instanceBuffer,
            static_cast<UINT>(sizeof(DirectX::XMFLOAT4X4)),
            viewMatrix,
            projectionMatrix,
            batch.model->GetTextureArray(),
            m_Light->GetDirection(),
            m_Light->GetDiffuseColor(),
            1.0f,
            1.0f,
            bumpLightControls,
            diffuseColors,
            lightPositions
        );
        if (!result)
            return false;
    }

    // =====================================================
    // Animated Player Character (SkinModel + SkinShaderClass)
    // =====================================================

    if (m_PlayerModel && m_SkinShader && m_Player)
    {
        XMFLOAT3 playerPos = m_Player->GetPosition();
        XMMATRIX matScale = XMMatrixScaling(1.6f, 1.6f, 1.6f);
        XMMATRIX matRot = XMMatrixRotationY(m_Player->GetCurrentYaw());
        XMMATRIX matTrans = XMMatrixTranslation(playerPos.x, playerPos.y, playerPos.z);
        XMMATRIX playerWorld = matScale * matRot * matTrans;

        m_PlayerModel->Render(m_D3D->GetDeviceContext());
        result = m_SkinShader->Render(
            m_D3D->GetDeviceContext(),
            m_PlayerModel->GetIndexCount(),
            playerWorld,
            viewMatrix,
            projectionMatrix,
            m_PlayerModel->GetTexture(),
            m_PlayerModel->GetNormalTexture(),
            diffuseColors,
            lightPositions,
            m_PlayerModel->GetBoneMatrices()
        );

        if (!result)
            return false;

        // Player Right Hand Sword (ModelClass + BumpMapShaderClass)
        if (m_SwordModel && m_BumpMapShader)
        {
            XMMATRIX handWorld = XMMatrixIdentity();
            if (m_PlayerModel->GetNodeWorldMatrix(L"mixamorig:RightHand", handWorld))
            {
                // Center sword grip (+0.35, 0, -0.35) -> origin, align diagonal blade along +Z, scale to one-handed size
                XMMATRIX toOrigin = XMMatrixTranslation(-0.35f, 0.0f, 0.35f);
                XMMATRIX alignZ = XMMatrixRotationY(XM_PIDIV4);
                const float swordScale = 0.50f;
                XMMATRIX scaleM = XMMatrixScaling(swordScale, swordScale, swordScale);

                // Orient in RightHand bone space (-X thumb/forward side, +Y fingers, +Z palm)
                const float tiltAngle = 0.35f;
                XMVECTOR targetZ = XMVector3Normalize(XMVectorSet(-cosf(tiltAngle), sinf(tiltAngle), 0.0f, 0.0f));
                XMVECTOR approxY = XMVectorSet(0.0f, 0.0f, 1.0f, 0.0f);
                XMVECTOR targetX = XMVector3Normalize(XMVector3Cross(approxY, targetZ));
                XMVECTOR targetY = XMVector3Cross(targetZ, targetX);

                XMMATRIX orientInHand(
                    targetX,
                    targetY,
                    targetZ,
                    XMVectorSet(0.005f, 0.018f, 0.012f, 1.0f)
                );

                XMMATRIX swordWorld = toOrigin * alignZ * scaleM * orientInHand * handWorld * playerWorld;

                m_SwordModel->Render(m_D3D->GetDeviceContext());
                result = m_BumpMapShader->Render(
                    m_D3D->GetDeviceContext(),
                    m_SwordModel->GetIndexCount(),
                    swordWorld,
                    viewMatrix,
                    projectionMatrix,
                    m_SwordModel->GetTextureArray(),
                    m_Light->GetDirection(),
                    m_Light->GetDiffuseColor(),
                    1.0f,
                    1.0f,
                    bumpLightControls,
                    diffuseColors,
                    lightPositions
                );

                if (!result)
                    return false;
            }
        }
    }

    // =====================================================
    // Animated Skeleton Monsters (EnemyClass + SkinModel + SkinShaderClass)
    // =====================================================
    for (size_t i = 0; i < m_Enemies.size(); ++i)
    {
        if (i < m_EnemyModels.size() && m_EnemyModels[i] && m_SkinShader && m_Enemies[i])
        {
            XMFLOAT3 enemyPos = m_Enemies[i]->GetPosition();
            XMMATRIX matScale = XMMatrixScaling(1.6f, 1.6f, 1.6f);
            XMMATRIX matRot = XMMatrixRotationY(m_Enemies[i]->GetCurrentYaw());
            XMMATRIX matTrans = XMMatrixTranslation(enemyPos.x, enemyPos.y, enemyPos.z);
            XMMATRIX enemyWorld = matScale * matRot * matTrans;

            m_EnemyModels[i]->Render(m_D3D->GetDeviceContext());
            result = m_SkinShader->Render(
                m_D3D->GetDeviceContext(),
                m_EnemyModels[i]->GetIndexCount(),
                enemyWorld,
                viewMatrix,
                projectionMatrix,
                m_EnemyModels[i]->GetTexture(),
                m_EnemyModels[i]->GetNormalTexture(),
                diffuseColors,
                lightPositions,
                m_EnemyModels[i]->GetBoneMatrices()
            );

            if (!result)
                return false;
        }
    }

    // =====================================================
    // Player Attack Bullets (ModelClass + LightShaderClass)
    // =====================================================
    if (m_BulletModel && m_LightShader)
    {
        for (const auto& bullet : m_bullets)
        {
            if (!bullet.active)
                continue;

            const float bScale = 0.5f;
            XMMATRIX scaleM = XMMatrixScaling(bScale, bScale, bScale);
            float bulletYaw = atan2f(bullet.direction.x, bullet.direction.z);
            XMMATRIX rotM = XMMatrixRotationY(bulletYaw);
            XMMATRIX transM = XMMatrixTranslation(bullet.position.x, bullet.position.y, bullet.position.z);
            XMMATRIX bulletWorld = scaleM * rotM * transM;

            m_BulletModel->Render(m_D3D->GetDeviceContext());
            result = m_LightShader->Render(
                m_D3D->GetDeviceContext(),
                m_BulletModel->GetIndexCount(),
                bulletWorld,
                viewMatrix,
                projectionMatrix,
                m_BulletModel->GetTexture(),
                diffuseColors,
                lightPositions
            );

            if (!result)
                return false;
        }
    }

    // =====================================================
    // ?��??? ??????
    // =====================================================

    // =====================================================
    // Pet Companion (ModelClass + BumpMapShaderClass)
    // =====================================================
    if (m_PetModel && m_BumpMapShader)
    {
        const float petScaleVal = 0.85f;
        XMMATRIX petScale = XMMatrixScaling(petScaleVal, petScaleVal, petScaleVal);
        XMMATRIX petRot = XMMatrixRotationX(XM_PIDIV2) * XMMatrixRotationY(m_petYaw);
        XMMATRIX petTrans = XMMatrixTranslation(
            m_petPosition.x,
            m_petPosition.y,
            m_petPosition.z
        );
        XMMATRIX petWorld = petScale * petRot * petTrans;

        m_PetModel->Render(m_D3D->GetDeviceContext());
        result = m_BumpMapShader->Render(
            m_D3D->GetDeviceContext(),
            m_PetModel->GetIndexCount(),
            petWorld,
            viewMatrix,
            projectionMatrix,
            m_PetModel->GetTextureArray(),
            m_Light->GetDirection(),
            m_Light->GetDiffuseColor(),
            1.0f,
            1.0f,
            bumpLightControls,
            diffuseColors,
            lightPositions
        );

        if (!result)
            return false;
    }

    // =====================================================
    // Sky Flying Purple Pets (Pet_People + BumpMapShader)
    // =====================================================
    if (m_PurplePetModel && m_BumpMapShader)
    {
        const float purplePetScaleVal = 0.85f;
        XMMATRIX petScale = XMMatrixScaling(purplePetScaleVal, purplePetScaleVal, purplePetScaleVal);

        for (size_t i = 0; i < m_skyPets.size(); ++i)
        {
            const SkyPet& pet = m_skyPets[i];

            XMMATRIX petRot = XMMatrixRotationZ(pet.roll)
                            * XMMatrixRotationX(XM_PIDIV2 + pet.pitch)
                            * XMMatrixRotationY(pet.yaw);

            XMMATRIX petTrans = XMMatrixTranslation(
                pet.position.x,
                pet.position.y,
                pet.position.z
            );
            XMMATRIX petWorld = petScale * petRot * petTrans;

            m_PurplePetModel->Render(m_D3D->GetDeviceContext());
            result = m_BumpMapShader->Render(
                m_D3D->GetDeviceContext(),
                m_PurplePetModel->GetIndexCount(),
                petWorld,
                viewMatrix,
                projectionMatrix,
                m_PurplePetModel->GetTextureArray(),
                m_Light->GetDirection(),
                m_Light->GetDiffuseColor(),
                1.0f,
                1.0f,
                bumpLightControls,
                diffuseColors,
                lightPositions
            );

            if (!result)
                return false;
        }
    }

    m_Inventory->Render(
        viewMatrix,
        projectionMatrix
    );

    // =====================================================
    // In-Game HUD Rendering
    // =====================================================
    if (m_Text)
    {
        XMMATRIX worldMatrix = XMMatrixIdentity();
        XMMATRIX orthoMatrix = XMMatrixOrthographicLH(
            (float)m_screenWidth,
            (float)m_screenHeight,
            0.0f,
            1000.0f
        );

        m_Text->Render(
            m_D3D->GetDeviceContext(),
            worldMatrix,
            orthoMatrix
        );
    }

    // =====================================================
    // Player HP Bar & Game Over UI Rendering
    // =====================================================
    if (m_HpBar)
    {
        XMMATRIX worldMatrix = XMMatrixIdentity();
        XMMATRIX orthoMatrix = XMMatrixOrthographicLH(
            (float)m_screenWidth,
            (float)m_screenHeight,
            0.0f,
            1000.0f
        );

        m_HpBar->Render(
            m_D3D->GetDeviceContext(),
            worldMatrix,
            orthoMatrix,
            m_isGameOver,
            m_skeletonKills
        );
    }

    // ??? ????
    m_D3D->EndScene();

    return true;
}

#pragma endregion
