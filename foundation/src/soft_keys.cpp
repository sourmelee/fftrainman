#include "trainman/soft_keys.hpp"

namespace trainman::mui {
const char* soft_key_text(int label, bool english) {
    static const char* const jar[24] = {"", "戻る", "決定", "終了", "ﾒﾆｭｰ", "♪ｵﾌ", "♪<", "♪<<", "♪<<<", "切替", "説明", "情報",
                                        "詳細", "編成", "装備", "全体", "単体", "ｾｰﾌﾞ", "整列", "削除", "送信", "ﾘﾄﾗｲ", "ｻｲﾄへ", ""};
    static const char* const own[24] = {"", "Back", "OK", "Quit", "Menu", "♪Off", "♪<", "♪<<", "♪<<<", "Switch", "Help", "Info",
                                        "Details", "Party", "Equip", "All", "One", "Save", "Sort", "Delete", "Send", "Retry", "Site", ""};
    return label < 0 || label >= 24 ? "" : english ? own[label] : jar[label];
}
}  // namespace trainman::mui
