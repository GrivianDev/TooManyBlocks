#include "Scene.h"

#include <algorithm>

#include "Logger.h"

constexpr float SPATIAL_FAT_AABB_MARGIN = 0.5f;

void Scene::onNameChanged(SceneComponent* component, const std::string& oldName, const std::string& newName) {
    if (!oldName.empty()) {
        auto it = m_nameIndex.find(oldName);
        if (it != m_nameIndex.end()) {
            it->second.erase(component);

            if (it->second.empty()) {
                m_nameIndex.erase(it);
            }
        }
    }

    if (!newName.empty()) {
        m_nameIndex[newName].insert(component);
    }
}

void Scene::onTagAdded(SceneComponent* component, const std::string& tag) { m_tagIndex[tag].insert(component); }

void Scene::onTagRemoved(SceneComponent* component, const std::string& tag) {
    auto it = m_tagIndex.find(tag);
    if (it == m_tagIndex.end()) return;

    it->second.erase(component);

    if (it->second.empty()) {
        m_tagIndex.erase(it);
    }
}

void Scene::onSpatialDirty(SceneComponent* component) { m_spatialDirty.push_back(component); }

Scene::Scene() : m_spatialAabbTree(SPATIAL_FAT_AABB_MARGIN), m_physics(this) {}

Scene::~Scene() {
    while (!m_allSceneObjects.empty()) {
        SceneComponent* component = m_allSceneObjects.begin()->first;
        destroy(component);
    }
}

void Scene::destroy(SceneComponent* component) {
    if (!component || component->scene != this) return;
    component->scene = nullptr;

    const std::vector<SceneComponent*> children = component->children;  // copy
    for (SceneComponent* child : children) {
        destroy(child);
    }

    // Remove from name index
    {
        auto it = m_nameIndex.find(component->getName());
        if (it != m_nameIndex.end()) {
            it->second.erase(component);

            if (it->second.empty()) {
                m_nameIndex.erase(it);
            }
        }
    }

    // Remove from tag index
    for (const std::string& tag : component->getTags()) {
        auto it = m_tagIndex.find(tag);
        if (it != m_tagIndex.end()) {
            it->second.erase(component);

            if (it->second.empty()) {
                m_tagIndex.erase(it);
            }
        }
    }

    // Remove from type index
    {
        auto it = m_typeIndex.find(typeid(*component));
        if (it != m_typeIndex.end()) {
            it->second.erase(component);

            if (it->second.empty()) {
                m_typeIndex.erase(it);
            }
        }
    }

    if (Collider* collider = dynamic_cast<Collider*>(component)) {
        m_physics.onColliderDestroyed(collider);
    }

    m_capabilityRegistry.unregisterObject(component);

    // Remove from aabb tree
    if (component->getSpatialIndex() >= 0) {
        m_spatialAabbTree.remove(component->getSpatialIndex());
    }

    m_spatialDirty.erase(std::remove(m_spatialDirty.begin(), m_spatialDirty.end(), component), m_spatialDirty.end());

    m_allSceneObjects.erase(component);
}

SceneComponent* Scene::findByName(const std::string& name) const {
    auto it = m_nameIndex.find(name);
    if (it == m_nameIndex.end() || it->second.empty()) return nullptr;
    return *it->second.begin();
}

SceneComponent* Scene::findByTag(const std::string& tag) const {
    auto it = m_tagIndex.find(tag);
    if (it == m_tagIndex.end() || it->second.empty()) return nullptr;
    return *it->second.begin();
}

std::unordered_set<SceneComponent*> Scene::findAllByName(const std::string& name) const {
    auto it = m_nameIndex.find(name);
    if (it == m_nameIndex.end()) return {};
    return it->second;
}

std::unordered_set<SceneComponent*> Scene::findAllByTag(const std::string& tag) const {
    auto it = m_tagIndex.find(tag);
    if (it == m_tagIndex.end()) return {};
    return it->second;
}

void Scene::query(const BoundingBox& bounds, std::function<void(Renderable*)> callback) const {
    m_spatialAabbTree.query(bounds, [&callback](SceneComponent* object) {
        if (Renderable* r = dynamic_cast<Renderable*>(object)) {
            callback(r);
        }
    });
}

void Scene::query(const BoundingBox& bounds, std::function<void(Collider*)> callback) const {
    m_spatialAabbTree.query(bounds, [&callback](SceneComponent* object) {
        if (Collider* r = dynamic_cast<Collider*>(object)) {
            callback(r);
        }
    });
}

void Scene::querySegment(
    const glm::vec3& start,
    const glm::vec3& delta,
    std::function<float(Renderable*, float)> callback
) const {
    m_spatialAabbTree.querySegment(start, delta, [&callback](SceneComponent* object, float maxFraction) {
        if (Renderable* candidate = dynamic_cast<Renderable*>(object)) {
            return callback(candidate, maxFraction);
        }
        return maxFraction;
    });
}

void Scene::querySegment(
    const glm::vec3& start,
    const glm::vec3& delta,
    std::function<float(Collider*, float)> callback
) const {
    m_spatialAabbTree.querySegment(start, delta, [&callback](SceneComponent* object, float maxFraction) {
        if (Collider* candidate = dynamic_cast<Collider*>(object)) {
            return callback(candidate, maxFraction);
        }
        return maxFraction;
    });
}

void Scene::updateSpatialDirtyComponents() {
    for (SceneComponent* c : m_spatialDirty) {
        const BoundingBox& bounds = c->getGlobalBounds();
        if (bounds.isInvalid()) {
            if (c->getSpatialIndex() >= 0) {
                m_spatialAabbTree.remove(c->getSpatialIndex());
                c->setSpatialIndex(INVALID_TREE_NODE);
            }
            continue;
        }

        if (c->getSpatialIndex() >= 0) {
            m_spatialAabbTree.update(c->getSpatialIndex(), c->getGlobalBounds());
        } else {
            int spatialIndex = m_spatialAabbTree.insert(c, c->getGlobalBounds());
            c->setSpatialIndex(spatialIndex);
        }
    }
    m_spatialDirty.clear();
}

void Scene::update(float deltaTime) {
    for (Updatable* u : getAll<Updatable>()) {
        u->update(deltaTime);
    }
    updateSpatialDirtyComponents();
    m_physics.update(deltaTime);
    updateSpatialDirtyComponents();
}
