#include "art/Import.hpp"
#include <png.h>
#include <algorithm>
#include <stdexcept>

namespace monster_art {
namespace {
struct Image {
    png_image data{};
    Image() { data.version=PNG_IMAGE_VERSION; }
    ~Image() { png_image_free(&data); }
};
}
Drawing read_png(const Bytes& bytes, Policy& policy) {
    Image png;
    auto& img=png.data;
    if (!png_image_begin_read_from_memory(&img,bytes.data(),bytes.size()))
        throw std::runtime_error(img.message);
    if (img.width!=img.height || img.width%side || img.width<side || img.width>side*8)
        throw std::runtime_error("Export the 20x20 frame at 1x.");
    const int scale=int(img.width)/side;
    if (scale!=1) policy.warn("Converting a "+std::to_string(scale)+"x grid to 1x. Export 20x20 for release.");
    img.format=PNG_FORMAT_RGBA;
    Bytes data(PNG_IMAGE_SIZE(img));
    if (!png_image_finish_read(&img,nullptr,data.data(),0,nullptr))
        throw std::runtime_error(img.message);
    Drawing grid{};
    for (int y=0;y<side;++y) for (int x=0;x<side;++x) {
        const auto* p=&data[4*(y*scale*int(img.width)+x*scale)];
        const auto where="("+std::to_string(x)+","+std::to_string(y)+")";
        for (int j=0;j<scale;++j) for(int i=0;i<scale;++i) {
            const auto* q=p+4*(j*img.width+i);
            if (q[3]!=p[3] || (p[3] && !std::equal(p,p+3,q)))
                throw std::runtime_error(where+" has a mixed block. Align the art to whole pixels.");
        }
        if (p[3]!=0 && p[3]!=255) throw std::runtime_error(where+" is partially transparent.");
        grid[y][x]=p[3] ? policy.material((p[0]<<16)|(p[1]<<8)|p[2],where) : '.';
    }
    return grid;
}
}
