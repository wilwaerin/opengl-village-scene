#pragma once

#include <vector>
#include <array>
#include "VillageSceneNode.h"
#include "../nclgl/OGLRenderer.h"
#include "../nclgl/Camera.h"
#include "../nclgl/Extra/OGLTexture.h"
#include "../nclgl/HeightMap.h"
#include "../nclgl/Extra/GLTFLoader.h"
#include "../nclgl/MeshAnimation.h"
#include "../nclgl/MeshMaterial.h"

class Renderer : public OGLRenderer {
public:

    Renderer(Window& parent);

    ~Renderer() override;

    void RenderScene() override;

    void UpdateScene(float dt) override;

protected:

    GLTFScene lampScene;
    Matrix4 lampLocalMatrix;

    VillageSceneNode* lampNode = nullptr;

    bool lampEnabled = true;

    GLint lampEnabledLocation = -1;
    GLint lampPositionLocation = -1;
    GLint lampDirectionLocation = -1;
    GLint lampSettingsLocation = -1;
    GLint lampConeLocation = -1;
    GLint lampEmissionLocation = -1;

    bool LoadLamp();

    void UploadLampLight();

    void DrawLamp(const Matrix4& world);

    Shader* bloomExtractShader = nullptr;
    Shader* bloomBlurShader = nullptr;
    Shader* postCompositeShader = nullptr;

    GLuint sceneFBO = 0;
    GLuint sceneColourTexture = 0;
    GLuint sceneDepthBuffer = 0;

    GLuint postVAO = 0;

    GLuint bloomFBO[2] = {};
    GLuint bloomTextures[2] = {};

    int postWidth = 0;
    int postHeight = 0;
    int bloomWidth = 0;
    int bloomHeight = 0;

    bool postTargetsValid = false;
    bool colourCorrectionEnabled = true;
    bool bloomEnabled = true;

    GLint blurStepLocation = -1;
    GLint compositeBloomLocation = -1;
    GLint compositeColourLocation = -1;

    bool CreatePostProcessing();

    bool ResizePostTargets();

    void DestroyPostProcessing();

    void DrawPostProcessing();

    struct CameraTourPoint {
        Vector3 position;
        Vector3 target;
    };

    std::vector<CameraTourPoint> cameraTourPoints;

    bool cameraTourEnabled = false;
    float cameraTourTime = 0.0f;
    float cameraTourDuration = 60.0f;

    void CreateCameraTour();

    void UpdateSceneCamera(float dt);

    static Vector3 InterpolateCameraPath(
        const Vector3& p0,
        const Vector3& p1,
        const Vector3& p2,
        const Vector3& p3,
        float t);

    std::unique_ptr<VillageSceneNode> sceneRoot;

    VillageSceneNode* farmNode = nullptr;
    VillageSceneNode* villagerNode = nullptr;

    std::vector<VillageSceneNode*> npcNodes;
    std::array<VillageSceneNode*, 4> npcBenchNodes{};
    std::vector<VillageSceneNode*> animalNodes;
    std::vector<VillageSceneNode*> carNodes;

    void CreateSceneGraph();

    void UpdateSceneGraph();

    void DrawSceneGraph(const VillageSceneNode& node, bool shadowOnly);

    VillageSceneNode* AddSceneNode(
        VillageSceneNode* parent, const std::string& name,
        SceneObject type, const Matrix4& local, int index = -1);

    void DrawSceneMesh(const GLTFScene& scene, int index,
        const Matrix4& world, bool forceTwoSided);

    bool LoadVillager();
    void UpdateVillager(float dt);
    void DrawVillager(const Matrix4& world);

    enum class VillagerMotion { Idle, Walking, Running };
    Mesh* villagerMesh = nullptr;
    MeshAnimation* villagerIdleAnimation = nullptr;
    MeshAnimation* villagerWalkingAnimation = nullptr;
    MeshAnimation* villagerRunningAnimation = nullptr;
    std::vector<UniqueOGLTexture> villagerTextures;
    std::vector<Matrix4> villagerJoints;
    Matrix4 villagerMatrix;
    Vector3 villagerPosition;
    float villagerYaw = 0.0f;
    float villagerAnimationTime = 0.0f;
    VillagerMotion villagerMotion = VillagerMotion::Idle;

    enum class NPCAction { Idle, Walking, Running, Sitting };
    struct NPCResource {
        Mesh* mesh = nullptr;
        MeshAnimation* idle = nullptr;
        MeshAnimation* walk = nullptr;
        MeshAnimation* run = nullptr;
        MeshAnimation* sit = nullptr;
        UniqueOGLTexture texture;
    };
    struct NPCInstance {
        int kind = 0;
        NPCAction state = NPCAction::Idle;
        NPCAction defaultState = NPCAction::Idle;
        Vector3 position;
        Matrix4 model;
        std::vector<Matrix4> joints;
        std::vector<Vector3> route;
        int nextWaypoint = 0;
        float yaw = 0.0f;
        float scale = 1.15f;
        float speed = 1.2f;
        float pause = 0.0f;
        float animTime = 0.0f;
        bool transformDirty = true;
    };
    static constexpr size_t NPCResourceCount = 4;
    std::array<NPCResource, NPCResourceCount> npcResources{};
    std::vector<NPCInstance> npcInstances;

    bool LoadNPCs();
    void UpdateNPCs(float dt);
    void DrawNPC(int index, const Matrix4& world);
    bool IsNPCCorridorClear(const Vector3& from, const Vector3& to) const;
    bool IsNPCPositionClear(float x, float z, float buildingPadding) const;

    Mesh* npcBenchMesh = nullptr;
    std::array<Matrix4, 4> npcBenchMatrices{};
    std::array<Vector3, 4> npcBenchPositions{};
    std::array<float, 4> npcBenchYaw{};
    void CreateNPCBenches();
    void DrawNPCBench(const Matrix4& world);

    GLTFScene fountainScene;
    UniqueOGLTexture fountainTexture;
    Matrix4 fountainMatrix;
    bool LoadFountain();
    void DrawFountain(const Matrix4& world);

    struct AnimalInstance {
        int kind = 0;
        Vector3 position;
        std::vector<Vector3> route;
        int nextWaypoint = 1;
        float yaw = 0.0f;
        float scale = 1.0f;
        float speed = 0.0f;
        float pause = 0.0f;
        float animationTime = 0.0f;
        float phase = 0.0f;
        float baseHeight = 0.0f;
        bool walking = false;
        Matrix4 model;
    };
    Mesh* horseMesh = nullptr;
    Mesh* chickenMesh = nullptr;
    MeshAnimation* horseIdle = nullptr;
    MeshAnimation* horseWalking = nullptr;
    UniqueOGLTexture horseTexture;
    UniqueOGLTexture chickenTexture;
    std::vector<Matrix4> horseJoints;
    std::vector<AnimalInstance> animals;
    bool LoadAnimals();
    void UpdateAnimals(float dt);
    void DrawAnimal(int index, const Matrix4& world);

    GLint useSkinningLocation = -1;
    GLint jointsLocation = -1;

    bool CreateShadowMap();
    void RenderShadowMap();

    GLuint shadowFBO = 0;
    GLuint shadowTexture = 0;

    static constexpr int ShadowMapSize = 4096;

    Matrix4 lightViewProjection;

    GLint shadowPassLocation = -1;
    GLint lightViewProjectionLocation = -1;

    struct TreeInstance {
        int modelIndex;
        Matrix4 transform;
    };

    bool LoadTrees();
    void CreateTrees();

    GLTFScene treeScene;
    std::vector<TreeInstance> trees;

    GLint treeAlphaMaskLocation = -1;
    GLint treeAlphaCutoffLocation = -1;

    struct Building {
        int modelIndex = 0;
        Matrix4 transform;
    };

    enum class CarStage {
        Entering,
        Circulating,
        Leaving
    };

    struct Car {
        Vector3 position;
        float distance = 0.0f;
        float yaw = 0.0f;
        float respawnDelay = 0.0f;
        int routeIndex = 0;
        int completedLaps = 0;
        int targetLaps = 2;
        CarStage stage = CarStage::Entering;
        bool active = false;
        int modelIndex = 0;
        float wheelRotation = 0.0f;
    };

    struct CarRoute {
        std::vector<Vector3> points;

        std::vector<float> distances;
        float length = 0.0f;
    };

    struct TrafficRoute {
        CarRoute entrance;
        CarRoute loop;
        CarRoute exit;
    };

    struct Junction {
        Vector3 centre;
        float halfSize = 9.0f;
        int owner = -1;
    };

    struct CarModel {
        std::vector<int> nodes;
        Matrix4 adjustment;
    };

    struct FencePiece {
        int modelIndex;
        Matrix4 transform;
    };

    bool LoadFence();
    void CreateFence();

    GLTFScene fenceScene;
    std::vector<FencePiece> fencePieces;

    void CreateQuad();

    bool LoadShader();

    void CreateCamera();

    bool LoadTextures();

    bool CreateTerrain();

    float GetTerrainHeight(float worldX, float worldZ) const;

    float GetRoadHeight() const;

    void CreateBuildings();

    void CreateSea();

    void CreateRoads();

    void CreateRingRoad();

    bool CreateSkybox();

    bool CreateWaterShader();

    bool CreateWaterDepthTexture();

    bool LoadCarModels();

    void AddCarModel(
        int bodyNode,
        const std::vector<int>& nodes,
        const Vector3& origin,
        float scale,
        float sourceRotation = 0.0f);

    void CreateCarModels();

    Matrix4 GetCarPartMatrix(
        const GLTFNode& node, const CarModel& model, float wheelRotation) const;

    void AddRoutePoint(CarRoute& route, float x, float z);

    void AddRouteArc(CarRoute& route, float x, float z,
        float radius, float startDegrees, float endDegrees);

    void CreateCarRoutes();

    Vector3 GetRoutePosition(const CarRoute& route, float distance) const;

    const CarRoute& GetCarRoute(const Car& car) const;

    void SetCarPose(Car& car);

    void CreateCar();

    void AdvanceCar(Car& car, float travelDistance);

    void TrySpawnCar();

    bool IsInsideJunction(const Vector3& position, const Junction& junction) const;

    bool HasCarAhead(int carIndex, const Vector3& nextPosition,
        const Vector3& direction) const;

    void StepTraffic(float dt);

    void UpdateCar(float dt);

    void DrawSkybox();

    void DrawTerrain(const Matrix4& world);

    void DrawSea(const Matrix4& world);

    void DrawCarModel(
        const Matrix4& carMatrix,
        int modelIndex,
        float wheelRotation);

    bool LoadBuildingModels();

    bool LoadFarmHouse();

    void DrawFarmHouse(const Matrix4& world);

    Mesh* quad = nullptr;
    Mesh* ringRoad = nullptr;
    Mesh* seaMesh = nullptr;
    HeightMap* terrain = nullptr;
    Shader* basicShader = nullptr;
    Camera* camera = nullptr;
    Shader* skyboxShader = nullptr;
    Shader* waterShader = nullptr;
    UniqueOGLTexture skyboxTexture;
    UniqueOGLTexture waterDepthTexture;

    GLTFScene buildingScene;
    GLTFScene farmHouseScene;
    Matrix4 farmHouseMatrix;
    std::vector<Building> buildings;
    GLTFScene carScene;
    std::vector<CarModel> carModels;
    float waterTime = 0.0f;
    UniqueOGLTexture brickTexture;
    UniqueOGLTexture grassTexture;
    UniqueOGLTexture sandTexture;

    UniqueOGLTexture groundTextures[5];

    Matrix4 terrainModelMatrix;
    Matrix4 seaModelMatrix;
    Matrix4 roadModelMatrices[2];
    Matrix4 ringRoadModelMatrix;
    Matrix4 bridgeModelMatrix;

    Vector3 terrainPosition = Vector3(-100.0f, -1.0f, -100.0f);
    float terrainWidth = 200.0f;
    float terrainDepth = 200.0f;
    float terrainHeight = 8.0f;

    std::vector<Car> cars;
    std::vector<TrafficRoute> carRoutes;
    std::vector<Junction> junctions;
    float carSpeed = 8.0f;
    float followingDistance = 7.0f;

    float spawnInterval = 5.0f;
    float spawnTimer = 0.0f;
    int nextPoolIndex = 0;
    int nextRouteIndex = 0;
    int spawnCount = 0;

    Vector3 directionToLight =
        Vector3(0.802f, 0.60f, 0.585f);

    int useSolidColourLocation = -1;
    int solidColourLocation = -1;
    int lightDirectionLocation = -1;
    int textureLocation = -1;
    int useTerrainBlendLocation = -1;
    int sandTextureLocation = -1;
    int fogSkyTextureLocation = -1;
    int waterTimeLocation = -1;
    int waterCameraLocation = -1;
    int waterLightLocation = -1;

};
