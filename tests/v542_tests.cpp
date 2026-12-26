#include "Tests.hpp"
#include "graphics/Sprites.hpp"
#include "cli/Simulation.hpp"

// V5.4.2 feature regressions: start grace, hearing, searching, interceptors,
// corridor sight, timing-aware solver blocking, generation fallback, guards.

// Long single corridor: row 1 from the entrance to column 29, then down column
// 29 to the exit. Every interior cell is a chokepoint.
Maze corridor_maze(Difficulty d){
    Maze m(31,31,7,nullptr,d);
    for(int c=1;c<=29;++c)m.terrain.grid[m.terrain.id({1,c})]=PATH;
    for(int r=1;r<=29;++r)m.terrain.grid[m.terrain.id({r,29})]=PATH;
    m.terrain.grid[m.terrain.entrance]=PATH;m.terrain.grid[m.terrain.exit_cell]=EXIT;m.rebuild_graph();m.reset_game();return m;
}

void test_start_grace(){
    for(auto d:{Difficulty::Low,Difficulty::Medium,Difficulty::High}){
        Maze m(33,33,11,nullptr,d);m.generate(10);
        std::vector<int> cells;for(const auto& x:m.monsters)cells.push_back(x.cell);
        m.advance_to(30000);
        require(m.outcome==Outcome::Playing&&!m.timer_started&&m.elapsed_ms==0,"idle player at the entrance is never caught before starting");
        for(std::size_t i=0;i<cells.size();++i)require(m.monsters[i].cell==cells[i],"monsters stay frozen before the first input");
        m.set_auto_solve(true);require(m.timer_started,"auto-solve also starts the game");
        m.advance_to(m.now+1000);
        int moved=0;for(std::size_t i=0;i<cells.size();++i)moved+=m.monsters[i].cell!=cells[i];
        require(moved>0,"monsters move once released");
    }
}

void test_hearing_and_per_monster_scent(){
    auto m=open_maze(41,41);m.player=m.terrain.id({20,20});
    m.monsters={monster(0,m.terrain.id({20,10}),NEVER),monster(1,m.terrain.id({1,1}),NEVER)};
    const int radius=m.hearing_radius();
    require(radius==m.settings.hearing_cells+m.settings.hearing_per_100*41/100,"hearing radius scales with map size");
    Millis last_heard=-1;
    for(int i=0;i<16;++i){
        m.advance_to(i*100);m.move_player(0,1);
        if(m.terrain.manhattan(m.monsters[0].cell,m.player)<=radius)last_heard=m.now;
    }
    require(last_heard>0&&last_heard<1500,"player walked out of the first monster's hearing range");
    require(m.monsters[1].state!=MonsterState::Hunting&&m.monsters[1].scent_until==NEVER,"far monster never hears");
    m.advance_to(last_heard+m.settings.scent_ms-1);
    require(m.monsters[0].state==MonsterState::Hunting,"hunt persists until this monster's own scent expires");
    // Keep moving out of range: the player is active but this monster cannot hear.
    for(Millis t=m.now+50;t<last_heard+m.settings.scent_ms;t+=50){m.advance_to(t);m.move_player(t%100?1:-1,0);}
    m.advance_to(last_heard+m.settings.scent_ms);
    require(m.monsters[0].state==MonsterState::Searching,"a monster that stops hearing starts searching while the player keeps moving");
    m.monsters[0].next_move=m.now+1;m.advance_to(m.now+1);
    const auto& searcher = m.monsters[0];
    require(m.terrain.walkable(searcher.target),"a sweep chooses a walkable target");
    auto distances = m.terrain.distance_field(searcher.target);
    int gap = INF_DISTANCE;
    for (int row = searcher.hint.min_row; row <= searcher.hint.max_row; ++row)
        for (int col = searcher.hint.min_col; col <= searcher.hint.max_col; ++col)
            gap = std::min(gap, (*distances)[m.terrain.id({row,col})]);
    require(gap <= std::min<Millis>(SWEEP_SPREAD,(m.now-searcher.clue_at)/180),
            "the suspicion sweep can only expand from a delivered clue along walkable corridors");
}

void test_interceptor_assignment(){
    // Open room (rows 1-13, cols 1-9) whose only way out is a corridor to the exit.
    auto build=[](int player_col){
        Maze m(31,31,3,nullptr,Difficulty::Medium);
        for(int r=1;r<=13;++r)for(int c=1;c<=9;++c)m.terrain.grid[m.terrain.id({r,c})]=PATH;
        for(int c=10;c<=29;++c)m.terrain.grid[m.terrain.id({7,c})]=PATH;
        for(int r=7;r<=29;++r)m.terrain.grid[m.terrain.id({r,29})]=PATH;
        m.terrain.grid[m.terrain.entrance]=PATH;m.terrain.grid[m.terrain.exit_cell]=EXIT;m.rebuild_graph();m.reset_game();
        m.player=m.terrain.id({7,player_col});m.monsters={monster(0,m.terrain.id({7,20}),NEVER),monster(1,m.terrain.id({11,6}),NEVER)};
        m.move_player(0,1);return m;
    };
    auto a=build(2),b=build(3);
    require(a.monsters[0].hint.min_col==b.monsters[0].hint.min_col,"fixtures share one clue area");
    const auto& cutter=a.monsters[0];
    require(cutter.state==MonsterState::Hunting&&cutter.role==MonsterRole::Cutter,"corridor monster is sent to intercept");
    Point t=a.terrain.point(cutter.target);
    require(t.r==7&&t.c>=10&&t.c<=20,"interceptor waits at a chokepoint between the clue and the exit");
    require(!cutter.hint.contains(t),"interception point lies outside the clue area");
    require(a.monsters[1].role==MonsterRole::Chaser,"Medium sends at most one interceptor");
    require(a.monsters[0].target==b.monsters[0].target,"interception uses the clue area, not the exact player cell");
    Maze low(31,31,3,nullptr,Difficulty::Low);
    require(low.settings.cutters==0,"Low never intercepts");
}

void test_corridor_sight(){
    auto setup=[](Difficulty d,int monster_col,bool wall){
        Maze s(31,31,123,nullptr,d);
        for(int r=1;r<s.terrain.rows-1;++r)for(int c=1;c<s.terrain.cols-1;++c)s.terrain.grid[s.terrain.id({r,c})]=PATH;
        s.terrain.grid[s.terrain.entrance]=PATH;s.terrain.grid[s.terrain.exit_cell]=EXIT;
        if(wall)s.terrain.grid[s.terrain.id({10,12})]=WALL;
        s.rebuild_graph();s.reset_game();s.player=s.terrain.id({10,10});
        auto x=monster(0,s.terrain.id({10,monster_col}),10);x.target=s.terrain.id({1,1});x.next_replan=NEVER;s.monsters={x};
        s.set_auto_solve(true);s.set_auto_solve(false);  // start without moving: nobody hears anything
        s.advance_to(10);return s;
    };
    auto seen=setup(Difficulty::High,14,false);
    require(!seen.monsters[0].sighted&&seen.monsters[0].glimpses==1&&seen.monsters[0].cell==seen.terrain.id({10,14})&&
            seen.monsters[0].gaze==2&&seen.monsters[0].scan_until>seen.now,"a first sighting stops and turns toward the player");
    seen.advance_to(10+seen.settings.monster_move_ms*PATROL_PACE_PERCENT/100);
    require(seen.monsters[0].sighted&&seen.monsters[0].state==MonsterState::Hunting,"High monster charges after the notice beat");
    require(seen.monsters[0].target==seen.player||seen.monsters[0].cell==seen.player,"spotting gives the exact cell");
    auto close=setup(Difficulty::High,12,false);close.advance_to(400);
    require(!close.monsters[0].sighted,"a first sighting needs SIGHT_MIN_CELLS of distance");
    require(!setup(Difficulty::High,14,true).monsters[0].sighted,"walls block sight");
    require(!setup(Difficulty::Medium,14,false).monsters[0].sighted,"Medium has no corridor sight");
    // A hunter following clues can also see the player, after the same notice beat.
    Maze h(31,31,123,nullptr,Difficulty::High);
    for(int r=1;r<h.terrain.rows-1;++r)for(int c=1;c<h.terrain.cols-1;++c)h.terrain.grid[h.terrain.id({r,c})]=PATH;
    h.terrain.grid[h.terrain.entrance]=PATH;h.terrain.grid[h.terrain.exit_cell]=EXIT;h.rebuild_graph();h.reset_game();
    h.player=h.terrain.id({10,9});h.monsters={monster(0,h.terrain.id({10,14}),NEVER)};h.move_player(0,1);
    require(h.monsters[0].state==MonsterState::Hunting,"fixture monster heard the move");
    h.monsters[0].next_move=h.now+1;h.advance_to(h.now+1);
    require(!h.monsters[0].sighted&&h.monsters[0].glimpses==1,"a hunter notices the player in view");
    h.advance_to(h.now+h.settings.monster_move_ms);
    require(h.monsters[0].sighted&&h.monsters[0].target==h.player,"a hunter that keeps seeing the player charges");
    // A charge keeps tracking inside SIGHT_MIN_CELLS instead of heading for a stale cell.
    Maze c(31,31,123,nullptr,Difficulty::High);
    for(int r=1;r<c.terrain.rows-1;++r)for(int k=1;k<c.terrain.cols-1;++k)c.terrain.grid[c.terrain.id({r,k})]=PATH;
    c.terrain.grid[c.terrain.entrance]=PATH;c.terrain.grid[c.terrain.exit_cell]=EXIT;c.rebuild_graph();c.reset_game();
    c.player=c.terrain.id({10,12});auto chaser=monster(0,c.terrain.id({10,10}),NEVER);
    chaser.state=MonsterState::Hunting;chaser.sighted=true;chaser.target=c.terrain.id({10,11});chaser.scent_until=NEVER/2;
    chaser.next_replan=NEVER;c.monsters={chaser};c.set_auto_solve(true);c.set_auto_solve(false);
    c.monsters[0].next_move=c.now+1;c.advance_to(c.now+1);
    require(c.monsters[0].sighted&&c.monsters[0].target==c.player,"a charge two cells away retargets the player's current cell");
}

void test_timing_aware_blocking(){
    auto far=corridor_maze();far.player=far.terrain.id({1,2});
    auto x=monster(0,far.terrain.id({20,29}),NEVER);far.monsters={x};
    far.set_auto_solve(true);
    require(!far.overlay_avoids_monsters,"route through a distant monster is shown in amber");
    far.advance_to(40);
    require(far.automatic_steps==1&&far.player==far.terrain.id({1,3}),"a distant monster does not freeze the solver");
    auto near=corridor_maze();near.player=near.terrain.id({1,2});
    near.monsters={monster(0,near.terrain.id({1,10}),NEVER)};near.set_auto_solve(true);near.advance_to(40);
    require(near.automatic_steps==0,"a nearby monster blocking the only route makes the solver wait");
    require(near.auto_boldness()==0,"fresh solver has no loop escalation");
    auto parked=corridor_maze();parked.player=parked.terrain.id({1,2});
    parked.monsters={monster(0,parked.terrain.id({20,29}),NEVER)};parked.set_auto_solve(true);
    for(Millis t=40;t<=AUTO_STATIONARY_MS+200;t+=40)parked.advance_to(t);
    require(parked.player!=parked.terrain.id({1,2}),"solver advanced toward the distant monster");
    int stop=parked.player;parked.advance_to(parked.now+400);
    require(parked.terrain.manhattan(stop,parked.player)<=2,"a parked monster becomes a wall even at a distance");
}

void test_generation_fallback_and_guards(){
    Maze single(31,31,0,nullptr,Difficulty::Low);
    for(int r=1;r<=29;++r)single.terrain.grid[single.terrain.id({r,1})]=PATH;
    for(int c=1;c<=29;++c)single.terrain.grid[single.terrain.id({29,c})]=PATH;
    single.terrain.grid[single.terrain.entrance]=PATH;single.terrain.grid[single.terrain.exit_cell]=EXIT;single.rebuild_graph();
    require(!single.route_diversity_met(),"fixture fails the Low requirement");
    single.add_connections_until_diverse();
    require(single.route_diversity_met(),"fallback always reaches the profile requirement");
    for(int r=0;r<single.terrain.rows;++r)for(int c=0;c<single.terrain.cols;++c)
        if(r==0||c==0||r==single.terrain.rows-1||c==single.terrain.cols-1){
            int u=single.terrain.id({r,c});
            require(u==single.terrain.entrance||u==single.terrain.exit_cell||single.terrain.grid[u]==WALL,"fallback keeps the outer wall");
        }
    require(single.terrain.grid[single.terrain.exit_cell]==EXIT,"fallback preserves the exit");
#ifndef NDEBUG
    auto m=open_maze();m.terrain.grid[m.terrain.id({5,5})]=WALL;bool threw=false;
    try{m.advance_to(10);}catch(const std::logic_error&){threw=true;}
    require(threw,"terrain edits without rebuild_graph() are detected");
    m.rebuild_graph();m.advance_to(10);
#endif
    bool range=false;
    try{parse_number("99999999999999999999999",1000);}catch(const std::runtime_error& e){range=std::string(e.what()).find("out of range")!=std::string::npos;}
    require(range,"huge numbers report a readable range error");
}

void test_bounded_threat_fields(){
    for(unsigned seed:{1u,5u,9u}){
        Maze m(61,61,seed,nullptr);m.generate(0);
        for(int source:{m.terrain.entrance,m.terrain.exit_cell,m.terrain.id({31,31})}){
            if(!m.terrain.walkable(source))continue;
            auto field=m.terrain.local_field(source);
            for(int u=0;u<static_cast<int>(m.terrain.grid.size());++u){
                if(!m.terrain.walkable(u))continue;
                int exact=bfs(m,source,u);
                if(exact<=THREAT_RADIUS)require(field->at(u)==exact,"bounded field is exact within its radius");
                else require(field->at(u)==THREAT_RADIUS+1&&field->at(u)<=exact,"bounded field is a lower bound beyond its radius");
            }
        }
    }
}

void test_searching_eyes(){
    for(int id=0;id<MAX_MONSTERS;++id){
        const auto& sprite=monster_appearance(id).sprite;int eyes=0;
        for(auto row:sprite)for(char pixel:row)eyes+=pixel=='E';
        std::vector<Vertex> calm,searching;
        append_sprite(calm,{5,5},sprite);append_sprite(searching,{5,5},sprite,false,false,0.0f,true);
        int changed=0;for(std::size_t i=0;i<calm.size();++i)changed+=calm[i].g!=searching[i].g;
        require(calm.size()==searching.size()&&changed==eyes*6,"searching changes only the eye pixels");
    }
}

void run_v542() {
    test_start_grace();
    test_hearing_and_per_monster_scent();
    test_interceptor_assignment();
    test_corridor_sight();
    test_timing_aware_blocking();
    test_generation_fallback_and_guards();
    test_bounded_threat_fields();
    test_searching_eyes();
}
