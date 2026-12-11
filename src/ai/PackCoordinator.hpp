#pragma once

#include "ai/Monster.hpp"
#include "maze/MazeGraph.hpp"

void set_duty(Monster& m, PackDuty duty, Millis now);
void coordinate_pack(std::vector<Monster>& monsters, const MazeGraph& terrain, bool backstage, Millis now);
