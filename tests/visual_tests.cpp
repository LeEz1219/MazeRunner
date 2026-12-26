#include "Tests.hpp"
#include "graphics/Geometry.hpp"
#include "graphics/Sprites.hpp"

void test_geometry_and_projection(){
    for(auto dims:std::vector<std::pair<int,int>>{{30,30},{33,33},{63,63},{31,101},{101,31},{125,125}}){
        Maze m(dims.first,dims.second,42,nullptr);m.generate(3);
        auto expected=m;
        const auto& map=m.terrain;
        const auto tiles=build_tile_map(m);
        require(tiles.size()==map.grid.size()*4,"exactly one RGBA texel per cell");
        require(tiles==build_tile_map(m),"camera and redraws cannot shuffle tiles");
        require(tiles[4*map.exit_cell+2]==7 && build_tile_map(m,false)[4*map.exit_cell+2]==0,
                "custom exit replaces the themed gate");
        int fixtures=0,details=0;
        for(int u=0;u<int(map.grid.size());++u){
            const Point p=map.point(u);
            const bool wall=!map.walkable(u);
            const auto differs=[&](int r,int c){
                const int v=map.id({r,c});
                return wall!=(v>=0 && map.grid[v]==WALL);
            };
            const int mask=differs(p.r-1,p.c)+2*differs(p.r,p.c+1)+
                           4*differs(p.r+1,p.c)+8*differs(p.r,p.c-1);
            require(tiles[4*u]==mask,"clockwise wall and floor edges match the atlas");
            require(tiles[4*u+1]/8==(wall?0:1),"tile selects the correct material band");
            int object=tiles[4*u+2];
            if(object==1 || object==2){
                require(wall && (mask&4),"fixtures face south over a floor or outer edge");
                ++fixtures;
            } else if(object>=3 && object<=6){
                require(wall,"wall details never obscure the path");
                ++details;
            } else require(object==0 || (object==7 && u==map.exit_cell),"unknown tile object");
        }
        require(fixtures>0 && details>0,"board carries both fixtures and wall details");
        for(auto viewport:std::vector<std::pair<int,int>>{{1200,900},{1600,600},{600,1000}}){
            auto a=scene_projection(m,viewport.first,viewport.second);
            require(std::abs(a[0]*viewport.first-a[9]*viewport.second/VIEW_SIN)<0.01,"horizontal and camera-vertical scales preserve aspect");
            for(float x:{0.0f,float(map.cols)})for(float y:{-10.0f/24,map.rows+6.0f/24})
                require(std::abs(a[0]*x+a[12])<=1 && std::abs(a[5]*y+a[13])<=1 &&
                        std::abs(a[6]*y+a[14])<1,"fit includes raised caps and overhanging details");
        }
        std::vector<Vertex> actors;
        std::vector<const PixelSprite*> sprites{&KNIGHT_SPRITE,&EXIT_SPRITE};
        for(const auto& appearance:MONSTER_APPEARANCES) sprites.push_back(&appearance.sprite);
        for(const auto*s:sprites){
            actors.clear();append_sprite(actors,m.terrain.point(m.player),*s);
            require(actors.size()>100&&actors.size()<20*20*6,"sprite is detailed and has transparent pixels");
            for(const auto&v:actors)require(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z),"sprite coordinates finite");
        }
        std::vector<Vertex> route;m.set_auto_solve(true);append_route(route,m,{0.2f,0.7f,1},24);
        require(route.size()==(m.solution_overlay.size()-1)*12,"every full-route segment receives glow and center line");
        expected.set_auto_solve(true);m.advance_to(5000);expected.advance_to(5000);
        require(snapshot(m)==snapshot(expected),"tile and sprite generation consume no gameplay RNG");
    }
    auto m=fixture(Difficulty::Low);bool threw=false;
    try{scene_projection(m,0,100);}catch(const std::invalid_argument&){threw=true;}
    require(threw,"zero-size projection rejected before division");
}

void test_distinct_monster_silhouettes(){
    require(MONSTER_APPEARANCES.size()>=MAX_MONSTERS,"every supported monster has its own variant");
    std::set<std::string> silhouettes,names;
    for(int id=0;id<MAX_MONSTERS;++id){
        const auto& appearance=monster_appearance(id);
        std::string silhouette;int eyes=0;
        for(auto row:appearance.sprite)for(char pixel:row){silhouette+=pixel=='.'?'.':'#';eyes+=pixel=='E';}
        require(silhouettes.insert(silhouette).second,"each spawn has a different silhouette, not just a recolor");
        require(names.insert(std::string(appearance.name)).second,"each variant has a unique name");
        require(eyes>0,"all variants retain visible patrol/hunting eyes");
        std::vector<Vertex> normal,mirrored,hunting;
        append_sprite(normal,{5,5},appearance.sprite);
        append_sprite(mirrored,{5,5},appearance.sprite,true);
        append_sprite(hunting,{5,5},appearance.sprite,false,true);
        require(normal.size()==mirrored.size()&&normal.size()==hunting.size(),"facing and hunt state preserve silhouette geometry");
        int changed=0;
        for(std::size_t i=0;i<normal.size();++i)changed+=normal[i].g!=hunting[i].g;
        require(changed==eyes*6,"hunting changes only the eye pixels");
    }
    for(auto difficulty:{Difficulty::Low,Difficulty::Medium,Difficulty::High}){
        Maze m(31,31,42,nullptr,difficulty);m.generate(MAX_MONSTERS);
        std::set<const PixelSprite*> appearances;
        for(const auto& monster:m.monsters)appearances.insert(&monster_appearance(monster.id).sprite);
        require(m.monsters.size()==MAX_MONSTERS&&appearances.size()==MAX_MONSTERS,"ten-monster games spawn ten different appearances");
    }
}

void run_visual() {
    test_geometry_and_projection();
    test_distinct_monster_silhouettes();
}
