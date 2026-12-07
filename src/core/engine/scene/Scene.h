#ifndef TOOMANYBLOCKS_SCENE_H
#define TOOMANYBLOCKS_SCENE_H

#include <memory>
#include <string>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "engine/Updatable.h"
#include "engine/datastructures/PolymorphicRegistry.h"
#include "engine/scene/SceneComponent.h"
#include "engine/scene/entities/Entity.h"
#include "engine/scene/lights/Light.h"
#include "engine/scene/physics/system/PhysicsSystem.h"
#include "engine/scene/renderables/Renderable.h"
#include "engine/scene/spatial/AABBTree.h"
#include "engine/scene/spatial/SpatialQueriable.h"

class Scene : public SpatialQueriable<Renderable*>, public SpatialQueriable<Collider*>, public Updatable {
    friend class SceneComponent;

private:
    std::unordered_map<SceneComponent*, std::unique_ptr<SceneComponent>> m_allSceneObjects;

    std::unordered_map<std::type_index, unsigned int> m_typeCounter;
    std::unordered_map<std::string, std::unordered_set<SceneComponent*>> m_nameIndex;
    std::unordered_map<std::string, std::unordered_set<SceneComponent*>> m_tagIndex;
    std::unordered_map<std::type_index, std::unordered_set<SceneComponent*>> m_typeIndex;

    PolymorphicRegistry<SceneComponent, Light, Updatable, Renderable, PhysicsBody, Collider> m_capabilityRegistry;

    AABBTree<SceneComponent*> m_spatialAabbTree;
    std::vector<SceneComponent*> m_spatialDirty;

    PhysicsSystem m_physics;

    void onNameChanged(SceneComponent* component, const std::string& oldName, const std::string& newName);

    void onTagAdded(SceneComponent* component, const std::string& tag);

    void onTagRemoved(SceneComponent* component, const std::string& tag);

    void onSpatialDirty(SceneComponent* component);

public:
    Scene();
    ~Scene();

    template <typename T, typename... Args>
    T* create(Args&&... args) {
        static_assert(std::is_base_of<SceneComponent, T>::value, "T must derive from SceneComponent");
        std::unique_ptr<T> object = std::make_unique<T>(std::forward<Args>(args)...);

        T* ptr = object.get();
        ptr->setScene(this);

        const std::type_index index = typeid(T);
        ptr->setName(std::string(index.name()) + "_" + std::to_string(m_typeCounter[index]++));

        m_allSceneObjects.emplace(ptr, std::move(object));
        m_typeIndex[index].insert(ptr);
        m_spatialDirty.push_back(ptr);

        m_capabilityRegistry.registerObject(ptr);

        return ptr;
    }

    void destroy(SceneComponent* component);

    // Queries
    SceneComponent* findByName(const std::string& name) const;
    SceneComponent* findByTag(const std::string& tag) const;
    template <typename T>
    T* findByExactType() const {
        static_assert(std::is_base_of<SceneComponent, T>::value, "T must derive from SceneComponent");
        auto it = m_typeIndex.find(typeid(T));
        if (it == m_typeIndex.end() || it->second.empty()) return nullptr;
        return static_cast<T*>(*it->second.begin());
    }

    std::unordered_set<SceneComponent*> findAllByName(const std::string& name) const;
    std::unordered_set<SceneComponent*> findAllByTag(const std::string& tag) const;
    template <typename T>
    std::unordered_set<T*> findAllByExactType() const {
        static_assert(std::is_base_of<SceneComponent, T>::value, "T must derive from SceneComponent");
        auto it = m_typeIndex.find(typeid(T));
        if (it == m_typeIndex.end()) return {};

        std::unordered_set<T*> result;
        for (const SceneComponent* object : it->second) {
            result.insert(static_cast<T*>(object));
        }
        return result;
    }

    inline size_t objectCount() const { return m_allSceneObjects.size(); }

    template <typename T>
    const std::vector<T*>& getAll() const {
        return m_capabilityRegistry.get<T>();
    }

    void query(const BoundingBox& bounds, std::function<void(Renderable*)> callback) const override;

    void query(const BoundingBox& bounds, std::function<void(Collider*)> callback) const override;

    void querySegment(
        const glm::vec3& start,
        const glm::vec3& delta,
        std::function<float(Renderable*, float)> callback
    ) const override;

    void querySegment(
        const glm::vec3& start,
        const glm::vec3& delta,
        std::function<float(Collider*, float)> callback
    ) const override;

    // Exact line traces (filtered by collision channels) are done through physics(), not the scene
    inline PhysicsSystem& physics() { return m_physics; }
    inline const PhysicsSystem& physics() const { return m_physics; }

    void updateSpatialDirtyComponents();

    void update(float deltaTime) override;
};

#endif
