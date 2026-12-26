#include "app/InputHandler.hpp"
#include "app/GameApplication.hpp"
#include <GLFW/glfw3.h>
#include <algorithm>

/// Read current cursor coordinates using the same DPI-aware transform as rendering.
std::pair<float,float> ui_cursor(GLFWwindow* window) {
    double x=0,y=0;int ww=0,wh=0,fw=0,fh=0;
    glfwGetCursorPos(window,&x,&y);glfwGetWindowSize(window,&ww,&wh);glfwGetFramebufferSize(window,&fw,&fh);
    return UiTransform(fw,fh).pointer(x,y,ww,wh,fw,fh);
}

/// Route menu navigation and game controls according to the visible screen.
void key_callback(GLFWwindow* window,int key,int,int action,int mods) {
    auto* app=static_cast<GameApplication*>(glfwGetWindowUserPointer(window));if(!app)return;
    if(action==GLFW_RELEASE) {app->release_key(key);return;}
    if(action!=GLFW_PRESS&&action!=GLFW_REPEAT)return;
    auto& ui=app->ui;
    // Esc never quits: it leaves a text field, pauses/resumes, or leaves results.
    // Quitting stays explicit (Q or the QUIT button).
    if(key==GLFW_KEY_ESCAPE&&action==GLFW_PRESS) {
        if(ui.screen==Screen::Playing)ui.show(Screen::Paused);
        else if(ui.screen==Screen::Paused)ui.show(Screen::Playing);
        else if(ui.screen==Screen::Result)ui.show(Screen::Setup);
        else if(ui.screen==Screen::Setup&&UiState::is_field(ui.focus))ui.select(Control::Start);
        app->release_hold();
        return;
    }
    if(ui.screen==Screen::Loading)return;
    if(key==GLFW_KEY_TAB) {ui.tab((mods&GLFW_MOD_SHIFT)!=0,app->maze.get());return;}
    bool editing=ui.screen==Screen::Setup&&UiState::is_field(ui.focus);
    if(editing) {
        if(key==GLFW_KEY_BACKSPACE)ui.erase();
        else if(key==GLFW_KEY_DELETE)ui.erase(true);
        else if(key==GLFW_KEY_A&&(mods&GLFW_MOD_CONTROL))ui.replace_field=true;
        else if(key==GLFW_KEY_UP)ui.step(ui.focus,1);
        else if(key==GLFW_KEY_DOWN)ui.step(ui.focus,-1);
        else if(key==GLFW_KEY_ENTER||key==GLFW_KEY_KP_ENTER)ui.select(Control::Start);
        return;
    }
    if(action!=GLFW_PRESS)return;
    if(key==GLFW_KEY_ENTER||key==GLFW_KEY_KP_ENTER||key==GLFW_KEY_SPACE) {
        if (ui.screen==Screen::Playing && (ui.focus==Control::AutoSolve || ui.focus==Control::Pause)) app->release_hold();
        ui.activate(ui.focus,app->maze.get());return;
    }
    if(ui.screen==Screen::Setup&&(key==GLFW_KEY_LEFT||key==GLFW_KEY_RIGHT)) {
        // A shortcut should leave Enter on the same control, normally Start.
        const auto focus=ui.focus;
        ui.activate(key==GLFW_KEY_LEFT?Control::ThemePrev:Control::ThemeNext);
        ui.select(focus);
        return;
    }
    if(key==GLFW_KEY_Q) {ui.quit=true;return;}
    if(ui.screen!=Screen::Playing||!app->maze||!app->renderer)return;
    if(key==GLFW_KEY_HOME) {app->renderer->reset_view();return;}
    if(key==GLFW_KEY_EQUAL||key==GLFW_KEY_KP_ADD) {app->renderer->change_zoom(1);return;}
    if(key==GLFW_KEY_MINUS||key==GLFW_KEY_KP_SUBTRACT) {app->renderer->change_zoom(-1);return;}
    if(key==GLFW_KEY_G) {app->release_hold();ui.activate(Control::AutoSolve,app->maze.get());return;}
    switch(key) {
        case GLFW_KEY_W:case GLFW_KEY_UP:app->press_move(key,-1,0);break;
        case GLFW_KEY_S:case GLFW_KEY_DOWN:app->press_move(key,1,0);break;
        case GLFW_KEY_A:case GLFW_KEY_LEFT:app->press_move(key,0,-1);break;
        case GLFW_KEY_D:case GLFW_KEY_RIGHT:app->press_move(key,0,1);break;
        default:break;
    }
}

/// Text input uses GLFW Unicode events; only decimal digits reach numeric fields.
void character_callback(GLFWwindow* window,unsigned int codepoint) {
    auto* app=static_cast<GameApplication*>(glfwGetWindowUserPointer(window));if(app)app->ui.digit(codepoint);
}

/// Activate menu buttons on a complete left click, with no click-through to gameplay.
void mouse_callback(GLFWwindow* window,int button,int action,int) {
    if(button!=GLFW_MOUSE_BUTTON_LEFT)return;
    auto* app=static_cast<GameApplication*>(glfwGetWindowUserPointer(window));if(!app)return;
    const bool playing=app->ui.screen==Screen::Playing;
    const bool automatic=app->maze && app->maze->auto_solve;
    auto p=ui_cursor(window);app->ui.pointer_button(action==GLFW_PRESS,p.first,p.second,app->maze.get());
    if (playing && (app->ui.screen!=Screen::Playing || (app->maze && automatic!=app->maze->auto_solve))) app->release_hold();
}

/// Keep camera zoom available during play without changing any game state.
void scroll_callback(GLFWwindow* window,double,double dy) {
    auto* app=static_cast<GameApplication*>(glfwGetWindowUserPointer(window));
    if(app&&app->renderer&&app->ui.screen==Screen::Playing)app->renderer->change_zoom(dy);
}

/// Pause automatically when the player switches away from the game window.
void focus_callback(GLFWwindow* window,int focused) {
    auto* app=static_cast<GameApplication*>(glfwGetWindowUserPointer(window));
    if(app&&!focused)app->release_hold();
    if(app&&!focused&&app->ui.screen==Screen::Playing)app->ui.show(Screen::Paused);
}
