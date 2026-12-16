#include "fig/Kiwi.hpp"

#include <zlib.h>
#include <zstd.h>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <string_view>

namespace monster_art::kiwi {
namespace {

[[noreturn]] void fail(const char* why) { throw std::runtime_error(why); }

// Kiwi uses little-endian chunk sizes, variable-length integers and rotated
// float bits. All cursor movement goes through take(), including skipped data.
class Reader {
    const Bytes& data;
    std::size_t offset = 0;
public:
    explicit Reader(const Bytes& bytes) : data(bytes) {}
    bool done() const { return offset == data.size(); }
    const std::uint8_t* take(std::size_t n) {
        if (n > data.size() - offset) fail("Truncated Figma data.");
        auto p = data.data() + offset;
        offset += n;
        return p;
    }
    unsigned byte() { return *take(1); }
    std::uint32_t le32() {
        auto p = take(4);
        return p[0] | (p[1] << 8) | (p[2] << 16) | (std::uint32_t(p[3]) << 24);
    }
    std::uint32_t uint32() {
        std::uint32_t value = 0;
        for (int shift = 0; shift <= 28; shift += 7) {
            auto b = byte();
            if (shift == 28 && b > 15) fail("Oversized Figma integer.");
            value |= (b & 127u) << shift;
            if (b < 128) return value;
        }
        fail("Bad varint.");
    }
    int integer() {
        auto n = uint32();
        int magnitude = static_cast<int>(n >> 1);
        return n & 1 ? -1 - magnitude : magnitude;
    }
    double real() {
        if (*take(1) == 0) return 0;
        --offset;
        auto word = le32();
        word = (word << 23) | (word >> 9);
        float result;
        static_assert(sizeof(result) == sizeof(word));
        std::memcpy(&result, &word, sizeof(result));
        return result;
    }
    std::string_view string() {
        if (done()) fail("Missing string in Figma data.");
        auto start = data.data() + offset;
        auto end = static_cast<const std::uint8_t*>(std::memchr(start, 0, data.size() - offset));
        if (!end) fail("Unterminated Figma string.");
        offset += end - start + 1;
        return {reinterpret_cast<const char*>(start), static_cast<std::size_t>(end - start)};
    }
    Bytes chunk(std::size_t limit) {
        const auto length = le32();
        const auto input = take(length);
        if (length < 4) fail("Empty Figma chunk.");
        Bytes result(limit);
        if (std::memcmp(input, "\x28\xb5\x2f\xfd", 4) == 0) {
            auto size = ZSTD_decompress(result.data(), result.size(), input, length);
            if (ZSTD_isError(size)) fail("Damaged or oversized Zstandard chunk.");
            result.resize(size);
        } else {
            z_stream s{};
            s.next_in = const_cast<Bytef*>(input);
            s.avail_in = length;
            s.next_out = result.data();
            s.avail_out = static_cast<uInt>(limit);
            if (inflateInit2(&s, -MAX_WBITS) != Z_OK) fail("Cannot initialize DEFLATE.");
            int status = inflate(&s, Z_FINISH);
            inflateEnd(&s);
            if (status != Z_STREAM_END || s.total_in != length)
                fail("Damaged or oversized DEFLATE chunk.");
            result.resize(s.total_out);
        }
        return result;
    }
};

// The schema in each local copy supplies its own type indices and field tags.
// A field added by the editor can be skipped without assuming fixed byte offsets.
struct Field {
    std::string name;
    int type;
    bool array;
    bool keep;
};
enum Kind { enumeration, structure, message };
struct Definition {
    unsigned kind;
    std::vector<Field> fields;
    std::map<std::uint32_t, std::size_t> positions;
    const Field& at(std::uint32_t tag) const {
        auto it = positions.find(tag);
        if (it == positions.end()) fail("Unknown field in a Figma message.");
        return fields[it->second];
    }
};

bool useful(std::string_view name) {
    static constexpr std::string_view wanted[] = {
        "nodeChanges", "guid", "sessionID", "localID", "phase", "parentIndex", "type",
        "name", "size", "x", "y", "transform", "m00", "m01", "m02", "m10", "m11", "m12",
        "visible", "opacity", "color", "r", "g", "b", "a", "fillPaints", "strokePaints",
        "effects", "cornerRadius", "mask", "blendMode", "rectangleTopLeftCornerRadius",
        "rectangleTopRightCornerRadius", "rectangleBottomLeftCornerRadius",
        "rectangleBottomRightCornerRadius", "documentColorProfile"
    };
    for (auto key : wanted) if (key == name) return true;
    return false;
}

class Decoder {
    std::vector<Definition> types;
    int root = -1;
    std::size_t operations = 4000000, entries = 360000, text_bytes = 4 * 1024 * 1024;
    void charge(std::size_t n) {
        if (n > entries) fail("Figma document has too many layers. Use a masters-only file.");
        entries -= n;
    }
    void set_text(Value* out, std::string_view value) {
        if (!out) return;
        if (value.size() > text_bytes) fail("Figma document contains too much text.");
        text_bytes -= value.size();
        out->text = value;
    }
    void field(Reader& input, const Field& f, Value* parent, int depth) {
        Value* result = nullptr;
        if (parent && f.keep) {
            charge(1);
            auto added = parent->fields.try_emplace(f.name);
            if (!added.second) fail("Repeated Figma field.");
            result = &added.first->second;
        }
        if (!f.array) return read(input, f.type, result, depth + 1);
        auto count = input.uint32();
        if (f.type == -2) { input.take(count); return; } // byte arrays, e.g. embedded data
        if (count > 250000) fail("Figma array is too large.");
        if (result) { charge(count); result->items.resize(count); }
        for (std::uint32_t i = 0; i < count; ++i)
            read(input, f.type, result ? &result->items[i] : nullptr, depth + 1);
    }
    void read(Reader& input, int type, Value* out, int depth) {
        if (depth > 48 || !operations--) fail("Figma message exceeds the complexity limit.");
        if (type < 0) {
            double number = 0;
            switch (type) {
                case -1: case -2: number = input.byte(); break;
                case -3: number = input.integer(); break;
                case -4: number = input.uint32(); break;
                case -5: number = input.real(); break;
                case -6: return set_text(out, input.string());
                case -7: case -8:
                    // 64-bit revision counters use at most nine bytes.
                    for (int i = 0; i < 9; ++i) if (input.byte() < 128) break;
                    return;
                default: fail("Unsupported primitive in Figma schema.");
            }
            if (out) {
                if (!std::isfinite(number)) fail("Non-finite Figma value.");
                out->number = number;
            }
            return;
        }
        const auto& def = types.at(type);
        if (def.kind == enumeration) {
            const auto tag = input.uint32();
            if (out) set_text(out, def.at(tag).name);
        } else if (def.kind == structure) {
            for (const auto& f : def.fields) field(input, f, out, depth);
        } else {
            while (auto tag = input.uint32()) field(input, def.at(tag), out, depth);
        }
    }
public:
    explicit Decoder(const Bytes& schema) {
        Reader input(schema);
        const auto count = input.uint32();
        if (count > 4096) fail("Oversized Figma schema.");
        types.resize(count);
        std::size_t remaining = 65536;
        for (std::uint32_t i = 0; i < count; ++i) {
            if (input.string() == "Message") root = static_cast<int>(i);
            auto& def = types[i];
            def.kind = input.byte();
            auto fields = input.uint32();
            if (def.kind > message || fields > remaining) fail("Bad Figma schema.");
            remaining -= fields;
            for (std::uint32_t j = 0; j < fields; ++j) {
                auto name = input.string();
                int type = input.integer();
                bool array = input.byte() & 1;
                auto tag = input.uint32();
                if (name.size() > 512 || (def.kind != enumeration &&
                    (type < -8 || type >= static_cast<int>(count))))
                    fail("Invalid type in Figma schema.");
                if (!def.positions.emplace(tag, j).second) fail("Duplicate Figma schema tag.");
                def.fields.push_back({std::string(name), type, array, useful(name)});
            }
        }
        if (root < 0 || types[root].kind != message || !input.done())
            fail("Missing or incompatible Figma schema.");
    }
    Value decode(const Bytes& encoded) {
        Reader input(encoded);
        Value result;
        read(input, root, &result, 0);
        if (!input.done() || result.get("type").text != "NODE_CHANGES")
            fail("Expected a Figma local design snapshot.");
        return result;
    }
};
} // namespace

Value read_message(const Bytes& canvas) {
    Reader file(canvas);
    if (std::memcmp(file.take(8), "fig-kiwi", 8) != 0) fail("Expected a fig-kiwi canvas.");
    file.le32(); // Version. The embedded schema determines the encoding.
    Decoder decoder(file.chunk(2 * 1024 * 1024));
    return decoder.decode(file.chunk(32 * 1024 * 1024));
}

} // namespace monster_art::kiwi
