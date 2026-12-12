#pragma once
#include <memory>
#include <string>
#include <vector>
#include <utility>
#include "../nclgl/Matrix4.h"

enum class SceneObject {
    Group, Terrain, Sea, Road, Building,
    FarmHouse, Fence, Tree, Car, Lamp, Villager, NPC, NPCBench, Fountain, Animal
};

class VillageSceneNode {
public:
    VillageSceneNode(const std::string& nodeName,
        SceneObject nodeType = SceneObject::Group, int objectIndex = -1)
        : name(nodeName), type(nodeType), index(objectIndex) {
    }

    VillageSceneNode* AddChild(std::unique_ptr<VillageSceneNode> child) {
        VillageSceneNode* result = child.get();
        children.push_back(std::move(child));
        return result;
    }

    void SetLocalTransform(const Matrix4& transform) {
        localTransform = transform;
        dirty = true;
    }

    const Matrix4& GetWorldTransform() const { return worldTransform; }

    void UpdateWorld(const Matrix4& parentWorld, bool parentChanged = false) {
        const bool changed = dirty || parentChanged;
        if (changed) {
            worldTransform = parentWorld * localTransform;
            dirty = false;
        }
        for (auto& child : children) {
            child->UpdateWorld(worldTransform, changed);
        }
    }

    std::string name;
    SceneObject type;
    int index;
    bool enabled = true;
    bool castsShadow = true;
    std::vector<std::unique_ptr<VillageSceneNode>> children;

private:
    Matrix4 localTransform;
    Matrix4 worldTransform;
    bool dirty = true;
};
