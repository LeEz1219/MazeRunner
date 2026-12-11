#pragma once

#include "simulation/Maze.hpp"
#include <algorithm>
#include <cmath>
#include <queue>
#include <set>
#include <sstream>
#include <stdexcept>

extern int checks;
void require(bool value,const char* label);
Maze open_maze(int rows=31,int cols=31,std::ostream* logs=nullptr);
Monster monster(int id,int cell,Millis next=140);
bool astar(const Maze& m,int start,int goal,std::vector<int>& path,const std::vector<int>& blocked={});
void check_overlay(const Maze& m);
int bfs(const Maze&m,int start,int goal,const std::vector<int>&blocked={});
std::string snapshot(const Maze&m);
void run_feedback();
void oscillate(Maze& m,Millis until);
void run_director();
Maze fixture(Difficulty d,int rows=51,int cols=51);
void run_difficulty();
void run_visual();
Maze corridor_maze(Difficulty d=Difficulty::Medium);
void run_v542();
void run_v543a();
void run_stalker();
void run_ui();
