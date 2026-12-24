#pragma once
#include <algorithm>
#include <vector>
#include <cmath>

namespace vox {
struct Region {
    int start, end, brush;
};
struct Matrix {
    int length = 0;
    std::vector<Region> regions, redo;
    void reset(int samples) {
        length = samples;
        regions.clear();
        redo.clear();
    }
    void paint(int a, int b, int brush) {
        if (a > b) std::swap(a,b);
        a = std::max(0,a);
        b = std::min(length,b);
        if (a >= b || (brush != 0 && brush != 3)) return;
        regions.push_back({a,b,brush});
        redo.clear();
    }
    void undoLast() {
        if (regions.empty()) return;
        redo.push_back(regions.back());
        regions.pop_back();
    }
    void redoLast() {
        if (redo.empty()) return;
        regions.push_back(redo.back());
        redo.pop_back();
    }
};

template<class Read>
std::vector<float> envelope(int samples, int channels, int width, Read read) {
    std::vector<float> peaks(width);
    for (int i=0; i<samples; ++i) {
        auto& peak = peaks[static_cast<long long>(i)*width/samples];
        for (int c=0; c<channels; ++c) {
            float v = std::abs(read(c,i));
            if (std::isfinite(v)) peak = std::max(peak,v);
        }
    }
    return peaks;
}
}
