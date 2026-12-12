#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::LoadBuildingModels() {
    if (!GLTFLoader::Load(
        "../GLTF/Buildings/rural.gltf", buildingScene) ||
        buildingScene.meshes.size() != 9 ||
        buildingScene.materials.size() != 9) {

        std::cerr << "Rural building pack could not be loaded.\n";
        return false;
    }

    for (int i = 0; i < 9; ++i) {
        if (!buildingScene.meshes[i] ||
            buildingScene.materials[i].allLayers.size() !=
            static_cast<size_t>(
                buildingScene.meshes[i]->GetSubMeshCount())) {
            return false;
        }

        for (const GLTFMaterialLayer& layer :
            buildingScene.materials[i].allLayers) {

            if (!layer.albedo) {
                std::cerr << "Rural building texture missing.\n";
                return false;
            }
        }
    }

    std::cout << "Nine rural building models loaded.\n";
    return true;
}

void Renderer::CreateBuildings() {
    struct Placement {
        int model;
        float x, z, yaw, scale;
    };

    const std::vector<Placement> layout = {

        {0, -13, -12,   0, 0.90f},
        {1, -28, -13,   0, 1.00f},
        {2, -44, -12,   0, 0.95f},
        {2, -13, -28,  90, 0.90f},
        {0, -12, -44,  90, 1.00f},
        {3, -31, -44, 180, 1.05f},
        {5, -45, -34, -90, 0.80f},

        {2,  13, -12,   0, 1.00f},
        {0,  29, -13,   0, 0.95f},
        {1,  44, -12,   0, 0.90f},
        {1,  12, -29, -90, 0.95f},
        {2,  13, -44, -90, 0.90f},
        {4, -44, 27, 180, 1.05f},
        {6,  46, -30,  90, 0.75f},

        {1, -13,  12, 180, 0.95f},
        {2, -29,  13, 180, 0.90f},
        {0, -44,  12, 180, 1.00f},
        {0, -12,  29,  90, 0.90f},
        {2, -13,  44,  90, 0.95f},
        {7, -31,  45,   0, 0.85f},
        {3, -45,  31, -90, 0.90f},

        {0,  13,  12, 180, 0.95f},
        {1,  28,  13, 180, 0.90f},
        {2,  44,  12, 180, 1.00f},
        {2,  12,  29, -90, 0.95f},
        {0,  13,  44, -90, 0.90f},
        {8,  32,  44,   0, 0.90f},
        {5,  46,  29,  90, 0.80f},

       { 0, -28, -28,   0, 0.90f },
       {2,  28, -28,   0, 0.85f},
       {1, -28,  28, 180, 0.85f},
       {0,  28,  28, 180, 0.90f},

       {2, -45, -46, 180, 0.85f},
       {0,  46, -45, 180, 0.85f},
       {0, -45,  46,   0, 0.85f},
       {1,  46,  46,   0, 0.85f}
    };

    buildings.clear();
    buildings.reserve(layout.size());

    for (const Placement& p : layout) {

        if (p.x > 20.0f && p.x < 40.0f &&
            p.z > -40.0f && p.z < -20.0f) {
            continue;
        }
        if (p.z > 0.0f) {

            const bool keepFarmStorage =
                p.model == 8 && p.x > 0.0f;

            const bool keepWhiteBarn =
                p.model == 4 && p.x < 0.0f;

            if (!keepFarmStorage && !keepWhiteBarn) {
                continue;
            }
        }

        Building building;
        building.modelIndex = p.model;

        building.transform =
            Matrix4::Translation(Vector3(
                p.x,
                GetTerrainHeight(p.x, p.z),
                p.z
            )) *
            Matrix4::Rotation(
                p.yaw,
                Vector3(0, 1, 0)
            ) *
            Matrix4::Scale(
                Vector3(p.scale, p.scale, p.scale)
            );

        buildings.push_back(building);
    }
}

bool Renderer::LoadFarmHouse() {
    if (!GLTFLoader::Load(
        "../GLTF/FarmHouse/scene.gltf", farmHouseScene) ||
        farmHouseScene.meshes.empty() ||
        farmHouseScene.materials.size() != farmHouseScene.meshes.size()) {

        std::cerr << "Farm house could not be loaded.\n";
        return false;
    }

    for (size_t i = 0; i < farmHouseScene.meshes.size(); ++i) {
        if (!farmHouseScene.meshes[i] ||
            farmHouseScene.materials[i].allLayers.size() !=
            static_cast<size_t>(
                farmHouseScene.meshes[i]->GetSubMeshCount())) {
            return false;
        }

        for (const GLTFMaterialLayer& layer :
            farmHouseScene.materials[i].allLayers) {

            if (!layer.albedo) {
                std::cerr << "Farm house texture missing.\n";
                return false;
            }
        }
    }

    const float x = -26.0f;
    const float z = 27.0f;
    const float scale = 3.0f;

    farmHouseMatrix =
        Matrix4::Translation(Vector3(
            x,
            GetTerrainHeight(x, z),
            z
        )) *
        Matrix4::Rotation(
            -90.0f,
            Vector3(0, 1, 0)
        ) *
        Matrix4::Scale(
            Vector3(scale, scale, scale)
        ) *

        Matrix4::Translation(
            Vector3(-2.34f, 0.80f, -9.535f)
        );

    std::cout << "Farm house loaded successfully.\n";
    return true;
}

void Renderer::DrawFarmHouse(const Matrix4& world) {
    glUniform1i(useTerrainBlendLocation, 0);
    glActiveTexture(GL_TEXTURE0);

    for (const GLTFNode& node : farmHouseScene.sceneNodes) {
        if (node.meshID == GLTFNode::NO_MESH) {
            continue;
        }

        Mesh* mesh =
            farmHouseScene.meshes[node.meshID].get();

        const GLTFMaterial& material =
            farmHouseScene.materials[node.meshID];

        modelMatrix = world * node.worldMatrix;
        UpdateShaderMatrices();

        for (int part = 0;
            part < mesh->GetSubMeshCount();
            ++part) {

            const GLTFMaterialLayer& layer =
                material.allLayers[part];

            if (layer.doubleSided) {
                glDisable(GL_CULL_FACE);
            }
            else {
                glEnable(GL_CULL_FACE);
            }

            const bool isWindow =
                layer.name == "TT_checker_2048x2048_UV_GRID";

            glUniform1i(
                useSolidColourLocation,
                isWindow ? 1 : 0
            );

            if (isWindow) {
                glUniform4f(
                    solidColourLocation,
                    0.12f, 0.17f, 0.18f, 1.0f
                );
            }
            else {
                glBindTexture(
                    GL_TEXTURE_2D,
                    layer.albedo->GetObjectID()
                );
            }

            mesh->DrawSubMesh(part);
        }
    }

    glUniform1i(useSolidColourLocation, 0);
    glEnable(GL_CULL_FACE);
}

bool Renderer::LoadFence() {
    if (!GLTFLoader::Load("../GLTF/Fence/fence.gltf", fenceScene)) {
        return false;
    }

    if (fenceScene.meshes.size() != 4 ||
        fenceScene.materials.size() != 4) {
        return false;
    }

    for (int i = 0; i < 4; ++i) {
        if (!fenceScene.meshes[i]) {
            return false;
        }

        const auto& layers = fenceScene.materials[i].allLayers;

        if (layers.size() != static_cast<size_t>(
            fenceScene.meshes[i]->GetSubMeshCount())) {
            return false;
        }

        for (const auto& layer : layers) {
            if (!layer.albedo) {
                return false;
            }
        }
    }

    return true;
}

void Renderer::CreateFence() {
    fencePieces.clear();

    const float panelHeight = 1.30f;
    const float postHeight = 1.45f;
    const float targetPanelWidth = 2.0f;

    const Vector3 points[] = {
    Vector3(-23.5f, 0.0f,  8.0f),
    Vector3(-51.0f, 0.0f,  8.0f),
    Vector3(-51.0f, 0.0f, 43.0f),
    Vector3(-8.0f, 0.0f, 43.0f),
    Vector3(-8.0f, 0.0f,  8.0f),
    Vector3(-20.5f, 0.0f,  8.0f)
    };

    auto addPost = [&](float x, float z) {
        FencePiece post;
        post.modelIndex = 1;

        post.transform =
            Matrix4::Translation(Vector3(
                x, GetTerrainHeight(x, z), z)) *
            Matrix4::Scale(Vector3(
                postHeight, postHeight, postHeight));

        fencePieces.push_back(post);
        };

    for (int edge = 0; edge < 5; ++edge) {
        const Vector3& start = points[edge];
        const Vector3& end = points[edge + 1];

        const float dx = end.x - start.x;
        const float dz = end.z - start.z;
        const float length = std::sqrt(dx * dx + dz * dz);

        const int panelCount = static_cast<int>(
            std::ceil(length / targetPanelWidth));

        const float panelWidth = length / panelCount;

        const float yaw =
            std::atan2(-dz, dx) * 57.2957795f;

        for (int i = 0; i < panelCount; ++i) {
            const float postT =
                static_cast<float>(i) / panelCount;

            addPost(
                start.x + dx * postT,
                start.z + dz * postT
            );

            const float panelT =
                (static_cast<float>(i) + 0.5f) / panelCount;

            const float x = start.x + dx * panelT;
            const float z = start.z + dz * panelT;

            FencePiece panel;
            panel.modelIndex = 0;

            panel.transform =
                Matrix4::Translation(Vector3(
                    x, GetTerrainHeight(x, z), z)) *
                Matrix4::Rotation(
                    yaw, Vector3(0.0f, 1.0f, 0.0f)) *
                Matrix4::Scale(Vector3(
                    panelWidth, panelHeight, panelHeight));

            fencePieces.push_back(panel);
        }
    }

    addPost(points[5].x, points[5].z);

    const float gateWidth = 1.40f;
    const float gateHeight = 1.78f;
    const float gateZ = 8.0f;

    const float gateCentres[] = {
        -22.75f,
        -21.25f
    };

    for (int side = 0; side < 2; ++side) {
        const float x = gateCentres[side];

        FencePiece gate;
        gate.modelIndex = 2 + side;

        gate.transform =
            Matrix4::Translation(Vector3(
                x,
                GetTerrainHeight(x, gateZ) + 0.05f,
                gateZ)) *
            Matrix4::Scale(Vector3(
                gateWidth,
                gateHeight,
                gateHeight));

        fencePieces.push_back(gate);
    }
}

bool Renderer::LoadTrees() {
    if (!GLTFLoader::Load("../GLTF/Trees/trees.gltf", treeScene) ||
        treeScene.meshes.size() != 3 ||
        treeScene.materials.size() != 3) {

        std::cerr << "Tree models could not be loaded.\n";
        return false;
    }

    for (int i = 0; i < 3; ++i) {
        if (!treeScene.meshes[i]) return false;

        const auto& layers = treeScene.materials[i].allLayers;

        if (layers.size() != static_cast<size_t>(
            treeScene.meshes[i]->GetSubMeshCount())) {
            return false;
        }

        for (const auto& layer : layers) {
            if (!layer.albedo) return false;
        }
    }

    treeAlphaMaskLocation = glGetUniformLocation(
        basicShader->GetProgram(), "useAlphaMask");

    treeAlphaCutoffLocation = glGetUniformLocation(
        basicShader->GetProgram(), "alphaCutoff");

    return treeAlphaMaskLocation >= 0 &&
        treeAlphaCutoffLocation >= 0;
}

void Renderer::CreateTrees() {
    trees.clear();

    std::vector<Vector3> placed;
    std::mt19937 random(8502);

    std::uniform_real_distribution<float> angle(0.0f, 360.0f);
    std::uniform_real_distribution<float> size(0.80f, 1.10f);
    std::uniform_int_distribution<int> model(0, 2);

    auto addTree = [&](float x, float z, float scale) {
        TreeInstance tree;
        tree.modelIndex = model(random);

        tree.transform =
            Matrix4::Translation(Vector3(
                x, GetTerrainHeight(x, z), z)) *
            Matrix4::Rotation(
                angle(random), Vector3(0, 1, 0)) *
            Matrix4::Scale(Vector3(
                scale, scale, scale));

        trees.push_back(tree);
        placed.emplace_back(x, 0.0f, z);
        };

    addTree(-43.0f, 38.0f, 0.90f);
    addTree(-12.8f, 36.8f, 0.80f);
    addTree(-39.0f, 13.0f, 0.90f);

    addTree(12.0f, 45.0f, 0.90f);
    addTree(51.0f, 42.0f, 0.85f);
    addTree(51.0f, 8.0f, 0.75f);

    std::uniform_real_distribution<float> randomX(-50.0f, 50.0f);
    std::uniform_real_distribution<float> randomZ(-50.0f, -8.0f);

    int villageCount = 0;

    for (int attempt = 0;
        attempt < 2000 && villageCount < 24;
        ++attempt) {

        const float x = randomX(random);
        const float z = randomZ(random);

        if (std::abs(x) < 8.0f) continue;

        if (std::abs(x - 30.0f) < 14.5f &&
            std::abs(z + 30.0f) < 14.5f) {
            continue;
        }

        bool blocked = false;

        for (const Building& building : buildings) {
            const Vector3 centre =
                building.transform.GetPositionVector();

            const float dx = x - centre.x;
            const float dz = z - centre.z;

            if (dx * dx + dz * dz < 9.5f * 9.5f) {
                blocked = true;
                break;
            }
        }

        if (blocked) continue;

        for (const Vector3& centre : placed) {
            const float dx = x - centre.x;
            const float dz = z - centre.z;

            if (dx * dx + dz * dz < 5.5f * 5.5f) {
                blocked = true;
                break;
            }
        }

        if (blocked) continue;

        addTree(x, z, size(random));
        ++villageCount;
    }

    std::cout << "Trees placed: " << trees.size() << '\n';
}
