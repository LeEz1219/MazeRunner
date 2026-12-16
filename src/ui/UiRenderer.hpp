#pragma once

#include "graphics/Geometry.hpp"
#include "graphics/MonsterArt.hpp"
#include "ui/UiState.hpp"
#include <GL/glew.h>

// Opaque UI quads share the game's vertex format and shader. The font and icons
// are embedded, so menus require neither a font package nor image asset files.
class UiRenderer {
    MonsterArt art;
    GLuint program=0,vao=0,buffer=0;
    GLint projection=-1;
    std::vector<Vertex> vertices;
    const RGB ink{0.055f,0.07f,0.085f}, panel{0.085f,0.105f,0.125f};
    const RGB white{0.92f,0.92f,0.86f},muted{0.56f,0.62f,0.66f},gold{0.87f,0.71f,0.39f};
    void rect(UiRect box,RGB color);
    void border(UiRect b,RGB color,float thickness=2);
    void text(float x,float y,std::string value,float size,RGB color,bool preserve_case=false);
    void centered(UiRect b,const std::string& label,float size,RGB color);
    void icon(float x,float y,const PixelSprite& sprite,float size,bool hunting=false);
    void widget(const UiWidget& w,const UiState& ui);
    void setup(const UiState& ui);
    void hud(const Maze& maze);
    void release();
public:
    explicit UiRenderer(const MonsterArt& artwork = {});
    UiRenderer(const UiRenderer&)=delete;
    UiRenderer& operator=(const UiRenderer&)=delete;
    ~UiRenderer();
    void draw(int width,int height,const UiState& ui,const Maze* maze=nullptr);
};
