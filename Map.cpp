#include "Map.h"

using namespace DirectX;

std::vector<SceneObjectInfo> Map::CreateSceneInfo()
{
    using V3 = XMFLOAT3;

    std::vector<SceneObjectInfo> objects;

    auto MakeObj = [](
        const std::string& name,
        const wchar_t* model,
        const wchar_t* texture,
        V3 pos,
        V3 scale,
        V3 rot,
        bool followsPlayer,
        bool spins,
        const wchar_t* normalMap = nullptr,
        bool useNormalMap = false) -> SceneObjectInfo
    {
        SceneObjectInfo info;
        info.name = name;
        info.modelFile = model;
        info.textureFile = texture;
        info.position = pos;
        info.scale = scale;
        info.rotation = rot;
        info.followsPlayer = followsPlayer;
        info.spins = spins;
        info.normalMapFile = normalMap;
        info.useNormalMap = useNormalMap;
        return info;
    };

    // =====================================================
    // 1. Player: Handled separately by SkinModel + SkinShaderClass
    //    (Idle / Run / Attack skeletal animations from ./data/Character/Player/Animation)
    // =====================================================

    // =====================================================
    // 2. Village NPCs (Lit by Point Lights)
    // =====================================================

    // General Store Merchant NPC
    objects.push_back(MakeObj(
        "ShopNPC",
        L"./data/Character/Character/Character2.fbx",
        L"./data/Character/Character/Character2.dds",
        V3(-14.5f, -0.30f, 3.0f),
        V3(1.5f, 1.5f, 1.5f),
        V3(XM_PIDIV2, XM_PI, 0.0f),
        false, false,
        L"./data/Character/Character/Character2_Nomal.dds",
        true
    ));

    // Blacksmith Master Artisan NPC
    objects.push_back(MakeObj(
        "BlacksmithNPC",
        L"./data/Character/Character/Character3.fbx",
        L"./data/Character/Character/Character3.dds",
        V3(13.5f, -0.30f, -3.0f),
        V3(1.5f, 1.5f, 1.5f),
        V3(XM_PIDIV2, -XM_PI * 0.25f, 0.0f),
        false, false,
        L"./data/Character/Character/Character3_Nomal.dds",
        true
    ));

    // Town Plaza Girl NPC
    objects.push_back(MakeObj(
        "PlazaNPC_Girl",
        L"./data/Character/Character/Character2.fbx",
        L"./data/Character/Character/Character2.dds",
        V3(2.5f, -0.30f, 0.0f),
        V3(1.5f, 1.5f, 1.5f),
        V3(XM_PIDIV2, -XM_PI * 0.7f, 0.0f),
        false, false,
        L"./data/Character/Character/Character2_Nomal.dds",
        true
    ));

    // Town Plaza Boy NPC
    objects.push_back(MakeObj(
        "PlazaNPC_Boy",
        L"./data/Character/Character/Character3.fbx",
        L"./data/Character/Character/Character3.dds",
        V3(-2.5f, -0.30f, 2.5f),
        V3(1.5f, 1.5f, 1.5f),
        V3(XM_PIDIV2, XM_PI * 0.4f, 0.0f),
        false, false,
        L"./data/Character/Character/Character3_Nomal.dds",
        true
    ));

    // =====================================================
    // 3. Ground (Multi-Texture & Anisotropic Normal Map)
    // =====================================================

    objects.push_back(MakeObj(
        "TownGrass",
        L"./data/Ground/Ground.fbx",
        L"./data/Ground/Ground.dds",
        V3(0.0f, -1.05f, 0.0f),
        V3(40.0f, 40.0f, 40.0f),
        V3(XM_PIDIV2, 0.0f, 0.0f),
        false, false,
        L"./data/Ground/Ground_Normal.dds",
        true
    ));

    // =====================================================
    // 4. Central Landmark: Ancient Town Well (with Normal Map)
    // =====================================================

    objects.push_back(MakeObj(
        "VillageWell",
        L"./data/Props/Well.fbx",
        L"./data/Props/Well.dds",
        V3(0.0f, 1.0f, 1.0f),
        V3(4.0f, 4.0f, 4.0f),
        V3(XM_PIDIV2, 0.0f, 0.0f),
        false, false,
        L"./data/Props/Well_Nomal.dds",
        true
    ));

    // =====================================================
    // 5. South Gatehouse District (Town Entrance)
    // =====================================================

    // Left Gatehouse Guard Post (Mossy House, scale 7.5, Y = -1.05f, moved clear of South Fence)
    objects.push_back(MakeObj(
        "Gatehouse_Left",
        L"./data/Props/Mossy House.fbx",
        L"./data/Props/Mossy House.dds",
        V3(-8.5f, -1.05f, -23.0f),
        V3(7.5f, 7.5f, 7.5f),
        V3(XM_PIDIV2, XM_PIDIV2, 0.0f),
        false, false,
        L"./data/Props/Mossy House_Nomal.dds",
        true
    ));

    // Right Gatehouse Guard Post (Fantasy Mossy House, scale 7.5, Y = -1.05f, symmetric with Left)
    objects.push_back(MakeObj(
        "Gatehouse_Right",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(8.5f, -1.05f, -23.0f),
        V3(7.5f, 7.5f, 7.5f),
        V3(XM_PIDIV2, -XM_PIDIV2, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // =====================================================
    // 6. West Commercial & Market Street (Facing Shops)
    // =====================================================

    // North side of Market Street: General Store (Stone House1, scale 11.0, Y = -1.05f)
    objects.push_back(MakeObj(
        "GeneralStore",
        L"./data/Props/Stone House1.fbx",
        L"./data/Props/Stone House1.dds",
        V3(-16.0f, -1.05f, 7.0f),
        V3(11.0f, 11.0f, 11.0f),
        V3(XM_PIDIV2, 0.0f, 0.0f),
        false, false,
        L"./data/Props/Stone House1_Nomal.dds",
        true
    ));

    // South side of Market Street: Village Tavern / Inn (Mossy House, scale 10.5, Y = -1.05f)
    objects.push_back(MakeObj(
        "VillageInn",
        L"./data/Props/Mossy House.fbx",
        L"./data/Props/Mossy House.dds",
        V3(-16.0f, -1.05f, -7.0f),
        V3(10.5f, 10.5f, 10.5f),
        V3(XM_PIDIV2, XM_PI, 0.0f),
        false, false,
        L"./data/Props/Mossy House_Nomal.dds",
        true
    ));

    // Far West Hidden Workshop (Fantasy Mossy House, scale 9.5, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_Alley_West",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(-26.5f, -1.05f, 0.0f),
        V3(9.5f, 9.5f, 9.5f),
        V3(XM_PIDIV2, XM_PIDIV2, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // =====================================================
    // 7. East Artisan & Blacksmith District
    // =====================================================

    // Main Blacksmith Workshop (Fantasy Mossy House, scale 11.0, Y = -1.05f)
    objects.push_back(MakeObj(
        "Blacksmith",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(16.5f, -1.05f, -6.5f),
        V3(11.0f, 11.0f, 11.0f),
        V3(XM_PIDIV2, XM_PI * 0.75f, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // Stonemason & Crafts House (Mossy House, scale 10.0, Y = -1.05f)
    objects.push_back(MakeObj(
        "MasonHouse",
        L"./data/Props/Mossy House.fbx",
        L"./data/Props/Mossy House.dds",
        V3(16.5f, -1.05f, 7.5f),
        V3(10.0f, 10.0f, 10.0f),
        V3(XM_PIDIV2, -XM_PIDIV2, 0.0f),
        false, false,
        L"./data/Props/Mossy House_Nomal.dds",
        true
    ));

    // Far East Craftsman Quarters (Fantasy Mossy House, scale 9.5, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_Alley_East",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(26.5f, -1.05f, 0.0f),
        V3(9.5f, 9.5f, 9.5f),
        V3(XM_PIDIV2, -XM_PIDIV2, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // =====================================================
    // 8. North Town Hall & Grand Manor Hill
    // =====================================================

    // Grand Castle (Castle, scale 14.0, Y = -1.05f so base rests on ground)
    objects.push_back(MakeObj(
        "Castle",
        L"./data/Props/Castle.fbx",
        L"./data/Props/Castle.dds",
        V3(0.0f, -1.2f, 20.8f),
        V3(14.0f, 14.0f, 14.0f),
        V3(XM_PIDIV2, -90.0f, 0.0f),
        false, false,
        L"./data/Props/Castle_Nomal.dds",
        true
    ));

    // Left Estate Residence (Mossy House, scale 9.5, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_North_L",
        L"./data/Props/Mossy House.fbx",
        L"./data/Props/Mossy House.dds",
        V3(-12.5f, -1.05f, 18.0f),
        V3(9.5f, 9.5f, 9.5f),
        V3(XM_PIDIV2, XM_PI * 0.25f, 0.0f),
        false, false,
        L"./data/Props/Mossy House_Nomal.dds",
        true
    ));

    // Right Estate Residence (Fantasy Mossy House, scale 9.5, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_North_R",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(12.5f, -1.05f, 18.0f),
        V3(9.5f, 9.5f, 9.5f),
        V3(XM_PIDIV2, -XM_PI * 0.25f, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // =====================================================
    // 9. South Residential Cottages (Cozy Neighborhood)
    // =====================================================

    // South-West Cottage (Mossy House, scale 9.0, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_SouthWest",
        L"./data/Props/Mossy House.fbx",
        L"./data/Props/Mossy House.dds",
        V3(-18.5f, -1.05f, -17.5f),
        V3(9.0f, 9.0f, 9.0f),
        V3(XM_PIDIV2, XM_PI * 0.35f, 0.0f),
        false, false,
        L"./data/Props/Mossy House_Nomal.dds",
        true
    ));

    // South-East Cottage (Fantasy Mossy House, scale 9.0, Y = -1.05f)
    objects.push_back(MakeObj(
        "House_SouthEast",
        L"./data/Props/Fantasy Mossy House.fbx",
        L"./data/Props/Fantasy Mossy House.dds",
        V3(18.5f, -1.05f, -17.5f),
        V3(9.0f, 9.0f, 9.0f),
        V3(XM_PIDIV2, -XM_PI * 0.35f, 0.0f),
        false, false,
        L"./data/Props/Fantasy Mossy House_Nomal.dds",
        true
    ));

    // =====================================================
    // 10. Exactly 16 Strategic Village Street Lamps (Point Lights)
    // =====================================================

    const V3 lampScale(5.0f, 5.0f, 5.0f);
    const V3 lampRotation(XM_PIDIV2, 0.0f, 0.0f);
    const float lampY = 1.43f; // Base touches ground Y = -1.05f perfectly!

    const V3 lampPositions[16] = {
        // 1 & 2: South Gate Towers (Entrance Gateway)
        V3(-3.5f, lampY, -25.0f),
        V3(3.5f, lampY, -25.0f),

        // 3 & 4: Main Avenue Boulevard (Leading to Plaza)
        V3(-4.0f, lampY, -14.0f),
        V3(4.0f, lampY, -14.0f),

        // 5, 6, 7, 8: Central Town Plaza Corners (Well Surroundings)
        V3(-5.5f, lampY, -4.5f),
        V3(5.5f, lampY, -4.5f),
        V3(-5.5f, lampY, 6.5f),
        V3(5.5f, lampY, 6.5f),

        // 9 & 10: West Market Street (Shop Entry & Inner Alley)
        V3(-11.0f, lampY, 0.0f),
        V3(-21.0f, lampY, 0.0f),

        // 11 & 12: East Forge District (Blacksmith Entry & Yard)
        V3(11.0f, lampY, 0.0f),
        V3(21.0f, lampY, 0.0f),

        // 13 & 14: North Town Hall Boulevard
        V3(-4.5f, lampY, 14.5f),
        V3(4.5f, lampY, 14.5f),

        // 15 & 16: South Residential Cottage Lanes
        V3(-12.5f, lampY, -16.0f),
        V3(12.5f, lampY, -16.0f)
    };

    for (int i = 0; i < 16; ++i)
    {
        objects.push_back(MakeObj(
            "VillageLamp",
            L"./data/Props/Lamp.fbx",
            L"./data/Props/Lamp.dds",
            lampPositions[i],
            lampScale,
            lampRotation,
            false, false,
            L"./data/Props/Lamp_Nomal.dds",
            true
        ));
    }

    // =====================================================
    // 11. Perimeter Fortification Fences
    // =====================================================

    const V3 fenceScale(2.0f, 2.0f, 2.0f);
    const V3 fenceRotationH(XM_PIDIV2, 0.0f, 0.0f);
    const V3 fenceRotationV(XM_PIDIV2, XM_PIDIV2, 0.0f);
    const float fenceY = -0.45f; // Base rests cleanly on ground Y = -1.05f (world minY ~ -1.07f)

    // North Border Fence (Z = 28.0f)
    for (float x = -32.0f; x <= 32.0f; x += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_North",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(x, fenceY, 28.0f),
            fenceScale,
            fenceRotationH,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // South Border Fence - Left of Gate (Z = -28.0f, X = -32 to -4.5)
    for (float x = -32.0f; x <= -4.5f; x += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_South_West",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(x, fenceY, -28.0f),
            fenceScale,
            fenceRotationH,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // South Border Fence - Right of Gate (Z = -28.0f, X = 4.5 to 32)
    for (float x = 4.5f; x <= 32.0f; x += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_South_East",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(x, fenceY, -28.0f),
            fenceScale,
            fenceRotationH,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // West Border Fence (X = -32.0f, Z = -28 to 28)
    for (float z = -28.0f; z <= 28.0f; z += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_West",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(-32.0f, fenceY, z),
            fenceScale,
            fenceRotationV,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // East Border Fence (X = 32.0f, Z = -28 to 28)
    for (float z = -28.0f; z <= 28.0f; z += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_East",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(32.0f, fenceY, z),
            fenceScale,
            fenceRotationV,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // Courtyard Decorative Fences
    // Tavern Garden Fence
    for (float x = -19.5f; x <= -12.5f; x += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_Inn_Garden",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(x, fenceY, -2.5f),
            fenceScale,
            fenceRotationH,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // Blacksmith Yard Fence
    for (float x = 12.5f; x <= 19.5f; x += 1.8f)
    {
        objects.push_back(MakeObj(
            "Fence_Blacksmith_Yard",
            L"./data/Props/Fence.fbx",
            L"./data/Props/Fence.dds",
            V3(x, fenceY, -2.0f),
            fenceScale,
            fenceRotationH,
            false, false,
            L"./data/Props/Fence_Nomal.dds",
            true
        ));
    }

    // =====================================================
    // 12. Village Landscaping & Surrounding Forest (Trees - Instanced)
    // =====================================================

    const V3 treeScale(5.0f, 5.0f, 5.0f);
    const V3 treeRot(XM_PIDIV2, 0.0f, 0.0f);
    const float treeY = 1.5f;

    auto AddTree = [&](const std::string& name, float x, float z)
    {
        SceneObjectInfo info = MakeObj(
            name,
            L"./data/Props/Tree.fbx",
            L"./data/Props/Tree.dds",
            V3(x, treeY, z),
            treeScale,
            treeRot,
            false, false,
            L"./data/Props/Tree_Nomal.dds",
            true
        );
        info.isInstanced = true;
        objects.push_back(info);
    };

    // South Gate Welcome Trees
    AddTree("Tree_NormalMap", -5.5f, -27.0f);
    AddTree("Tree_NormalMap", 5.5f, -27.0f);

    // Boulevard Avenue Trees
    AddTree("Tree_Avenue_L", -6.5f, -14.0f);
    AddTree("Tree_Avenue_R", 6.5f, -14.0f);

    // Plaza Corner Shaded Rest Trees
    AddTree("Tree_NormalMap", -7.5f, 1.0f);
    AddTree("Tree_NormalMap", 7.5f, 1.0f);

    // Town Hall / Castle Estate Trees
    AddTree("Tree_NormalMap", -6.5f, 14.5f);
    AddTree("Tree_NormalMap", 6.5f, 14.5f);

    // Backwoods Forest Clusters behind North Castle
    const float forestX[] = { -22.0f, -15.0f, -7.0f, 7.0f, 15.0f, 22.0f };
    for (float fx : forestX)
    {
        AddTree("Tree_NorthForest", fx, 29.5f);
    }

    // Outer Mountain Forest Clusters (Four Corners)
    AddTree("Tree_NormalMap", -30.0f, -25.0f);
    AddTree("Tree_NormalMap", 30.0f, -25.0f);
    AddTree("Tree_NormalMap", -30.0f, 25.0f);
    AddTree("Tree_NormalMap", 30.0f, 25.0f);

    return objects;
}
