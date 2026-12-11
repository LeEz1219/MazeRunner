#include "ui/UiState.hpp"
#include "simulation/Maze.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

/// Identify controls which accept decimal text input.
bool UiState::is_field(Control id) { return id==Control::Width||id==Control::Height||id==Control::Count; }

/// Obtain the selected edit buffer without changing the other fields.
std::string& UiState::field(Control id) {
    if(id==Control::Width) return form.width;
    if(id==Control::Height) return form.height;
    return form.count;
}

/// Change screens with no stale held mouse button or text edit state.
void UiState::show(Screen next) {
    screen=next; hover=pressed=Control::None; replace_field=true; message.clear();
    focus=next==Screen::Setup?Control::Start:next==Screen::Paused?Control::Resume:
          next==Screen::Result?Control::Again:Control::None;
}

/// Describe every interactive control in visual and keyboard navigation order.
std::vector<UiWidget> UiState::widgets(const Maze* maze) const {
    if(screen==Screen::Setup) {
        int r=0,c=0,n=0; bool valid=form.values(r,c,n);
        return {
            {Control::Low,{50,158,206,116},"LOW",form.difficulty==Difficulty::Low},
            {Control::Medium,{272,158,206,116},"MEDIUM",form.difficulty==Difficulty::Medium},
            {Control::High,{494,158,206,116},"HIGH",form.difficulty==Difficulty::High},
            {Control::Small,{70,342,142,42},"SMALL",r==33&&c==33},
            {Control::Standard,{224,342,142,42},"STANDARD",r==63&&c==63},
            {Control::Large,{378,342,142,42},"LARGE",r==101&&c==101},
            {Control::WidthMinus,{70,422,42,44},"-"},
            {Control::Width,{118,422,116,44},form.width},
            {Control::WidthPlus,{240,422,42,44},"+"},
            {Control::HeightMinus,{370,422,42,44},"-"},
            {Control::Height,{418,422,116,44},form.height},
            {Control::HeightPlus,{540,422,42,44},"+"},
            {Control::CountMinus,{70,554,44,46},"-"},
            {Control::Count,{122,554,90,46},form.count},
            {Control::CountPlus,{220,554,44,46},"+"},
            {Control::Start,{50,658,500,56},"ENTER THE MAZE",false,valid},
            {Control::Quit,{568,658,132,56},"QUIT"}
        };
    }
    if(screen==Screen::Playing) return {
        {Control::AutoSolve,{560,22,260,48},maze&&maze->auto_solve?"AUTO-SOLVE: ON":"AUTO-SOLVE: OFF",maze&&maze->auto_solve},
        {Control::Pause,{836,22,130,48},"PAUSE"}
    };
    if(screen==Screen::Paused) return {
        {Control::Resume,{325,354,350,48},"RESUME"},
        {Control::Setup,{325,416,350,48},"NEW GAME"},
        {Control::Quit,{325,478,350,48},"QUIT"}
    };
    if(screen==Screen::Result) return {
        {Control::Again,{325,414,350,48},"PLAY AGAIN"},
        {Control::Setup,{325,476,350,48},"CHANGE SETUP"},
        {Control::Quit,{325,538,350,48},"QUIT"}
    };
    return {};
}

/// Focus a control and select its numeric text for convenient replacement.
void UiState::select(Control id) { focus=id; replace_field=true; }

/// Move keyboard focus through enabled controls, wrapping at both ends.
void UiState::tab(bool backwards,const Maze* maze) {
    auto all=widgets(maze);std::vector<Control> enabled;
    for(const auto& w:all) if(w.enabled) enabled.push_back(w.id);
    if(enabled.empty()) return;
    auto found=std::find(enabled.begin(),enabled.end(),focus);
    int at=found==enabled.end()?(backwards?0:-1):int(found-enabled.begin());
    select(enabled[(at+(backwards?-1:1)+int(enabled.size()))%enabled.size()]);
}

/// Accept only ASCII decimal digits, with a three-digit bound on each buffer.
void UiState::digit(unsigned int codepoint) {
    if(screen!=Screen::Setup||!is_field(focus)||codepoint<'0'||codepoint>'9') return;
    auto& text=field(focus);
    if(replace_field) { text.clear();replace_field=false; }
    if(text.size()<3) text.push_back(char(codepoint));
    message.clear();
}

/// Clear the selected text or remove the last digit from the active field.
void UiState::erase(bool all) {
    if(screen!=Screen::Setup||!is_field(focus)) return;
    auto& text=field(focus);
    if(all||replace_field) text.clear(); else if(!text.empty()) text.pop_back();
    replace_field=false; message.clear();
}

/// Step dimensions through odd sizes and keep the monster count inside 0..10.
void UiState::step(Control id,int direction) {
    int value=0;const bool count=id==Control::Count;
    int minimum=count?0:5,maximum=count?10:501;
    if(!SetupForm::number(field(id),minimum,maximum,value)) value=count?5:31;
    if(!count&&value%2==0) value+=direction>0?1:-1; else value+=direction*(count?1:2);
    field(id)=std::to_string(std::clamp(value,minimum,maximum));
    replace_field=true;message.clear();
}

/// Commit settings and defer generation until the loading screen can be drawn.
void UiState::request_start() {
    int r=0,c=0,n=0;
    if(!form.values(r,c,n)) { message=form.error();return; }
    form.width=std::to_string(c);form.height=std::to_string(r);form.count=std::to_string(n);
    show(Screen::Loading);
}

/// Apply one enabled button action; gameplay receives only explicit auto toggles.
void UiState::activate(Control id,Maze* maze) {
    auto all=widgets(maze);
    auto found=std::find_if(all.begin(),all.end(),[&](const UiWidget& w){return w.id==id&&w.enabled;});
    if(found==all.end()) return;
    select(id);
    switch(id) {
        case Control::Low:form.difficulty=Difficulty::Low;break;
        case Control::Medium:form.difficulty=Difficulty::Medium;break;
        case Control::High:form.difficulty=Difficulty::High;break;
        case Control::Small:form.width=form.height="33";break;
        case Control::Standard:form.width=form.height="63";break;
        case Control::Large:form.width=form.height="101";break;
        case Control::WidthMinus:step(Control::Width,-1);break;
        case Control::WidthPlus:step(Control::Width,1);break;
        case Control::HeightMinus:step(Control::Height,-1);break;
        case Control::HeightPlus:step(Control::Height,1);break;
        case Control::CountMinus:step(Control::Count,-1);break;
        case Control::CountPlus:step(Control::Count,1);break;
        case Control::Start:case Control::Again:request_start();break;
        case Control::Pause:
            if (maze) maze->cancel_held_move();
            show(Screen::Paused);break;
        case Control::Resume:show(Screen::Playing);break;
        case Control::Setup:show(Screen::Setup);break;
        case Control::AutoSolve:if(maze)maze->set_auto_solve(!maze->auto_solve);break;
        case Control::Quit:quit=true;break;
        default:break;
    }
}

/// Hit test against exactly the rectangles used by the renderer.
Control UiState::hit(float x,float y,const Maze* maze) const {
    for(const auto& w:widgets(maze)) if(w.enabled&&w.box.contains(x,y)) return w.id;
    return Control::None;
}

/// Trigger a click only when press and release both land on the same control.
void UiState::pointer_button(bool down,float x,float y,Maze* maze) {
    Control target=hit(x,y,maze);
    if(down) { pressed=target; if(target!=Control::None)select(target); }
    else { Control origin=pressed;pressed=Control::None;if(origin!=Control::None&&origin==target)activate(target,maze); }
}
