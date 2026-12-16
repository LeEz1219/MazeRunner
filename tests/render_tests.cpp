#include "render_helpers.hpp"
#include "art/ArtLoader.hpp"
// The scan diamond sits inside the selected corridor arm for one move interval.
void test_scan_marker() {
    auto maze = monster_gallery();
    auto& monster = maze.monsters.front();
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
    test_scan_marker();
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
        Maze game(21,31,8,nullptr);game.generate(5);game.set_auto_solve(true);game.advance_to(12400);
        require(std::string(game.director_phase())=="RELIEF" && game.radio_area_label()=="21x25" && game.director_reports()>0,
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
        int black=0,gray=0,red=0,blue=0,cyan=0;
        for(size_t i=0;i<pixels.size();i+=3){int r=pixels[i],g=pixels[i+1],b=pixels[i+2];
            black+=r==0&&g==0&&b==0;gray+=r==g&&g==b&&r>25;
            red+=r>200&&g<70&&b<90;blue+=b>170&&r<100&&g<150;cyan+=b>160&&g>150&&r<130;}
        require(black>200000&&gray>200000,"Floor/wall palette not black and gray");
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
        auto gallery=monster_gallery();Renderer renderer(gallery,art);
        renderer.draw(1500,1000,gallery);auto all=capture(1500,1000,"artifacts/screenshots/monsters.ppm");
        for(int i=0;i<MAX_MONSTERS;++i){
            auto omitted=gallery;omitted.monsters.erase(omitted.monsters.begin()+i);
            Renderer omitted_renderer(omitted,art);
            omitted_renderer.draw(1500,1000,omitted);auto fewer=capture(1500,1000,"");
            int changed=0;for(std::size_t j=0;j<all.size();j+=3)
                changed+=all[j]!=fewer[j]||all[j+1]!=fewer[j+1]||all[j+2]!=fewer[j+2];
            require(changed>500,"Registered monster missing or hidden in the real renderer");
        }
        renderer.draw(1500,1000,gallery);capture(1500,1000,"artifacts/screenshots/monsters.ppm");
        require(glGetError()==GL_NO_ERROR,"Ten-monster gallery rendering failed");
    }
    {
        Maze actual(21,31,42,nullptr,Difficulty::Medium);actual.generate(6);actual.set_auto_solve(true);actual.advance_to(1000);
        Renderer renderer(actual,art);renderer.draw(1200,900,actual);capture(1200,900,"artifacts/screenshots/game.ppm");
        require(glGetError()==GL_NO_ERROR,"Generated maze rendering failed");
    }
    {
        Maze largest(501,501,42,nullptr,Difficulty::Low);largest.generate(10);largest.set_auto_solve(true);
        Renderer renderer(largest,art);renderer.draw(800,600,largest);glFinish();require(glGetError()==GL_NO_ERROR,"501x501 mesh render failed");
    }
    std::cout<<"PASS: real OpenGL shader compilation, depth rendering, palette, sprites, aspect ratios, zoom, minimized view, and maximum-size mesh.\n";
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
