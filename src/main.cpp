#include <string>
#include "App.h"

int main(int argc, char* argv[]) {
    // 0. 引数取得
    std::string fileA = (argc > 1) ? argv[1] : "None";
    std::string fileB = (argc > 2) ? argv[2] : "None";

    std::string title = "FDiff - DiffTool";

    App app;
    if (app.init(title.c_str(),1280,720) == 0){
        app.getEngine().compareFiles("file_a.txt", "file_b.txt");
        app.run();
    }
    app.cleanup();
    return 0;
}

#ifdef _WIN32
#include <windows.h>

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
    return main(__argc, __argv); 
}
#endif