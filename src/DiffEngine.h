#pragma once
#include <string>
#include <vector>
#include <filesystem>

namespace fs = std::filesystem;

enum class LineType { 
    Common, // 変更なし
    Add,    // 新規追加
    Delete, // 削除
    Change, // 書き換え（左と右で内容が違う）
    Empty   // 差分調整用の空行
};

struct DiffLine {
    std::string text;
    LineType type = LineType::Common;
    int lineNo = 0;
};
class DiffEngine {
public:
    DiffEngine() = default;
    ~DiffEngine() = default;

    bool compareFiles(const fs::path& pathA, const fs::path& pathB);
    void clear();
    const std::vector<DiffLine>& getLeftLines() const { return leftLines; }
    const std::vector<DiffLine>& getRightLines() const { return rightLines; }
    size_t getLineCount() const { return leftLines.size(); }
    std::string getLeftFileName() const { return leftPath.filename().string(); }
    std::string getRightFileName() const { return rightPath.filename().string(); }
    fs::path getLeftPath() const { return leftPath; }
    fs::path getRightPath() const { return rightPath; }
    int getAddCount() const { return addCount; }
    int getDelCount() const { return delCount; }
private:
    fs::path leftPath;
    fs::path rightPath;
    std::vector<DiffLine> leftLines;
    std::vector<DiffLine> rightLines;
    int addCount = 0;
    int delCount = 0;
    std::vector<std::string> loadFile(const fs::path& path);
    int levenshtein_distance(const std::string& s1, const std::string& s2);
};