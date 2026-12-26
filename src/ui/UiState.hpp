#pragma once

#include "core/Difficulty.hpp"
#include "graphics/Themes.hpp"
#include <algorithm>
#include <vector>
#include <utility>

class Maze;

// The front end is independent of simulation time and uses a fixed logical canvas.
// The same widget rectangles drive drawing, pointer hit testing, and keyboard focus.
constexpr float UI_WIDTH=1000, UI_HEIGHT=760;
enum class Screen { Setup, Loading, Playing, Paused, Result };
enum class Control {
    None, ThemePrev, ThemeNext, Low, Medium, High, Small, Standard, Large,
    WidthMinus, Width, WidthPlus, HeightMinus, Height, HeightPlus,
    CountMinus, Count, CountPlus, Start, Quit, AutoSolve, Pause,
    Resume, Setup, Again
};
struct UiRect {
    float x,y,w,h;
    /// Use half-open bounds so touching edges never activate two controls.
    bool contains(float px,float py) const { return px>=x&&py>=y&&px<x+w&&py<y+h; }
};
// Both the painter and the hit test use these logical coordinates.
struct SetupLayout {
    UiRect landscape, selector, panel;
    float x, y, gap;
    bool wide;
    explicit SetupLayout(Theme theme) {
        selector={296,688,408,48};
        wide=theme==Theme::NeonEclipse;
        const bool frost=theme==Theme::Frostwatch;
        if(wide) {
            landscape={0,0,1000,332}; panel={0,332,1000,428};
        } else if(frost) {
            landscape={0,0,1000,760}; panel={262,219,476,535};
        } else {
            landscape={0,24,510,522}; panel={510,22,478,622};
        }
        x=panel.x+34;
        y=frost?266:wide?404:120;
        gap=frost?77:98;
    }
};
struct UiWidget { Control id; UiRect box; std::string label; bool selected=false, enabled=true; };
struct UiTransform {
    float scale=1, x=0, y=0;
    /// Fit all controls inside the framebuffer, preserving proportions on resize.
    UiTransform(int width,int height) {
        scale=std::max(0.001f,std::min(width/UI_WIDTH,height/UI_HEIGHT));
        x=(width-UI_WIDTH*scale)/2; y=(height-UI_HEIGHT*scale)/2;
    }
    /// Translate GLFW's window coordinates through framebuffer scaling to the UI.
    std::pair<float,float> pointer(double px,double py,int ww,int wh,int fw,int fh) const {
        if(ww<=0||wh<=0||fw<=0||fh<=0) return {-1,-1};
        return {float((px*fw/ww-x)/scale),float((py*fh/wh-y)/scale)};
    }
};

struct SetupForm {
    Difficulty difficulty=Difficulty::Medium;
    std::string width="33",height="33",count="6";
    Theme theme=Theme::Moonkeep;
    /// Accept a complete bounded decimal field; empty or partial edits stay invalid.
    static bool number(const std::string& text,int minimum,int maximum,int& result) {
        if(text.empty()||text.size()>3) return false;
        int value=0;
        for(char c:text) { if(c<'0'||c>'9') return false; value=value*10+c-'0'; }
        if(value<minimum||value>maximum) return false;
        result=value; return true;
    }
    /// Return normalized game dimensions only after every field validates.
    bool values(int& rows,int& cols,int& monsters) const {
        if(!number(height,5,501,rows)||!number(width,5,501,cols)||!number(count,0,10,monsters)) return false;
        rows+=rows%2==0; cols+=cols%2==0; return true;
    }
    /// Explain the first invalid field directly in the setup screen.
    std::string error() const {
        int ignored=0;
        if(!number(width,5,501,ignored)) return "WIDTH MUST BE BETWEEN 5 AND 501.";
        if(!number(height,5,501,ignored)) return "HEIGHT MUST BE BETWEEN 5 AND 501.";
        if(!number(count,0,10,ignored)) return "MONSTERS MUST BE BETWEEN 0 AND 10.";
        return {};
    }
};

// Input state is separate from Maze, so menu actions cannot move actors or emit scent.
struct UiState {
    Screen screen=Screen::Setup;
    SetupForm form;
    Control focus=Control::Start,hover=Control::None,pressed=Control::None;
    bool replace_field=true, quit=false;
    std::string message;
    static bool is_field(Control id);
    std::string& field(Control id);
    void show(Screen next);
    std::vector<UiWidget> widgets(const Maze* maze=nullptr) const;
    void select(Control id);
    void tab(bool backwards,const Maze* maze=nullptr);
    void digit(unsigned int codepoint);
    void erase(bool all=false);
    void step(Control id,int direction);
    void request_start();
    void activate(Control id,Maze* maze=nullptr);
    Control hit(float x,float y,const Maze* maze=nullptr) const;
    void pointer_button(bool down,float x,float y,Maze* maze=nullptr);
};
