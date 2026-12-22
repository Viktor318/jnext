// ===========================================================================
// hungarian-ui: the main window's size and the picture in it (View > Scale),
// gui/window_fit.h — pure rules, no Qt.
//
// No VHDL oracle: host display plumbing. The oracle is the decision (Viktor,
// 2026-12-03, doc/hu/jnext-atadas.md, wish list 7):
//  - in the step modes a dragged frame jumps to the nearest of 1x, 1.5x, 2x,
//    3x that fits on the monitor (Fuse's and EightyOne's behaviour);
//  - in Custom size the picture fills the area at 640:512, centred, drawn with
//    "sharp smoothing": an integer nearest-neighbour enlargement to at least
//    the target, then an area-averaging reduction to it.
// For the arithmetic the oracle is the definition itself: a box filter keeps
// the picture's total brightness, a whole-number ratio is exactly the
// nearest-neighbour picture, and only target pixels across a source-pixel
// boundary mix two colours.
//
// Runs with no Qt, so it is part of the SDL-only set too (like crt_shader_policy_test).
//
// Run: ./build/test/window_fit_test
// ===========================================================================

#include "gui/window_fit.h"
#include "../row_id.h"

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {

int g_total = 0, g_pass = 0, g_fail = 0;

void check(const char* id, const char* desc, bool cond, const std::string& detail = {}) {
    report_row_id(id);
    ++g_total;
    if (cond) { ++g_pass; std::printf("  PASS %s: %s\n", id, desc); }
    else {
        ++g_fail;
        std::printf("  FAIL %s: %s", id, desc);
        if (!detail.empty()) std::printf(" [%s]", detail.c_str());
        std::printf("\n");
    }
}

using namespace window_fit;

// Every target pixel's taps: weights add up to 65536, sources in range and
// increasing by exactly one from tap to tap.
bool map_sane(const AxisMap& m, std::string& why) {
    if (static_cast<int>(m.first.size()) != m.t || static_cast<int>(m.count.size()) != m.t) {
        why = "sizes";
        return false;
    }
    for (int i = 0; i < m.t; ++i) {
        uint32_t sum = 0;
        const int f = m.first[static_cast<size_t>(i)], c = m.count[static_cast<size_t>(i)];
        if (c < 1) { why = "no tap at " + std::to_string(i); return false; }
        for (int j = 0; j < c; ++j) {
            const Tap& t = m.taps[static_cast<size_t>(f + j)];
            if (t.src < 0 || t.src >= m.n) { why = "src out of range at " + std::to_string(i); return false; }
            if (j > 0 && t.src != m.taps[static_cast<size_t>(f + j - 1)].src + 1) {
                why = "taps not adjacent at " + std::to_string(i);
                return false;
            }
            sum += t.weight;
        }
        if (sum != 65536u) { why = "sum " + std::to_string(sum) + " at " + std::to_string(i); return false; }
    }
    return true;
}

int blended(const AxisMap& m) {
    int n = 0;
    for (int c : m.count) if (c > 1) ++n;
    return n;
}

} // namespace

int main() {
    // WFIT-01
    {
        const Size a = step_size(2), b = step_size(3), c = step_size(4), d = step_size(6);
        check("WFIT-01", "the steps' pictures: 2 = 640x512, 3 = 960x768, 4 = 1280x1024, 6 = 1920x1536",
              a.w == 640 && a.h == 512 && b.w == 960 && b.h == 768 && c.w == 1280 && c.h == 1024 &&
              d.w == 1920 && d.h == 1536);
    }

    // WFIT-02
    {
        std::string bad;
        auto want = [&](const char* name, int got, int expect) {
            if (got != expect) bad += std::string(name) + "=" + std::to_string(got) + " ";
        };
        const int big = 100000;
        want("width 700", nearest_step(700, 0, Edge::Width, big, big), 2);
        want("width 820", nearest_step(820, 0, Edge::Width, big, big), 3);
        want("width 1100", nearest_step(1100, 0, Edge::Width, big, big), 3);
        want("width 1130", nearest_step(1130, 0, Edge::Width, big, big), 4);
        want("width 1700", nearest_step(1700, 0, Edge::Width, big, big), 6);
        want("width 5000", nearest_step(5000, 0, Edge::Width, big, big), 6);
        want("width 10", nearest_step(10, 0, Edge::Width, big, big), 2);
        want("height 1000", nearest_step(0, 1000, Edge::Height, big, big), 4);
        want("height 700", nearest_step(0, 700, Edge::Height, big, big), 3);
        // A corner takes both: 1280x900 is 2x by the width, 1.76x by the height, 1.88x together -> 2x;
        // 1000x512 is 1.56x and 1x, 1.28x together -> 1.5x.
        want("corner 1280x900", nearest_step(1280, 900, Edge::Both, big, big), 4);
        want("corner 1000x512", nearest_step(1000, 512, Edge::Both, big, big), 3);
        // Only the steps that fit: a 1920x1000 work area takes 1.5x (960x768) but not 2x (1024 high).
        want("2x asked, 1.5x fits", nearest_step(1280, 1024, Edge::Both, 1920, 1000), 3);
        want("3x asked, 1.5x fits", nearest_step(1920, 1536, Edge::Both, 1920, 1000), 3);
        want("nothing fits", nearest_step(1280, 1024, Edge::Both, 500, 400), 2);
        check("WFIT-02", "a dragged frame goes to the nearest step: by the width for a side, the height for the top or "
                         "bottom, the mean of both for a corner; only steps that fit the work area count, 1x when none does",
              bad.empty(), bad);
    }

    // WFIT-03
    {
        check("WFIT-03", "Windows' WM_SIZING sides: left/right (1, 2) decide by the width, top/bottom (3, 6) by the "
                         "height, the corners (4, 5, 7, 8) by both",
              edge_from_wmsz(1) == Edge::Width && edge_from_wmsz(2) == Edge::Width &&
              edge_from_wmsz(3) == Edge::Height && edge_from_wmsz(6) == Edge::Height &&
              edge_from_wmsz(4) == Edge::Both && edge_from_wmsz(5) == Edge::Both &&
              edge_from_wmsz(7) == Edge::Both && edge_from_wmsz(8) == Edge::Both);
    }

    // WFIT-04
    {
        const Rect a = fill_rect(1160, 928);    // exactly 640:512
        const Rect b = fill_rect(1920, 928);    // wide: bars left and right
        const Rect c = fill_rect(800, 1200);    // tall: bars above and below
        const Rect d = fill_rect(1920, 1080);   // a full-HD screen: 1350x1080
        const Rect e = fill_rect(0, 500);
        check("WFIT-04", "the Custom picture is the largest 640:512 rectangle in the area, centred: 1160x928 fills "
                         "1160x928; 1920x928 gives 1160x928 at x=380; 800x1200 gives 800x640 at y=280; 1920x1080 gives "
                         "1350x1080 at x=285; an empty area gives nothing",
              a.x == 0 && a.y == 0 && a.w == 1160 && a.h == 928 &&
              b.x == 380 && b.y == 0 && b.w == 1160 && b.h == 928 &&
              c.x == 0 && c.y == 280 && c.w == 800 && c.h == 640 &&
              d.x == 285 && d.y == 0 && d.w == 1350 && d.h == 1080 &&
              e.w == 0 && e.h == 0,
              "b=" + std::to_string(b.x) + "," + std::to_string(b.w) + "x" + std::to_string(b.h) +
              " d=" + std::to_string(d.x) + "," + std::to_string(d.w) + "x" + std::to_string(d.h));
    }

    // WFIT-05
    {
        const AxisMap m = sharp_axis(640, 640);
        std::string why;
        bool ident = map_sane(m, why);
        for (int i = 0; ident && i < 640; ++i)
            ident = m.count[static_cast<size_t>(i)] == 1 && m.taps[static_cast<size_t>(m.first[static_cast<size_t>(i)])].src == i;
        check("WFIT-05", "the same size is the identity: every target pixel is its own source pixel, weight 65536",
              ident, why);
    }

    // WFIT-06
    {
        const AxisMap h = sharp_axis(640, 1280), v = sharp_axis(256, 768);
        std::string why;
        bool ok = map_sane(h, why) && map_sane(v, why) && blended(h) == 0 && blended(v) == 0;
        for (int i = 0; ok && i < 1280; ++i) ok = h.taps[static_cast<size_t>(h.first[static_cast<size_t>(i)])].src == i / 2;
        for (int i = 0; ok && i < 768; ++i) ok = v.taps[static_cast<size_t>(v.first[static_cast<size_t>(i)])].src == i / 3;
        check("WFIT-06", "a whole-number ratio is plain nearest neighbour: 640 -> 1280 takes source i/2, 256 -> 768 "
                         "takes i/3, nothing is mixed", ok, why);
    }

    // WFIT-07
    {
        // 640 -> 1160 (the 1.81x of a full-HD window): enlarged x2 to 1280, then reduced.
        const AxisMap m = sharp_axis(640, 1160);
        std::string why;
        const bool sane = map_sane(m, why);
        int most = 0;
        for (int c : m.count) most = c > most ? c : most;
        const int mixed = blended(m);
        check("WFIT-07", "640 -> 1160: every target pixel takes one source pixel or two neighbours, weights adding "
                         "to 65536; only pixels across a boundary mix (at most one per boundary, some at all)",
              sane && most <= 2 && mixed > 0 && mixed <= 639,
              why + " most=" + std::to_string(most) + " mixed=" + std::to_string(mixed));
    }

    // WFIT-08
    {
        const AxisMap m = sharp_axis(256, 100);   // smaller than the source: a plain area average
        std::string why;
        const bool sane = map_sane(m, why);
        int most = 0;
        for (int c : m.count) most = c > most ? c : most;
        check("WFIT-08", "below the source size (256 -> 100) it averages the covered pixels: sane taps, up to 4 each",
              sane && most >= 3 && most <= 4, why + " most=" + std::to_string(most));
    }

    // WFIT-09
    {
        // One white pixel on black, 64x32 -> 116x58 (the 1.8125 ratio both ways): the box filter keeps the light.
        const int sw = 64, sh = 32, dw = 116, dh = 58;
        std::vector<uint32_t> src(static_cast<size_t>(sw) * sh, 0xFF000000u), dst(static_cast<size_t>(dw) * dh, 0u), tmp;
        src[static_cast<size_t>(10) * sw + 20] = 0xFFFFFFFFu;
        sharp_scale(src.data(), sw, sh, sw, dst.data(), dw, sharp_axis(sw, dw), sharp_axis(sh, dh), tmp);
        double light = 0;
        bool opaque = true;
        for (uint32_t p : dst) {
            light += (p & 0xFFu) / 255.0;
            opaque = opaque && (p >> 24) == 0xFFu;
        }
        // Enlarged 2x2 then reduced by 128/116 and 64/58: the pixel's 4 enlarged pixels cover 4 * (116/128) * (58/64).
        const double expect = 4.0 * (116.0 / 128.0) * (58.0 / 64.0);
        const bool kept = light > expect - 0.05 && light < expect + 0.05;
        check("WFIT-09", "sharp_scale keeps a pixel's light (box filter): one white pixel, 64x32 -> 116x58, sums to "
                         "4 x (116/128) x (58/64) within rounding; every result is opaque",
              kept && opaque, "light=" + std::to_string(light) + " expect=" + std::to_string(expect));
    }

    // WFIT-10
    {
        // The emulator's frame: 640x256 shown at 640x512 is the plain row doubling of the step path.
        const int sw = 640, sh = 256;
        std::vector<uint32_t> src(static_cast<size_t>(sw) * sh), dst(static_cast<size_t>(sw) * 512), tmp;
        for (size_t i = 0; i < src.size(); ++i) src[i] = 0xFF000000u | static_cast<uint32_t>(i * 2654435761u & 0xFFFFFFu);
        sharp_scale(src.data(), sw, sh, sw, dst.data(), sw, sharp_axis(sw, sw), sharp_axis(sh, 512), tmp);
        bool same = true;
        for (int y = 0; same && y < 512; ++y)
            for (int x = 0; same && x < sw; ++x)
                same = dst[static_cast<size_t>(y) * sw + x] == src[static_cast<size_t>(y / 2) * sw + x];
        check("WFIT-10", "640x256 -> 640x512 is exactly the step path's nearest-neighbour row doubling", same);
    }

    // WFIT-11
    {
        // GH #594's full border: 720x576 at 50 Hz, 720x480 at 60 Hz instead of 640x512.
        const Size b50{720, 576}, b60{720, 480};
        const Size s15 = step_size(3, b50), s2 = step_size(4, b60);
        const Rect f50 = fill_rect(1920, 1080, b50), f60 = fill_rect(1920, 1080, b60);
        const int n50 = nearest_step(1080, 864, Edge::Both, 3000, 3000, b50);    // exactly 1.5x
        const int n60 = nearest_step(2160, 1440, Edge::Height, 2100, 3000, b60);  // 3x is too wide: 2x
        check("WFIT-11", "with the full border the steps multiply 720x576 / 720x480 and the fill rectangle keeps that shape: "
                         "1.5x = 1080x864, 2x = 1440x960; 1920x1080 holds 1350x1080 at x 285 and 1620x1080 at x 150",
              s15.w == 1080 && s15.h == 864 && s2.w == 1440 && s2.h == 960 && n50 == 3 && n60 == 4
              && f50.x == 285 && f50.y == 0 && f50.w == 1350 && f50.h == 1080
              && f60.x == 150 && f60.y == 0 && f60.w == 1620 && f60.h == 1080,
              "n50=" + std::to_string(n50) + " n60=" + std::to_string(n60));
    }

    std::printf("\nTotal: %4d  Passed: %4d  Failed: %4d  Skipped: %4d\n", g_total, g_pass, g_fail, 0);
    return g_fail == 0 ? 0 : 1;
}
