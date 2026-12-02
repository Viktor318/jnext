#pragma once
// hungarian-ui: where the main window opens (startup.window_position).
//
// A remembered position is used only while the window can still be grabbed at
// that place: a monitor unplugged, a smaller desktop or a hand-edited file must
// not open the window where nobody can reach its title bar. Pure geometry, so
// the suite checks the rule without a real desktop.
#include <QList>
#include <QPoint>
#include <QRect>
#include <QSize>

#include <algorithm>

namespace window_place {

/// The title strip (the window's top kStripHeight rows, the frame's top-left at
/// `pos`) must show at least kMinVisibleWidth pixels of it (all of it when the
/// window is narrower) on ONE screen's available area.
inline constexpr int kStripHeight = 20;
inline constexpr int kMinVisibleWidth = 100;

inline bool position_visible(const QPoint& pos, const QSize& size, const QList<QRect>& screens)
{
    if (size.width() <= 0) return false;
    const QRect strip(pos, QSize(size.width(), kStripHeight));
    const int need = std::min(kMinVisibleWidth, size.width());
    for (const QRect& s : screens) {
        const QRect on = strip.intersected(s);
        if (on.width() >= need && on.height() >= kStripHeight) return true;
    }
    return false;
}

} // namespace window_place
