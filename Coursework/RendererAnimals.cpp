#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::LoadAnimals() {
    for (const char* filename : {
        "Horse.msh", "Horse.mat", "Horse_Idle.anm", "Horse_Walking.anm",
        "Chicken.msh", "Chicken.mat" }) {
        if (!std::ifstream(std::string(MESHDIR) + filename).good()) {
            std::cerr << "Missing animal asset: " << filename << '\n';
            return false;
        }
    }
    horseMesh = Mesh::LoadFromMeshFile("Horse.msh");
    chickenMesh = Mesh::LoadFromMeshFile("Chicken.msh");
    if (!horseMesh || !chickenMesh) return false;
    if (horseMesh->GetJointCount() != 40 ||
        horseMesh->GetInverseBindPose() == nullptr ||
        horseMesh->GetSubMeshCount() != 1 || chickenMesh->GetSubMeshCount() != 1) {
        std::cerr << "Animal mesh layout mismatch.\n";
        return false;
    }
    horseIdle = new MeshAnimation("Horse_Idle.anm");
    horseWalking = new MeshAnimation("Horse_Walking.anm");
    for (MeshAnimation* a : { horseIdle, horseWalking }) {
        if (!a || a->GetJointCount() != 40 || a->GetFrameCount() == 0 ||
            a->GetFrameRate() <= 0.0f) {
            std::cerr << "Horse animation format mismatch.\n";
            return false;
        }
    }
    horseJoints.resize(40);
    auto textureFromMat = [&](const char* name, UniqueOGLTexture& output)->bool {
        MeshMaterial m(name);
        const MeshMaterialEntry* layer = m.GetMaterialForLayer(0);
        const std::string* file = nullptr;
        if (!layer || !layer->GetEntry("Diffuse", &file) || !file) return false;
        const std::string full = std::string(TEXTUREDIR) + *file;
        if (!std::ifstream(full).good()) return false;
        glActiveTexture(GL_TEXTURE0);
        output = OGLTexture::TextureFromFile(full);
        return output && output->GetObjectID() != 0;
        };
    if (!textureFromMat("Horse.mat", horseTexture) ||
        !textureFromMat("Chicken.mat", chickenTexture)) {
        std::cerr << "Animal textures missing.\n";
        return false;
    }

    animals.clear();

    AnimalInstance horse;
    horse.kind = 0;

    horse.position = Vector3(-36.0f, 0.0f, 17.0f);
    horse.route = { Vector3(-36,0,17), Vector3(-33,0,17),
                  Vector3(-33,0,20), Vector3(-36,0,20) };
    horse.nextWaypoint = 1;
    horse.scale = 1.58f;
    horse.baseHeight = 0.832563f * horse.scale;
    horse.speed = 0.8f;
    horse.pause = 2.5f;
    animals.push_back(horse);

    const Vector3 chickenCentres[4] = {
        Vector3(19.0f,0,34.0f), Vector3(24.0f,0,35.0f),
        Vector3(18.0f,0,40.0f), Vector3(25.0f,0,29.0f)
    };
    for (int i = 0;i < 4;++i) {
        AnimalInstance hen;
        hen.kind = 1;
        hen.position = chickenCentres[i];
        hen.route = {
            chickenCentres[i],
            chickenCentres[i] + Vector3(1.6f,0,0.0f),
            chickenCentres[i] + Vector3(1.2f,0,1.3f),
            chickenCentres[i] + Vector3(-0.4f,0,1.2f)
        };
        hen.scale = 0.31f;
        hen.baseHeight = 0.948242f * hen.scale;
        hen.speed = 0.30f + 0.045f * i;
        hen.pause = 0.8f + i * 0.45f;
        hen.phase = static_cast<float>(i) * 1.31f;
        animals.push_back(hen);
    }
    UpdateAnimals(0.0f);
    std::cout << "Farm animals: " << animals.size() << " instances (1 horse + 4 chickens).\n";
    return true;
}

void Renderer::UpdateAnimals(float dt) {
    const float step = std::max(0.0f, dt);
    for (AnimalInstance& a : animals) {
        a.animationTime += step;
        a.walking = false;
        if (a.pause > 0.0f) {
            a.pause = std::max(0.0f, a.pause - step);
        }
        else if (!a.route.empty()) {
            const Vector3 dest = a.route[a.nextWaypoint % a.route.size()];
            const float dx = dest.x - a.position.x;
            const float dz = dest.z - a.position.z;
            const float dist = std::sqrt(dx * dx + dz * dz);
            if (dist <= 0.035f) {
                a.nextWaypoint = (a.nextWaypoint + 1) % static_cast<int>(a.route.size());
                a.pause = a.kind == 0 ? 3.0f : 1.4f;
                a.animationTime = 0.0f;
            }
            else {
                a.walking = true;
                const float travel = std::min(dist, a.speed * step);
                a.position.x += dx / dist * travel;
                a.position.z += dz / dist * travel;

                a.yaw = std::atan2(dx, dz) * 180.0f / Pi;
                if (travel >= dist - 0.001f) {
                    a.nextWaypoint = (a.nextWaypoint + 1) % static_cast<int>(a.route.size());
                    a.pause = a.kind == 0 ? 3.0f : 1.4f;
                }
            }
        }
        const float ground = GetTerrainHeight(a.position.x, a.position.z);
        float bob = 0.0f;
        float tilt = 0.0f;
        if (a.kind == 1) {

            const float t = a.animationTime * 4.2f + a.phase;
            bob = a.walking ? 0.012f * std::sin(t * 2.0f) : 0.0f;
            tilt = a.walking ? 0.0f : 10.0f * std::max(0.0f, std::sin(t));
        }
        a.position.y = ground + a.baseHeight + bob;
        a.model = Matrix4::Translation(a.position) *
            Matrix4::Rotation(a.yaw, Vector3(0, 1, 0)) *
            Matrix4::Rotation(tilt, Vector3(1, 0, 0)) *
            Matrix4::Scale(Vector3(a.scale, a.scale, a.scale));
    }

    if (!animals.empty() && horseMesh) {
        const AnimalInstance& a = animals.front();
        const MeshAnimation* clip = a.walking ? horseWalking : horseIdle;
        if (clip && clip->GetFrameCount() > 0) {
            const unsigned int frame = static_cast<unsigned int>(
                a.animationTime * clip->GetFrameRate()) % clip->GetFrameCount();
            const Matrix4* pose = clip->GetJointData(frame);
            const Matrix4* inv = horseMesh->GetInverseBindPose();
            for (unsigned int j = 0;j < 40;++j)
                horseJoints[j] = pose[j] * inv[j];
        }
    }
}

void Renderer::DrawAnimal(int index, const Matrix4& world) {
    if (index < 0 || index >= static_cast<int>(animals.size())) return;
    const AnimalInstance& a = animals[index];
    Mesh* mesh = a.kind == 0 ? horseMesh : chickenMesh;
    const UniqueOGLTexture& tex = a.kind == 0 ? horseTexture : chickenTexture;
    if (!mesh || !tex) return;
    glUniform1i(useTerrainBlendLocation, 0);
    glUniform1i(useSolidColourLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 1);
    glUniform1f(treeAlphaCutoffLocation, 0.3f);
    if (a.kind == 0 && !horseJoints.empty()) {
        glUniform1i(useSkinningLocation, 1);
        glUniformMatrix4fv(jointsLocation, static_cast<GLsizei>(horseJoints.size()),
            GL_FALSE, horseJoints[0].values);
    }
    else {
        glUniform1i(useSkinningLocation, 0);
    }
    modelMatrix = world;
    UpdateShaderMatrices();
    const GLboolean cull = glIsEnabled(GL_CULL_FACE);
    const GLboolean blend = glIsEnabled(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex->GetObjectID());
    mesh->Draw();
    glUniform1i(useSkinningLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 0);
    if (cull) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
}
