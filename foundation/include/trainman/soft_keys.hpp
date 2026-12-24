#pragma once
// The soft key labels (class_20.method_1060): each screen names a left and a right label every
// frame it runs, -1 leaving one as it is; the head of the next main-loop frame shows them. The
// phone drew them outside the 240x320 picture. A screen in which soft key 1 is the volume key
// (class_20.method_863) shows the volume there instead.
namespace trainman::mui {
struct SoftKeys {
    int left = -1, right = -1;                                       // class_20.field_892, 893
    void set(int l, int r) { if (l != -1) left = l; if (r != -1) right = r; }
    void volume(int step) { set(5 + step, -1); }                     // field_903: 0..3
    void clear() { left = right = -1; }
};
// class_20.field_875; `english` gives FFTrainman's own words for the English interface.
const char* soft_key_text(int label, bool english);
}  // namespace trainman::mui
