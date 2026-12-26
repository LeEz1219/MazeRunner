#include "graphics/Geometry.hpp"
#include "simulation/Maze.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

/// Scale an opaque material color without introducing texture dependencies.
RGB shade(RGB color, float amount) { return {color.r * amount, color.g * amount, color.b * amount}; }

/// Expand one planar quadrilateral into the shared triangle vertex format.
void append_quad(std::vector<Vertex>& vertices, Vec3 a, Vec3 b, Vec3 c, Vec3 d, RGB color) {
    for (Vec3 p : {a, b, c, a, c, d}) vertices.push_back({p.x, p.y, p.z, color.r, color.g, color.b});
}

/// Append a horizontal rectangle in grid space, for caps and ground markings.
void append_floor_rect(std::vector<Vertex>& vertices, float x0, float y0, float x1, float y1,
                       float height, RGB color) {
    append_quad(vertices, {x0,y0,height}, {x1,y0,height}, {x1,y1,height}, {x0,y1,height}, color);
}

/// Encode one RGBA texel per cell. The shader indexes the original 24x40 frames
/// directly, so even a 501x501 maze needs less than 1 MiB of per-map GPU storage.
std::vector<unsigned char> build_tile_map(const Maze& maze, bool themed_gate) {
    const auto& map=maze.terrain;
    const int count=static_cast<int>(map.grid.size());
    std::vector<unsigned char> cells(4*count,0);
    const auto object=[&](int u)->unsigned char& { return cells[4*u+2]; };
    // Bits in the art pack are clockwise, unlike the simulation's adjacency array.
    constexpr std::array<Point,4> edges{{{-1,0},{0,1},{1,0},{0,-1}}};
    const auto variation=[](int u) {
        std::uint32_t v=std::uint32_t(u+1)*0x9e3779b1u;
        v=(v^(v>>16))*0x85ebca6bu;
        return v^(v>>13);
    };
    for (int u=0;u<count;++u) {
        const Point p=map.point(u);
        const bool wall=map.grid[u]==WALL;
        int mask=0;
        for (int d=0;d<4;++d) {
            const int neighbor=map.id({p.r+edges[d].r,p.c+edges[d].c});
            const bool solid=neighbor>=0 && map.grid[neighbor]==WALL;
            if (wall!=solid) mask|=1<<d;
        }
        cells[4*u]=static_cast<unsigned char>(mask);
        cells[4*u+1]=static_cast<unsigned char>((wall?0:8)+(variation(u)&7));
    }
    // Object zero is unoccupied. The other indices are one plus the column
    // in the last atlas row. Reserve space for the doorway and for each light.
    if (themed_gate) object(map.exit_cell)=7;
    const auto vacant=[&](int u, int radius) {
        const Point p=map.point(u);
        for (int r=p.r-radius;r<=p.r+radius;++r)
            for (int c=p.c-radius;c<=p.c+radius;++c) {
                const int v=map.id({r,c});
                if (v>=0 && (object(v) || v==map.exit_cell || v==map.entrance)) return false;
            }
        return true;
    };
    for (int u=0;u<count;++u) {
        const auto grain=variation(u);
        if (map.grid[u]==WALL && (cells[4*u]&4) && (grain>>8)%5==0 && vacant(u,3))
            object(u)=static_cast<unsigned char>(1+((grain>>4)&1));
    }
    for (int u=0;u<count;++u) {
        const auto grain=variation(u);
        if (map.grid[u]==WALL && !object(u) && (grain>>16)%8==0 && vacant(u,1))
            object(u)=static_cast<unsigned char>(3+((grain>>5)&3));
        // Keep the sheet's ornamental masonry sparse. A lamp or plant gets
        // a plain stone behind it instead of a second overlapping ornament.
        auto& row=cells[4*u+1];
        if (row>=6 && row<8 && (object(u) || (grain>>24)%3))
            row=static_cast<unsigned char>((grain>>12)%6);
    }
    // Bake a 5x5 relative light-source offset once, not a search per fragment.
    // A 36-pixel glow reaches two rows down. Bit 5 selects the green gate glow.
    for (int u=0;u<count;++u) {
        if (object(u)!=1 && object(u)!=2 && object(u)!=7) continue;
        const Point p=map.point(u);
        for (int dr=-1;dr<=2;++dr) for (int dc=-1;dc<=1;++dc) {
            const int v=map.id({p.r+dr,p.c+dc});
            if (v>=0) cells[4*v+3]=static_cast<unsigned char>(1+(2-dr)*5+(2-dc)+(object(u)==7?32:0));
        }
    }
    return cells;
}

/// Resolve a pixel's material. Hunting changes monster eyes from gold to red;
/// creature appearance does not assign new AI roles or alter their abilities.
RGB sprite_color(char pixel, bool hunting, bool searching) {
    switch (pixel) {
        case 'K': return {0.045f,0.05f,0.065f};
        case 'S': return {0.29f,0.35f,0.43f};
        case 'L': return {0.86f,0.92f,0.97f};
        case 'W': return {0.94f,0.87f,0.67f};
        case 'Y': return {1.0f,0.83f,0.43f};
        case 'A': return {0.82f,0.58f,0.19f};
        case 'B': return {0.19f,0.40f,0.87f};
        case 'R': return {0.96f,0.19f,0.21f};
        case 'r': return {0.55f,0.06f,0.12f};
        case 'T': return {0.45f,0.23f,0.12f};
        case 'G': return {0.40f,0.78f,0.27f};
        case 'g': return {0.17f,0.39f,0.13f};
        case 'P': return {0.71f,0.29f,0.77f};
        case 'p': return {0.36f,0.11f,0.43f};
        case 'C': return {0.32f,0.73f,0.84f};
        case 'D': return {0.14f,0.34f,0.51f};
        case 'E': return hunting ? RGB{1.0f,0.12f,0.08f} : searching ? RGB{1.0f,0.52f,0.10f} : RGB{1.0f,0.83f,0.23f};
        default: return {1,0,1};
    }
}

/// Place a crisp, camera-facing sprite within its grid cell. Transparent pixels
/// emit no geometry, so depth testing preserves proper gaps between overlapping sprites.
void append_sprite(std::vector<Vertex>& vertices, Point cell, const PixelSprite& sprite,
                   bool mirror, bool hunting, float lift, bool searching) {
    constexpr float pixel_size = 0.044f;
    const float left = cell.c + 0.5f - 10 * pixel_size;
    const float foot = cell.r + 0.82f;
    for (int r=0;r<20;++r) for (int c=0;c<20;++c) {
        char pixel = sprite[r][mirror ? 19-c : c];
        if (pixel == '.') continue;
        float x = left + c*pixel_size, bottom = (19-r)*pixel_size;
        const auto at = [&](float px, float up) {
            return Vec3{px,foot-VIEW_COS*up,0.035f+lift+VIEW_SIN*up};
        };
        append_quad(vertices,at(x,bottom),at(x+pixel_size,bottom),
                    at(x+pixel_size,bottom+pixel_size),at(x,bottom+pixel_size),sprite_color(pixel,hunting,searching));
    }
}

/// Draw a small octagonal ground ring so the knight stays identifiable when tiny.
void append_actor_ring(std::vector<Vertex>& vertices, Point cell, RGB color) {
    constexpr float pi = 3.14159265359f;
    for (int i=0;i<8;++i) {
        float a=i*pi/4, b=(i+1)*pi/4;
        const auto at=[&](float angle,float radius) {
            return Vec3{cell.c+0.5f+radius*std::cos(angle),cell.r+0.55f+radius*std::sin(angle),0.022f};
        };
        append_quad(vertices,at(a,0.30f),at(b,0.30f),at(b,0.265f),at(a,0.265f),color);
    }
}

/// Keep cells proportionate on any framebuffer. A 25-degree orthographic tilt
/// exposes wall height without rotating WASD directions or hiding maze junctions.
/// Zoom follows the knight and clamps at map edges; zoom=1 shows the entire maze.
std::array<float,16> scene_projection(const Maze& maze, int width, int height, float zoom) {
    if (width<=0 || height<=0) throw std::invalid_argument("Framebuffer dimensions must be positive.");
    zoom=std::clamp(zoom,1.0f,64.0f);
    float x_extent=float(maze.terrain.cols), y_min=-maze.terrain.rows*VIEW_COS, y_max=WALL_HEIGHT*VIEW_SIN;
    float fit=std::min(width/(x_extent+1.4f),height/(y_max-y_min+1.4f))*zoom;
    float sx=2*fit/width, sy=2*fit/height;
    float center_x=x_extent/2, center_y=(y_min+y_max)/2;
    if (zoom>1.0f) {
        Point p=maze.terrain.point(maze.player);
        float half_x=width/(2*fit), half_y=height/(2*fit);
        if (2*half_x<x_extent) center_x=std::clamp(p.c+0.5f,half_x,x_extent-half_x);
        if (2*half_y<y_max-y_min) center_y=std::clamp(-(p.r+0.5f)*VIEW_COS,y_min+half_y,y_max-half_y);
    }
    float depth=1.8f/(maze.terrain.rows*VIEW_SIN+2.0f);
    return {{sx,0,0,0, 0,-VIEW_COS*sy,-VIEW_SIN*depth,0,
             0,VIEW_SIN*sy,-VIEW_COS*depth,0,
             -center_x*sx,-center_y*sy,maze.terrain.rows*0.5f*VIEW_SIN*depth,1}};
}

/// Draw a luminous themed route, retaining amber for a blocked route. The
/// final segment stops at the gate threshold so the doorway stays legible.
void append_route(std::vector<Vertex>& vertices, const Maze& maze, RGB color, float pitch) {
    if (!maze.auto_solve) return;
    if (!maze.overlay_avoids_monsters) color={1,0.65f,0};
    const float core=std::clamp(0.6f/pitch,0.07f,0.20f);
    for (std::size_t i=1;i<maze.solution_overlay.size();++i) {
        Point a=maze.solution_overlay[i-1], b=maze.solution_overlay[i];
        const float length=maze.terrain.id(b)==maze.terrain.exit_cell ? 0.5f : 1.0f;
        const float x=a.c+0.5f, y=a.r+0.5f;
        const float end_x=x+length*(b.c-a.c),end_y=y+length*(b.r-a.r);
        for (int layer=0;layer<2;++layer) {
            const float half=layer ? core : core+0.07f;
            append_floor_rect(vertices,std::min(x,end_x)-half,std::min(y,end_y)-half,
                              std::max(x,end_x)+half,std::max(y,end_y)+half,
                              layer ? 0.014f : 0.008f,layer ? color : shade(color,0.28f));
        }
    }
}
