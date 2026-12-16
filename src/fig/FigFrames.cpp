#include "fig/Kiwi.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <stdexcept>

namespace monster_art {
namespace {
using kiwi::Value;
using Id = std::uint64_t;
using Children = std::map<Id, std::vector<const Value*>>;

std::uint32_t part(double n) {
    if (n < 0 || n > 4294967295. || n != std::floor(n))
        throw std::runtime_error("Invalid layer identifier.");
    return static_cast<std::uint32_t>(n);
}

Id id(const Value& record) {
    const auto& guid = record.get("guid");
    return (Id(part(guid.num("sessionID"))) << 32) | part(guid.num("localID"));
}

int whole(double n, const std::string& name) {
    if (std::abs(n) > 4096 || std::abs(n - std::round(n)) > 0.0001)
        throw std::runtime_error(name + " needs whole-pixel positions and sizes.");
    return static_cast<int>(std::round(n));
}

bool visible(const Value& node) { return node.num("visible", 1) != 0; }

const Value* solid(const Value& layer, const std::string& name) {
    if (layer.num("opacity", 1) != 1 || layer.num("mask") ||
        std::any_of(layer.get("effects").items.begin(), layer.get("effects").items.end(), visible) ||
        std::any_of(layer.get("strokePaints").items.begin(), layer.get("strokePaints").items.end(), visible))
        throw std::runtime_error(name + " has a mask, effect, stroke or reduced opacity.");
    auto& blend = layer.get("blendMode").text;
    if (!blend.empty() && blend != "NORMAL" && blend != "PASS_THROUGH")
        throw std::runtime_error(name + " has a custom blend mode.");
    for (auto key : {"cornerRadius", "rectangleTopLeftCornerRadius", "rectangleTopRightCornerRadius",
                     "rectangleBottomLeftCornerRadius", "rectangleBottomRightCornerRadius"})
        if (layer.num(key) != 0) throw std::runtime_error(name + " has rounded corners.");
    const Value* color = nullptr;
    for (const auto& fill : layer.get("fillPaints").items) {
        if (!visible(fill)) continue;
        const auto& mode = fill.get("blendMode").text;
        if (color || fill.get("type").text != "SOLID" || fill.num("opacity", 1) != 1 ||
            fill.get("color").num("a", 1) != 1 || (!mode.empty() && mode != "NORMAL"))
            throw std::runtime_error(name + " needs one opaque solid fill per rectangle.");
        color = &fill.get("color");
    }
    return color;
}

std::uint32_t channel(double n) {
    if (n < 0 || n > 1) throw std::runtime_error("Invalid sRGB channel.");
    return static_cast<std::uint32_t>(std::lround(n * 255));
}

// Child transforms are relative to their immediate container, including Eyes.
// Overlaps are rejected so layer ordering cannot change the resulting pixels.
void paint(const Value& node, const Children& children, Drawing& output, const std::string& name,
           int origin_x = 0, int origin_y = 0, int depth = 0) {
    if (depth > 16) throw std::runtime_error(name + " has cyclic or deeply nested layers.");
    if (!visible(node)) {
        if (depth == 0) throw std::runtime_error(name + " is hidden.");
        return;
    }
    const auto& type = node.get("type").text;
    const auto& matrix = node.get("transform");
    if (matrix.num("m00", 1) != 1 || matrix.num("m11", 1) != 1 ||
        matrix.num("m01") != 0 || matrix.num("m10") != 0)
        throw std::runtime_error(name + " contains a rotated, flipped or scaled layer.");
    // A master can sit anywhere on its design page. Its own origin is pixel (0,0).
    int x = depth ? origin_x + whole(matrix.num("m02"), name) : 0;
    int y = depth ? origin_y + whole(matrix.num("m12"), name) : 0;
    const auto* color = solid(node, name);
    auto it = children.find(id(node));
    if (depth == 0 || type == "GROUP") {
        if (color) throw std::runtime_error(name + " needs a transparent frame and groups.");
        if (it != children.end()) for (const auto* child : it->second)
            paint(*child, children, output, name, x, y, depth + 1);
        return;
    }
    if ((type != "RECTANGLE" && type != "ROUNDED_RECTANGLE") || it != children.end())
        throw std::runtime_error(name + " contains " + type + ". Use rectangles and groups.");
    if (!color) throw std::runtime_error(name + " has a rectangle with no visible fill.");
    int w = whole(node.get("size").num("x"), name);
    int h = whole(node.get("size").num("y"), name);
    if (x < 0 || y < 0 || w < 1 || h < 1 || x + w > side || y + h > side)
        throw std::runtime_error(name + " has a rectangle outside its 20x20 frame.");
    const auto code = symbol((channel(color->num("r")) << 16) | (channel(color->num("g")) << 8)
                              | channel(color->num("b")), name);
    for (int row = y; row < y + h; ++row) for (int col = x; col < x + w; ++col) {
        if (output[row][col] != '.') throw std::runtime_error(name + " has overlapping rectangles.");
        output[row][col] = code;
    }
}
} // namespace

void decode_frames(const Bytes& canvas, Collection& result) {
    const auto message = kiwi::read_message(canvas);
    Children children;
    std::set<Id> ids;
    std::array<const Value*, names.size()> masters{};
    for (const auto& node : message.get("nodeChanges").items) {
        if (node.get("phase").text == "REMOVED") continue;
        if (!ids.insert(id(node)).second) throw std::runtime_error("Duplicate Figma layer ID.");
        if (node.get("documentColorProfile").text == "DISPLAY_P3")
            throw std::runtime_error("Change the document color profile to sRGB.");
        if (node.fields.count("parentIndex")) children[id(node.get("parentIndex"))].push_back(&node);
        if (node.get("type").text != "FRAME") continue;
        const auto& name = node.get("name").text;
        auto match = std::find(names.begin(), names.end(), name);
        if (match == names.end()) continue; // Other boards can coexist with the masters.
        auto& master = masters[match - names.begin()];
        if (master) throw std::runtime_error("Duplicate master frame: " + name);
        if (node.get("size").num("x") != side || node.get("size").num("y") != side)
            throw std::runtime_error(name + " must be a 20x20 frame.");
        master = &node;
    }
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (!masters[i]) throw std::runtime_error("Missing frame: " + std::string(names[i]));
        paint(*masters[i], children, result[i], std::string(names[i]));
    }
}

} // namespace monster_art
