#include "art/Import.hpp"
#include <archive.h>
#include <archive_entry.h>
#include <stdexcept>

namespace monster_art {

// Read just the canvas in memory. ZIP entries are never extracted to disk.
Bytes read_canvas(const std::filesystem::path& file) {
    constexpr std::size_t limit = 32 * 1024 * 1024;
    if (std::filesystem::file_size(file) > limit)
        throw std::runtime_error("Use a dedicated monster file smaller than 32 MiB.");
    std::unique_ptr<archive, decltype(&archive_read_free)> owner(archive_read_new(), archive_read_free);
    auto* zip = owner.get();
    if (!zip || archive_read_support_format_zip(zip) != ARCHIVE_OK ||
        archive_read_open_filename(zip, file.string().c_str(), 16384) != ARCHIVE_OK)
        throw std::runtime_error("Could not open a .fig ZIP archive.");
    Bytes canvas;
    archive_entry* entry = nullptr;
    int count = 0;
    for (;;) {
        int status = archive_read_next_header(zip, &entry);
        if (status == ARCHIVE_EOF) break;
        if (status != ARCHIVE_OK || !entry || ++count > 2048)
            throw std::runtime_error("Invalid or oversized .fig archive directory.");
        const auto* path = archive_entry_pathname(entry);
        if (!path || std::string_view(path) != "canvas.fig") continue;
        if (!canvas.empty() || archive_entry_filetype(entry) != AE_IFREG)
            throw std::runtime_error("Expected a single regular canvas.fig.");
        std::array<std::uint8_t, 16384> block{};
        for (;;) {
            auto n = archive_read_data(zip, block.data(), block.size());
            if (!n) break;
            if (n < 0 || static_cast<std::size_t>(n) > limit - canvas.size())
                throw std::runtime_error("Damaged or oversized canvas.fig.");
            canvas.insert(canvas.end(), block.begin(), block.begin() + n);
        }
        if (canvas.empty()) throw std::runtime_error("Empty canvas.fig.");
    }
    if (canvas.empty()) throw std::runtime_error("The .fig ZIP has no canvas.fig.");
    return canvas;
}

} // namespace monster_art
