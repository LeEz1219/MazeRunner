#pragma once

#include "graphics/Geometry.hpp"
#include "graphics/MonsterArt.hpp"
#include "ui/UiState.hpp"
#include <GL/glew.h>

// Opaque UI quads share the game's vertex format and shader. The font and icons
// are embedded, so menus require neither a font package nor image asset files.
class UiRenderer {
    MonsterArt art;
    GLuint program=0,vao=0,buffer=0,landscape=0;
    Theme loaded=Theme::Count;
    GLint projection=-1;
    std::vector<Vertex> vertices;
    RGB ink{},panel{},white{},muted{},gold{},edge{},alert{};
    void draw_landscape(Theme theme, UiTransform transform, int height);
    void flush();
    void rect(UiRect box,RGB color);
    void border(UiRect b,RGB color,float thickness=2);
    void text(float x,float y,std::string value,float size,RGB color,bool preserve_case=false);
    void centered(UiRect b,const std::string& label,float size,RGB color);
    void icon(float x,float y,const PixelSprite& sprite,float size,bool hunting=false);
    void widget(const UiWidget& w,const UiState& ui);
    void setup(const UiState& ui);
    void hud(const Maze& maze, Theme theme);
    void release();
public:
    explicit UiRenderer(const MonsterArt& artwork = {});
    UiRenderer(const UiRenderer&)=delete;
    UiRenderer& operator=(const UiRenderer&)=delete;
    ~UiRenderer();
    void draw(int width,int height,const UiState& ui,const Maze* maze=nullptr);
};
