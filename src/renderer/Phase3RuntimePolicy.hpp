#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <unordered_map>
#include <vector>

namespace rendercore {
struct Phase3GlowSample { double x = 0.0; double y = 0.0; double area = 0.0; };

inline std::vector<bool> phase3DenseGlowSuppressionMask(
    std::vector<Phase3GlowSample> const& samples,
    double radius = 15.0,
    std::size_t minCluster = 4
) {
    std::vector<bool> suppressed(samples.size(), false);
    if (!std::isfinite(radius) || radius <= 0.0 || minCluster < 2
        || samples.size() < minCluster) return suppressed;

    struct CellCoord { std::int32_t x = 0; std::int32_t y = 0; };
    auto cellKey = [](std::int32_t x, std::int32_t y) noexcept {
        return (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x)) << 32)
            | static_cast<std::uint32_t>(y);
    };
    std::vector<CellCoord> coordinates(samples.size());
    std::vector<bool> valid(samples.size(), false);
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> cells;
    cells.reserve(samples.size());

    for (std::size_t i = 0; i < samples.size(); ++i) {
        auto const& p = samples[i];
        if (!std::isfinite(p.x) || !std::isfinite(p.y)
            || !std::isfinite(p.area) || p.area <= 0.0) continue;
        double const cx = std::floor(p.x / radius);
        double const cy = std::floor(p.y / radius);
        if (cx < std::numeric_limits<std::int32_t>::min() + 1.0
            || cx > std::numeric_limits<std::int32_t>::max() - 1.0
            || cy < std::numeric_limits<std::int32_t>::min() + 1.0
            || cy > std::numeric_limits<std::int32_t>::max() - 1.0) continue;
        coordinates[i] = {static_cast<std::int32_t>(cx), static_cast<std::int32_t>(cy)};
        valid[i] = true;
        cells[cellKey(coordinates[i].x, coordinates[i].y)].push_back(i);
    }

    double const radiusSquared = radius * radius;
    std::vector<std::size_t> dense;
    dense.reserve(samples.size());
    for (std::size_t i = 0; i < samples.size(); ++i) {
        if (!valid[i]) continue;
        std::size_t neighbors = 0;
        auto const center = coordinates[i];
        for (std::int32_t dx = -1; dx <= 1 && neighbors < minCluster; ++dx) {
            for (std::int32_t dy = -1; dy <= 1 && neighbors < minCluster; ++dy) {
                auto const it = cells.find(cellKey(center.x + dx, center.y + dy));
                if (it == cells.end()) continue;
                for (auto const j : it->second) {
                    double const x = samples[i].x - samples[j].x;
                    double const y = samples[i].y - samples[j].y;
                    if (x * x + y * y <= radiusSquared && ++neighbors >= minCluster) break;
                }
            }
        }
        if (neighbors >= minCluster) dense.push_back(i);
    }

    std::sort(dense.begin(), dense.end(), [&](std::size_t a, std::size_t b) {
        return samples[a].area != samples[b].area
            ? samples[a].area > samples[b].area : a < b;
    });
    std::unordered_map<std::uint64_t, std::vector<std::size_t>> retained;
    retained.reserve(dense.size());
    for (auto index : dense) {
        auto const center = coordinates[index];
        bool nearRetained = false;
        for (std::int32_t dx = -1; dx <= 1 && !nearRetained; ++dx) {
            for (std::int32_t dy = -1; dy <= 1 && !nearRetained; ++dy) {
                auto const it = retained.find(cellKey(center.x + dx, center.y + dy));
                if (it == retained.end()) continue;
                for (auto kept : it->second) {
                    double const x = samples[index].x - samples[kept].x;
                    double const y = samples[index].y - samples[kept].y;
                    if (x * x + y * y <= radiusSquared) {
                        nearRetained = true;
                        break;
                    }
                }
            }
        }
        if (nearRetained) suppressed[index] = true;
        else retained[cellKey(center.x, center.y)].push_back(index);
    }
    return suppressed;
}

class Phase3AreaThrottle {
public:
    static constexpr std::size_t kActionCount = 5;
    bool shouldDefer(std::size_t index, float dt, float targetHz,
                     float& combinedDt, std::uint64_t contextKey) noexcept {
        combinedDt = dt;
        if (index >= m_accumulated.size()) return false;
        if (!contextKey || !std::isfinite(dt) || dt <= 0.f
            || !std::isfinite(targetHz) || targetHz <= 0.f || targetHz > 240.f) {
            reset(index);
            return false;
        }

        // Never carry elapsed time from one active effect set into another.
        if (m_contextKeys[index] != contextKey) {
            m_contextKeys[index] = contextKey;
            m_accumulated[index] = 0.f;
        }

        auto& accumulated = m_accumulated[index];
        accumulated = std::min(accumulated + dt, 0.25f);
        if (accumulated + 1e-6f < 1.f / targetHz) return true;
        combinedDt = accumulated;
        accumulated = 0.f;
        return false;
    }

    void reset(std::size_t index) noexcept {
        if (index >= m_accumulated.size()) return;
        m_accumulated[index] = 0.f;
        m_contextKeys[index] = 0;
    }

    void reset() noexcept {
        m_accumulated.fill(0.f);
        m_contextKeys.fill(0);
    }
private:
    std::array<float, kActionCount> m_accumulated{};
    std::array<std::uint64_t, kActionCount> m_contextKeys{};
};

inline float phase3AdjustedSpawnDelay(float delay) noexcept {
    if (!std::isfinite(delay) || delay < 0.f || delay > 0.05f) return delay;
    return std::max(0.08f, delay * 3.f);
}
inline bool phase3ShouldSuppressSpawnRepeat(
    double elapsedSeconds, double cooldownSeconds = 0.25
) noexcept {
    return std::isfinite(elapsedSeconds) && std::isfinite(cooldownSeconds)
        && elapsedSeconds >= 0.0 && cooldownSeconds > 0.0
        && elapsedSeconds < cooldownSeconds;
}
} // namespace rendercore
