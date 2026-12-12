#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::LoadFountain() {
    const std::string path = "../GLTF/Fountain/scene.gltf";
    const std::string diffuse = "../GLTF/Fountain/textures/lambert1_diffuse.png";
    if (!std::ifstream(path).good() || !std::ifstream(diffuse).good()) {
        std::cerr << "Fountain files missing. Extract old_fountain.zip to ../GLTF/Fountain/\n";
        return false;
    }
    if (!GLTFLoader::Load(path, fountainScene) || fountainScene.meshes.empty()) {
        std::cerr << "Old Fountain glTF could not be loaded.\n";
        return false;
    }

    fountainTexture = OGLTexture::TextureFromFile(diffuse);
    if (!fountainTexture || fountainTexture->GetObjectID() == 0) return false;
    const float x = 30.0f, z = -30.0f;
    fountainMatrix = Matrix4::Translation(Vector3(x, GetTerrainHeight(x, z), z)) *
        Matrix4::Scale(Vector3(22.0f, 22.0f, 22.0f));
    return true;
}

void Renderer::DrawFountain(const Matrix4& world) {
    if (!fountainTexture) return;
    glUniform1i(useSkinningLocation, 0);
    glUniform1i(useTerrainBlendLocation, 0);
    glUniform1i(useSolidColourLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fountainTexture->GetObjectID());
    const GLboolean hadCull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);
    for (const GLTFNode& part : fountainScene.sceneNodes) {
        if (part.meshID == GLTFNode::NO_MESH) continue;
        Mesh* mesh = fountainScene.meshes[part.meshID].get();
        if (!mesh) continue;
        modelMatrix = world * part.worldMatrix;
        UpdateShaderMatrices();
        for (int sub = 0; sub < mesh->GetSubMeshCount(); ++sub)
            mesh->DrawSubMesh(sub);
    }
    if (hadCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
}

VillageSceneNode* Renderer::AddSceneNode(
    VillageSceneNode* parent, const std::string& name,
    SceneObject type, const Matrix4& local, int index) {
    auto node = std::make_unique<VillageSceneNode>(name, type, index);
    node->SetLocalTransform(local);
    VillageSceneNode* result = parent->AddChild(std::move(node));
    result->UpdateWorld(parent->GetWorldTransform());
    return result;
}

void Renderer::CreateSceneGraph() {
    carNodes.clear();
    sceneRoot = std::make_unique<VillageSceneNode>("Scene");
    sceneRoot->UpdateWorld(Matrix4());

    auto environment = AddSceneNode(sceneRoot.get(), "Environment",
        SceneObject::Group, Matrix4());
    auto roads = AddSceneNode(sceneRoot.get(), "Roads",
        SceneObject::Group, Matrix4());
    auto village = AddSceneNode(sceneRoot.get(), "Village",
        SceneObject::Group, Matrix4());
    farmNode = AddSceneNode(sceneRoot.get(), "Farm",
        SceneObject::Group, Matrix4::Translation(Vector3(-31, 0, 31)));
    auto fields = AddSceneNode(sceneRoot.get(), "Fields",
        SceneObject::Group, Matrix4());
    auto vehicles = AddSceneNode(sceneRoot.get(), "Vehicles",
        SceneObject::Group, Matrix4());

    auto addWorld = [&](VillageSceneNode* parent, const std::string& name,
        SceneObject type, const Matrix4& world, int index = -1) {
            return AddSceneNode(parent, name, type,
                parent->GetWorldTransform().Inverse() * world, index);
        };

    addWorld(environment, "Terrain", SceneObject::Terrain, terrainModelMatrix);
    auto sea = addWorld(environment, "Sea", SceneObject::Sea, seaModelMatrix);
    sea->castsShadow = false;

    for (int i = 0; i < 2; ++i) {
        addWorld(roads, "Road", SceneObject::Road, roadModelMatrices[i], i);
    }
    addWorld(roads, "Ring road", SceneObject::Road, ringRoadModelMatrix, 2);
    addWorld(roads, "Bridge", SceneObject::Road, bridgeModelMatrix, 3);

    for (const Building& building : buildings) {
        const Vector3 p = building.transform.GetPositionVector();
        VillageSceneNode* parent = p.z > 0
            ? (p.x < 0 ? farmNode : fields) : village;
        addWorld(parent, "Building", SceneObject::Building,
            building.transform, building.modelIndex);
    }

    auto houseNode = addWorld(
        farmNode,
        "Farm house",
        SceneObject::FarmHouse,
        farmHouseMatrix);

    lampNode = AddSceneNode(
        houseNode,
        "Entrance lamp",
        SceneObject::Lamp,
        lampLocalMatrix);

    auto fence = AddSceneNode(farmNode, "Fence", SceneObject::Group, Matrix4());
    for (const FencePiece& piece : fencePieces) {
        addWorld(fence, "Fence piece", SceneObject::Fence,
            piece.transform, piece.modelIndex);
    }

    for (const TreeInstance& tree : trees) {
        const Vector3 p = tree.transform.GetPositionVector();
        VillageSceneNode* parent = p.z > 0
            ? (p.x < 0 ? farmNode : fields) : village;
        addWorld(parent, "Tree", SceneObject::Tree,
            tree.transform, tree.modelIndex);
    }

    for (size_t i = 0; i < cars.size(); ++i) {
        carNodes.push_back(AddSceneNode(vehicles, "Car",
            SceneObject::Car, Matrix4(), static_cast<int>(i)));
    }

    addWorld(village, "Old Fountain", SceneObject::Fountain,
        fountainMatrix);
    villagerNode = addWorld(village, "Walking villager", SceneObject::Villager,
        villagerMatrix);
    for (int b = 0; b < 4; ++b) {
        npcBenchNodes[b] = addWorld(village, "Fountain-facing bench",
            SceneObject::NPCBench, npcBenchMatrices[b], b);
    }
    npcNodes.clear();
    npcNodes.reserve(npcInstances.size());
    for (size_t i = 0; i < npcInstances.size(); ++i)
        npcNodes.push_back(addWorld(village, "Village NPC", SceneObject::NPC,
            npcInstances[i].model, static_cast<int>(i)));
    animalNodes.clear();
    animalNodes.reserve(animals.size());
    for (size_t i = 0;i < animals.size();++i) {

        VillageSceneNode* parent = animals[i].kind == 0 ? farmNode : fields;
        animalNodes.push_back(addWorld(parent, "Farm Animal", SceneObject::Animal,
            animals[i].model, static_cast<int>(i)));
    }
    UpdateSceneGraph();
}

void Renderer::UpdateSceneGraph() {
    if (!sceneRoot) return;
    for (size_t i = 0; i < carNodes.size(); ++i) {
        const Car& car = cars[i];
        carNodes[i]->enabled = car.active;
        carNodes[i]->SetLocalTransform(
            Matrix4::Translation(car.position) *
            Matrix4::Rotation(car.yaw, Vector3(0, 1, 0)));
    }
    if (villagerNode) {
        villagerNode->SetLocalTransform(villagerMatrix);
    }
    for (size_t i = 0;i < npcInstances.size();++i) {
        if (i < npcNodes.size() && npcNodes[i] && npcInstances[i].transformDirty) {
            npcNodes[i]->SetLocalTransform(npcInstances[i].model);
            npcInstances[i].transformDirty = false;
        }
    }
    for (size_t i = 0;i < animals.size() && i < animalNodes.size();++i) {
        if (!animalNodes[i]) continue;
        const VillageSceneNode* parent = animals[i].kind == 0 ? farmNode : sceneRoot.get();
        animalNodes[i]->SetLocalTransform(
            parent->GetWorldTransform().Inverse() * animals[i].model);
    }
    sceneRoot->UpdateWorld(Matrix4());
}

void Renderer::DrawSceneGraph(const VillageSceneNode& node, bool shadowOnly) {
    if (!node.enabled) return;
    if (node.type != SceneObject::Group && (!shadowOnly || node.castsShadow)) {
        const Matrix4& world = node.GetWorldTransform();
        glUniform1i(useTerrainBlendLocation, 0);
        glUniform1i(useSolidColourLocation, 0);
        glUniform1i(treeAlphaMaskLocation, 0);
        glUniform1i(useSkinningLocation, 0);

        switch (node.type) {
        case SceneObject::Terrain: DrawTerrain(world); break;
        case SceneObject::Sea: DrawSea(world); break;
        case SceneObject::Road:
            glUniform1i(useSolidColourLocation, 1);
            glUniform4f(solidColourLocation, 0.16f, 0.16f, 0.16f, 1.0f);
            modelMatrix = world;
            UpdateShaderMatrices();
            (node.index == 2 ? ringRoad : quad)->Draw();
            break;
        case SceneObject::Building:
            DrawSceneMesh(buildingScene, node.index, world, false); break;
        case SceneObject::FarmHouse: DrawFarmHouse(world); break;
        case SceneObject::Fence:
            DrawSceneMesh(fenceScene, node.index, world, true); break;
        case SceneObject::Tree:
            DrawSceneMesh(treeScene, node.index, world, true); break;
        case SceneObject::Car: {
            const Car& car = cars[node.index];
            DrawCarModel(world, car.modelIndex, car.wheelRotation);
            break;
        }
        case SceneObject::Villager: DrawVillager(world); break;
        case SceneObject::NPC: DrawNPC(node.index, world); break;
        case SceneObject::NPCBench: DrawNPCBench(world); break;
        case SceneObject::Fountain: DrawFountain(world); break;
        case SceneObject::Animal: DrawAnimal(node.index, world); break;
        case SceneObject::Lamp: DrawLamp(world); break;
        default: break;
        }
    }
    for (const auto& child : node.children) {
        DrawSceneGraph(*child, shadowOnly);
    }
}

void Renderer::DrawSceneMesh(const GLTFScene& scene, int index,
    const Matrix4& world, bool forceTwoSided) {
    Mesh* mesh = scene.meshes[index].get();
    const auto& material = scene.materials[index];
    modelMatrix = world;
    UpdateShaderMatrices();
    glActiveTexture(GL_TEXTURE0);

    const GLboolean hadCull = glIsEnabled(GL_CULL_FACE);
    const GLboolean hadBlend = glIsEnabled(GL_BLEND);
    glDisable(GL_BLEND);

    for (int part = 0; part < mesh->GetSubMeshCount(); ++part) {
        const auto& layer = material.allLayers[part];
        if (forceTwoSided || layer.doubleSided) glDisable(GL_CULL_FACE);
        else glEnable(GL_CULL_FACE);

        glUniform1i(treeAlphaMaskLocation,
            layer.albedo && layer.alphaMode == GLTFAlphaMode::Mask ? 1 : 0);
        glUniform1f(treeAlphaCutoffLocation, layer.alphaCutoff);
        glUniform1i(useSolidColourLocation, layer.albedo ? 0 : 1);
        if (layer.albedo) {
            glBindTexture(GL_TEXTURE_2D, layer.albedo->GetObjectID());
        }
        else {
            glUniform4f(solidColourLocation, layer.albedoColour.x,
                layer.albedoColour.y, layer.albedoColour.z, layer.albedoColour.w);
        }
        mesh->DrawSubMesh(part);
    }
    glUniform1i(treeAlphaMaskLocation, 0);
    glUniform1i(useSolidColourLocation, 0);
    if (hadCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (hadBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
}
