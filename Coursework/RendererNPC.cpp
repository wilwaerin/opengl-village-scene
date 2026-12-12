#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::LoadVillager() {
    const char* files[] = {
        "Villager.msh", "Villager_Idle.anm", "Villager_Walking.anm",
        "Villager_Running.anm", "Villager.mat"
    };
    for (const char* filename : files) {
        const std::string path = std::string(MESHDIR) + filename;
        if (!std::ifstream(path).good()) {
            std::cerr << "Villager asset missing: " << path << '\n';
            return false;
        }
    }

    villagerMesh = Mesh::LoadFromMeshFile("Villager.msh");
    if (!villagerMesh) {
        std::cerr << "Villager mesh could not be read.\n";
        return false;
    }
    villagerIdleAnimation = new MeshAnimation("Villager_Idle.anm");
    villagerWalkingAnimation = new MeshAnimation("Villager_Walking.anm");
    villagerRunningAnimation = new MeshAnimation("Villager_Running.anm");

    const unsigned int jointCount = villagerMesh->GetJointCount();
    if (jointCount != 24 || jointCount > 64 ||
        villagerMesh->GetInverseBindPose() == nullptr ||
        villagerMesh->GetSubMeshCount() != 1) {
        std::cerr << "Villager mesh has an invalid skeleton or submesh.\n";
        return false;
    }

    const MeshAnimation* clips[] = {
        villagerIdleAnimation, villagerWalkingAnimation, villagerRunningAnimation
    };
    for (const MeshAnimation* clip : clips) {
        if (!clip || clip->GetJointCount() != jointCount ||
            clip->GetFrameCount() == 0 || clip->GetFrameRate() <= 0.0f) {
            std::cerr << "Villager animation is invalid.\n";
            return false;
        }
    }

    MeshMaterial material("Villager.mat");
    glActiveTexture(GL_TEXTURE0);
    for (int i = 0; i < villagerMesh->GetSubMeshCount(); ++i) {
        const MeshMaterialEntry* entry = material.GetMaterialForLayer(i);
        const std::string* filename = nullptr;
        if (!entry || !entry->GetEntry("Diffuse", &filename) || !filename) {
            std::cerr << "Villager diffuse material is missing.\n";
            return false;
        }
        std::string relativePath = *filename;
        while (!relativePath.empty() &&
            (relativePath.front() == '/' || relativePath.front() == '\\')) {
            relativePath.erase(0, 1);
        }
        const std::string path = std::string(TEXTUREDIR) + relativePath;
        if (!std::ifstream(path).good()) {
            std::cerr << "Villager texture missing: " << path << '\n';
            return false;
        }
        auto texture = OGLTexture::TextureFromFile(path);
        if (!texture || texture->GetObjectID() == 0) {
            std::cerr << "Villager texture could not be loaded.\n";
            return false;
        }
        villagerTextures.push_back(std::move(texture));
    }

    const float x = -22.0f;
    const float z = 15.0f;
    villagerPosition = Vector3(x, GetTerrainHeight(x, z), z);
    villagerYaw = 180.0f;
    villagerMatrix =
        Matrix4::Translation(villagerPosition) *
        Matrix4::Rotation(villagerYaw, Vector3(0, 1, 0)) *
        Matrix4::Scale(Vector3(1.2f, 1.2f, 1.2f));

    villagerJoints.resize(jointCount);
    villagerMotion = VillagerMotion::Idle;
    villagerAnimationTime = 0.0f;
    UpdateVillager(0.0f);
    std::cout << "Villager loaded (" << jointCount
        << " joints, Idle/Walking/Running).\n";
    return true;
}

void Renderer::UpdateVillager(float dt) {
    if (!villagerMesh || villagerJoints.empty()) return;

    if (villagerMotion != VillagerMotion::Idle) {
        villagerMotion = VillagerMotion::Idle;
        villagerAnimationTime = 0.0f;
    }
    else {
        villagerAnimationTime += std::max(0.0f, dt);
    }

    if (!villagerIdleAnimation || villagerIdleAnimation->GetFrameCount() == 0)
        return;
    const unsigned int frame = static_cast<unsigned int>(
        villagerAnimationTime * villagerIdleAnimation->GetFrameRate()) %
        villagerIdleAnimation->GetFrameCount();
    const Matrix4* pose = villagerIdleAnimation->GetJointData(frame);
    const Matrix4* inverseBind = villagerMesh->GetInverseBindPose();
    for (unsigned int i = 0; i < villagerMesh->GetJointCount(); ++i) {
        villagerJoints[i] = pose[i] * inverseBind[i];
    }

    villagerPosition.y = GetTerrainHeight(villagerPosition.x, villagerPosition.z);
    villagerMatrix = Matrix4::Translation(villagerPosition) *
        Matrix4::Rotation(villagerYaw, Vector3(0, 1, 0)) *
        Matrix4::Scale(Vector3(1.2f, 1.2f, 1.2f));
}

void Renderer::DrawVillager(const Matrix4& world) {
    if (!villagerMesh || villagerJoints.empty()) return;

    glUniform1i(useTerrainBlendLocation, 0);
    glUniform1i(useSolidColourLocation, 0);
    glUniform1i(useSkinningLocation, 1);
    glUniformMatrix4fv(jointsLocation,
        static_cast<GLsizei>(villagerJoints.size()), GL_FALSE,
        villagerJoints[0].values);

    modelMatrix = world;
    UpdateShaderMatrices();
    const GLboolean hadCulling = glIsEnabled(GL_CULL_FACE);
    const GLboolean hadBlending = glIsEnabled(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glUniform1i(treeAlphaMaskLocation, 1);
    glUniform1f(treeAlphaCutoffLocation, 0.3f);

    glActiveTexture(GL_TEXTURE0);

    glBindTexture(GL_TEXTURE_2D, villagerTextures[0]->GetObjectID());
    villagerMesh->Draw();
    glUniform1i(useSkinningLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 0);
    if (hadCulling) glEnable(GL_CULL_FACE);
    if (hadBlending) glEnable(GL_BLEND);
}

bool Renderer::LoadNPCs() {
    const char* names[NPCResourceCount] = { "Young", "Elder", "Lady", "OldWoman" };
    for (size_t i = 0; i < NPCResourceCount; ++i) {
        NPCResource& resource = npcResources[i];
        const std::string base = std::string("NPC_") + names[i];
        const std::string meshName = base + ".msh";
        const std::string idleName = base + "_Idle.anm";
        const std::string walkName = base + "_Walking.anm";
        const std::string runName = base + "_Running.anm";
        const std::string matName = base + ".mat";
        const std::string sitName = base + "_Sitting.anm";
        for (const std::string& fileName : { meshName,idleName,walkName,runName,matName }) {
            if (!std::ifstream(std::string(MESHDIR) + fileName).good()) {
                std::cerr << "Missing NPC asset: " << fileName << '\n';
                return false;
            }
        }
        if (i == 3 && !std::ifstream(std::string(MESHDIR) + sitName).good()) {
            std::cerr << "Missing old woman sitting clip.\n";
            return false;
        }
        resource.mesh = Mesh::LoadFromMeshFile(meshName);
        if (!resource.mesh) return false;
        resource.idle = new MeshAnimation(idleName);
        resource.walk = new MeshAnimation(walkName);
        resource.run = new MeshAnimation(runName);
        if (i == 3) resource.sit = new MeshAnimation(sitName);
        const unsigned int jointCount = resource.mesh->GetJointCount();
        if (jointCount != 24 || jointCount > 64 ||
            !resource.mesh->GetInverseBindPose() ||
            resource.mesh->GetSubMeshCount() != 1) return false;
        for (MeshAnimation* clip : { resource.idle,resource.walk,resource.run,resource.sit }) {
            if (clip && (clip->GetJointCount() != jointCount ||
                clip->GetFrameCount() == 0 || clip->GetFrameRate() <= 0.0f)) return false;
        }
        MeshMaterial mat(matName);
        const MeshMaterialEntry* entry = mat.GetMaterialForLayer(0);
        const std::string* diffuse = nullptr;
        if (!entry || !entry->GetEntry("Diffuse", &diffuse) || !diffuse) return false;
        const std::string path = std::string(TEXTUREDIR) + *diffuse;
        if (!std::ifstream(path).good()) return false;
        resource.texture = OGLTexture::TextureFromFile(path);
        if (!resource.texture || resource.texture->GetObjectID() == 0) return false;
    }

    const char* rigNames[] = {
        "mixamorig:Hips", "mixamorig:Spine", "mixamorig:Spine1",
        "mixamorig:Spine2", "mixamorig:Neck", "mixamorig:Head",
        "mixamorig:HeadTop_End", "headfront", "mixamorig:LeftShoulder",
        "mixamorig:LeftArm", "mixamorig:LeftForeArm", "mixamorig:LeftHand",
        "mixamorig:RightShoulder", "mixamorig:RightArm",
        "mixamorig:RightForeArm", "mixamorig:RightHand",
        "mixamorig:LeftUpLeg", "mixamorig:LeftLeg",
        "mixamorig:LeftFoot", "mixamorig:LeftToeBase",
        "mixamorig:RightUpLeg", "mixamorig:RightLeg",
        "mixamorig:RightFoot", "mixamorig:RightToeBase"
    };
    for (int j = 0; j < 24; ++j) {
        if (npcResources[1].mesh->GetIndexForJoint(rigNames[j]) != j ||
            npcResources[3].mesh->GetIndexForJoint(rigNames[j]) != j ||
            npcResources[1].mesh->GetParentForJoint(j) !=
            npcResources[3].mesh->GetParentForJoint(j)) {
            std::cerr << "Elder sitting retarget skeleton mismatch.\n";
            return false;
        }
    }

    npcInstances.clear();
    npcInstances.reserve(24);
    auto spawn = [&](int kind, NPCAction defaultState,
        float x, float z, float yaw, float scale,
        float speed, float delay,
        const std::vector<Vector3>& points = std::vector<Vector3>{}) {
            NPCInstance inst;
            inst.kind = kind;
            inst.defaultState = defaultState;
            inst.state = defaultState;
            inst.position = Vector3(x, GetTerrainHeight(x, z), z);
            inst.yaw = yaw;
            inst.scale = scale;
            inst.speed = speed;
            inst.pause = delay;
            inst.animTime = static_cast<float>(npcInstances.size() % 5) * 0.37f;
            inst.route = points;
            inst.nextWaypoint = inst.route.empty() ? 0 : 1;
            inst.joints.resize(24);
            inst.model = Matrix4::Translation(inst.position) *
                Matrix4::Rotation(inst.yaw, Vector3(0, 1, 0)) *
                Matrix4::Scale(Vector3(scale, scale, scale));
            inst.transformDirty = true;
            npcInstances.push_back(std::move(inst));
        };

    for (int b = 0; b < 4; ++b) {
        const int kind = (b % 2 == 0) ? 3 : 1;
        const Vector3& p = npcBenchPositions[b];

        const float yaw = npcBenchYaw[b] + 180.0f;
        const float a = yaw * Pi / 180.0f;

        const float localX = -0.25f, localZ = 0.75f;
        const float spawnX = p.x + std::cos(a) * localX + std::sin(a) * localZ;
        const float spawnZ = p.z - std::sin(a) * localX + std::cos(a) * localZ;
        spawn(kind, NPCAction::Sitting, spawnX, spawnZ, yaw,
            kind == 1 ? 1.12f : 1.15f, 0.0f, 0.0f);
    }

    auto chat = [&](int kind, float x, float z, float centreX, float centreZ) {
        if (!IsNPCPositionClear(x, z, 7.2f)) {
            std::cerr << "Chat NPC near a building: " << x << ", " << z << '\n';
        }
        const float yaw = std::atan2(centreX - x, centreZ - z) * 180.0f / Pi;
        spawn(kind, NPCAction::Idle, x, z, yaw, 1.15f, 0.0f, 0.0f);
        };

    chat(2, 26, -44, 29, -44.5f);
    chat(4, 29, -46, 29, -44.5f);
    chat(0, 32, -44, 29, -44.5f);

    chat(4, 36, -52, 37.5f, -51.5f); chat(2, 39, -51, 37.5f, -51.5f);

    chat(0, -4, -39, -3, -41); chat(2, -1, -41, -3, -41); chat(4, -4, -44, -3, -41);

    chat(2, 28.5f, -21, 30, -21);
    chat(4, 31.5f, -21, 30, -21);

    auto walk = [&](int kind, NPCAction movement, float speed,
        const std::vector<Vector3>& pts) {
            if (pts.size() < 2) return;
            bool clear = true;
            for (size_t k = 0; k < pts.size(); ++k)
                clear = IsNPCCorridorClear(pts[k], pts[(k + 1) % pts.size()]) && clear;
            if (!clear) {
                std::cerr << "Blocked NPC route disabled (kind " << kind << ").\n";

                spawn(kind, NPCAction::Idle, pts[0].x, pts[0].z, 0.0f, 1.15f, 0.0f, 0.0f);
                return;
            }
            spawn(kind, movement, pts[0].x, pts[0].z, 0.0f, 1.15f, speed,
                0.4f + kind * 0.65f, pts);
        };

    walk(0, NPCAction::Running, 3.5f, {
        Vector3(4,0,-3),Vector3(57,0,-3),
        Vector3(57,0,-57),Vector3(4,0,-57) });
    walk(2, NPCAction::Walking, 1.15f, {
        Vector3(-55,0,-55),Vector3(-4,0,-55),
        Vector3(-4,0,-4),Vector3(-55,0,-4) });
    walk(4, NPCAction::Walking, 1.22f, {
        Vector3(-54,0,6),Vector3(-6,0,6),
        Vector3(-6,0,54),Vector3(-54,0,54) });
    walk(0, NPCAction::Walking, 1.45f, {
        Vector3(6,0,6),Vector3(56,0,6),
        Vector3(56,0,55),Vector3(6,0,55) });

    UpdateNPCs(0.0f);
    std::cout << "NPC crowd ready: " << npcInstances.size()
        << " instances, four shared Meshy models + original villager.\n";
    return true;
}

bool Renderer::IsNPCPositionClear(float x, float z, float radius) const {

    for (const Building& b : buildings) {
        Vector3 centre = b.transform.GetPositionVector();
        const float dx = x - centre.x, dz = z - centre.z;
        if (dx * dx + dz * dz < radius * radius) return false;
    }
    const float fx = x - 30.0f, fz = z + 30.0f;
    if (fx * fx + fz * fz < 5.0f * 5.0f) return false;
    return true;
}

bool Renderer::IsNPCCorridorClear(const Vector3& a, const Vector3& b) const {
    const float dx = b.x - a.x, dz = b.z - a.z;
    const float distance = std::sqrt(dx * dx + dz * dz);
    const int steps = std::max(1, static_cast<int>(std::ceil(distance / 0.5f)));
    for (int s = 0; s <= steps; ++s) {
        const float t = static_cast<float>(s) / steps;
        if (!IsNPCPositionClear(a.x + dx * t, a.z + dz * t, 7.2f)) return false;
    }
    return true;
}

void Renderer::UpdateNPCs(float dt) {
    for (NPCInstance& inst : npcInstances) {
        NPCResource* r = inst.kind == 4 ? nullptr : &npcResources[inst.kind];
        Mesh* mesh = r ? r->mesh : villagerMesh;
        if (!mesh) continue;
        NPCAction nextState = inst.defaultState;
        const bool moving = !inst.route.empty();
        if (moving) {
            if (inst.pause > 0.0f) {
                inst.pause = std::max(0.0f, inst.pause - std::max(0.0f, dt));
                nextState = NPCAction::Idle;
            }
            else {
                const Vector3 end = inst.route[inst.nextWaypoint % inst.route.size()];
                const float dx = end.x - inst.position.x;
                const float dz = end.z - inst.position.z;
                const float dist = std::sqrt(dx * dx + dz * dz);
                if (dist < 0.025f) {
                    inst.nextWaypoint = (inst.nextWaypoint + 1) % inst.route.size();
                    inst.pause = inst.defaultState == NPCAction::Running ? 0.15f : 1.0f;
                    nextState = NPCAction::Idle;
                }
                else {
                    const float travel = std::min(dist, inst.speed * std::max(0.0f, dt));
                    const float newX = inst.position.x + dx / dist * travel;
                    const float newZ = inst.position.z + dz / dist * travel;
                    if (!IsNPCPositionClear(newX, newZ, 7.2f)) {

                        inst.pause = 2.0f;
                        nextState = NPCAction::Idle;
                    }
                    else {
                        inst.position.x = newX;
                        inst.position.z = newZ;
                        inst.yaw = std::atan2(dx, dz) * 180.0f / Pi;
                        inst.transformDirty = true;
                        if (travel >= dist - 0.001f) {
                            inst.nextWaypoint = (inst.nextWaypoint + 1) % inst.route.size();
                            inst.pause = inst.defaultState == NPCAction::Running ? 0.15f : 1.0f;
                        }
                    }
                }
            }
        }
        if (inst.state != nextState) {
            inst.animTime = 0.0f;
            inst.state = nextState;
        }
        else inst.animTime += std::max(0.0f, dt);

        const MeshAnimation* clip = r ? r->idle : villagerIdleAnimation;
        if (inst.state == NPCAction::Walking) clip = r ? r->walk : villagerWalkingAnimation;
        if (inst.state == NPCAction::Running) clip = r ? r->run : villagerRunningAnimation;
        if (inst.state == NPCAction::Sitting) {

            clip = npcResources[3].sit;
        }
        if (!clip) continue;
        const unsigned int frame = static_cast<unsigned int>(
            inst.animTime * clip->GetFrameRate()) % clip->GetFrameCount();
        const Matrix4* pose = clip->GetJointData(frame);
        const Matrix4* inverseBind = inst.state == NPCAction::Sitting
            ? npcResources[3].mesh->GetInverseBindPose()
            : mesh->GetInverseBindPose();
        for (unsigned int j = 0; j < mesh->GetJointCount(); ++j)
            inst.joints[j] = pose[j] * inverseBind[j];

        if (inst.transformDirty) {
            inst.position.y = GetTerrainHeight(inst.position.x, inst.position.z);
            inst.model = Matrix4::Translation(inst.position) *
                Matrix4::Rotation(inst.yaw, Vector3(0, 1, 0)) *
                Matrix4::Scale(Vector3(inst.scale, inst.scale, inst.scale));
        }
    }
}

void Renderer::DrawNPC(int index, const Matrix4& world) {
    if (index < 0 || index >= static_cast<int>(npcInstances.size())) return;
    const NPCInstance& inst = npcInstances[index];
    const NPCResource* r = inst.kind == 4 ? nullptr : &npcResources[inst.kind];
    Mesh* mesh = r ? r->mesh : villagerMesh;
    GLuint diffuse = 0;
    if (r && r->texture) diffuse = r->texture->GetObjectID();
    if (!r && !villagerTextures.empty() && villagerTextures[0])
        diffuse = villagerTextures[0]->GetObjectID();
    if (!mesh || !diffuse || inst.joints.empty()) return;

    glUniform1i(useTerrainBlendLocation, 0);
    glUniform1i(useSolidColourLocation, 0);
    glUniform1i(useSkinningLocation, 1);
    glUniformMatrix4fv(jointsLocation, static_cast<GLsizei>(inst.joints.size()),
        GL_FALSE, inst.joints[0].values);
    modelMatrix = world;
    UpdateShaderMatrices();
    const GLboolean oldCull = glIsEnabled(GL_CULL_FACE);
    const GLboolean oldBlend = glIsEnabled(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glUniform1i(treeAlphaMaskLocation, 1);
    glUniform1f(treeAlphaCutoffLocation, 0.3f);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, diffuse);
    mesh->Draw();
    glUniform1i(treeAlphaMaskLocation, 0);
    glUniform1i(useSkinningLocation, 0);
    if (oldCull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (oldBlend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
}

void Renderer::CreateNPCBenches() {
    std::vector<Vector3> pos, normals;
    std::vector<unsigned int> indices;
    auto addBox = [&](float minX, float minY, float minZ,
        float maxX, float maxY, float maxZ) {
            const Vector3 corners[8] = {
                Vector3(minX,minY,minZ),Vector3(maxX,minY,minZ),
                Vector3(maxX,maxY,minZ),Vector3(minX,maxY,minZ),
                Vector3(minX,minY,maxZ),Vector3(maxX,minY,maxZ),
                Vector3(maxX,maxY,maxZ),Vector3(minX,maxY,maxZ)
            };
            const int faces[6][4] = {
                {0,3,2,1},{4,5,6,7},{0,4,7,3},
                {1,2,6,5},{3,7,6,2},{0,1,5,4}
            };
            const Vector3 faceNormals[6] = {
                Vector3(0,0,-1),Vector3(0,0,1),Vector3(-1,0,0),
                Vector3(1,0,0),Vector3(0,1,0),Vector3(0,-1,0)
            };
            for (int side = 0;side < 6;++side) {
                const unsigned int base = static_cast<unsigned int>(pos.size());
                for (int j = 0;j < 4;++j) {
                    pos.push_back(corners[faces[side][j]]);
                    normals.push_back(faceNormals[side]);
                }
                indices.insert(indices.end(), { base,base + 1,base + 2,base,base + 2,base + 3 });
            }
        };
    addBox(-1.3f, 0.43f, -0.37f, 1.3f, 0.52f, 0.37f);
    addBox(-1.3f, 0.52f, 0.29f, 1.3f, 1.05f, 0.40f);
    for (float xx : {-1.08f, 1.08f})
        for (float zz : {-0.24f, 0.24f})
            addBox(xx - 0.085f, 0.0f, zz - 0.085f,
                xx + 0.085f, 0.43f, zz + 0.085f);
    npcBenchMesh = Mesh::MeshFromVectors(pos, {}, {}, normals, {}, {}, {}, indices, {});

    const Vector3 positions[4] = {
        Vector3(22.0f,0.0f,-22.0f),
        Vector3(38.0f,0.0f,-22.0f),
        Vector3(38.0f,0.0f,-38.0f),
        Vector3(22.0f,0.0f,-38.0f)
    };
    for (int i = 0; i < 4; ++i) {
        npcBenchPositions[i] = Vector3(positions[i].x,
            GetTerrainHeight(positions[i].x, positions[i].z), positions[i].z);
        const float dx = 30.0f - positions[i].x;
        const float dz = -30.0f - positions[i].z;

        npcBenchYaw[i] = std::atan2(-dx, -dz) * 180.0f / Pi;
        npcBenchMatrices[i] = Matrix4::Translation(npcBenchPositions[i]) *
            Matrix4::Rotation(npcBenchYaw[i], Vector3(0, 1, 0));
    }
}

void Renderer::DrawNPCBench(const Matrix4& world) {
    if (!npcBenchMesh) return;
    glUniform1i(useSkinningLocation, 0);
    glUniform1i(useTerrainBlendLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 0);
    glUniform1i(useSolidColourLocation, 1);
    glUniform4f(solidColourLocation, 0.30f, 0.17f, 0.085f, 1.0f);
    modelMatrix = world;
    UpdateShaderMatrices();
    npcBenchMesh->Draw();
    glUniform1i(useSolidColourLocation, 0);
}
