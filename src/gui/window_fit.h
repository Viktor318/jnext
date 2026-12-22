#pragma once
// hungarian-ui: the main window's size and the picture in it (View > Scale).
//
// Two modes (Viktor, 2026-12-03, doc/hu/jnext-atadas.md, wish list 7):
//  - the steps 1x, 1.5x, 2x, 3x: the frame can be dragged, and the size jumps
//    to the nearest step that fits on the monitor (as in Fuse and EightyOne);
//  - Custom size: any size, maximise works; the picture fills the space it
//    gets at 640:512, centred, the rest black, and is drawn with "sharp
//    smoothing": first an integer nearest-neighbour enlargement to at least
//    the target size, then an area-averaging reduction to it. Pixels stay
//    even and almost sharp; only the edges between them get one blended pixel.
//    Full screen in Custom mode does the same.
//
// Pure geometry and pixel arithmetic, no Qt: the suite (window_fit_test)
// checks the rules without a window or a desktop.
#include <cstdint>
#include <cstdlib>
#include <vector>

namespace window_fit {

/// The picture at 1x: 640x512 (EmulatorWidget::NATIVE_W x DISPLAY_H). With the
/// full border (GH #594) it is 720x576 or 720x480: the functions below take
/// that as `base` (EmulatorWidget::picture_base()).
inline constexpr int kBaseW = 640;
inline constexpr int kBaseH = 512;

/// The steps in half steps, as EmulatorWidget::set_scale_x2 takes them.
inline constexpr int kSteps[] = {2, 3, 4, 6};

struct Size { int w = 0, h = 0; };
struct Rect { int x = 0, y = 0, w = 0, h = 0; };

/// The picture's size at a step (in pixels): 2 = 640x512, 3 = 960x768, 4 = 1280x1024, 6 = 1920x1536.
constexpr Size step_size(int halves, Size base = {kBaseW, kBaseH})
{
    return {base.w * halves / 2, base.h * halves / 2};
}

/// Which side of the frame is being dragged: a left or right side decides by
/// the width, a top or bottom one by the height, a corner by both.
enum class Edge { Width, Height, Both };

/// Windows' WM_SIZING wParam (WMSZ_LEFT = 1 ... WMSZ_BOTTOMRIGHT = 8) as an Edge.
constexpr Edge edge_from_wmsz(unsigned wmsz)
{
    switch (wmsz) {
        case 1: case 2: return Edge::Width;    // WMSZ_LEFT, WMSZ_RIGHT
        case 3: case 6: return Edge::Height;   // WMSZ_TOP, WMSZ_BOTTOM
        default:        return Edge::Both;     // the four corners
    }
}

/// The step nearest to a picture area dragged to `w` x `h`, among the steps
/// whose picture fits in `max_w` x `max_h` (the monitor's work area less the
/// window's frame, menu, toolbar and status bar); the smallest step, 1x, when
/// none of them fits. Nearest is measured in steps: by the width, the height,
/// or for a corner the mean of the two.
inline int nearest_step(int w, int h, Edge edge, int max_w, int max_h, Size base = {kBaseW, kBaseH})
{
    const double by_w = 2.0 * w / base.w;
    const double by_h = 2.0 * h / base.h;
    const double want = edge == Edge::Width ? by_w : edge == Edge::Height ? by_h : (by_w + by_h) / 2.0;
    int best = kSteps[0];
    double best_d = -1.0;
    for (int s : kSteps) {
        const Size z = step_size(s, base);
        if (s != kSteps[0] && (z.w > max_w || z.h > max_h)) continue;
        const double d = want > s ? want - s : s - want;
        if (best_d < 0 || d < best_d) { best = s; best_d = d; }
    }
    return best;
}

/// The largest rectangle of the picture's shape (`base`, 640:512) inside `pw` x `ph`, centred (the rest is the
/// black bars). Empty for an empty area.
inline Rect fill_rect(int pw, int ph, Size base = {kBaseW, kBaseH})
{
    if (pw <= 0 || ph <= 0 || base.w <= 0 || base.h <= 0) return {};
    Rect r;
    if (static_cast<int64_t>(pw) * base.h <= static_cast<int64_t>(ph) * base.w) {
        r.w = pw;   // the width limits it
        r.h = static_cast<int>((static_cast<int64_t>(pw) * base.h + base.w / 2) / base.w);
    } else {
        r.h = ph;   // the height limits it
        r.w = static_cast<int>((static_cast<int64_t>(ph) * base.w + base.h / 2) / base.h);
    }
    if (r.w < 1) r.w = 1;
    if (r.h < 1) r.h = 1;
    if (r.w > pw) r.w = pw;
    if (r.h > ph) r.h = ph;
    r.x = (pw - r.w) / 2;
    r.y = (ph - r.h) / 2;
    return r;
}

/// One source pixel's share in a target pixel, in 1/65536ths.
struct Tap { int src = 0; uint32_t weight = 0; };

/// "Sharp smoothing" along one axis, `n` source pixels to `t` target pixels:
/// each source pixel is first repeated k = max(1, ceil(t / n)) times (nearest
/// neighbour, so k*n >= t), then the k*n pixels are averaged down to t, each
/// target pixel taking every repeated pixel it covers in proportion to the
/// overlap. Target pixel i reads taps[first[i] .. first[i] + count[i]); its
/// weights add up to exactly 65536. For t a whole multiple of n every target
/// pixel has one tap (the plain nearest-neighbour picture); otherwise only the
/// target pixels across a boundary between two source pixels mix them.
struct AxisMap {
    int n = 0, t = 0;
    std::vector<int> first;
    std::vector<int> count;
    std::vector<Tap> taps;
};

inline AxisMap sharp_axis(int n, int t)
{
    AxisMap m;
    m.n = n;
    m.t = t;
    if (n <= 0 || t <= 0) return m;
    const int64_t k = (t + n - 1) / n;           // >= 1
    const int64_t up = k * n;                     // the enlarged length, >= t
    // In units of 1/t enlarged pixel: target pixel i covers [i*up, (i+1)*up),
    // source pixel s covers [s*k*t, (s+1)*k*t).
    const int64_t src_len = k * t;
    m.first.resize(static_cast<size_t>(t));
    m.count.resize(static_cast<size_t>(t));
    for (int i = 0; i < t; ++i) {
        const int64_t a = static_cast<int64_t>(i) * up;
        const int64_t b = a + up;
        const int64_t s0 = a / src_len;
        const int64_t s1 = (b - 1) / src_len;
        m.first[static_cast<size_t>(i)] = static_cast<int>(m.taps.size());
        // Cumulative rounding: each weight is the difference of two rounded
        // running totals, so none is negative and they add up to exactly 65536.
        auto rounded = [&](int64_t covered) { return static_cast<uint32_t>((covered * 65536 + up / 2) / up); };
        for (int64_t s = s0; s <= s1; ++s) {
            const int64_t lo = s * src_len > a ? s * src_len : a;
            const int64_t hi = (s + 1) * src_len < b ? (s + 1) * src_len : b;
            const uint32_t w = rounded(hi - a) - rounded(lo - a);
            if (w == 0) continue;
            const int src = static_cast<int>(s < n ? s : n - 1);
            m.taps.push_back({src, w});
        }
        m.count[static_cast<size_t>(i)] =
            static_cast<int>(m.taps.size()) - m.first[static_cast<size_t>(i)];
    }
    return m;
}

namespace detail {
inline uint32_t mix(const uint32_t* px, const Tap* taps, int count, int stride)
{
    uint32_t r = 0, g = 0, b = 0;   // 8-bit channels times weights < 2^24 each
    for (int j = 0; j < count; ++j) {
        const uint32_t p = px[static_cast<size_t>(taps[j].src) * static_cast<size_t>(stride)];
        const uint32_t w = taps[j].weight;
        r += ((p >> 16) & 0xFFu) * w;
        g += ((p >> 8) & 0xFFu) * w;
        b += (p & 0xFFu) * w;
    }
    return 0xFF000000u | (((r + 32768u) >> 16) << 16) | (((g + 32768u) >> 16) << 8) | ((b + 32768u) >> 16);
}
} // namespace detail

/// Scale an ARGB32 picture `src` (sw x sh, `src_stride` pixels per row) into
/// `dst` (mx.t x my.t, `dst_stride` pixels per row) with the maps of
/// sharp_axis(sw, dw) and sharp_axis(sh, dh): the rows first (into `tmp`,
/// resized here), then the columns. A target pixel with one tap is a plain
/// copy. The result is opaque (alpha 0xFF), as the emulator's frames are.
inline void sharp_scale(const uint32_t* src, int sw, int sh, int src_stride,
                        uint32_t* dst, int dst_stride,
                        const AxisMap& mx, const AxisMap& my, std::vector<uint32_t>& tmp)
{
    const int dw = mx.t, dh = my.t;
    if (!src || !dst || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0 || mx.n != sw || my.n != sh) return;
    tmp.resize(static_cast<size_t>(dw) * static_cast<size_t>(sh));
    for (int y = 0; y < sh; ++y) {
        const uint32_t* s = src + static_cast<size_t>(y) * static_cast<size_t>(src_stride);
        uint32_t* o = tmp.data() + static_cast<size_t>(y) * static_cast<size_t>(dw);
        for (int x = 0; x < dw; ++x) {
            const int f = mx.first[static_cast<size_t>(x)];
            const int c = mx.count[static_cast<size_t>(x)];
            o[x] = c == 1 ? (s[mx.taps[static_cast<size_t>(f)].src] | 0xFF000000u)
                          : detail::mix(s, &mx.taps[static_cast<size_t>(f)], c, 1);
        }
    }
    for (int y = 0; y < dh; ++y) {
        uint32_t* o = dst + static_cast<size_t>(y) * static_cast<size_t>(dst_stride);
        const int f = my.first[static_cast<size_t>(y)];
        const int c = my.count[static_cast<size_t>(y)];
        if (c == 1) {
            const uint32_t* row = tmp.data() + static_cast<size_t>(my.taps[static_cast<size_t>(f)].src) * static_cast<size_t>(dw);
            for (int x = 0; x < dw; ++x) o[x] = row[x];
        } else {
            for (int x = 0; x < dw; ++x)
                o[x] = detail::mix(tmp.data() + x, &my.taps[static_cast<size_t>(f)], c, dw);
        }
    }
}

} // namespace window_fit
