#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::LoadCarModels() {
    const bool loaded = GLTFLoader::Load(
        "../GLTF/Cars/scene.gltf",
        carScene
    );

    if (!loaded || carScene.meshes.empty()) {
        std::cout << "Car model could not be loaded!" << std::endl;
        return false;
    }

    for (const auto& texture : carScene.textures) {
        if (!texture) {
            std::cout << "A car texture could not be loaded!"
                << std::endl;
            return false;
        }
    }

    std::cout << "Car pack loaded successfully." << std::endl;
    std::cout << "Meshes: " << carScene.meshes.size() << std::endl;
    std::cout << "Textures: " << carScene.textures.size() << std::endl;
    std::cout << "Nodes: " << carScene.sceneNodes.size() << std::endl;

    return true;
}

void Renderer::AddCarModel(
    int bodyNode,
    const std::vector<int>& nodes,
    const Vector3& origin,
    float scale,
    float sourceRotation) {

    CarModel model;
    model.nodes = nodes;

    Matrix4 removeDisplayTransform =
        carScene.sceneNodes[bodyNode].worldMatrix.Inverse();

    Matrix4 alignAxes =
        Matrix4::Rotation(90.0f, Vector3(0, 1, 0)) *
        Matrix4::Rotation(-90.0f, Vector3(1, 0, 0));

    Matrix4 correctSourceDirection =
        Matrix4::Rotation(
            sourceRotation,
            Vector3(0, 0, 1)
        );

    model.adjustment =
        alignAxes *
        Matrix4::Scale(Vector3(scale, scale, scale)) *
        Matrix4::Translation(
            Vector3(-origin.x, -origin.y, -origin.z)
        ) *
        correctSourceDirection *
        removeDisplayTransform;

    carModels.push_back(model);
}

void Renderer::CreateCarModels() {
    carModels.clear();

    AddCarModel(
        53, { 52, 54, 55, 56, 58, 60, 62 },
        Vector3(0.000122f, 77.509277f, 0.032166f),
        0.000816119f
    );

    AddCarModel(
        65, { 64, 66, 67, 68, 70, 72, 74 },
        Vector3(0.0f, 0.0f, 0.0f),
        0.000686228f
    );

    AddCarModel(
        102,
        { 100, 101, 103, 104, 105, 107,
          108, 110, 111, 113, 114 },
        Vector3(0.000122f, -33.286377f, -2.665192f),
        0.000770873f
    );

    AddCarModel(
        75, { 76, 77, 78, 80, 82, 84, 86 },
        Vector3(0.0f, -10.785278f, 2.926974f),
        0.000815472f
    );
}

Matrix4 Renderer::GetCarPartMatrix(
    const GLTFNode& node, const CarModel& model, float wheelRotation) const {
    Matrix4 partMatrix = node.worldMatrix;

    if (node.parent != GLTFNode::NO_PARENT) {
        const GLTFNode& parent =
            carScene.sceneNodes[node.parent];

        const bool isWheel =
            parent.name.find("Wheel_") == 0;

        if (isWheel) {

            Matrix4 wheelInCar =
                model.adjustment * parent.worldMatrix;

            Vector3 wheelCentre =
                wheelInCar * Vector3(0.0f, 0.0f, 0.0f);

            Vector3 axlePoint =
                wheelInCar * Vector3(1.0f, 0.0f, 0.0f);

            Vector3 axleDirection = axlePoint - wheelCentre;

            float rotationSign =
                axleDirection.z >= 0.0f ? -1.0f : 1.0f;

            Matrix4 spin =
                Matrix4::Rotation(
                    wheelRotation * rotationSign,
                    Vector3(1.0f, 0.0f, 0.0f)
                );

            partMatrix =
                parent.worldMatrix *
                spin *
                node.localMatrix;
        }
    }
    return partMatrix;
}

void Renderer::AddRoutePoint(CarRoute& route, float x, float z) {
    Vector3 point(x, GetRoadHeight(), z);
    if (!route.points.empty()) {
        float length = (point - route.points.back()).Length();
        if (length < 0.001f) {
            return;
        }
        route.length += length;
    }
    route.points.push_back(point);
    route.distances.push_back(route.length);
}

void Renderer::AddRouteArc(CarRoute& route, float x, float z,
    float radius, float startDegrees, float endDegrees) {
    const int steps = 24;

    for (int i = 0; i <= steps; ++i) {
        float progress = static_cast<float>(i) / steps;
        float angle = (startDegrees + (endDegrees - startDegrees) * progress);
        angle *= Pi / 180.0f;
        AddRoutePoint(route, x + std::cos(angle) * radius,
            z + std::sin(angle) * radius);
    }
}

void Renderer::CreateCarRoutes() {
    carRoutes.clear();

    TrafficRoute upper;
    AddRoutePoint(upper.entrance, BridgeTrafficEndX, -1.5f);
    AddRoutePoint(upper.entrance, -54.5f, -1.5f);
    AddRouteArc(upper.entrance, -54.5f, -4.5f, 3.0f, 90.0f, 180.0f);
    AddRoutePoint(upper.entrance, -57.5f, -44.0f);
    AddRouteArc(upper.entrance, -44.0f, -44.0f, 13.5f, 180.0f, 270.0f);
    AddRoutePoint(upper.entrance, 44.0f, -57.5f);
    AddRouteArc(upper.entrance, 44.0f, -44.0f, 13.5f, 270.0f, 360.0f);
    AddRoutePoint(upper.entrance, 57.5f, -6.0f);

    AddRoutePoint(upper.loop, 57.5f, -6.0f);
    AddRoutePoint(upper.loop, 57.5f, -4.5f);
    AddRouteArc(upper.loop, 54.5f, -4.5f, 3.0f, 0.0f, 90.0f);
    AddRoutePoint(upper.loop, -54.5f, -1.5f);
    AddRouteArc(upper.loop, -54.5f, -4.5f, 3.0f, 90.0f, 180.0f);
    AddRoutePoint(upper.loop, -57.5f, -44.0f);
    AddRouteArc(upper.loop, -44.0f, -44.0f, 13.5f, 180.0f, 270.0f);
    AddRoutePoint(upper.loop, 44.0f, -57.5f);
    AddRouteArc(upper.loop, 44.0f, -44.0f, 13.5f, 270.0f, 360.0f);
    AddRoutePoint(upper.loop, 57.5f, -6.0f);

    AddRoutePoint(upper.exit, 57.5f, -6.0f);
    AddRoutePoint(upper.exit, 57.5f, -1.5f);
    AddRouteArc(upper.exit, 60.5f, -1.5f, 3.0f, 180.0f, 90.0f);
    AddRoutePoint(upper.exit, BridgeTrafficEndX, 1.5f);
    carRoutes.push_back(upper);

    TrafficRoute lower;
    AddRoutePoint(lower.entrance, BridgeTrafficEndX, -1.5f);
    AddRoutePoint(lower.entrance, 4.5f, -1.5f);
    AddRouteArc(lower.entrance, 4.5f, 1.5f, 3.0f, 270.0f, 180.0f);
    AddRoutePoint(lower.entrance, 1.5f, 57.5f);
    AddRouteArc(lower.entrance, 4.5f, 57.5f, 3.0f, 180.0f, 90.0f);
    AddRoutePoint(lower.entrance, 44.0f, 60.5f);
    AddRouteArc(lower.entrance, 44.0f, 44.0f, 16.5f, 90.0f, 0.0f);
    AddRoutePoint(lower.entrance, 60.5f, 6.0f);

    AddRoutePoint(lower.loop, 60.5f, 6.0f);
    AddRoutePoint(lower.loop, 60.5f, 1.5f);
    AddRouteArc(lower.loop, 57.5f, 1.5f, 3.0f, 0.0f, -90.0f);
    AddRoutePoint(lower.loop, 4.5f, -1.5f);
    AddRouteArc(lower.loop, 4.5f, 1.5f, 3.0f, 270.0f, 180.0f);
    AddRoutePoint(lower.loop, 1.5f, 57.5f);
    AddRouteArc(lower.loop, 4.5f, 57.5f, 3.0f, 180.0f, 90.0f);
    AddRoutePoint(lower.loop, 44.0f, 60.5f);
    AddRouteArc(lower.loop, 44.0f, 44.0f, 16.5f, 90.0f, 0.0f);
    AddRoutePoint(lower.loop, 60.5f, 6.0f);

    AddRoutePoint(lower.exit, 60.5f, 6.0f);
    AddRoutePoint(lower.exit, 60.5f, 4.5f);
    AddRouteArc(lower.exit, 63.5f, 4.5f, 3.0f, 180.0f, 270.0f);
    AddRoutePoint(lower.exit, BridgeTrafficEndX, 1.5f);
    carRoutes.push_back(lower);

    junctions.clear();
    const Vector3 centres[] = {
        Vector3(59.0f, 0.0f, 0.0f),
        Vector3(0.0f, 0.0f, 0.0f),
        Vector3(-59.0f, 0.0f, 0.0f),
        Vector3(0.0f, 0.0f, 59.0f)
    };
    for (const Vector3& centre : centres) {
        Junction junction;
        junction.centre = centre;
        junctions.push_back(junction);
    }
}

Vector3 Renderer::GetRoutePosition(const CarRoute& route, float distance) const {
    if (distance <= 0.0f) {
        return route.points.front();
    }
    if (distance >= route.length) {
        return route.points.back();
    }

    for (size_t i = 1; i < route.points.size(); ++i) {
        if (distance <= route.distances[i]) {
            float segmentLength = route.distances[i] - route.distances[i - 1];
            float progress = (distance - route.distances[i - 1]) / segmentLength;
            return route.points[i - 1] +
                (route.points[i] - route.points[i - 1]) * progress;
        }
    }
    return route.points.back();
}

const Renderer::CarRoute& Renderer::GetCarRoute(const Car& car) const {
    const TrafficRoute& route = carRoutes[car.routeIndex];
    if (car.stage == CarStage::Entering) {
        return route.entrance;
    }
    if (car.stage == CarStage::Leaving) {
        return route.exit;
    }
    return route.loop;
}

void Renderer::SetCarPose(Car& car) {
    const CarRoute& route = GetCarRoute(car);
    car.position = GetRoutePosition(route, car.distance);

    Vector3 before = GetRoutePosition(route, car.distance - 0.5f);
    Vector3 after = GetRoutePosition(route, car.distance + 0.5f);
    Vector3 direction = after - before;
    car.yaw = std::atan2(-direction.z, direction.x) * 180.0f / Pi;
}

void Renderer::CreateCar() {
    cars.clear();
    cars.resize(10);

    const int ruralModels[] = {
        0, 1, 0, 3, 1, 0, 2, 1, 0, 3
    };

    for (size_t i = 0; i < cars.size(); ++i) {
        cars[i].targetLaps = ruralModels[i];

        cars[i].modelIndex = ruralModels[i];
    }

    const float initialDistances[] = { 100.0f, 95.0f, 220.0f, 180.0f };
    for (int i = 0; i < 4; ++i) {
        Car& car = cars[i];
        car.active = true;
        car.routeIndex = i % 2;
        car.stage = CarStage::Circulating;
        car.distance = initialDistances[i];
        SetCarPose(car);
    }

    spawnTimer = 2.0f;
    nextPoolIndex = 4;
    nextRouteIndex = 0;
    spawnCount = 0;

    for (Junction& junction : junctions) {
        junction.owner = -1;
        for (size_t i = 0; i < cars.size(); ++i) {
            if (cars[i].active && IsInsideJunction(cars[i].position, junction)) {
                junction.owner = static_cast<int>(i);
                break;
            }
        }
    }
}

void Renderer::AdvanceCar(Car& car, float travelDistance) {

    const float wheelRadius = 0.3f;
    const float radiansToDegrees = 180.0f / Pi;

    car.wheelRotation +=
        (travelDistance / wheelRadius) * radiansToDegrees;

    car.wheelRotation = std::fmod(car.wheelRotation, 360.0f);

    car.distance += travelDistance;

    while (car.distance >= GetCarRoute(car).length) {
        float finishedLength = GetCarRoute(car).length;

        if (car.stage == CarStage::Leaving) {
            car.distance = finishedLength;
            car.active = false;
            car.respawnDelay = 2.0f;
            break;
        }

        car.distance -= finishedLength;

        if (car.stage == CarStage::Entering) {
            car.stage = CarStage::Circulating;
        }
        else {
            ++car.completedLaps;
            if (car.targetLaps > 0 && car.completedLaps >= car.targetLaps) {
                car.stage = CarStage::Leaving;
            }
        }
    }
    SetCarPose(car);
}

void Renderer::TrySpawnCar() {

    if (spawnTimer > 0.0f) {
        return;
    }
    const Vector3& entrance = carRoutes[0].entrance.points.front();
    for (const Car& car : cars) {
        if (car.active && (car.position - entrance).Length() < 10.0f) {
            return;
        }
    }

    for (size_t offset = 0; offset < cars.size(); ++offset) {
        int index = (nextPoolIndex + static_cast<int>(offset)) %
            static_cast<int>(cars.size());
        Car& car = cars[index];
        if (car.active || car.respawnDelay > 0.0f) {
            continue;
        }

        car.active = true;
        car.routeIndex = nextRouteIndex;
        car.stage = CarStage::Entering;
        car.completedLaps = 0;
        car.distance = 0.0f;
        SetCarPose(car);

        nextRouteIndex = (nextRouteIndex + 1) % static_cast<int>(carRoutes.size());
        nextPoolIndex = (index + 1) % static_cast<int>(cars.size());

        const float arrivalOffsets[] = { 0.0f, 2.0f, 0.5f, 3.0f };
        spawnTimer = spawnInterval + arrivalOffsets[spawnCount % 4];
        ++spawnCount;
        return;
    }
}

bool Renderer::IsInsideJunction(const Vector3& position, const Junction& junction) const {
    return std::abs(position.x - junction.centre.x) <= junction.halfSize &&
        std::abs(position.z - junction.centre.z) <= junction.halfSize;
}

bool Renderer::HasCarAhead(int carIndex, const Vector3& nextPosition,
    const Vector3& direction) const {
    for (size_t i = 0; i < cars.size(); ++i) {
        if (static_cast<int>(i) == carIndex || !cars[i].active) {
            continue;
        }

        float otherYaw = cars[i].yaw * Pi / 180.0f;
        Vector3 otherDirection(std::cos(otherYaw), 0.0f, -std::sin(otherYaw));
        if (Vector3::Dot(direction, otherDirection) < 0.5f) {
            continue;
        }
        Vector3 offset = cars[i].position - nextPosition;
        float forward = offset.x * direction.x + offset.z * direction.z;
        float sideways = std::abs(offset.x * direction.z - offset.z * direction.x);

        if (forward > 0.0f && forward < followingDistance && sideways < 2.4f) {
            return true;
        }
    }
    return false;
}

void Renderer::StepTraffic(float dt) {
    spawnTimer -= dt;
    for (Car& car : cars) {
        if (!car.active && car.respawnDelay > 0.0f) {
            car.respawnDelay -= dt;
        }
    }
    TrySpawnCar();

    for (size_t i = 0; i < cars.size(); ++i) {
        Car& car = cars[i];
        if (!car.active) {
            continue;
        }

        Car nextCar = car;
        AdvanceCar(nextCar, carSpeed * dt);
        Vector3 direction = (nextCar.position - car.position).Normalised();

        if (HasCarAhead(static_cast<int>(i), nextCar.position, direction)) {
            continue;
        }

        bool junctionBlocked = false;
        for (const Junction& junction : junctions) {
            if (IsInsideJunction(nextCar.position, junction) &&
                junction.owner != -1 && junction.owner != static_cast<int>(i)) {
                junctionBlocked = true;
                break;
            }
        }
        if (junctionBlocked) {
            continue;
        }

        for (Junction& junction : junctions) {
            if (nextCar.active && IsInsideJunction(nextCar.position, junction)) {
                junction.owner = static_cast<int>(i);
            }
            else if (junction.owner == static_cast<int>(i)) {
                junction.owner = -1;
            }
        }
        car = nextCar;
    }
}

void Renderer::UpdateCar(float dt) {
    while (dt > 0.0f) {
        float step = dt > 0.05f ? 0.05f : dt;
        StepTraffic(step);
        dt -= step;
    }
}

void Renderer::DrawCarModel(
    const Matrix4& carMatrix,
    int modelIndex,
    float wheelRotation) {

    if (modelIndex < 0 ||
        modelIndex >= static_cast<int>(carModels.size())) {
        return;
    }

    const CarModel& model = carModels[modelIndex];

    glUniform1i(useTerrainBlendLocation, 0);
    glActiveTexture(GL_TEXTURE0);

    for (int nodeIndex : model.nodes) {
        const GLTFNode& node = carScene.sceneNodes[nodeIndex];

        if (node.meshID == GLTFNode::NO_MESH) {
            continue;
        }

        Mesh* mesh = carScene.meshes[node.meshID].get();

        const GLTFMaterial& material =
            carScene.materials[node.meshID];

        Matrix4 partMatrix = GetCarPartMatrix(node, model, wheelRotation);

        modelMatrix =
            carMatrix *
            model.adjustment *
            partMatrix;

        UpdateShaderMatrices();

        for (int layerIndex = 0;
            layerIndex < mesh->GetSubMeshCount();
            ++layerIndex) {

            const GLTFMaterialLayer& layer =
                material.allLayers[layerIndex];

            if (layer.doubleSided) {
                glDisable(GL_CULL_FACE);
            }
            else {
                glEnable(GL_CULL_FACE);
            }

            if (layer.albedo) {
                glUniform1i(useSolidColourLocation, 0);

                glBindTexture(
                    GL_TEXTURE_2D,
                    layer.albedo->GetObjectID()
                );
            }
            else {
                glUniform1i(useSolidColourLocation, 1);

                glUniform4f(
                    solidColourLocation,
                    layer.albedoColour.x,
                    layer.albedoColour.y,
                    layer.albedoColour.z,
                    layer.albedoColour.w
                );
            }

            mesh->DrawSubMesh(layerIndex);
        }
    }

    glEnable(GL_CULL_FACE);
    glUniform1i(useSolidColourLocation, 0);
}
