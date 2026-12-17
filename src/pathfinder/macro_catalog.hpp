#pragma once
#include <string>
#include <vector>

namespace pathfinder {
    struct MacroMetadata {
        std::string levelId;
        std::string levelHash;
        std::string gameVersion;
        std::string physicsProfile;
        std::string source; // "local" or "online"
        std::string filePath;
    };

    // Catalog interface: local storage and remote provider will be implemented
    // in separate modules. A macro is usable only when level hash, game version
    // and physics profile match.
    std::vector<MacroMetadata> findLocalMacros(
        std::string const& levelId,
        std::string const& levelHash
    );
}
