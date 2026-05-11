#pragma once
#include <string>
#include <vector>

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

    bool compareFiles(const std::string& pathA, const std::string& pathB);
    void clear();
    const std::vector<DiffLine>& getLeftLines() const { return leftLines; }
    const std::vector<DiffLine>& getRightLines() const { return rightLines; }
    size_t getLineCount() const { return leftLines.size(); }
private:
    std::vector<DiffLine> leftLines;
    std::vector<DiffLine> rightLines;
    std::vector<std::string> loadFile(const std::string& path);
    int levenshtein_distance(const std::string& s1, const std::string& s2);
};