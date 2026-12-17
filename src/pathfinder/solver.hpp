#pragma once
#include "level_model.hpp"
#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>

namespace pathfinder {
    struct SearchProgress {
        float percent = 0.f;
        std::uint64_t exploredStates = 0;
        bool reachedEnd = false;
        bool unsupportedObjects = false;
    };

    // The 2.2 solver is intentionally a stub until its physics and collision
    // model are implemented and validated against Geometry Dash 2.2091.
    // It must never claim that an unvalidated candidate is a completable route.
    using ProgressCallback = std::function<void(SearchProgress const&)>;

    std::vector<std::uint8_t> findRoute(
        LevelDocument const& level,
        std::atomic_bool& stop,
        ProgressCallback const& progress
    );
}
