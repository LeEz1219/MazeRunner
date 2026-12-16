#include "ui/UiRenderer.hpp"
#include "graphics/Shaders.hpp"
#include "graphics/Sprites.hpp"
#include "simulation/Maze.hpp"
#include "ui/Font.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <sstream>
#include <iomanip>
#include <stdexcept>

/// Add an opaque rectangle in logical UI pixels.
void UiRenderer::rect(UiRect box,RGB color) { append_floor_rect(vertices,box.x,box.y,box.x+box.w,box.y+box.h,0,color); }

/// Add a one- or two-pixel outline without covering its interior.
void UiRenderer::border(UiRect b,RGB color,float thickness) {
    rect({b.x,b.y,b.w,thickness},color);rect({b.x,b.y+b.h-thickness,b.w,thickness},color);
    rect({b.x,b.y,thickness,b.h},color);rect({b.x+b.w-thickness,b.y,thickness,b.h},color);
}

/// Emit the embedded bitmap font, keeping pixel edges aligned within a glyph.
void UiRenderer::text(float x,float y,std::string value,float size,RGB color,bool preserve_case) {
    for(unsigned char c:value) {
        auto glyph=ui_glyph(preserve_case ? static_cast<char>(c) : static_cast<char>(std::toupper(c)));
        for(int r=0;r<7;++r)for(int col=0;col<5;++col)
            if(glyph[r]&(1u<<(4-col)))rect({x+col*size,y+r*size,size,size},color);
        x+=6*size;
    }
}

/// Center a single-line label in its rectangle.
void UiRenderer::centered(UiRect b,const std::string& label,float size,RGB color) {
    float length=label.empty()?0.0f:float(label.size()*6-1)*size;
    text(b.x+(b.w-length)/2,b.y+(b.h-7*size)/2,label,size,color);
}

/// Reuse the actual game sprites as flat menu illustrations.
void UiRenderer::icon(float x,float y,const PixelSprite& sprite,float size,bool hunting) {
    for(int r=0;r<20;++r)for(int c=0;c<20;++c)if(sprite[r][c]!='.')
        rect({x+c*size,y+r*size,size,size},sprite_color(sprite[r][c],hunting));
}

/// Draw a button or editable field with selection, hover, and keyboard focus.
void UiRenderer::widget(const UiWidget& w,const UiState& ui) {
    bool primary=w.id==Control::Start||w.id==Control::Resume||w.id==Control::Again;
    RGB fill=primary?gold:w.selected?RGB{0.17f,0.19f,0.17f}:panel;
    RGB label=primary?ink:white;
    if(!w.enabled) {fill={0.15f,0.16f,0.16f};label=muted;}
    else if(ui.pressed==w.id) fill=shade(fill,0.72f);
    else if(ui.hover==w.id) fill=shade(fill,1.25f);
    rect(w.box,fill);
    border(w.box,w.selected||ui.focus==w.id?gold:RGB{0.22f,0.25f,0.27f},ui.focus==w.id?3:1);
    if(UiState::is_field(w.id)&&ui.focus==w.id&&ui.replace_field)
        rect({w.box.x+12,w.box.y+8,w.box.w-24,w.box.h-16},{0.23f,0.29f,0.35f});
    if(w.id==Control::Low||w.id==Control::Medium||w.id==Control::High) {
        text(w.box.x+18,w.box.y+19,w.label,3,w.selected?gold:white);
        const bool low=w.id==Control::Low,medium=w.id==Control::Medium;
        text(w.box.x+18,w.box.y+62,low?"MORE ROUTES":medium?"BALANCED CHASE":"FAST PURSUIT",1.7f,muted);
        text(w.box.x+18,w.box.y+84,low?"ROOM TO BREATHE":medium?"STAY ALERT":"LESS FORGIVING",1.6f,muted);
        if(w.selected)rect({w.box.x+18,w.box.y+w.box.h-7,w.box.w-36,3},gold);
    } else centered(w.box,w.label,w.id==Control::Start?3.0f:2.0f,label);
}

/// Render the setup's descriptive labels, settings summary, and character art.
void UiRenderer::setup(const UiState& ui) {
    text(50,38,"MAZE RUNNER",5,white);text(52,91,"CHOOSE YOUR NEXT ESCAPE.",2,muted);
    text(850,51,"V" MAZERUNNER_VERSION,2,gold,true);rect({50,118,900,1},{0.22f,0.25f,0.27f});
    text(50,134,"01  DIFFICULTY",2,gold);
    text(50,302,"02  MAZE SIZE",2,gold);rect({50,328,650,171},panel);
    text(542,356,"PRESETS",1.6f,muted);
    text(70,402,"WIDTH",1.6f,muted);text(370,402,"HEIGHT",1.6f,muted);
    text(70,481,"5-501 CELLS. EVEN VALUES ROUND UP. CLICK VALUES TO TYPE.",1.6f,muted);
    text(50,522,"03  MONSTERS",2,gold);rect({50,546,650,76},panel);
    int monster_count=0;bool count_valid=SetupForm::number(ui.form.count,0,10,monster_count);
    for(int i=0;i<MAX_MONSTERS;++i) {
        float x=300+37.0f*i;
        if(count_valid&&i<monster_count)icon(x,565,art.sprite(i),1.3f);
        else border({x+4,569,18,20},{0.20f,0.23f,0.26f},1);
    }
    std::string error=ui.form.error();
    if(!error.empty())text(50,634,error,1.8f,{0.99f,0.47f,0.39f});
    else if(!ui.message.empty())text(50,634,ui.message,1.6f,{0.99f,0.47f,0.39f});
    else text(50,634,"0 MONSTERS FOR A QUIET EXPLORE. 10 FOR A FULL HUNT.",1.7f,muted);
    rect({730,158,220,556},panel);border({730,158,220,556},{0.22f,0.25f,0.27f},1);
    icon(805,187,art.knight(),3.5f);text(760,288,"YOUR RUN",2,gold);
    text(760,327,difficulty_settings(ui.form.difficulty).name,2.5f,white);
    int r=0,c=0,n=0;
    if(ui.form.values(r,c,n)) {
        text(760,366,std::to_string(c)+" X "+std::to_string(r)+" CELLS",1.7f,white);
        text(760,397,std::to_string(n)+" MONSTERS",1.7f,white);
    } else text(760,366,"CHECK SETTINGS",1.6f,muted);
    rect({760,440,160,1},{0.22f,0.25f,0.27f});
    text(760,467,"HOW TO PLAY",1.7f,gold);
    text(760,503,"WASD OR ARROWS",1.6f,white);text(760,530,"G   AUTO-SOLVE",1.6f,white);
    text(760,557,"ESC PAUSE",1.6f,white);text(760,584,"WHEEL ZOOM",1.6f,white);
    text(760,641,"REACH THE GREEN",1.5f,muted);text(760,664,"EXIT TO ESCAPE.",1.5f,muted);
    text(50,734,"MOUSE TO SELECT  /  TAB TO FOCUS  /  ENTER TO CONFIRM",1.7f,muted);
}

/// Place persistent controls and status outside the maze's reserved viewport.
void UiRenderer::hud(const Maze& maze) {
    rect({18,16,964,62},ink);border({18,16,964,62},{0.22f,0.25f,0.27f},1);
    text(34,27,"MAZE RUNNER",2,gold);
    std::ostringstream time;time<<std::fixed<<std::setprecision(1)<<maze.elapsed_ms/1000.0;
    if(!maze.timer_started&&maze.outcome==Outcome::Playing)
        text(34,53,std::string(maze.settings.name)+"  |  MOVE OR PRESS G TO START",1.6f,gold);
    else {
        int hunting=0,searching=0;
        for(const auto& m:maze.monsters) {hunting+=m.state==MonsterState::Hunting;searching+=m.state==MonsterState::Searching;}
        text(186,28,std::string(maze.withdrawing() ? "BACKSTAGE " : maze.director_phase())+" M"+std::to_string(maze.menace())+" | RADIO "+std::to_string(maze.director_reports())+
             " | "+maze.radio_area_label(),1.5f,maze.director_hint_width()>maze.settings.hint_area_size ? gold : muted);
        text(34,53,std::string(maze.settings.name)+"  |  "+time.str()+" S  |  "+
             std::to_string(maze.manual_steps+maze.automatic_steps)+" STEPS",1.6f,white);
        if(searching)text(387,53,std::to_string(searching)+" SEARCH",1.45f,{1,0.79f,0.22f});
        if(hunting)text(478,53,std::to_string(hunting)+" HUNT",1.45f,{1,0.43f,0.36f});
    }
    rect({18,711,964,35},ink);
    text(34,723,"WASD / ARROWS MOVE   G AUTO-SOLVE   ESC PAUSE   WHEEL ZOOM   HOME FIT",1.55f,muted);
    const RGB amber{1,0.79f,0.22f}, alert{1,0.27f,0.23f};
    rect({730,726,15,3},amber);
    text(753,723,"SEARCH",1.55f,amber);
    for (int i=0;i<5;++i) rect({837.0f+3*i,723.0f+3*std::abs(i-2),3,3},alert);
    text(860,723,"HUNT",1.55f,alert);
}

/// Release partially allocated GPU objects while their context is still current.
void UiRenderer::release() {
    if(buffer)glDeleteBuffers(1,&buffer);
    if(vao)glDeleteVertexArrays(1,&vao);
    if(program)glDeleteProgram(program);
    buffer=vao=program=0;
}

/// Allocate a reusable overlay batch using the existing OpenGL 3.3 shader.
UiRenderer::UiRenderer(const MonsterArt& artwork) : art(artwork) {
    try {
        program=create_shader_program();projection=glGetUniformLocation(program,"viewProjection");
        glGenVertexArrays(1,&vao);glGenBuffers(1,&buffer);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(offsetof(Vertex,r)));glEnableVertexAttribArray(1);
        glBindVertexArray(0);
        if(projection<0||glGetError()!=GL_NO_ERROR)throw std::runtime_error("Unable to initialize menu graphics.");
    } catch(...) {release();throw;}
}

/// Destroy the UI before destroying its window/context.
UiRenderer::~UiRenderer() {release();}

/// Draw a complete setup/loading screen or a gameplay HUD and modal overlay.
void UiRenderer::draw(int width,int height,const UiState& ui,const Maze* maze) {
    if(width<=0||height<=0)return;
    glViewport(0,0,width,height);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glDisable(GL_CULL_FACE);
    vertices.clear();
    if(ui.screen==Screen::Setup||ui.screen==Screen::Loading) {
        glClearColor(0.02f,0.028f,0.035f,1);glClear(GL_COLOR_BUFFER_BIT);
        rect({0,0,UI_WIDTH,UI_HEIGHT},ink);
        if(ui.screen==Screen::Setup)setup(ui);
        else {
            icon(470,235,art.knight(),3);
            centered({100,345,800,50},"CARVING YOUR MAZE...",3,gold);
            centered({100,408,800,30},"PREPARING PATHS AND MONSTERS",1.8f,muted);
        }
    } else if(maze) {
        hud(*maze);
        if(ui.screen==Screen::Paused||ui.screen==Screen::Result) {
            const bool paused=ui.screen==Screen::Paused;
            rect({284,224,440,paused?332.0f:396.0f},ink);border({284,224,440,paused?332.0f:396.0f},gold);
            const bool won=maze->outcome==Outcome::Won;
            centered({300,251,400,42},paused?"PAUSED":won?"YOU ESCAPED!":"CAUGHT!",3,won||paused?gold:RGB{1,0.43f,0.36f});
            if(paused)centered({300,305,400,26},"TAKE A BREATHER.",1.8f,muted);
            else {
                std::ostringstream result;result<<std::fixed<<std::setprecision(1)<<maze->elapsed_ms/1000.0<<" SECONDS";
                centered({300,310,400,24},result.str(),2,white);
                centered({300,346,400,24},std::to_string(maze->manual_steps+maze->automatic_steps)+" STEPS",2,muted);
            }
        }
    }
    for(const auto& w:ui.widgets(maze))widget(w,ui);
    UiTransform t(width,height);
    std::array<float,16> matrix{{2*t.scale/width,0,0,0,0,-2*t.scale/height,0,0,0,0,1,0,
                               -1+2*t.x/width,1-2*t.y/height,0,1}};
    glUseProgram(program);glUniformMatrix4fv(projection,1,GL_FALSE,matrix.data());
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(Vertex)),vertices.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,static_cast<GLsizei>(vertices.size()));glBindVertexArray(0);
}
