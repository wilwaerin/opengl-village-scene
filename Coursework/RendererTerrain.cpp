#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::CreateTerrain() {
    terrain = new HeightMap(TEXTUREDIR "island_coast.png");

    Vector3 terrainSize = terrain->GetHeightMapSize();

    if (terrainSize.x <= 0.0f || terrainSize.z <= 0.0f) {
        return false;
    }

    float scaleX = terrainWidth / terrainSize.x;
    float scaleY = terrainHeight / 255.0f;
    float scaleZ = terrainDepth / terrainSize.z;

    terrainModelMatrix =
        Matrix4::Translation(terrainPosition) *
        Matrix4::Scale(Vector3(scaleX, scaleY, scaleZ));
    return true;
}

float Renderer::GetTerrainHeight(float worldX, float worldZ) const {
    Vector3 terrainSize = terrain->GetHeightMapSize();

    float scaleX = terrainWidth / terrainSize.x;
    float scaleY = terrainHeight / 255.0f;
    float scaleZ = terrainDepth / terrainSize.z;

    float localX = (worldX - terrainPosition.x) / scaleX;
    float localZ = (worldZ - terrainPosition.z) / scaleZ;

    float localHeight = terrain->GetHeightAt(localX, localZ);
    return terrainPosition.y + localHeight * scaleY;
}

float Renderer::GetRoadHeight() const {
    return terrainPosition.y + (140.0f / 255.0f) * terrainHeight + 0.03f;
}

void Renderer::CreateSea() {

    std::vector<float> axis = { -400.0f, -250.0f, -160.0f, -120.0f };
    for (int i = -110; i <= 110; ++i) {
        axis.push_back(static_cast<float>(i));
    }
    axis.insert(axis.end(), { 120.0f, 160.0f, 250.0f, 400.0f });

    std::vector<Vector3> positions;
    std::vector<Vector3> normals;
    std::vector<unsigned int> indices;
    const unsigned int side = static_cast<unsigned int>(axis.size());
    positions.reserve(side * side);
    normals.reserve(side * side);
    indices.reserve((side - 1) * (side - 1) * 6);

    for (float z : axis) {
        for (float x : axis) {
            positions.push_back(Vector3(x, 0.0f, z));
            normals.push_back(Vector3(0.0f, 1.0f, 0.0f));
        }
    }
    for (unsigned int z = 0; z + 1 < side; ++z) {
        for (unsigned int x = 0; x + 1 < side; ++x) {
            const unsigned int a = z * side + x;
            const unsigned int b = a + 1;
            const unsigned int c = a + side;
            const unsigned int d = c + 1;

            indices.insert(indices.end(), { a, c, b, b, c, d });
        }
    }
    seaMesh = Mesh::MeshFromVectors(
        positions, {}, {}, normals, {}, {}, {}, indices, {}
    );
    seaModelMatrix = Matrix4::Translation(Vector3(0.0f, 1.0f, 0.0f));
}

void Renderer::CreateRoads() {
    float roadHeight = GetRoadHeight();

    roadModelMatrices[0] =
        Matrix4::Translation(Vector3(0.0f, roadHeight, 0.0f)) *
        Matrix4::Rotation(-90.0f, Vector3(1.0f, 0.0f, 0.0f)) *
        Matrix4::Scale(Vector3(120.0f, 6.0f, 1.0f));

    roadModelMatrices[1] =
        Matrix4::Translation(Vector3(0.0f, roadHeight, 0.0f)) *
        Matrix4::Rotation(-90.0f, Vector3(1.0f, 0.0f, 0.0f)) *
        Matrix4::Scale(Vector3(6.0f, 120.0f, 1.0f));

    CreateRingRoad();

    ringRoadModelMatrix =
        Matrix4::Translation(Vector3(0.0f, roadHeight, 0.0f));

    const float bridgeLength = BridgeEndX - BridgeStartX;
    const float bridgeCentre = (BridgeStartX + BridgeEndX) * 0.5f;
    bridgeModelMatrix =
        Matrix4::Translation(Vector3(bridgeCentre, roadHeight, 0.0f)) *
        Matrix4::Rotation(-90.0f, Vector3(1.0f, 0.0f, 0.0f)) *
        Matrix4::Scale(Vector3(bridgeLength, 6.0f, 1.0f));
}

void Renderer::CreateRingRoad() {
    std::vector<Vector3> positions;
    std::vector<Vector2> texCoords;
    std::vector<Vector3> normals;
    std::vector<unsigned int> indices;

    const float outerRadius = 18.0f;
    const float innerRadius = 12.0f;

    const int cornerSegments = 12;

    Vector3 cornerCentres[4] = {
        Vector3(44.0f, 0.0f,  44.0f),
        Vector3(-44.0f, 0.0f,  44.0f),
        Vector3(-44.0f, 0.0f, -44.0f),
        Vector3(44.0f, 0.0f, -44.0f)
    };

    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= cornerSegments; ++step) {
            float angleDegrees =
                corner * 90.0f +
                step * (90.0f / cornerSegments);

            float angleRadians = angleDegrees * Pi / 180.0f;

            float directionX = std::cos(angleRadians);
            float directionZ = std::sin(angleRadians);

            Vector3 centre = cornerCentres[corner];

            positions.push_back(Vector3(
                centre.x + directionX * outerRadius,
                0.0f,
                centre.z + directionZ * outerRadius
            ));

            positions.push_back(Vector3(
                centre.x + directionX * innerRadius,
                0.0f,
                centre.z + directionZ * innerRadius
            ));

            normals.push_back(Vector3(0.0f, 1.0f, 0.0f));
            normals.push_back(Vector3(0.0f, 1.0f, 0.0f));

            texCoords.push_back(Vector2(0.0f, 0.0f));
            texCoords.push_back(Vector2(1.0f, 0.0f));
        }
    }

    int pairCount = static_cast<int>(positions.size()) / 2;

    for (int pair = 0; pair < pairCount; ++pair) {
        int nextPair = pair + 1;

        if (nextPair == pairCount) {
            nextPair = 0;
        }

        unsigned int outer = pair * 2;
        unsigned int inner = outer + 1;

        unsigned int nextOuter = nextPair * 2;
        unsigned int nextInner = nextOuter + 1;

        indices.push_back(outer);
        indices.push_back(inner);
        indices.push_back(nextOuter);

        indices.push_back(nextOuter);
        indices.push_back(inner);
        indices.push_back(nextInner);
    }

    ringRoad = Mesh::MeshFromVectors(
        positions,
        {},
        texCoords,
        normals,
        {},
        {},
        {},
        indices,
        {}
    );
}

bool Renderer::CreateSkybox() {
    skyboxShader = new Shader(
        "SkyboxVertex.glsl",
        "SkyboxFragment.glsl"
    );

    if (!skyboxShader->LoadSuccess()) {
        std::cout << "Skybox shader could not be loaded!"
            << std::endl;
        return false;
    }

    skyboxTexture = OGLTexture::TextureFromFile(
        TEXTUREDIR "wasteland_clouds_puresky.jpg"
    );

    if (!skyboxTexture) {
        std::cout << "Skybox texture could not be loaded!"
            << std::endl;
        return false;
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(
        GL_TEXTURE_2D,
        skyboxTexture->GetObjectID()
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glBindTexture(GL_TEXTURE_2D, 0);

    BindShader(skyboxShader);

    glUniform1i(
        glGetUniformLocation(
            skyboxShader->GetProgram(),
            "skyboxTex"
        ),
        0
    );

    return true;
}

bool Renderer::CreateWaterShader() {
    waterShader = new Shader(
        "WaterVertex.glsl",
        "WaterFragment.glsl"
    );

    if (!waterShader->LoadSuccess()) {
        std::cout << "Water shader could not be loaded!"
            << std::endl;
        return false;
    }

    GLuint program = waterShader->GetProgram();

    waterTimeLocation =
        glGetUniformLocation(program, "waterTime");

    waterCameraLocation =
        glGetUniformLocation(program, "cameraPosition");

    waterLightLocation =
        glGetUniformLocation(program, "directionToLight");

    BindShader(waterShader);

    glUniform1i(
        glGetUniformLocation(program, "skyTex"),
        0
    );

    return true;
}

bool Renderer::CreateWaterDepthTexture() {
    const int resolution = 512;
    const float minDepth = -4.0f;
    const float maxDepth = 8.0f;

    const float seaHeight =
        seaModelMatrix.GetPositionVector().y;

    std::vector<unsigned char> pixels(
        resolution * resolution * 4
    );

    for (int z = 0; z < resolution; ++z) {
        for (int x = 0; x < resolution; ++x) {
            float u = (x + 0.5f) / resolution;
            float v = (z + 0.5f) / resolution;

            float worldX = terrainPosition.x + u * terrainWidth;
            float worldZ = terrainPosition.z + v * terrainDepth;

            float depth =
                seaHeight - GetTerrainHeight(worldX, worldZ);

            float depthAmount = (depth - minDepth) / (maxDepth - minDepth);

            if (depthAmount < 0.0f) depthAmount = 0.0f;
            if (depthAmount > 1.0f) depthAmount = 1.0f;

            const unsigned int value =
                static_cast<unsigned int>(depthAmount * 65535.0f + 0.5f);
            const int index = (z * resolution + x) * 4;
            pixels[index] = static_cast<unsigned char>(value >> 8);
            pixels[index + 1] = static_cast<unsigned char>(value & 255);
            pixels[index + 2] = 0;
            pixels[index + 3] = 255;
        }
    }

    waterDepthTexture = OGLTexture::TextureFromData(
        reinterpret_cast<char*>(pixels.data()),
        resolution,
        resolution,
        4
    );

    if (!waterDepthTexture) {
        std::cout << "Water depth texture could not be created!\n";
        return false;
    }

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(
        GL_TEXTURE_2D,
        waterDepthTexture->GetObjectID()
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_2D, 0);

    BindShader(waterShader);

    GLuint program = waterShader->GetProgram();
    glUniform1f(glGetUniformLocation(program, "seaLevel"), seaHeight);

    glUniform1i(
        glGetUniformLocation(program, "waterDepthTex"),
        1
    );

    glUniform2f(
        glGetUniformLocation(program, "terrainOrigin"),
        terrainPosition.x,
        terrainPosition.z
    );

    glUniform2f(
        glGetUniformLocation(program, "terrainSize"),
        terrainWidth,
        terrainDepth
    );
    return true;
}

void Renderer::DrawSkybox() {
    glDepthMask(GL_FALSE);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);

    BindShader(skyboxShader);
    UpdateShaderMatrices();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(
        GL_TEXTURE_2D,
        skyboxTexture->GetObjectID()
    );

    quad->Draw();

    glBindTexture(GL_TEXTURE_2D, 0);

    glEnable(GL_CULL_FACE);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
}

void Renderer::DrawTerrain(const Matrix4& world) {
    glUniform1i(useSolidColourLocation, 0);
    glUniform1i(useTerrainBlendLocation, 1);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(
        GL_TEXTURE_2D,
        groundTextures[0]->GetObjectID()
    );

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, sandTexture->GetObjectID());

    for (int i = 1; i < 5; ++i) {
        glActiveTexture(GL_TEXTURE0 + i + 2);
        glBindTexture(
            GL_TEXTURE_2D,
            groundTextures[i]->GetObjectID()
        );
    }

    modelMatrix = world;
    UpdateShaderMatrices();
    terrain->Draw();

    glUniform1i(useTerrainBlendLocation, 0);
    glActiveTexture(GL_TEXTURE0);
}

void Renderer::DrawSea(const Matrix4& world) {
    BindShader(waterShader);

    glUniform1f(waterTimeLocation, waterTime);

    Vector3 cameraPosition = camera->GetPosition();

    glUniform3f(
        waterCameraLocation,
        cameraPosition.x,
        cameraPosition.y,
        cameraPosition.z
    );

    glUniform3f(
        waterLightLocation,
        directionToLight.x,
        directionToLight.y,
        directionToLight.z
    );

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(
        GL_TEXTURE_2D,
        skyboxTexture->GetObjectID()
    );

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(
        GL_TEXTURE_2D,
        waterDepthTexture->GetObjectID()
    );

    glActiveTexture(GL_TEXTURE0);

    modelMatrix = world;
    UpdateShaderMatrices();

    seaMesh->Draw();

    BindShader(basicShader);
}
