#include "DiffEngine.h"
#include <dtl/dtl.hpp>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <vector>
#include <sstream>

// レーベンシュタイン距離の計算（変更なし）
int DiffEngine::levenshtein_distance(const std::string& s1, const std::string& s2) {
    size_t len1 = s1.size(), len2 = s2.size();
    std::vector<std::vector<int>> dp(len1 + 1, std::vector<int>(len2 + 1));

    for (int i = 0; i <= len1; i++) dp[i][0] = i;
    for (int j = 0; j <= len2; j++) dp[0][j] = j;

    for (int i = 1; i <= len1; i++) {
        for (int j = 1; j <= len2; j++) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            dp[i][j] = std::min({ dp[i - 1][j] + 1,
                                 dp[i][j - 1] + 1,
                                 dp[i - 1][j - 1] + cost });
        }
    }
    return dp[len1][len2];
}

// 引数を fs::path に変更し、統計処理を追加
bool DiffEngine::compareFiles(const fs::path& pathA, const fs::path& pathB) {
    // 1. パスの保存
    leftPath = pathA;
    rightPath = pathB;

    auto linesA = loadFile(pathA);
    auto linesB = loadFile(pathB);
    dtl::Diff<std::string> diff(linesA, linesB);
    diff.compose();

    auto ses = diff.getSes().getSequence();
    clear();

    int leftCounter = 1;
    int rightCounter = 1;

    for (size_t i = 0; i < ses.size(); ) {
        std::vector<std::string> delBuffer;
        std::vector<std::string> addBuffer;

        while (i < ses.size() &&
            (ses[i].second.type == dtl::SES_DELETE || ses[i].second.type == dtl::SES_ADD)) {
            if (ses[i].second.type == dtl::SES_DELETE) {
                delBuffer.push_back(ses[i].first);
            }
            else {
                addBuffer.push_back(ses[i].first);
            }
            i++;
        }

        if (!delBuffer.empty() || !addBuffer.empty()) {
            size_t d = 0;
            size_t a = 0;

            auto get_sim = [&](const std::string& s1, const std::string& s2) {
                int dist = levenshtein_distance(s1, s2);
                int maxLen = std::max((int)s1.size(), (int)s2.size());
                return (maxLen == 0) ? 1.0f : 1.0f - ((float)dist / maxLen);
                };

            while (d < delBuffer.size() || a < addBuffer.size()) {
                if (d < delBuffer.size() && a < addBuffer.size()) {
                    float s_curr = get_sim(delBuffer[d], addBuffer[a]);
                    float s_skip_a = (a + 1 < addBuffer.size()) ? get_sim(delBuffer[d], addBuffer[a + 1]) : -1.0f;
                    float s_skip_d = (d + 1 < delBuffer.size()) ? get_sim(delBuffer[d + 1], addBuffer[a]) : -1.0f;
                    float s_next = (d + 1 < delBuffer.size() && a + 1 < addBuffer.size())
                        ? get_sim(delBuffer[d + 1], addBuffer[a + 1]) : -1.0f;

                    if (s_skip_a > s_curr && s_skip_a > s_next && s_skip_a > s_skip_d) {
                        leftLines.push_back({ "", LineType::Empty, 0 });
                        rightLines.push_back({ addBuffer[a++], LineType::Add, rightCounter++ });
                    }
                    else if (s_skip_d > s_curr && s_skip_d > s_next) {
                        leftLines.push_back({ delBuffer[d++], LineType::Delete, leftCounter++ });
                        rightLines.push_back({ "", LineType::Empty, 0 });
                    }
                    else {
                        if (s_curr > 0.4f) {
                            leftLines.push_back({ delBuffer[d++], LineType::Change, leftCounter++ });
                            rightLines.push_back({ addBuffer[a++], LineType::Change, rightCounter++ });
                        }
                        else {
                            leftLines.push_back({ delBuffer[d++], LineType::Delete, leftCounter++ });
                            rightLines.push_back({ addBuffer[a++], LineType::Add, rightCounter++ });
                        }
                    }
                }
                else if (d < delBuffer.size()) {
                    leftLines.push_back({ delBuffer[d++], LineType::Delete, leftCounter++ });
                    rightLines.push_back({ "", LineType::Empty, 0 });
                }
                else if (a < addBuffer.size()) {
                    leftLines.push_back({ "", LineType::Empty, 0 });
                    rightLines.push_back({ addBuffer[a++], LineType::Add, rightCounter++ });
                }
            }
        }
        else if (i < ses.size()) {
            const std::string& text = ses[i].first;
            leftLines.push_back({ text, LineType::Common, leftCounter++ });
            rightLines.push_back({ text, LineType::Common, rightCounter++ });
            i++;
        }
    }

    // --- 統計の集計 ---
    addCount = 0;
    delCount = 0;
    auto ses_raw = diff.getSes().getSequence();
    for (const auto& item : ses_raw) {
        if (item.second.type == dtl::SES_ADD) addCount++;
        else if (item.second.type == dtl::SES_DELETE) delCount++;
    }

    return true;
}
#include <codecvt> // Windows/旧標準での変換に必要
#include <locale>

std::vector<std::string> DiffEngine::loadFile(const fs::path& path) {
    std::vector<std::string> lines;
    std::ifstream ifs(path, std::ios::binary); // バイナリモードで開く
    if (!ifs) return lines;

    // ファイルサイズ取得
    auto size = fs::file_size(path);
    std::vector<unsigned char> buffer(size);
    ifs.read(reinterpret_cast<char*>(buffer.data()), size);

    if (size < 2) { // 短すぎるファイル
        return lines;
    }

    // --- UTF-16 LE (FF FE) の判定 ---
    if (buffer[0] == 0xFF && buffer[1] == 0xFE) {
        // UTF-16LE から UTF-8 への変換
        // 本来 wstring_convert は非推奨になりつつありますが、現状最も手軽です
        std::wstring_convert<std::codecvt_utf8_utf16<wchar_t>, wchar_t> convert;
        const char16_t* p16 = reinterpret_cast<const char16_t*>(buffer.data() + 2); // BOM飛ばし
        size_t len16 = (size - 2) / 2;

        std::wstring wstr(reinterpret_cast<const wchar_t*>(p16), len16);
        std::string utf8str = convert.to_bytes(wstr);

        // 文字列を改行で分割して vector に入れる
        std::stringstream ss(utf8str);
        std::string tmp;
        while (std::getline(ss, tmp)) {
            // Windows特有の \r を除去
            if (!tmp.empty() && tmp.back() == '\r') tmp.pop_back();
            lines.push_back(tmp);
        }
    }
    // --- UTF-8 BOM (EF BB BF) ---
    else if (size >= 3 && buffer[0] == 0xEF && buffer[1] == 0xBB && buffer[2] == 0xBF) {
        std::string utf8str(reinterpret_cast<char*>(buffer.data() + 3), size - 3);
        std::stringstream ss(utf8str);
        std::string tmp;
        while (std::getline(ss, tmp)) {
            if (!tmp.empty() && tmp.back() == '\r') tmp.pop_back();
            lines.push_back(tmp);
        }
    }
    // --- それ以外（UTF-8 BOMなし or Shift-JISなど） ---
    else {
        std::string rawstr(reinterpret_cast<char*>(buffer.data()), size);
        std::stringstream ss(rawstr);
        std::string tmp;
        while (std::getline(ss, tmp)) {
            if (!tmp.empty() && tmp.back() == '\r') tmp.pop_back();
            lines.push_back(tmp);
        }
    }

    return lines;
}
void DiffEngine::clear() {
    leftLines.clear();
    rightLines.clear();
    addCount = 0;
    delCount = 0;
}