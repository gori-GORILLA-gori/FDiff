#include "App.h"

#include <iostream>
#include <string>
#include <filesystem>

void App::glfw_error_callback(int error, const char* description) {
    fprintf(stderr, "Glfw Error %d: %s\n", error, description);
}
App::App(){
}
App::~App(){
    cleanup();
}
int App::init(const char* WindowName,int WindowWidth,int WindowHeight){
        
    // 1. GLFW初期化
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) return 1;

    // OpenGL 3.0 + GLSL 130
    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    // ウィンドウ作成
    window = glfwCreateWindow(WindowWidth, WindowHeight, WindowName, NULL, NULL);
    if (window == NULL) return 1;
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // V-Sync 有効

    // 2. ImGuiコンテキスト初期化
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    io = &ImGui::GetIO();
    
    // 日本語フォントの読み込み
    // assets/NotoSansJP-Regular.otf はビルドディレクトリにコピーされている前提
    if (std::filesystem::exists("assets/NotoSansJP-Regular.otf")) {
        io->Fonts->AddFontFromFileTTF("assets/NotoSansJP-Regular.otf", 18.0f, NULL, io->Fonts->GetGlyphRangesJapanese());
    }
    else {
        // フォントがない場合のフォールバック（デフォルト）
        io->Fonts->AddFontDefault();
    }

    // --- ドッキング有効化 ---
    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io->ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io->ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    // スタイル設定（好みでDark/Light）
    ImGui::StyleColorsDark();

    // 3. バックエンドの初期化
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    return 0;
}
void App::run(){
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // フレーム開始
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // --- 全画面ドッキングの土台 (DockSpace) ---
        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
        
        ImGui::Begin("Debug");
        ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io->Framerate, io->Framerate);
        ImGui::End();

        // 共通変数
        const float lineNoWidth = 45.0f; // 行番号エリアの幅

        // --- 1. 左ウィンドウ (Original) ---
        ImGui::Begin("Original");

        // 縦同期のメイン取得（フォーカスかホバー時）
        if (ImGui::IsWindowFocused() || (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0)) {
            scrollY = ImGui::GetScrollY();
        }
        ImGui::SetScrollY(scrollY);

        // --- [左] 行番号エリア ---
        ImGui::BeginChild("LineNoL", ImVec2(lineNoWidth, 0), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::SetScrollY(scrollY);
        for (const auto& line : engine.getLeftLines()) {
            if (line.lineNo > 0) ImGui::TextDisabled("%4d", line.lineNo);
            else ImGui::TextUnformatted("");
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // --- [左] テキストエリア ---
        ImGui::BeginChild("TextL", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (ImGui::IsWindowFocused() || (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0)) {
            scrollY = ImGui::GetScrollY();
            scrollX = ImGui::GetScrollX();
        }
        ImGui::SetScrollY(scrollY);
        ImGui::SetScrollX(scrollX);

        for (const auto& line : engine.getLeftLines()) {
            ImVec2 pos = ImGui::GetCursorScreenPos();
            // 背景色決定
            ImU32 col = 0;
            if (line.type == LineType::Delete) col = IM_COL32(200, 0, 0, 80);
            else if (line.type == LineType::Change) col = IM_COL32(0, 100, 200, 80);

            if (col != 0) {
                // GetWindowWidth()より大きい幅を塗ることでスクロール先まで色を維持
                float drawWidth = std::max(ImGui::GetContentRegionAvail().x, 2000.0f);
                ImGui::GetWindowDrawList()->AddRectFilled(pos, ImVec2(pos.x + drawWidth, pos.y + ImGui::GetTextLineHeightWithSpacing()), col);
            }
            ImGui::TextUnformatted(line.text.c_str());
        }
        ImGui::EndChild();
        ImGui::End();


        // --- 2. 右ウィンドウ (Modified) ---
        ImGui::Begin("Modified");

        // 縦同期
        if (ImGui::IsWindowFocused() || (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0)) {
            scrollY = ImGui::GetScrollY();
        }
        ImGui::SetScrollY(scrollY);

        // --- [右] 行番号エリア ---
        ImGui::BeginChild("LineNoR", ImVec2(lineNoWidth, 0), false, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::SetScrollY(scrollY);
        for (const auto& line : engine.getRightLines()) {
            if (line.lineNo > 0) ImGui::TextDisabled("%4d", line.lineNo);
            else ImGui::TextUnformatted("");
        }
        ImGui::EndChild();

        ImGui::SameLine();

        // --- [右] テキストエリア ---
        ImGui::BeginChild("TextR", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar);
        if (ImGui::IsWindowFocused() || (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel != 0)) {
            scrollY = ImGui::GetScrollY();
            scrollX = ImGui::GetScrollX(); // 横も同期
        }
        ImGui::SetScrollY(scrollY);
        ImGui::SetScrollX(scrollX);

        for (const auto& line : engine.getRightLines()) {
            ImVec2 pos = ImGui::GetCursorScreenPos();
            ImU32 col = 0;
            if (line.type == LineType::Add) col = IM_COL32(0, 200, 0, 80);
            else if (line.type == LineType::Change) col = IM_COL32(0, 100, 200, 80);

            if (col != 0) {
                float drawWidth = std::max(ImGui::GetContentRegionAvail().x, 2000.0f);
                ImGui::GetWindowDrawList()->AddRectFilled(pos, ImVec2(pos.x + drawWidth, pos.y + ImGui::GetTextLineHeightWithSpacing()), col);
            }
            ImGui::TextUnformatted(line.text.c_str());
        }
        ImGui::EndChild();
        ImGui::End();


        // 4. レンダリング
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f); // 背景色（クリア）
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // マルチビューポートの更新（メインウィンドウの外に子ウィンドウを出せるようにする）
        if (io->ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            GLFWwindow* backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_current_context);
        }

        glfwSwapBuffers(window);
    }

}
void App::cleanup() {
    if (window) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        window = nullptr;
    }
}