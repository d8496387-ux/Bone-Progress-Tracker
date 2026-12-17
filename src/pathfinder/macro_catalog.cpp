#include "macro_catalog.hpp"

namespace pathfinder {
    std::vector<MacroMetadata> findLocalMacros(
        std::string const& levelId,
        std::string const& levelHash
    ) {
        (void)levelId;
        (void)levelHash;
        // Local catalog scanning is a later milestone; no files are trusted yet.
        return {};
    }
}
