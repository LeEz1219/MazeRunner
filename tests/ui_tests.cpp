#include "Tests.hpp"
#include "ui/UiState.hpp"
#include "ui/Font.hpp"

void test_setup_inputs(){
    for (char c : std::string(MAZERUNNER_VERSION)) {
        require(ui_glyph(c) != ui_glyph('?'), "every character in the setup version has a bitmap glyph");
    }
    UiState ui;int r=0,c=0,n=0;
    require(ui.form.values(r,c,n)&&r==33&&c==33&&n==6,"initial form valid");
    for(int index=0;index<int(Theme::Count);++index){
        require(ui.form.theme==Theme(index),"theme selector order");
        for(const auto& w:ui.widgets()){
            require(ui.hit(w.box.x+w.box.w/2,w.box.y+w.box.h/2)==w.id,"every theme uses matching hitboxes");
            require(w.box.x>=0&&w.box.y>=0&&w.box.x+w.box.w<=UI_WIDTH&&w.box.y+w.box.h<=UI_HEIGHT,"every theme fits");
        }
        ui.activate(Control::ThemeNext);
    }
    require(ui.form.theme==Theme::Moonkeep,"wrap forward to Moonkeep");
    ui.activate(Control::ThemePrev);
    require(ui.form.theme==Theme::SunkenKeep,"wrap backward to Sunken Keep");
    require(ui.form.values(r,c,n)&&r==33&&c==33&&n==6,"theme selection leaves the form intact");
    for(auto d:{Control::Low,Control::Medium,Control::High})ui.activate(d);
    require(ui.form.difficulty==Difficulty::High,"difficulty buttons update profile");
    ui.activate(Control::Small);require(ui.form.values(r,c,n)&&r==33&&c==33,"small preset");
    ui.activate(Control::Large);require(ui.form.values(r,c,n)&&r==101&&c==101,"large preset");
    ui.activate(Control::Standard);require(ui.form.values(r,c,n)&&r==63&&c==63,"standard preset");
    ui.activate(Control::Width);ui.digit('4');ui.digit('0');
    ui.activate(Control::Height);ui.digit('3');ui.digit('0');
    ui.activate(Control::Count);ui.digit('0');
    require(ui.form.values(r,c,n)&&r==31&&c==41&&n==0,"normalize even custom sizes and allow zero monsters");
    for(const char* invalid:{"", "4", "502", "999", "-5", "5x", "1e2", "1000"}) {
        ui.form.width=invalid;require(!ui.form.values(r,c,n),"bad width rejected");
        ui.activate(Control::Start);require(ui.screen==Screen::Setup,"invalid form cannot start");
        require(!ui.form.error().empty(),"invalid input has onscreen explanation");
    }
    ui.form.width="501";ui.form.height="501";ui.form.count="10";
    ui.activate(Control::WidthPlus);ui.activate(Control::HeightPlus);ui.activate(Control::CountPlus);
    require(ui.form.values(r,c,n)&&r==501&&c==501&&n==10,"stepper endpoints clamped");
    ui.form.count="0";ui.activate(Control::CountMinus);require(ui.form.count=="0","count minimum clamped");
    ui.form.width="40";ui.activate(Control::WidthMinus);require(ui.form.width=="39","even width steps down to odd");
    ui.form.width="40";ui.activate(Control::WidthPlus);require(ui.form.width=="41","even width steps up to odd");
    ui.activate(Control::Count);ui.digit('1');ui.digit('1');
    require(!ui.form.values(r,c,n),"eleven monsters rejected");ui.erase();require(ui.form.count=="1","backspace edits field");
    ui.digit(0x0661);ui.digit('x');require(ui.form.count=="1","nondecimal unicode ignored");
    ui.form.width="40";ui.request_start();require(ui.screen==Screen::Loading&&ui.form.width=="41","start commits normalized values");
}

void test_pointer_and_keyboard_focus(){
    UiState ui;
    auto all=ui.widgets();std::set<Control> focusable;
    for(const auto& w:all){
        require(w.box.x>=0&&w.box.y>=0&&w.box.x+w.box.w<=UI_WIDTH&&w.box.y+w.box.h<=UI_HEIGHT,"all controls inside canvas");
        require(ui.hit(w.box.x+w.box.w/2,w.box.y+w.box.h/2)==w.id,"widget and hit region match");
        focusable.insert(w.id);
    }
    std::set<Control> visited;
    for(std::size_t i=0;i<all.size();++i){ui.tab(false);visited.insert(ui.focus);}
    require(visited==focusable,"Tab reaches every setup control");
    Control saved=ui.focus;ui.tab(true);ui.tab(false);require(saved==ui.focus,"Shift Tab reverses traversal");
    const auto low=std::find_if(all.begin(),all.end(),[](const UiWidget& w){return w.id==Control::Low;});
    require(low!=all.end(),"Low control is present");
    const auto x=low->box.x+10, y=low->box.y+10;
    ui.pointer_button(true,x,y);ui.pointer_button(false,900,740);
    require(ui.form.difficulty==Difficulty::Medium,"dragging off a button cancels activation");
    ui.pointer_button(true,x,y);ui.pointer_button(false,x+2,y+2);
    require(ui.form.difficulty==Difficulty::Low,"complete pointer click selects Low");
    ui.form.width="";for(int i=0;i<20;++i){ui.tab(false);require(ui.focus!=Control::Start,"Tab skips disabled Start");}
    for(auto sizes:std::vector<std::array<int,4>>{{1280,960,1280,960},{800,600,1600,1200},{1400,600,1400,600},{600,1000,1200,2000}}){
        int ww=sizes[0],wh=sizes[1],fw=sizes[2],fh=sizes[3];UiTransform t(fw,fh);
        for(const auto& w:all){
            float x=w.box.x+w.box.w/2,y=w.box.y+w.box.h/2;
            auto p=t.pointer((t.x+x*t.scale)*ww/fw,(t.y+y*t.scale)*wh/fh,ww,wh,fw,fh);
            require(std::abs(p.first-x)<0.01f&&std::abs(p.second-y)<0.01f,"DPI and aspect transform preserves hit point");
        }
    }
    UiTransform minimized(0,0);require(minimized.pointer(1,1,0,0,0,0).first==-1,"minimized input safely rejected");
}

void test_screen_transitions(){
    Maze maze(31,31,42,nullptr);maze.generate(5);
    UiState ui;ui.activate(Control::Start);require(ui.screen==Screen::Loading,"Start enters Loading");
    ui.activate(Control::AutoSolve,&maze);require(!maze.auto_solve,"Loading rejects gameplay controls");
    ui.show(Screen::Playing);int player=maze.player;
    ui.activate(Control::AutoSolve,&maze);require(maze.auto_solve&&maze.player==player,"HUD toggle starts solver without displacement");
    ui.activate(Control::Pause,&maze);require(ui.screen==Screen::Paused,"HUD pause opens modal");
    ui.activate(Control::AutoSolve,&maze);require(maze.auto_solve,"paused modal blocks underlying HUD");
    ui.activate(Control::Resume,&maze);require(ui.screen==Screen::Playing,"resume returns to play");
    ui.show(Screen::Result);ui.activate(Control::Again,&maze);require(ui.screen==Screen::Loading,"result replay requests generation");
    ui.show(Screen::Result);ui.activate(Control::Setup,&maze);require(ui.screen==Screen::Setup,"result returns to settings");
    ui.activate(Control::Quit);require(ui.quit,"Quit is available without terminal");
}

void run_ui() {
    test_setup_inputs();
    test_pointer_and_keyboard_focus();
    test_screen_transitions();
}
