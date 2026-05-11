#include "DiffEngine.h"
#include <dtl/dtl.hpp>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <vector>

int DiffEngine::levenshtein_distance(const std::string& s1, const std::string& s2) {
    size_t len1 = s1.size(), len2 = s2.size();
    std::vector<std::vector<int>> dp(len1 + 1, std::vector<int>(len2 + 1));

    for (int i = 0; i <= len1; i++) dp[i][0] = i;
    for (int j = 0; j <= len2; j++) dp[0][j] = j;

    for (int i = 1; i <= len1; i++) {
        for (int j = 1; j <= len2; j++) {
            int cost = (s1[i - 1] == s2[j - 1]) ? 0 : 1;
            dp[i][j] = std::min({ dp[i - 1][j] + 1,      // 削除
                                 dp[i][j - 1] + 1,      // 挿入
                                 dp[i - 1][j - 1] + cost }); // 置換
        }
    }
    return dp[len1][len2];
}


bool DiffEngine::compareFiles(const std::string& pathA, const std::string& pathB) {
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

        // 2. 溜まった差分ブロックを「整列」させながら書き出し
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
                    // 全パターンのスコアを算出
                    float s_curr = get_sim(delBuffer[d], addBuffer[a]);
                    float s_skip_a = (a + 1 < addBuffer.size()) ? get_sim(delBuffer[d], addBuffer[a + 1]) : -1.0f;
                    float s_skip_d = (d + 1 < delBuffer.size()) ? get_sim(delBuffer[d + 1], addBuffer[a]) : -1.0f;
                    float s_next = (d + 1 < delBuffer.size() && a + 1 < addBuffer.size())
                        ? get_sim(delBuffer[d + 1], addBuffer[a + 1]) : -1.0f;

                    // 【判定1】右挿入が最も有力な場合 (d, a+1 が最強)
                    if (s_skip_a > s_curr && s_skip_a > s_next && s_skip_a > s_skip_d) {
                        // 自分(d)は次(a+1)と結ばれたがっている。今の a は「邪魔者」なので単独挿入。
                        leftLines.push_back({ "", LineType::Empty, 0 });
                        rightLines.push_back({ addBuffer[a++], LineType::Add, rightCounter++ });
                    }
                    // 【判定2】左削除が最も有力な場合 (d+1, a が最強)
                    else if (s_skip_d > s_curr && s_skip_d > s_next) {
                        // 相棒(a)は次(d+1)と結ばれたがっている。今の d は単独削除。
                        leftLines.push_back({ delBuffer[d++], LineType::Delete, leftCounter++ });
                        rightLines.push_back({ "", LineType::Empty, 0 });
                    }
                    // 【判定3】今のペア(d, a)が最強、または「次のペア(d+1, a+1)」を見据えて今を結ぶべき場合
                    else {
                        // Change か AddDelete かを確認して出力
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
    return true;
}

std::vector<std::string> DiffEngine::loadFile(const std::string& path) {
	std::vector<std::string> lines;
	std::ifstream ifs(path);
	if (!ifs) return lines;

    // 先頭3バイトを覗き見
    unsigned char bom[3] = { 0 };
    ifs.read(reinterpret_cast<char*>(bom), 3);

    // UTF-8 BOM (EF BB BF) かチェック
    if (bom[0] == 0xEF && bom[1] == 0xBB && bom[2] == 0xBF) {
        // BOMあり：そのまま（すでに3バイト進んでいる）
    }
    else {
        // BOMなし：ファイルの先頭（0）に戻る
        ifs.clear(); // readで終端に達した可能性に備えてクリア
        ifs.seekg(0, std::ios::beg);
    }

	std::string line;
	while (std::getline(ifs, line)) {
		lines.push_back(line);
	}
	return lines;
}
void DiffEngine::clear() {
	leftLines.clear();
	rightLines.clear();
}