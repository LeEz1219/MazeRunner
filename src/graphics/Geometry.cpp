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

/// Build raised gray masonry once. Exposed vertical faces and beveled caps have
/// directional shading; hidden interior faces are omitted. Large maps omit small
/// cap bevels to bound mesh memory while retaining real three-dimensional walls.
std::vector<Vertex> build_wall_mesh(const Maze& maze) {
    std::vector<Vertex> vertices;
    const bool detailed = maze.terrain.grid.size() <= 15000;
    // Count exposed faces first so the reservation matches the mesh instead of
    // over-allocating by a third on maximum-size maps.
    std::size_t quads = 0;
    for (int u = 0; u < static_cast<int>(maze.terrain.grid.size()); ++u) {
        if (maze.terrain.grid[u] != WALL) continue;
        Point p = maze.terrain.point(u);
        quads += detailed ? 5 : 1;
        for (Point q : {Point{p.r-1,p.c}, Point{p.r+1,p.c}, Point{p.r,p.c-1}, Point{p.r,p.c+1}}) {
            int v = maze.terrain.id(q);
            quads += v < 0 || maze.terrain.walkable(v);
        }
    }
    vertices.reserve(quads * 6);
    for (int u = 0; u < static_cast<int>(maze.terrain.grid.size()); ++u) {
        if (maze.terrain.grid[u] != WALL) continue;
        Point p = maze.terrain.point(u);
        float x = static_cast<float>(p.c), y = static_cast<float>(p.r);
        // Coordinate hashing changes only stone coloration, never gameplay RNG.
        std::uint32_t grain = std::uint32_t(u) * 2654435761u;
        float value = 0.36f + float((grain >> 24) & 15u) * 0.004f;
        RGB stone{value, value, value};
        float bevel = detailed ? 0.035f : 0.0f;
        float shoulder = WALL_HEIGHT - (detailed ? 0.045f : 0.0f);
        append_floor_rect(vertices, x+bevel, y+bevel, x+1-bevel, y+1-bevel, WALL_HEIGHT, shade(stone,1.18f));
        if (detailed) {
            append_quad(vertices,{x,y,shoulder},{x+1,y,shoulder},{x+1-bevel,y+bevel,WALL_HEIGHT},{x+bevel,y+bevel,WALL_HEIGHT},shade(stone,1.42f));
            append_quad(vertices,{x+1,y,shoulder},{x+1,y+1,shoulder},{x+1-bevel,y+1-bevel,WALL_HEIGHT},{x+1-bevel,y+bevel,WALL_HEIGHT},shade(stone,0.85f));
            append_quad(vertices,{x+1,y+1,shoulder},{x,y+1,shoulder},{x+bevel,y+1-bevel,WALL_HEIGHT},{x+1-bevel,y+1-bevel,WALL_HEIGHT},shade(stone,0.78f));
            append_quad(vertices,{x,y+1,shoulder},{x,y,shoulder},{x+bevel,y+bevel,WALL_HEIGHT},{x+bevel,y+1-bevel,WALL_HEIGHT},shade(stone,1.25f));
        }
        const auto exposed = [&](Point q) { int v=maze.terrain.id(q); return v<0 || maze.terrain.walkable(v); };
        if (exposed({p.r-1,p.c})) append_quad(vertices,{x,y,0},{x+1,y,0},{x+1,y,shoulder},{x,y,shoulder},shade(stone,0.85f));
        if (exposed({p.r+1,p.c})) append_quad(vertices,{x+1,y+1,0},{x,y+1,0},{x,y+1,shoulder},{x+1,y+1,shoulder},shade(stone,0.57f));
        if (exposed({p.r,p.c-1})) append_quad(vertices,{x,y+1,0},{x,y,0},{x,y,shoulder},{x,y+1,shoulder},shade(stone,0.76f));
        if (exposed({p.r,p.c+1})) append_quad(vertices,{x+1,y,0},{x+1,y+1,0},{x+1,y+1,shoulder},{x+1,y,shoulder},shade(stone,0.52f));
    }
    return vertices;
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
/// emit no geometry, so depth testing preserves proper gaps and wall occlusion.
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

/// Convert a wrapped hue to a fully saturated RGB color for the complete route.
RGB hue_color(float hue) {
    hue-=std::floor(hue);
    float sector=hue*6.0f, f=sector-std::floor(sector);
    switch (static_cast<int>(sector)) {
        case 0:return {1,f,0}; case 1:return {1-f,1,0}; case 2:return {0,1,f};
        case 3:return {0,1-f,1}; case 4:return {f,0,1}; default:return {1,0,1-f};
    }
}

/// Render every segment of the current-to-exit route as a narrow luminous trail.
/// An amber trail retains the existing warning that all snapshot routes are blocked.
void append_route(std::vector<Vertex>& vertices, const Maze& maze) {
    if (!maze.auto_solve) return;
    RGB color=maze.overlay_avoids_monsters ? hue_color(float(maze.now%100000)/1000.0f*0.3f) : RGB{1,0.65f,0};
    for (std::size_t i=1;i<maze.solution_overlay.size();++i) {
        Point a=maze.solution_overlay[i-1], b=maze.solution_overlay[i];
        for (int layer=0;layer<2;++layer) {
            float half=layer ? 0.055f : 0.135f;
            append_floor_rect(vertices,std::min(a.c,b.c)+0.5f-half,std::min(a.r,b.r)+0.5f-half,
                              std::max(a.c,b.c)+0.5f+half,std::max(a.r,b.r)+0.5f+half,
                              layer ? 0.014f : 0.008f,layer ? color : shade(color,0.22f));
        }
    }
}
