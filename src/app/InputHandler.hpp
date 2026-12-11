#pragma once

#include <utility>

struct GLFWwindow;

std::pair<float,float> ui_cursor(GLFWwindow* window);
void key_callback(GLFWwindow* window,int key,int,int action,int mods);
void character_callback(GLFWwindow* window,unsigned int codepoint);
void mouse_callback(GLFWwindow* window,int button,int action,int);
void scroll_callback(GLFWwindow* window,double,double dy);
void focus_callback(GLFWwindow* window,int focused);
