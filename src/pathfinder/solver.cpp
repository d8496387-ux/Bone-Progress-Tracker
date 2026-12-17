#include "solver.hpp"

namespace pathfinder {
    std::vector<std::uint8_t> findRoute(
        LevelDocument const& level,
        std::atomic_bool& stop,
        ProgressCallback const& progress
    ) {
        (void)level;
        (void)stop;
        if (progress) {
            SearchProgress state;
            state.unsupportedObjects = true;
            progress(state);
        }
        // No route is generated until the GD 2.2 physics model is implemented.
        return {};
    }
}
