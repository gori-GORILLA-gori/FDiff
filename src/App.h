#pragma once
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include "DiffEngine.h"

class App{
public:
    App();
    ~App();
    int init(const char* WindowName,int WindowWidth,int WindowHeight);
    void run();
    void cleanup();
    DiffEngine& getEngine() { return engine; }
private:
    static void glfw_error_callback(int error, const char* description);
    GLFWwindow* window = nullptr;
    ImGuiIO* io = nullptr;
    DiffEngine engine;
    float scrollY = 0.0f;
    float scrollX = 0.0f;
    float globalMaxY;
    float globalMaxX;
};