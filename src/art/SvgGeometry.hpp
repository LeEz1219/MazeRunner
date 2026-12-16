#pragma once
// Axis-aligned path and transform support adapted from the supplied ArtLibrary.
#include "art/Import.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <stdexcept>

namespace monster_art::svg {
struct Matrix {
    double a = 1, b = 0, c = 0, d = 1, e = 0, f = 0;
    /// This transform applied after `inner`.
    Matrix after(const Matrix& inner) const {
        return {a * inner.a + c * inner.b, b * inner.a + d * inner.b,
                a * inner.c + c * inner.d, b * inner.c + d * inner.d,
                a * inner.e + c * inner.f + e, b * inner.e + d * inner.f + f};
    }
    void apply(double x, double y, double& ox, double& oy) const { ox = a * x + c * y + e; oy = b * x + d * y + f; }
    bool axis_aligned() const {
        const auto zero = [](double v) { return std::abs(v) < 1e-9; };
        return (zero(b) && zero(c)) || (zero(a) && zero(d));
    }
};

/// Locale-independent number reader for SVG attributes and path data.
inline bool read_number(const char*& p, double& value) {
    while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\n' || *p == '\r') ++p;
    const char* start = p;
    double sign = 1;
    if (*p == '+' || *p == '-') { if (*p == '-') sign = -1; ++p; }
    double v = 0;
    bool digits = false;
    while (std::isdigit(static_cast<unsigned char>(*p))) { v = v * 10 + (*p - '0'); ++p; digits = true; }
    if (*p == '.') {
        ++p;
        double scale = 0.1;
        while (std::isdigit(static_cast<unsigned char>(*p))) { v += (*p - '0') * scale; scale /= 10; ++p; digits = true; }
    }
    if (!digits) { p = start; return false; }
    if (*p == 'e' || *p == 'E') {
        const char* mark = p++;
        int esign = 1, exponent = 0;
        if (*p == '+' || *p == '-') { if (*p == '-') esign = -1; ++p; }
        if (!std::isdigit(static_cast<unsigned char>(*p))) p = mark;
        else {
            while (std::isdigit(static_cast<unsigned char>(*p))) { exponent = std::min(exponent * 10 + (*p - '0'), 400); ++p; }
            v *= std::pow(10.0, esign * exponent);
        }
    }
    if (!std::isfinite(v) || v > 1e6) { p=start; return false; }
    value = sign * v;
    return true;
}

inline bool number_attribute(const std::string& text, double& value) {
    const char* p = text.c_str();
    if (!read_number(p, value)) return false;
    while (*p == ' ') ++p;
    return *p == '\0' || std::string(p) == "px";
}

/// Parse a transform list; anything that is not a translation, a scale or a
/// quarter-turn rotation is rejected by the caller via axis_aligned().
inline bool parse_transform(const std::string& text, Matrix& out, std::string& error) {
    Matrix total;
    const char* p = text.c_str();
    for (;;) {
        while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\n') ++p;
        if (!*p) break;
        std::string name;
        while (std::isalpha(static_cast<unsigned char>(*p))) name += *p++;
        while (*p == ' ') ++p;
        if (name.empty() || *p != '(') { error = "cannot read transform \"" + text + "\""; return false; }
        ++p;
        std::vector<double> args;
        double v;
        while (read_number(p, v)) args.push_back(v);
        while (*p == ' ') ++p;
        if (*p != ')') { error = "cannot read transform \"" + text + "\""; return false; }
        ++p;
        Matrix m;
        if (name == "matrix" && args.size() == 6) m = {args[0], args[1], args[2], args[3], args[4], args[5]};
        else if (name == "translate" && (args.size() == 1 || args.size() == 2)) m = {1, 0, 0, 1, args[0], args.size() == 2 ? args[1] : 0};
        else if (name == "scale" && (args.size() == 1 || args.size() == 2)) m = {args[0], 0, 0, args.size() == 2 ? args[1] : args[0], 0, 0};
        else if (name == "rotate" && (args.size() == 1 || args.size() == 3)) {
            const double quarter = args[0] / 90.0;
            if (std::abs(quarter - std::round(quarter)) > 1e-6) {
                error = "a layer is rotated by " + std::to_string(args[0]) + " degrees; flatten it in Figma so its edges follow the pixel grid";
                return false;
            }
            const int turns = ((static_cast<int>(std::lround(quarter)) % 4) + 4) % 4;
            const double cs = turns == 0 ? 1 : turns == 2 ? -1 : 0, sn = turns == 1 ? 1 : turns == 3 ? -1 : 0;
            Matrix r{cs, sn, -sn, cs, 0, 0};
            if (args.size() == 3) r = Matrix{1, 0, 0, 1, args[1], args[2]}.after(r.after(Matrix{1, 0, 0, 1, -args[1], -args[2]}));
            m = r;
        } else {
            error = "unsupported transform " + name + "(); flatten the layer in Figma so its edges follow the pixel grid";
            return false;
        }
        total = total.after(m);
    }
    if (!total.axis_aligned()) { error = "Use axis-aligned transforms."; return false; }
    out = total;
    return true;
}

/// Colour of a fill value: false for "none"; an error for gradients and unknown values.
inline bool parse_paint(const std::string& raw, bool& none, std::uint32_t& rgb, std::string& error) {
    std::string v = lower(raw);
    v.erase(0, v.find_first_not_of(" \t"));
    v.erase(v.find_last_not_of(" \t") + 1);
    none = false;
    if (v == "none" || v == "transparent") { none = true; return true; }
    if (v == "black") { rgb = 0; return true; }
    if (v == "white") { rgb = 0xFFFFFF; return true; }
    if (v.size() == 7 && v[0] == '#' && v.find_first_not_of("0123456789abcdef", 1) == std::string::npos) {
        rgb = static_cast<std::uint32_t>(std::stoul(v.substr(1), nullptr, 16)); return true;
    }
    if (v.size() == 4 && v[0] == '#' && v.find_first_not_of("0123456789abcdef", 1) == std::string::npos) {
        rgb = 0;
        for (int i = 1; i < 4; ++i) { const auto n = static_cast<std::uint32_t>(std::stoul(v.substr(static_cast<std::size_t>(i), 1), nullptr, 16)); rgb = (rgb << 8) | (n * 17); }
        return true;
    }
    if (v.rfind("rgb(", 0) == 0 && v.back() == ')') {
        const char* p = v.c_str() + 4;
        rgb = 0;
        for (int i = 0; i < 3; ++i) {
            double n;
            if (!read_number(p, n)) { error = "cannot read colour " + raw; return false; }
            if (*p == '%') { n = n * 255.0 / 100.0; ++p; }
            if (n < 0 || n > 255) { error = "Invalid RGB channel"; return false; }
            rgb = (rgb << 8) | static_cast<std::uint32_t>(std::lround(n));
        }
        if (std::string(p) != ")") { error="Malformed rgb()"; return false; }
        return true;
    }
    if (v.rfind("url(", 0) == 0) { error = "a layer uses a gradient or pattern fill; use flat palette colours"; return false; }
    error = "unsupported colour \"" + raw + "\"; use #RRGGBB palette colours";
    return false;
}

/// Material named by a Figma layer: material-<symbol> or an Eyes layer (brief 8.2).
inline char layer_symbol(const std::string& id) {
    if (id.rfind("material-", 0) == 0 && id.size() >= 10) {
        const char s = id[9];
        const bool ends = id.size() == 10 || !std::isalnum(static_cast<unsigned char>(id[10]));
        if (ends && symbols.find(s) != std::string_view::npos) return s;
    }
    const std::string l = lower(id);
    if (l == "e" || l == "eye" || l=="eyes" || l.rfind("eyes_",0)==0 || l.rfind("eyes-",0)==0 ||
        (l.size() > 2 && l[0] == 'e' && (l[1] == ' ' || l[1] == '_') && l.find("eye") != std::string::npos))
        return 'E';
    return 0;
}

using Polygon = std::vector<std::pair<long, long>>;

/// Snap a transformed coordinate to the pixel grid. Figma writes values such
/// as 7.99999, so a small tolerance is accepted; half pixels are not.
inline bool grid(double v, long& out) {
    const double r = std::round(v);
    if (!std::isfinite(v) || std::abs(v) > 100000 || std::abs(v - r) > 0.0001) return false;
    out = static_cast<long>(r);
    return true;
}

inline bool parse_path(const std::string& d, std::vector<std::vector<std::pair<double, double>>>& paths, std::string& error) {
    const char* p = d.c_str();
    double x = 0, y = 0, sx = 0, sy = 0;
    char command = 0;
    std::vector<std::pair<double, double>> current;
    auto flush = [&]() { if (current.size() > 1) paths.push_back(current); current.clear(); };
    for (;;) {
        while (*p == ' ' || *p == ',' || *p == '\t' || *p == '\n' || *p == '\r') ++p;
        if (!*p) break;
        if (std::isalpha(static_cast<unsigned char>(*p))) {
            command = *p++;
            if (std::string("CcSsQqTtAa").find(command) != std::string::npos) {
                error = "a layer has curved edges; use whole-pixel rectangles (or outline and flatten it in Figma)";
                return false;
            }
            if (command == 'Z' || command == 'z') {
                flush(); x = sx; y = sy; continue;
            }
            if (std::string("MmLlHhVv").find(command) == std::string::npos) {
                error = std::string("unsupported path command ") + command; return false;
            }
        }
        double a = 0, b = 0;
        switch (command) {
            case 'M': case 'm':
                if (!read_number(p, a) || !read_number(p, b)) { error = "cannot read path data"; return false; }
                flush();
                if (command == 'm') { a += x; b += y; }
                x = sx = a; y = sy = b;
                current.push_back({x, y});
                command = command == 'M' ? 'L' : 'l';
                break;
            case 'L': case 'l':
                if (!read_number(p, a) || !read_number(p, b)) { error = "cannot read path data"; return false; }
                if (command == 'l') { a += x; b += y; }
                x = a; y = b; current.push_back({x, y});
                break;
            case 'H': case 'h':
                if (!read_number(p, a)) { error = "cannot read path data"; return false; }
                x = command == 'h' ? x + a : a; current.push_back({x, y});
                break;
            case 'V': case 'v':
                if (!read_number(p, b)) { error = "cannot read path data"; return false; }
                y = command == 'v' ? y + b : b; current.push_back({x, y});
                break;
            default:
                error = "cannot read path data"; return false;
        }
    }
    flush();
    return true;
}

} // namespace monster_art::svg
