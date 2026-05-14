#pragma once

#include <filesystem>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#elif __APPLE__
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#include <limits.h>
#endif

namespace PathUtil {

    namespace fs = std::filesystem;

    /**
     * @brief 実行ファイルが存在するディレクトリの絶対パスを取得する
     */
    inline fs::path GetExecutableDir() {
        static fs::path cached_path;
        if (!cached_path.empty()) return cached_path;

#ifdef _WIN32
        wchar_t buffer[MAX_PATH];
        GetModuleFileNameW(NULL, buffer, MAX_PATH);
        cached_path = fs::path(buffer).parent_path();
#elif __APPLE__
        char buffer[1024];
        uint32_t size = sizeof(buffer);
        if (_NSGetExecutablePath(buffer, &size) == 0) {
            cached_path = fs::path(buffer).parent_path();
        }
#else
        char buffer[PATH_MAX];
        ssize_t count = readlink("/proc/self/exe", buffer, PATH_MAX);
        if (count != -1) {
            cached_path = fs::path(std::string(buffer, count)).parent_path();
        }
#endif
        return cached_path;
    }

    /**
     * @brief 実行ファイルからの相対パスを絶対パスに変換する
     */
    inline std::string FromAsset(const std::string& relative_path) {
        fs::path full_path = GetExecutableDir() / relative_path;
        // ImGuiなどのC-API向けにstringで返す
        return full_path.string();
    }

    /**
     * @brief ファイルが存在するかチェック（デバッグ用ログ出力付きにしても良い）
     */
    inline bool Exists(const std::string& path) {
        return fs::exists(path);
    }
}