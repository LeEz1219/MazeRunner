#pragma once

#include "art/Import.hpp"
#include <iosfwd>

// Only a fully constructed catalog can reach a renderer. Preview can commit
// valid slots independently. Release validation is an all-or-nothing operation.
struct ArtReport {
    MonsterArt art;
    std::array<bool, monster_art::count> accepted{};
    monster_art::Notes notes, errors;
    int loaded() const;
    bool ok() const { return errors.empty() && loaded() > 0; }
    void print(std::ostream& out, bool rows = false) const;
};
struct ArtLoader {
    static ArtReport read(const std::filesystem::path& source, bool strict);
    static std::filesystem::path discover(const char* executable);
};
