#include "App.h"

#include <iostream>
#include <string>
#include <filesystem>
#include <algorithm>
#include "PathUtil.h"

#include "imgui_internal.h" // DockBuilderに必要

#include <cstdlib>

void openInExternalApp(const fs::path& path) {
    if (path.empty() || !fs::exists(path)) return;

    std::string p = path.string();
#ifdef _WIN32
    // Windows: startコマンド。パスにスペースがあってもいいようにダブルクォートで囲む
    std::string cmd = "start \"\" \"" + p + "\"";
#elif __APPLE__
    // macOS: openコマンド
    std::string cmd = "open \"" + p + "\"";
#else
    // Linux: xdg-open
    std::string cmd = "xdg-open \"" + p + "\"";
#endif
    std::system(cmd.c_str());
}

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
    std::string fontPath = PathUtil::FromAsset("assets/NotoSansJP-Regular.otf");

    if (PathUtil::Exists(fontPath)) {
        io->Fonts->AddFontFromFileTTF(fontPath.c_str(), 18.0f, NULL, io->Fonts->GetGlyphRangesJapanese());
    }
    else {
        // どこを探してダメだったのか表示できるのでデバッグが捗る
        printf("Font Missing: %s\n", fontPath.c_str());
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

void App::run() {
    ImVec2 lastDisplaySize = ImVec2(0, 0);
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // 1. メインメニューバー
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("File")) {
                if (ImGui::MenuItem("Reload", "Ctrl+R")) { /* engine.reload(); */ }

                ImGui::Separator();

                // 外部アプリで開く
                if (ImGui::BeginMenu("Open in External App")) {
                    if (ImGui::MenuItem(("Left: " + engine.getLeftFileName()).c_str())) {
                        openInExternalApp(engine.getLeftPath());
                    }
                    if (ImGui::MenuItem(("Right: " + engine.getRightFileName()).c_str())) {
                        openInExternalApp(engine.getRightPath());
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("Open Both")) {
                        openInExternalApp(engine.getLeftPath());
                        openInExternalApp(engine.getRightPath());
                    }
                    ImGui::EndMenu();
                }

                ImGui::Separator();
                if (ImGui::MenuItem("Exit", "Alt+F4")) { glfwSetWindowShouldClose(window, true); }
                ImGui::EndMenu();
            }

            // --- 統計表示（既存通り） ---
            float statsWidth = ImGui::CalcTextSize("Add: 000  Del: 000").x + 20.0f;
            ImGui::SetCursorPosX(ImGui::GetWindowWidth() - statsWidth);
            ImGui::TextColored(ImVec4(0.4f, 1.0f, 0.4f, 1.0f), "Add: %d", engine.getAddCount());
            ImGui::SameLine();
            ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Del: %d", engine.getDelCount());

            ImGui::EndMainMenuBar();
        }

        // 2. DockSpace
        ImGuiID dockspace_id = ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

        // 3. ウィンドウサイズ変更を検知して再ドッキング
        ImVec2 currentDisplaySize = io->DisplaySize;
        if (currentDisplaySize.x != lastDisplaySize.x || currentDisplaySize.y != lastDisplaySize.y) {

            // レイアウトを強制再構築
            ImGui::DockBuilderRemoveNode(dockspace_id);
            ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockspace_id, currentDisplaySize);

            ImGuiID dock_id_left, dock_id_right;
            // ここで 0.5f を指定して半分に割る
            dock_id_left = ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Left, 0.5f, nullptr, &dock_id_right);

            // IDを固定したウィンドウ名を指定
            ImGui::DockBuilderDockWindow("###Diff_Left", dock_id_left);
            ImGui::DockBuilderDockWindow("###Diff_Right", dock_id_right);

            ImGui::DockBuilderFinish(dockspace_id);
            lastDisplaySize = currentDisplaySize;
        }

        // レイアウト定数
        const float lineNoWidth = 45.0f;
        const float signWidth = 20.0f;
        const ImU32 borderColor = ImGui::GetColorU32(ImGuiCol_Border);

        // --- スクロール制御 ---
        float deltaY = ImGui::GetIO().MouseWheel;
        float deltaX = ImGui::GetIO().MouseWheelH;
        if (ImGui::GetIO().KeyShift && deltaY != 0.0f) { deltaX = deltaY; deltaY = 0.0f; }

        if (deltaY != 0.0f) {
            scrollY -= deltaY * ImGui::GetTextLineHeightWithSpacing() * 3.0f;
            scrollY = std::clamp(scrollY, 0.0f, globalMaxY);
        }
        if (deltaX != 0.0f) {
            scrollX -= deltaX * 40.0f;
            scrollX = std::clamp(scrollX, 0.0f, globalMaxX);
        }

        float currentFrameMaxY = 0.0f;
        float currentFrameMaxX = 0.0f;

        auto renderDiffWindow = [&](const char* title, const std::vector<DiffLine>& lines, bool isLeft) {
            ImGui::Begin(title);

            const float textPadding = 12.0f;
            const float rowHeight = ImGui::GetTextLineHeightWithSpacing();

            auto getLineBgCol = [](LineType type) -> ImU32 {
                if (type == LineType::Delete)      return IM_COL32(200, 0  , 0  , 40);
                if (type == LineType::Add)         return IM_COL32(0  , 200, 0  , 40);
                if (type == LineType::Change)      return IM_COL32(0  , 100, 255, 40);
                if (type == LineType::Empty)       return IM_COL32(100, 100, 100, 40);
                return 0;
                };

            ImGuiWindowFlags commonFlags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;

            // --- 1. 行番号エリア ---
            ImGui::BeginChild(isLeft ? "L_No" : "R_No", ImVec2(lineNoWidth, 0), false, commonFlags);
            ImGui::SetScrollY(scrollY);
            for (const auto& line : lines) {
                ImU32 bgCol = getLineBgCol(line.type);
                if (bgCol != 0) {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + lineNoWidth, p.y + rowHeight), bgCol);
                }
                if (line.lineNo > 0) ImGui::TextDisabled("%4d", line.lineNo);
                else ImGui::TextUnformatted("");
            }
            ImGui::EndChild();

            ImGui::SameLine(0, 0);
            ImGui::GetWindowDrawList()->AddLine(ImGui::GetCursorScreenPos(), ImVec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y + ImGui::GetContentRegionAvail().y), borderColor);

            // --- 2. 記号エリア ---
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
            ImGui::BeginChild(isLeft ? "L_Sig" : "R_Sig", ImVec2(signWidth, 0), false, commonFlags);
            ImGui::PopStyleVar();
            ImGui::SetScrollY(scrollY);
            for (const auto& line : lines) {
                ImU32 bgCol = getLineBgCol(line.type);
                if (bgCol != 0) {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + signWidth, p.y + rowHeight), bgCol);
                }
                const char* txt = "";
                ImVec4 col = ImVec4(1, 1, 1, 1);
                if (line.type == LineType::Add) { txt = "+"; col = ImVec4(0.2f, 1.0f, 0.2f, 1.0f); }
                if (line.type == LineType::Delete) { txt = "-"; col = ImVec4(1.0f, 0.2f, 0.2f, 1.0f); }
                if (line.type == LineType::Change) { txt = "M"; col = ImVec4(0.2f, 0.6f, 1.0f, 1.0f); }

                if (txt[0] != '\0') {
                    ImGui::SetCursorPosX((signWidth - ImGui::CalcTextSize(txt).x) * 0.5f);
                    ImGui::TextColored(col, "%s", txt);
                }
                else ImGui::TextUnformatted("");
            }
            ImGui::EndChild();

            ImGui::SameLine(0, 0);
            ImGui::GetWindowDrawList()->AddLine(ImGui::GetCursorScreenPos(), ImVec2(ImGui::GetCursorScreenPos().x, ImGui::GetCursorScreenPos().y + ImGui::GetContentRegionAvail().y), borderColor);

            // --- 3. 空の列 (パディングエリア) ---
            ImGui::SameLine(0, 0);
            ImGui::BeginChild(isLeft ? "L_Pad" : "R_Pad", ImVec2(textPadding, 0), false, commonFlags);
            ImGui::SetScrollY(scrollY);
            for (const auto& line : lines) {
                ImU32 bgCol = getLineBgCol(line.type);
                if (bgCol != 0) {
                    ImVec2 p = ImGui::GetCursorScreenPos();
                    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + textPadding, p.y + rowHeight), bgCol);
                }
                ImGui::TextUnformatted("");
            }
            ImGui::EndChild();

            ImGui::SameLine(0, 0);

            // --- 4. テキストエリア (InputTextによる範囲選択・コピー) ---
            ImGuiWindowFlags textFlags = ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
            ImGui::BeginChild(isLeft ? "L_Txt" : "R_Txt", ImVec2(0, 0), false, textFlags);
            if (deltaY != 0.0f || deltaX != 0.0f) {
                if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows)) {
                    ImGui::SetWindowFocus(nullptr); // フォーカスを外す
                }
            }
            // スクロール同期
            if (ImGui::IsWindowFocused() && ImGui::IsAnyItemActive()) {
                scrollY = ImGui::GetScrollY();
                scrollX = ImGui::GetScrollX();
            }
            else {
                ImGui::SetScrollY(scrollY);
                ImGui::SetScrollX(scrollX);
            }

            // 横幅の最大値を計測するための変数
            float maxLineMaxWidth = ImGui::GetWindowWidth();

            for (int i = 0; i < (int)lines.size(); ++i) {
                ImU32 bgCol = getLineBgCol(lines[i].type);
                ImVec2 p = ImGui::GetCursorScreenPos();

                // 文字列の実際の長さを計算（横スクロールの限界値を決める）
                float textWidth = ImGui::CalcTextSize(lines[i].text.c_str()).x;
                maxLineMaxWidth = std::max(maxLineMaxWidth, textWidth + textPadding * 2.0f);

                // 背景塗り（とりあえず現在の表示幅分を塗る）
                if (bgCol != 0) {
                    float drawWidth = std::max(ImGui::GetContentRegionAvail().x, ImGui::GetScrollMaxX() + ImGui::GetWindowWidth());
                    ImGui::GetWindowDrawList()->AddRectFilled(p, ImVec2(p.x + drawWidth, p.y + rowHeight), bgCol);
                }

                // --- InputTextによるテキスト選択 ---
                // IDをユニークにし、ReadOnlyで編集不可にする
                char label[64]; sprintf(label, "##edit_%s_%d", isLeft ? "L" : "R", i);

                // 背景を透過させ、枠線を消すためのスタイル調整
                ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(0, 0, 0, 0));
                ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(0, 0, 0, 0));
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));

                // 編集用バッファ（読み取り専用なのでconst_castで渡しても安全）
                char* buf = const_cast<char*>(lines[i].text.c_str());
                ImGui::SetNextItemWidth(std::max(ImGui::GetContentRegionAvail().x, textWidth + 10.0f));

                ImGui::InputText(label, buf, lines[i].text.size() + 1,
                    ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_NoHorizontalScroll);

                ImGui::PopStyleVar();
                ImGui::PopStyleColor(2);
            }

            // 計測した最大幅をフレームの最大値に反映
            currentFrameMaxY = std::max(currentFrameMaxY, ImGui::GetScrollMaxY());
            currentFrameMaxX = std::max(currentFrameMaxX, maxLineMaxWidth - ImGui::GetWindowWidth());

            ImGui::EndChild();

            ImGui::End();
            };

        // 名前を "ファイル名 ### 固定ID" にすることで、IDを維持しつつ表示をファイル名に変える
        std::string titleL = engine.getLeftFileName() + "###Diff_Left";
        std::string titleR = engine.getRightFileName() + "###Diff_Right";

        renderDiffWindow(titleL.c_str(), engine.getLeftLines(), true);
        renderDiffWindow(titleR.c_str(), engine.getRightLines(), false);

        globalMaxY = currentFrameMaxY;
        globalMaxX = currentFrameMaxX;

        // レンダリング処理
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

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