#pragma once
#include <algorithm>
#include <cmath>
#include <string>

namespace esp {
inline int Channel(float value)
{
    return std::isfinite(value) ? static_cast<int>(std::max(0.0f, std::min(value, 255.0f))) : 0;
}
inline int Health(int value) { return std::max(0, std::min(value, 100)); }

inline bool HitboxEdge(const float* first, const float* second, int width, int height)
{
    return first && second && width > 0 && height > 0 &&
        std::isfinite(first[0]) && std::isfinite(first[1]) &&
        std::isfinite(second[0]) && std::isfinite(second[1]) &&
        first[0] >= 0 && first[0] <= width && first[1] >= 0 && first[1] <= height &&
        second[0] >= 0 && second[0] <= width && second[1] >= 0 && second[1] <= height;
}

inline bool Project(float x, float y, bool behind, int width, int height, float* out)
{
    if (!out || width <= 0 || height <= 0 || !std::isfinite(x) || !std::isfinite(y)) return false;
    out[0] = (x + 1.0f) * width * 0.5f;
    out[1] = (1.0f - y) * height * 0.5f;
    return !behind && x >= -1.0f && x <= 1.0f && y >= -1.0f && y <= 1.0f;
}
inline bool ClampToEdge(float* point, int width, int height, bool behind)
{
    if (!point || width <= 16 || height <= 16 || !std::isfinite(point[0]) || !std::isfinite(point[1])) return false;
    const float cx = width * 0.5f, cy = height * 0.5f;
    float dx = point[0] - cx, dy = point[1] - cy;
    if (behind) { dx = -dx; dy = -dy; }
    if (std::abs(dx) < 0.001f && std::abs(dy) < 0.001f) dy = 1.0f;
    const float scale = 1.0f / std::max(std::abs(dx) / (cx - 8), std::abs(dy) / (cy - 8));
    point[0] = cx + dx * scale;
    point[1] = cy + dy * scale;
    return true;
}
inline std::string WeaponName(const char* model)
{
    if (!model) return {};
    std::string name(model);
    const auto slash = name.find_last_of("/\\");
    if (slash != std::string::npos) name.erase(0, slash + 1);
    if (name.compare(0, 2, "p_") == 0 || name.compare(0, 2, "w_") == 0) name.erase(0, 2);
    if (name.size() >= 4 && name.compare(name.size() - 4, 4, ".mdl") == 0) name.resize(name.size() - 4);
    if (name == "mp5navy") name = "mp5";
    if (name == "glock18") name = "glock";
    return name;
}
}
