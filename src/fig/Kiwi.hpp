#pragma once

#include "art/Import.hpp"
#include <map>
#include <string>

namespace monster_art::kiwi {

// Retain just the subset of the schema used to recover editable frame artwork.
struct Value {
    double number = 0;
    std::string text;
    std::map<std::string, Value, std::less<>> fields;
    std::vector<Value> items;

    const Value& get(std::string_view key) const {
        static const Value missing{};
        auto i = fields.find(key);
        return i == fields.end() ? missing : i->second;
    }
    double num(std::string_view key, double fallback = 0) const {
        auto i = fields.find(key);
        return i == fields.end() ? fallback : i->second.number;
    }
};
Value read_message(const Bytes& canvas);

} // namespace monster_art::kiwi
