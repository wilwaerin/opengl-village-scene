#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::CreateShadowMap() {
    glGenTextures(1, &shadowTexture);

    glActiveTexture(GL_TEXTURE7);
    glBindTexture(GL_TEXTURE_2D, shadowTexture);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_DEPTH_COMPONENT24,
        ShadowMapSize,
        ShadowMapSize,
        0,
        GL_DEPTH_COMPONENT,
        GL_FLOAT,
        nullptr
    );

    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(
        GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    const float borderColour[] = {
        1.0f, 1.0f, 1.0f, 1.0f
    };

    glTexParameterfv(
        GL_TEXTURE_2D,
        GL_TEXTURE_BORDER_COLOR,
        borderColour
    );

    glGenFramebuffers(1, &shadowFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D,
        shadowTexture,
        0
    );

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    const bool complete =
        glCheckFramebufferStatus(GL_FRAMEBUFFER) ==
        GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    if (!complete) {
        std::cerr << "Shadow framebuffer could not be created.\n";
        return false;
    }

    BindShader(basicShader);

    const GLuint program = basicShader->GetProgram();

    shadowPassLocation = glGetUniformLocation(
        program, "shadowPass");

    lightViewProjectionLocation = glGetUniformLocation(
        program, "lightViewProjection");

    const GLint shadowSamplerLocation =
        glGetUniformLocation(program, "shadowTex");

    if (shadowPassLocation < 0 ||
        lightViewProjectionLocation < 0 ||
        shadowSamplerLocation < 0) {

        std::cerr << "Shadow shader uniforms are missing.\n";
        return false;
    }

    glUniform1i(shadowSamplerLocation, 7);
    glUniform1i(shadowPassLocation, 0);

    return true;
}

void Renderer::RenderShadowMap() {
    const Matrix4 savedView = viewMatrix;
    const Matrix4 savedProjection = projMatrix;
    const Matrix4 savedModel = modelMatrix;

    Vector3 lightDirection = directionToLight;

    if (lightDirection.Length() < 0.001f) {
        lightDirection = Vector3(0.802f, 0.121f, 0.585f);
    }

    lightDirection.Normalise();

    const Vector3 target(0.0f, 3.0f, 0.0f);
    const Vector3 lightPosition =
        target + lightDirection * 220.0f;

    const Vector3 up =
        std::abs(lightDirection.y) > 0.98f
        ? Vector3(0.0f, 0.0f, 1.0f)
        : Vector3(0.0f, 1.0f, 0.0f);

    viewMatrix = Matrix4::BuildViewMatrix(
        lightPosition, target, up);

    projMatrix = Matrix4::Orthographic(
        1.0f, 400.0f,
        100.0f, -100.0f,
        100.0f, -100.0f
    );

    lightViewProjection = projMatrix * viewMatrix;

    glActiveTexture(GL_TEXTURE7);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glViewport(0, 0, ShadowMapSize, ShadowMapSize);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glClear(GL_DEPTH_BUFFER_BIT);

    glEnable(GL_POLYGON_OFFSET_FILL);

    glPolygonOffset(2.0f, 4.0f);

    BindShader(basicShader);
    glUniform1i(shadowPassLocation, 1);
    glUniform1i(treeAlphaMaskLocation, 0);

    if (sceneRoot) {
        DrawSceneGraph(*sceneRoot, true);
    }

    glUniform1i(shadowPassLocation, 0);
    glUniform1i(treeAlphaMaskLocation, 0);

    glDisable(GL_POLYGON_OFFSET_FILL);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);

    viewMatrix = savedView;
    projMatrix = savedProjection;
    modelMatrix = savedModel;

    glEnable(GL_CULL_FACE);
}

bool Renderer::LoadLamp() {
    if (!GLTFLoader::Load(
        "../GLTF/Lamp/scene.gltf", lampScene) ||
        lampScene.meshes.empty() ||
        lampScene.materials.size() != lampScene.meshes.size()) {

        std::cerr << "Lamp model could not be loaded.\n";
        return false;
    }

    bool foundBulb = false;

    for (size_t i = 0; i < lampScene.meshes.size(); ++i) {
        if (!lampScene.meshes[i] ||
            lampScene.materials[i].allLayers.size() !=
            static_cast<size_t>(
                lampScene.meshes[i]->GetSubMeshCount())) {

            return false;
        }

        for (const auto& layer :
            lampScene.materials[i].allLayers) {

            const bool bulb =
                layer.name.find("_bulb") != std::string::npos;

            foundBulb = foundBulb || bulb;

            if (!bulb && !layer.albedo) {
                std::cerr << "Lamp body texture is missing.\n";
                return false;
            }
        }
    }

    if (!foundBulb) {
        std::cerr << "Lamp bulb material was not found.\n";
        return false;
    }

    lampLocalMatrix =
        Matrix4::Translation(
            Vector3(1.075f, 0.12f, 8.90f)) *
        Matrix4::Rotation(
            -90.0f, Vector3(0, 1, 0)) *
        Matrix4::Scale(
            Vector3(0.83f, 0.83f, 0.83f)) *

        Matrix4::Translation(
            Vector3(-0.001505f, -0.151383f, -0.006967f));

    const GLuint program = basicShader->GetProgram();

    lampEnabledLocation =
        glGetUniformLocation(program, "useLampLight");

    lampPositionLocation =
        glGetUniformLocation(program, "lampLightPosition");

    lampDirectionLocation =
        glGetUniformLocation(program, "lampLightDirection");

    lampSettingsLocation =
        glGetUniformLocation(program, "lampSettings");

    lampConeLocation =
        glGetUniformLocation(program, "lampConeCos");

    lampEmissionLocation =
        glGetUniformLocation(program, "materialEmission");

    if (lampEnabledLocation < 0 ||
        lampPositionLocation < 0 ||
        lampDirectionLocation < 0 ||
        lampSettingsLocation < 0 ||
        lampConeLocation < 0 ||
        lampEmissionLocation < 0) {

        std::cerr << "Lamp shader uniforms are missing.\n";
        return false;
    }

    return true;
}

void Renderer::UploadLampLight() {

    glUniform3f(lampEmissionLocation, 0, 0, 0);

    glUniform1i(
        lampEnabledLocation,
        lampEnabled && lampNode ? 1 : 0);

    if (!lampNode) {
        return;
    }

    const Matrix4& world = lampNode->GetWorldTransform();

    Vector3 direction =
        world * Vector3(0, -1, 0.25f) -
        world * Vector3(0, 0, 0);

    direction.Normalise();

    const Vector3 position =
        world * Vector3(
            -0.000435f, 0.107030f, 0.191455f) +
        direction * 0.10f;

    glUniform3f(
        lampPositionLocation,
        position.x, position.y, position.z);

    glUniform3f(
        lampDirectionLocation,
        direction.x, direction.y, direction.z);

    glUniform2f(lampSettingsLocation, 1.3f, 8.0f);

    glUniform2f(
        lampConeLocation,
        std::cos(25.0f * Pi / 180.0f),
        std::cos(45.0f * Pi / 180.0f));
}

void Renderer::DrawLamp(const Matrix4& world) {
    glActiveTexture(GL_TEXTURE0);

    const GLboolean hadCull = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_CULL_FACE);

    for (const auto& part : lampScene.sceneNodes) {
        if (part.meshID == GLTFNode::NO_MESH) {
            continue;
        }

        Mesh* mesh = lampScene.meshes[part.meshID].get();
        const auto& material = lampScene.materials[part.meshID];

        modelMatrix = world * part.worldMatrix;
        UpdateShaderMatrices();

        for (int i = 0; i < mesh->GetSubMeshCount(); ++i) {
            const auto& layer = material.allLayers[i];

            const bool bulb =
                layer.name.find("_bulb") != std::string::npos;

            glUniform3f(
                lampEmissionLocation,
                bulb && lampEnabled ? 2.8f : 0.0f,
                bulb && lampEnabled ? 1.8f : 0.0f,
                bulb && lampEnabled ? 0.8f : 0.0f);

            glUniform1i(
                useSolidColourLocation,
                layer.albedo ? 0 : 1);

            if (layer.albedo) {
                glBindTexture(
                    GL_TEXTURE_2D,
                    layer.albedo->GetObjectID());
            }
            else {

                glUniform4f(
                    solidColourLocation,
                    0.70f, 0.65f, 0.52f, 1.0f);
            }

            mesh->DrawSubMesh(i);
        }
    }

    glUniform3f(lampEmissionLocation, 0, 0, 0);
    glUniform1i(useSolidColourLocation, 0);

    if (hadCull) {
        glEnable(GL_CULL_FACE);
    }
}
