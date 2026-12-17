#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pathfinder {
    enum class ObjectKind : std::uint8_t {
        Unknown, Solid, Slope, Hazard, Portal, Pad, Orb, Trigger
    };

    struct LevelObject {
        int id = 0;
        ObjectKind kind = ObjectKind::Unknown;
        float x = 0.f;
        float y = 0.f;
        float rotation = 0.f;
        std::string raw;
    };

    struct LevelDocument {
        std::string levelHash;
        std::string gameVersion = "2.2091";
        std::vector<LevelObject> objects;
        bool hasUnknownGameplayObjects = false;
    };
}
