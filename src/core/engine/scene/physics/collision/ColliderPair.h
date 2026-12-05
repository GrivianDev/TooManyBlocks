#ifndef TOOMANYBLOCKS_COLLIDERPAIR_H
#define TOOMANYBLOCKS_COLLIDERPAIR_H

#include <unordered_set>

class Collider;

struct ColliderPair {
    Collider* a;
    Collider* b;

    inline bool operator==(const ColliderPair& other) const { return a == other.a && b == other.b; }
};

struct ColliderPairHash {
    inline size_t operator()(const ColliderPair& pair) const {
        size_t hashA = std::hash<Collider*>()(pair.a);
        size_t hashB = std::hash<Collider*>()(pair.b);
        return hashA ^ (hashB + 0x9e3779b9 + (hashA << 6) + (hashA >> 2));
    }
};

using ColliderPairSet = std::unordered_set<ColliderPair, ColliderPairHash>;

#endif
