#include "Renderer.h"
#include "RendererShared.h"

Renderer::Renderer(Window& parent) : OGLRenderer(parent) {
    glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    CreateQuad();

    if (!LoadShader()) {
        return;
    }

    if (!CreateShadowMap()) {
        return;
    }

    CreateCamera();

    CreateCameraTour();

    cameraTourEnabled = true;
    cameraTourTime = 0.0f;
    UpdateSceneCamera(0.0f);

    if (!CreateSkybox()) {
        return;
    }

    if (!CreateWaterShader()) {
        return;
    }

    if (!LoadTextures()) {
        return;
    }

    if (!CreateTerrain()) {
        return;
    }

    if (!LoadBuildingModels()) {
        return;
    }

    CreateBuildings();

    if (!LoadFarmHouse()) {
        return;
    }

    if (!LoadLamp()) {
        return;
    }

    if (!LoadFence()) return;
    CreateFence();

    if (!LoadTrees()) return;
    CreateTrees();

    CreateSea();
    if (!CreateWaterDepthTexture()) {
        return;
    }

    CreateRoads();

    if (!LoadCarModels()) {
        return;
    }

    CreateCarModels();

    CreateCarRoutes();
    CreateCar();

    if (!LoadVillager()) {
        return;
    }

    CreateNPCBenches();
    if (!LoadFountain()) return;
    if (!LoadNPCs()) return;
    if (!LoadAnimals()) return;

    CreateSceneGraph();

    if (!CreatePostProcessing()) {
        return;
    }

    init = true;
}

Renderer::~Renderer() {
    DestroyPostProcessing();

    delete quad;
    delete basicShader;
    delete camera;
    delete terrain;
    delete ringRoad;
    delete seaMesh;
    delete skyboxShader;
    delete waterShader;
    delete villagerMesh;
    delete villagerIdleAnimation;
    delete villagerWalkingAnimation;
    delete villagerRunningAnimation;
    for (NPCResource& resource : npcResources) {
        delete resource.mesh;
        delete resource.idle;
        delete resource.walk;
        delete resource.run;
        delete resource.sit;
    }
    delete npcBenchMesh;
    delete horseMesh;
    delete chickenMesh;
    delete horseIdle;
    delete horseWalking;

    if (shadowFBO) {
        glDeleteFramebuffers(1, &shadowFBO);
    }

    if (shadowTexture) {
        glDeleteTextures(1, &shadowTexture);
    }
}

void Renderer::UpdateScene(float dt) {

    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_F7)) {
        colourCorrectionEnabled = !colourCorrectionEnabled;

        std::cout
            << "Colour correction: "
            << (colourCorrectionEnabled ? "ON" : "OFF")
            << '\n';
    }

    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_F8)) {
        bloomEnabled = !bloomEnabled;

        std::cout
            << "Bloom: "
            << (bloomEnabled ? "ON" : "OFF")
            << '\n';
    }

    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_F9)) {
        lampEnabled = !lampEnabled;

        std::cout
            << "Entrance lamp: "
            << (lampEnabled ? "ON" : "OFF")
            << '\n';
    }

    waterTime += dt;

    UpdateSceneCamera(dt);

    UpdateCar(dt);
    UpdateVillager(dt);
    UpdateNPCs(dt);
    UpdateAnimals(dt);

    UpdateSceneGraph();
}

void Renderer::RenderScene() {

    projMatrix = Matrix4::Perspective(
        0.1f,
        1000.0f,
        static_cast<float>(width) / height,
        45.0f);

    const bool usePost =
        (colourCorrectionEnabled || bloomEnabled) &&
        ResizePostTargets();

    RenderShadowMap();

    glBindFramebuffer(
        GL_FRAMEBUFFER,
        usePost ? sceneFBO : 0);

    glViewport(0, 0, width, height);

    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    DrawSkybox();

    BindShader(basicShader);

    UploadLampLight();

    glUniform1i(shadowPassLocation, 0);

    glUniform3f(
        lightDirectionLocation,
        directionToLight.x,
        directionToLight.y,
        directionToLight.z);

    glUniformMatrix4fv(
        lightViewProjectionLocation,
        1,
        GL_FALSE,
        lightViewProjection.values);

    glActiveTexture(GL_TEXTURE7);
    glBindTexture(GL_TEXTURE_2D, shadowTexture);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(
        GL_TEXTURE_2D,
        skyboxTexture->GetObjectID());

    glActiveTexture(GL_TEXTURE0);

    if (sceneRoot) {
        DrawSceneGraph(*sceneRoot, false);
    }

    if (usePost) {
        DrawPostProcessing();
    }
}

void Renderer::CreateQuad() {
    std::vector<Vector3> positions = {
        Vector3(-0.5f,  0.5f, 0.0f),
        Vector3(-0.5f, -0.5f, 0.0f),
        Vector3(0.5f, -0.5f, 0.0f),
        Vector3(0.5f, 0.5f, 0.0f),

    };

    std::vector<Vector2> texCoords = {
        Vector2(0.0f, 4.0f),
        Vector2(0.0f, 0.0f),
        Vector2(4.0f, 0.0f),
        Vector2(4.0f, 4.0f)

    };

    std::vector<Vector3> normals = {
        Vector3(0.0f, 0.0f, 1.0f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector3(0.0f, 0.0f, 1.0f),
        Vector3(0.0f, 0.0f, 1.0f)
    };

    std::vector<unsigned int> indices = {
        0, 1, 2,
        0, 2, 3
    };

    quad = Mesh::MeshFromVectors(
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

bool Renderer::LoadShader() {
    basicShader = new Shader{
        "BasicVertex.glsl",
        "ColourFragment.glsl"
    };

    if (!basicShader->LoadSuccess()) {
        return false;
    }

    useSolidColourLocation = glGetUniformLocation(basicShader->GetProgram(), "useSolidColour");
    solidColourLocation = glGetUniformLocation(basicShader->GetProgram(), "solidColour");
    lightDirectionLocation = glGetUniformLocation(basicShader->GetProgram(), "directionToLight");
    textureLocation = glGetUniformLocation(basicShader->GetProgram(), "diffuseTex");

    useSkinningLocation = glGetUniformLocation(basicShader->GetProgram(), "useSkinning");
    jointsLocation = glGetUniformLocation(basicShader->GetProgram(), "joints[0]");
    if (useSkinningLocation < 0 || jointsLocation < 0) {
        std::cerr << "Missing skinning uniforms.\n";
        return false;
    }
    fogSkyTextureLocation = glGetUniformLocation(
        basicShader->GetProgram(),
        "fogSkyTex"
    );

    useTerrainBlendLocation = glGetUniformLocation(
        basicShader->GetProgram(),
        "useTerrainBlend"
    );

    sandTextureLocation = glGetUniformLocation(
        basicShader->GetProgram(),
        "sandTex"
    );
    BindShader(basicShader);

    glUniform1i(textureLocation, 0);
    glUniform1i(sandTextureLocation, 1);
    glUniform1i(fogSkyTextureLocation, 2);

    glUniform1i(
        glGetUniformLocation(basicShader->GetProgram(), "dryGroundTex"), 3
    );
    glUniform1i(
        glGetUniformLocation(basicShader->GetProgram(), "gardenGroundTex"), 4
    );
    glUniform1i(
        glGetUniformLocation(basicShader->GetProgram(), "gravelTex"), 5
    );
    glUniform1i(
        glGetUniformLocation(basicShader->GetProgram(), "farmSoilTex"), 6
    );
    return true;
}

void Renderer::CreateCamera() {
    camera = new Camera(
        -35.0f,
        0.0f,
        Vector3(0.0f, 10.0f, 15.0f)
    );

    viewMatrix = camera->BuildViewMatrix();

    projMatrix = Matrix4::Perspective(
        0.1f,
        1000.0f,
        static_cast<float>(width) / height,
        45.0f
    );
}

bool Renderer::LoadTextures() {
    brickTexture = OGLTexture::TextureFromFile(
        TEXTUREDIR "brick.tga"
    );

    grassTexture = OGLTexture::TextureFromFile(
        TEXTUREDIR "grass.jpg"
    );

    sandTexture = OGLTexture::TextureFromFile(
        TEXTUREDIR "sand.jpg"
    );
    if (!brickTexture || !grassTexture || !sandTexture) {
        std::cout << "Scene texture could not be loaded!\n";
        return false;
    }

    const char* groundFiles[] = {
    TEXTUREDIR "Ground/dirt_diff_4k.jpg",
    TEXTUREDIR "Ground/dry_ground_rocks_diff_4k.jpg",
    TEXTUREDIR "Ground/grass_path_3_diff_4k.jpg",
    TEXTUREDIR "Ground/gravel_diff_4k.jpg",
    TEXTUREDIR "Ground/farm_soil_diff_4k.jpg"
    };

    glActiveTexture(GL_TEXTURE0);

    for (int i = 0; i < 5; ++i) {
        groundTextures[i] = OGLTexture::TextureFromFile(groundFiles[i]);

        if (!groundTextures[i]) {
            std::cerr << "Ground texture missing: "
                << groundFiles[i] << "\n";
            return false;
        }

        glBindTexture(
            GL_TEXTURE_2D,
            groundTextures[i]->GetObjectID()
        );

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(
            GL_TEXTURE_2D,
            GL_TEXTURE_MIN_FILTER,
            GL_LINEAR_MIPMAP_LINEAR
        );
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    return true;
}
