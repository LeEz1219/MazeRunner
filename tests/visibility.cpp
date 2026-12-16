// Exercise the actual framebuffer, including the screen-space state cues.
#include "render_helpers.hpp"
#include <cstdint>
#include <numeric>

int main(int argc,char** argv) {
    const int trials=argc>1 ? std::stoi(argv[1]) : 100;
    require(trials>0 && trials<=1000,"Choose 1-1000 trials");
    bool passed=true;
    Offscreen egl(1920,1080);
    for (int n : {33,63,101}) {
        std::array<std::array<int,10>,2> misses{};
        std::array<int,2> totals{};
        std::uint64_t placement = 0;
        for (int seed = 1; seed <= trials; ++seed) {
            Maze maze(n,n,seed,nullptr,Difficulty::Medium);
            maze.generate(10);
            maze.now = 250;
            require(maze.monsters.size() == 10,"Need ten monsters");
            for (auto& actor : maze.monsters) {
                actor.scan_until = 0;
                placement = placement*997 + actor.cell*11 + actor.id;
            }
            Renderer renderer(maze);
            for (int res = 0; res < 2; ++res) {
                int width = res ? 1920 : 1280, height = res ? 1080 : 960;
                UiTransform t(width,height);
                int h = int(t.y+702*t.scale)-int(t.y+94*t.scale);
                auto projection = scene_projection(maze,width,h,1);
                double fit = projection[0]*width/2;
                auto render = [&](MonsterState state) {
                    for (auto& actor : maze.monsters) actor.state = state;
                    renderer.draw(width,h,maze);
                    return capture(width,h,"");
                };
                auto search = render(MonsterState::Searching);
                auto hunt = render(MonsterState::Hunting);
                auto changed = [&](std::size_t j) {
                    return search.at(j)!=hunt.at(j) || search.at(j+1)!=hunt.at(j+1)
                        || search.at(j+2)!=hunt.at(j+2);
                };
                int matched = 0;
                for (auto& actor : maze.monsters) {
                    auto p = maze.terrain.point(actor.cell);
                    int i = actor.id;
                    float lift = monster_appearance(i).hovering
                        ? 0.014f*(1.0f+std::sin(float(maze.now%100000)/300.0f+float(i))) : 0.0f;
                    // Use the game camera transform and the 0.88-cell sprite extent.
                    double cx = (p.c+0.5-n/2.)*fit+width/2.;
                    double cy = h/2.+((n/2.-p.r-.82)*VIEW_COS+(.035+lift-WALL_HEIGHT*.5)*VIEW_SIN+.44)*fit;
                    int count = 0;
                    for (int x = std::ceil(cx-.441*fit-.5); x+.5<=cx+.441*fit; ++x)
                        for (int y = std::ceil(cy-.441*fit-.5); y+.5<=cy+.441*fit; ++y)
                            count += changed((y*width+x)*3);
                    misses[res].at(i) += count==0;
                    matched += count;
                }
                int total = 0;
                for (std::size_t j=0; j<search.size(); j+=3) total += changed(j);
                require(total==matched,"Changed pixel count does not match the sprite regions");
                totals[res] += total;
            }
        }
        for (int r=0; r<=1; ++r) {
            std::cout << (r?"1920x1080":"1280x960") << " " << n << " hash=" << placement << " "
                << std::accumulate(misses[r].begin(),misses[r].end(),0) << "/" << trials*10 << " same  ";
            for (auto i : misses[r]) { std::cout << i << " "; if(i) passed=false; }
            std::cout << "  total pixels changed " << totals[r] << std::endl;
        }
    }
    return passed?0:1;
}
