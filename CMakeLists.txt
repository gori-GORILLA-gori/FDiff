cmake_minimum_required(VERSION 3.10)
project(FDiff)

set(CMAKE_CXX_STANDARD 17)

# --- 1. 外部ライブラリの設定 (GLFW) ---
add_subdirectory(external/glfw)

# --- 2. プロジェクト全体のインクルードパス ---
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui")
set(DTL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/dtl")
set(GLFW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/glfw")

# --- 3. ImGuiライブラリの作成 ---
# 毎回ビルドすると長いので、スタティックライブラリとして固める
file(GLOB IMGUI_SOURCES 
    "${IMGUI_DIR}/*.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
)
add_library(imgui_lib STATIC ${IMGUI_SOURCES})
target_include_directories(imgui_lib PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends ${GLFW_DIR}/include)

# --- 4. アプリ本体のロジックライブラリ (Core) ---
# ここに App.cpp や DiffEngine.cpp を追加していく
add_library(fdiff_core STATIC 
    src/App.cpp
    src/DiffEngine.cpp  # あとで追加
)
target_link_libraries(fdiff_core PUBLIC imgui_lib glfw)
target_include_directories(fdiff_core PUBLIC src ${DTL_DIR})

# --- 5. 実行ファイル (Executable) ---
# main.cpp は fdiff_core を叩くだけ
add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} PRIVATE fdiff_core opengl32 dwmapi)

# Windows GUI設定
set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE ON)

# --- 6. Assetsの自動コピー設定 ---
add_custom_command(
    TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
    COMMENT "Copying assets to build directory..."
)