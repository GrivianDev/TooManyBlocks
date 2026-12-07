#ifndef TOOMANYBLOCKS_SCENECOMPONENT_H
#define TOOMANYBLOCKS_SCENECOMPONENT_H

#include <string>
#include <unordered_set>
#include <vector>

#include "engine/geometry/BoundingVolume.h"
#include "engine/scene/Transform.h"

class Scene;

enum class AttachRule {
    Full,
    PosAndScale,
    PosAndRot,
    RotAndScale,
    PosOnly,
    RotOnly,
    ScaleOnly,
    None
};

class SceneComponent {
    friend class Scene;

private:
    inline void setScene(Scene* scene) { this->scene = scene; }

    inline void setSpatialIndex(int index) { m_spatialIndex = index; }

    inline int getSpatialIndex() const { return m_spatialIndex; }

protected:
    std::string m_name;
    std::unordered_set<std::string> m_tags;

    Scene* scene;

    SceneComponent* parent;
    std::vector<SceneComponent*> children;
    AttachRule m_attachRule;

    Transform m_localTransform;
    mutable Transform m_globalTransform;
    BoundingBox m_localBounds;
    mutable BoundingBox m_globalBounds;

    mutable bool m_worldStateDirty;

    bool m_visible;

    bool m_isCullable;

    int m_spatialIndex;

    void markWorldStateDirty() const;

    void updateWorldState() const;

    void updateBounds() const;

public:
    SceneComponent();
    virtual ~SceneComponent();

    void setName(const std::string& name);
    inline const std::string& getName() const { return m_name; }

    void addTag(const std::string& tag);
    void removeTag(const std::string& tag);
    inline bool hasTag(const std::string& tag) const { return m_tags.find(tag) != m_tags.end(); }
    inline const std::unordered_set<std::string>& getTags() const { return m_tags; }

    void attachChild(SceneComponent* child, AttachRule rule = AttachRule::Full);
    void detachChild(SceneComponent* child);
    void detachAll();
    inline const std::vector<SceneComponent*>& getChildren() const { return children; }

    inline SceneComponent* getParent() const { return parent; }
    inline Scene* getScene() const { return scene; }

    SceneComponent* findSceneRoot() const;

    SceneComponent* findChildByName(const std::string& name) const;
    SceneComponent* findChildByTag(const std::string& tag) const;

    template <typename T>
    T* findChildByType() const {
        static_assert(std::is_base_of<SceneComponent, T>::value, "T must derive from SceneComponent");

        for (SceneComponent* child : children) {
            if (T* result = dynamic_cast<T*>(child)) return result;
            if (T* result = child->findChildByType<T>()) return result;
        }

        return nullptr;
    }

    std::unordered_set<SceneComponent*> findChildrenByName(const std::string& name) const;
    std::unordered_set<SceneComponent*> findChildrenByTag(const std::string& tag) const;

    template <typename T>
    std::unordered_set<T*> findChildrenByType() const {
        static_assert(std::is_base_of<SceneComponent, T>::value, "T must derive from SceneComponent");

        std::unordered_set<T*> result;
        for (SceneComponent* child : children) {
            if (T* component = dynamic_cast<T*>(child)) result.insert(component);

            std::unordered_set<T*> childResults = child->findChildrenByType<T>();
            result.insert(childResults.begin(), childResults.end());
        }

        return result;
    }

    template <typename T>
    T* findParentByType() const {
        SceneComponent* current = getParent();
        while (current) {
            if (T* typedMatch = dynamic_cast<T*>(current)) return typedMatch;
            current = current->getParent();
        }
        return nullptr;
    }

    inline AttachRule getAttachRule() const { return m_attachRule; }

    inline const Transform& getLocalTransform() const { return m_localTransform; }
    inline const BoundingBox& getLocalBounds() const { return m_localBounds; }

    void setLocalTransform(const Transform& transform);
    void setLocalBounds(const BoundingBox& bounds);

    const Transform& getGlobalTransform() const;
    const BoundingBox& getGlobalBounds() const;

    inline void setVisible(bool visible) { m_visible = visible; }
    inline bool isVisible() const { return m_visible; }

    inline void setCullable(bool cullable) { m_isCullable = cullable; }
    inline bool isCullable() const { return m_isCullable; }
};

#endif
