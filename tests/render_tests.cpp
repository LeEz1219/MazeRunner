#include "render_helpers.hpp"
#include "art/ArtLoader.hpp"
#include "ai/Perception.hpp"
// The scan diamond sits inside the selected corridor arm for one move interval.
void test_scan_marker() {
    Maze maze(33, 33, 42, nullptr, Difficulty::High);
    maze.generate(1);
    for (int c = 4; c <= 6; ++c) maze.terrain.grid[maze.terrain.id({5,c})] = PATH;
    maze.rebuild_graph();
    auto& monster = maze.monsters.front();
    monster.cell = maze.terrain.id({5,5});
    monster.state = MonsterState::Searching;
    monster.scan_until = maze.now + 1;
    Renderer renderer(maze);
    auto marker_x = [&]() {
        renderer.draw(1200,900,maze);
        auto pixels = capture(1200,900,"");
        int count = 0, sum = 0;
        for (std::size_t i = 0; i < pixels.size(); i += 3) {
            if (pixels[i] == 255 && std::abs(int(pixels[i+1])-173) <= 1 &&
                std::abs(int(pixels[i+2])-48) <= 1) {
                sum += int((i / 3) % 1200);
                ++count;
            }
        }
        return count ? sum / count : -1;
    };
    monster.gaze = 2;
    int left = marker_x();
    monster.gaze = 3;
    require(left >= 0 && marker_x() > left, "scan marker follows the selected corridor arm");
    maze.now = monster.scan_until;
    require(marker_x() == -1, "scan marker disappears at the end of the pause");
    // The notice beat before a charge is a tell in every state, not only while searching.
    monster.scan_until = maze.now + 1;
    monster.state = MonsterState::Hunting;
    require(marker_x() == -1, "a hunter without a sighting has no marker");
    monster.glimpses = 1;
    require(marker_x() >= 0, "a hunter that notices the player shows the marker");
}
// A notice must change visible pixels at fit zoom in all four directions.
void test_notice_at_fit_zoom() {
    for (int size : {33, 101}) {
        Maze maze(size, size, 42, nullptr, Difficulty::High);
        maze.generate(1);
        const Point origin{5,5};
        for (Point d : MazeGraph::directions)
            for (int i = 0; i <= 4; ++i)
                maze.terrain.grid[maze.terrain.id({origin.r + i*d.r, origin.c + i*d.c})] = PATH;
        maze.rebuild_graph();
        auto& hunter = maze.monsters.front();
        hunter.cell = maze.terrain.id(origin);
        hunter.state = MonsterState::Hunting;
        Renderer renderer(maze);
        for (Point d : MazeGraph::directions) {
            maze.player = maze.terrain.id({origin.r + 4*d.r, origin.c + 4*d.c});
            Perception sight{maze.terrain, maze.settings, maze.player};
            require(sight.sight_check(hunter, maze.now) == Perception::Sight::Noticing,
                    "fixture must trigger a real notice");
            renderer.draw(1280, 768, maze);
            const auto visible = capture(1280, 768, "");
            hunter.glimpses = 0;
            renderer.draw(1280, 768, maze);
            require(visible != capture(1280, 768, ""), "hunter notice is invisible at fit zoom");
        }
    }
}
// Check actual framebuffer texels, including their orientation and atlas variant.
// The seed and geometry stay fixed while the six materials change.
void test_theme_tiles() {
    constexpr int width=1200,height=900;
    Maze maze(33,33,42,nullptr);
    maze.generate(0);
    const auto cells=build_tile_map(maze);
    const auto vp=scene_projection(maze,width,height);
    for(int i=0;i<int(Theme::Count);++i) {
        const auto theme=static_cast<Theme>(i);
        const auto atlas=theme_tiles(theme);
        require(atlas.size()==384*680*4,"Unexpected atlas dimensions");
        Renderer renderer(maze,{},theme);
        renderer.draw(width,height,maze);
        const auto image=capture(width,height,"");
        int samples[2]{};
        for(int u=0;u<int(maze.terrain.grid.size());++u) {
            // Sample only unobstructed masonry or floor, away from halo and sprites.
            if(cells[4*u+2] || cells[4*u+3] || u==maze.player) continue;
            const auto p=maze.terrain.point(u);
            const int x=int((1+vp[0]*(p.c+0.37f)+vp[12])*width/2);
            const int y=int((1+vp[5]*(p.r+0.43f)+vp[13])*height/2);
            const float tx=24*((2.0f*(x+0.5f)/width-1-vp[12])/vp[0]-p.c);
            const float ty=24*((2.0f*(y+0.5f)/height-1-vp[13])/vp[5]-p.r);
            if(std::abs(tx-std::round(tx))<0.01f || std::abs(ty-std::round(ty))<0.01f) continue;
            const int col=cells[4*u]*24+int(tx),row=cells[4*u+1]*40+10+int(ty);
            for(int channel=0;channel<3;++channel)
                require(image.at(3*(y*width+x)+channel)==atlas.at(4*(row*384+col)+channel),
                        "Terrain pixel differs from its nearest atlas texel");
            ++samples[maze.terrain.walkable(u)];
        }
        require(samples[0]>20 && samples[1]>20,"Insufficient unlit material samples");
        maze.set_auto_solve(true);
        renderer.draw(width,height,maze);
        const auto routed=capture(width,height,"");
        const auto route=theme_info(theme).route;
        int matches=0;
        for(std::size_t j=0;j<image.size();j+=3) {
            if(std::abs(routed[j]-255*route.r)<1 && std::abs(routed[j+1]-255*route.g)<1 &&
               std::abs(routed[j+2]-255*route.b)<1 && routed[j]!=image[j]) ++matches;
        }
        require(matches>100,"Themed route missing from framebuffer");
        maze.set_auto_solve(false);
    }
}
int main(int argc, char** argv){try{
    MonsterArt art;
#ifdef MAZERUNNER_ART
    if (argc == 2) {
        auto report=ArtLoader::read(argv[1],false);
        if (!report.ok()) throw std::runtime_error("Invalid artwork for render test");
        art=report.art;
    }
    else if (argc != 1) throw std::runtime_error("Expected one art file or directory");
#else
    (void)argc;
    (void)argv;
#endif
    Offscreen egl(1600,1200);
    test_theme_tiles();
    test_scan_marker();
    test_notice_at_fit_zoom();
    std::cout<<"OpenGL "<<glGetString(GL_VERSION)<<" | "<<glGetString(GL_RENDERER)<<'\n';
    {
        UiState ui;UiRenderer menu(art);
        menu.draw(1280,960,ui);capture(1280,960,"artifacts/screenshots/setup.ppm");
        for (auto choice : std::vector<std::pair<Control,int>>{{Control::Small,33},{Control::Standard,63},{Control::Large,101}}) {
            ui.activate(choice.first);
            int rows=0,cols=0,count=0;
            require(ui.form.values(rows,cols,count)&&rows==choice.second&&cols==choice.second,"preset dimensions");
            int selected=0;for(const auto& w:ui.widgets())if(w.id==Control::Small||w.id==Control::Standard||w.id==Control::Large)selected+=w.selected;
            require(selected==1,"exactly one matching preset highlighted");
            menu.draw(1280,960,ui);capture(1280,960,"artifacts/screenshots/preset-"+std::to_string(choice.second)+".ppm");
        }
        ui=UiState{};
        menu.draw(800,600,ui);capture(800,600,"artifacts/screenshots/setup-small.ppm");
        menu.draw(1600,600,ui);capture(1600,600,"artifacts/screenshots/setup-wide.ppm");
        menu.draw(600,1000,ui);capture(600,1000,"artifacts/screenshots/setup-portrait.ppm");
        ui.form.width="999";ui.select(Control::Width);
        menu.draw(1280,960,ui);capture(1280,960,"artifacts/screenshots/setup-invalid.ppm");
        ui.show(Screen::Loading);menu.draw(1280,960,ui);capture(1280,960,"artifacts/screenshots/loading.ppm");
        Maze game(33,33,12,nullptr);game.generate(5);game.set_auto_solve(true);game.advance_to(18600);
        require(std::string(game.director_phase())=="RELIEF" && game.radio_area_label()=="25x25" && game.director_reports()>0,
                "HUD capture uses a real widened director report");
        require(game.withdrawing() && game.withdrawal_steps()>0, "HUD capture shows a physical withdrawal");
        for(auto screen:{Screen::Playing,Screen::Paused,Screen::Result}) {
            ui.show(screen);
            if(screen==Screen::Result) {
                game.generate(0);game.set_auto_solve(true);game.advance_to(120000);
                require(game.outcome==Outcome::Won,"real zero-monster escape for results screenshot");
            }
            Renderer graphics(game,art);
            UiTransform t(1280,960);int bottom=int(t.y+702*t.scale),top=int(t.y+94*t.scale);
            graphics.draw(1280,bottom-top,game,960-bottom);menu.draw(1280,960,ui,&game);
            capture(1280,960,screen==Screen::Playing?"artifacts/screenshots/hud.ppm":screen==Screen::Paused?"artifacts/screenshots/pause.ppm":"artifacts/screenshots/result.ppm");
        }
        menu.draw(0,0,ui,&game);require(glGetError()==GL_NO_ERROR,"UI real renderer failed");
    }
    {
        Maze sample(33,33,1,nullptr,Difficulty::Medium);
        sample.generate(10);
        sample.set_auto_solve(true);
        for (int t=1000;t<=15000;t+=1000) sample.advance_to(t);
        UiState play;
        play.show(Screen::Playing);
        UiRenderer ui(art);
        Renderer graphics(sample,art);
        UiTransform transform(1280,960);
        const int bottom=int(transform.y+702*transform.scale),top=int(transform.y+94*transform.scale);
        graphics.draw(1280,bottom-top,sample,960-bottom);
        ui.draw(1280,960,play,&sample);
        capture(1280,960,"artifacts/screenshots/states.ppm");
    }
    auto maze=showcase();
    {
        Renderer renderer(maze,art);renderer.draw(1200,900,maze);
        require(glGetError()==GL_NO_ERROR,"Showcase draw failed");auto pixels=capture(1200,900,"artifacts/screenshots/showcase.ppm");
        int red=0,blue=0,cyan=0;
        for(size_t i=0;i<pixels.size();i+=3){int r=pixels[i],g=pixels[i+1],b=pixels[i+2];
            red+=r>200&&g<70&&b<90;blue+=b>170&&r<100&&g<150;cyan+=b>160&&g>150&&r<130;}
        require(red>10&&blue>20&&cyan>50,"One or more actor sprites hidden or missing");
        // Changing the demon palette must not invalidate the visibility test.
        auto fewerActors=maze;
        fewerActors.monsters.erase(fewerActors.monsters.begin()+1);
        Renderer omitted(fewerActors,art);
        omitted.draw(1200,900,fewerActors);
        auto withoutDemon=capture(1200,900,"");
        int changed=0;
        for (std::size_t i=0;i<pixels.size();++i) changed+=pixels[i]!=withoutDemon[i];
        require(changed>500,"Showcase demon is missing");
        renderer.draw(1600,600,maze);capture(1600,600,"artifacts/screenshots/wide.ppm");
        renderer.draw(600,1000,maze);capture(600,1000,"artifacts/screenshots/portrait.ppm");
        renderer.change_zoom(2);renderer.draw(1200,900,maze);capture(1200,900,"artifacts/screenshots/zoom.ppm");
        for(int i=0;i<20;++i)renderer.change_zoom(4);
        require(renderer.zoom_factor()==64,"Zoom maximum failed");
        renderer.reset_view();require(renderer.zoom_factor()==1,"Fit reset failed");
        renderer.draw(0,0,maze);require(glGetError()==GL_NO_ERROR,"Minimized framebuffer failed");
    }
    {
        auto gallery=monster_gallery();Renderer renderer(gallery,art);renderer.change_zoom(2);
        renderer.draw(1500,1000,gallery);auto all=capture(1500,1000,"artifacts/screenshots/monsters.ppm");
        for(int i=0;i<MAX_MONSTERS;++i){
            auto omitted=gallery;omitted.monsters.erase(omitted.monsters.begin()+i);
            Renderer omitted_renderer(omitted,art);omitted_renderer.change_zoom(2);
            omitted_renderer.draw(1500,1000,omitted);auto fewer=capture(1500,1000,"");
            int changed=0;for(std::size_t j=0;j<all.size();j+=3)
                changed+=all[j]!=fewer[j]||all[j+1]!=fewer[j+1]||all[j+2]!=fewer[j+2];
            require(changed>500,"Registered monster missing or hidden in the real renderer");
        }
        renderer.draw(1500,1000,gallery);capture(1500,1000,"artifacts/screenshots/monsters.ppm");
        require(glGetError()==GL_NO_ERROR,"Ten-monster gallery rendering failed");
    }
    {
        Maze actual(33,33,42,nullptr,Difficulty::Medium);actual.generate(6);actual.set_auto_solve(true);actual.advance_to(1000);
        Renderer renderer(actual,art);renderer.draw(1200,900,actual);capture(1200,900,"artifacts/screenshots/game.ppm");
        require(glGetError()==GL_NO_ERROR,"Generated maze rendering failed");
    }
    {
        Maze largest(501,501,42,nullptr,Difficulty::Low);largest.generate(10);largest.set_auto_solve(true);
        Renderer renderer(largest,art);renderer.draw(800,600,largest);glFinish();require(glGetError()==GL_NO_ERROR,"501x501 terrain render failed");
    }
    std::cout<<"PASS: real OpenGL shader compilation, depth rendering, palette, sprites, aspect ratios, zoom, minimized view, and maximum-size tile map.\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
