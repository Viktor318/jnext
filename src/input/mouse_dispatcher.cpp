#include "input/mouse_dispatcher.h"
#include "input/mouse.h"

// =============================================================================
// MouseDispatcher — host-side adapter from SDL events to KempstonMouse.
//
// Closes plan rows MOUSE-13/14/15 (gap G43) — see mouse_dispatcher.h header
// comment for the full design rationale.
//
// VHDL surface this dispatcher feeds into (already covered by MOUSE-01..11):
//   zxnext.vhd:3546   port_fbdf_dat <= i_MOUSE_X
//   zxnext.vhd:3553   port_ffdf_dat <= i_MOUSE_Y
//   zxnext.vhd:3560   port_fadf_dat <= wheel(3:0) & '1'
//                                       & (not btn(2)) & (not btn(0)) & (not btn(1))
//
// VHDL has no oracle for the SDL-event-to-register translation itself —
// that is host-adapter work, equivalent to the PS/2 driver on real Next
// hardware which the FPGA does not specify.
// =============================================================================

namespace {
// hungarian-ui: NR 0x0A bit 3 swaps left (bit 1) and right (bit 0); the middle (bit 2) stays.
uint8_t swap_left_right(uint8_t m)
{
    return static_cast<uint8_t>((m & 0x04) | ((m & 0x01) << 1) | ((m & 0x02) >> 1));
}
} // namespace

void MouseDispatcher::reset()
{
    button_mask_  = 0;
    host_mask_    = 0;
    wheel_nibble_ = 0;
    motion_quarter_x_ = 0;
    motion_quarter_y_ = 0;
    // Re-emit cleared state to the mouse so it observes the dispatcher reset.
    mouse_.set_buttons(0);
    mouse_.set_wheel(0);
}

void MouseDispatcher::resync()
{
    // Adopt the bound KempstonMouse's canonical (just-restored) button mask
    // and wheel nibble as our shadow accumulators, so a subsequent event
    // builds on the restored value rather than a stale one. Deliberately no
    // set_buttons()/set_wheel() re-emit: the mouse is already correct.
    button_mask_  = mouse_.buttons();
    host_mask_    = mouse_.button_reverse() ? swap_left_right(button_mask_) : button_mask_;
    wheel_nibble_ = static_cast<uint8_t>(mouse_.wheel() & 0x0F);
    motion_quarter_x_ = 0;
    motion_quarter_y_ = 0;
}

void MouseDispatcher::handle_motion(int dx, int dy)
{
    // Kempston mouse Y register convention (per specnext.dev wiki and real
    // hardware): the Y counter INCREMENTS when the mouse moves UP — i.e. a
    // Cartesian "math-Y" axis. SDL `e.motion.yrel` and Qt `QPoint::y()`
    // increments are positive when the mouse moves DOWN (screen-Y), so we
    // negate `dy` here to convert host screen-Y into Kempston Cartesian-Y.
    //
    // Kempston-mouse games typically invert again in software (e.g.
    // trainyard's `dif_y = prw_y - raw_y` with a `// Y axis inversion`
    // comment) to recover screen-Y for cursor rendering — the round-trip
    // is what real hardware delivers.
    //
    // KempstonMouse::inject_delta does the modulo-256 wrap-around per
    // zxnext.vhd:3546 / 3553 (the X/Y registers are raw 8-bit fields).
    //
    // hungarian-ui - NR 0x0A bits 1:0 (mouse DPI), as the Next's PS/2 adapter
    // scales each delta (ps2_mouse.v, xydelta: 00 = <<1, 01 = as is, 10 = >>1,
    // 11 = >>2). Counted in quarters, the remainder carried to the next event
    // (see the header for why); at 01 the remainder stays 0 and every delta
    // passes unchanged.
    static constexpr int kQuarters[4] = {8, 4, 2, 1};
    const int q = kQuarters[mouse_.dpi() & 0x03];
    motion_quarter_x_ += dx * q;
    motion_quarter_y_ += dy * q;
    const int sx = motion_quarter_x_ / 4;   // toward zero: even in both directions
    const int sy = motion_quarter_y_ / 4;
    motion_quarter_x_ -= sx * 4;
    motion_quarter_y_ -= sy * 4;
    mouse_.inject_delta(sx, -sy);
}

void MouseDispatcher::handle_button(uint8_t sdl_button, bool pressed)
{
    // SDL_BUTTON_LEFT=1, SDL_BUTTON_MIDDLE=2, SDL_BUTTON_RIGHT=3.
    // KempstonMouse mask convention (mouse.h:33):
    //   bit 0 = R   (port 0xFADF bit 0 — VHDL i_MOUSE_BUTTON(1))
    //   bit 1 = L   (port 0xFADF bit 1 — VHDL i_MOUSE_BUTTON(0))
    //   bit 2 = M   (port 0xFADF bit 2 — VHDL i_MOUSE_BUTTON(2))
    uint8_t bit = 0;
    switch (sdl_button) {
    case SDL_BUTTON_LEFT:   bit = 0x02; break;  // L → bit 1
    case SDL_BUTTON_MIDDLE: bit = 0x04; break;  // M → bit 2
    case SDL_BUTTON_RIGHT:  bit = 0x01; break;  // R → bit 0
    default:
        // SDL_BUTTON_X1/X2 and unknowns are ignored — the Kempston mouse
        // protocol exposes only L/M/R.
        return;
    }
    if (pressed) {
        host_mask_ = static_cast<uint8_t>(host_mask_ | bit);
    } else {
        host_mask_ = static_cast<uint8_t>(host_mask_ & ~bit);
    }
    // hungarian-ui: NR 0x0A bit 3 swaps left and right on the way out (ps2_mouse.v, mbutton).
    button_mask_ = mouse_.button_reverse() ? swap_left_right(host_mask_) : host_mask_;
    mouse_.set_buttons(button_mask_);
}

void MouseDispatcher::handle_wheel(int sdl_wheel_y)
{
    // 4-bit unsigned modulo-16 accumulator. Matches the VHDL roll-over at
    // zxnext.vhd:3560 / :104 (plan row MOUSE-10 = G — VHDL exposes only
    // the raw 4-bit field, signed/unsigned is host-adapter semantics).
    //
    // We treat SDL_EVENT_MOUSE_WHEEL.y as a signed step count: positive (wheel
    // rolled away from user) increments the counter, negative decrements,
    // both with 4-bit wrap. This matches the documented Kempston "wheel
    // ticks" behaviour observed by NextZXOS mouse drivers.
    int acc = static_cast<int>(wheel_nibble_) + sdl_wheel_y;
    // C++ `%` on negatives is implementation-defined for sign; use a
    // bitmask after normalising into 0..15 (works for any signed input).
    acc &= 0x0F;
    wheel_nibble_ = static_cast<uint8_t>(acc);
    mouse_.set_wheel(wheel_nibble_);
}

bool MouseDispatcher::handle_sdl_event(const SDL_Event& e)
{
    switch (e.type) {
    case SDL_EVENT_MOUSE_MOTION: {
        // SDL3 delivers xrel/yrel as float (SDL2: Sint32). Accumulate the
        // sub-unit remainder rather than truncating each event on its own —
        // see motion_residue_* in the header for why (GH #57).
        const float fx = motion_residue_x_ + e.motion.xrel;
        const float fy = motion_residue_y_ + e.motion.yrel;
        const int   dx = static_cast<int>(fx);   // truncates toward zero
        const int   dy = static_cast<int>(fy);
        motion_residue_x_ = fx - static_cast<float>(dx);
        motion_residue_y_ = fy - static_cast<float>(dy);
        handle_motion(dx, dy);
        return true;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        handle_button(e.button.button, true);
        return true;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        handle_button(e.button.button, false);
        return true;
    case SDL_EVENT_MOUSE_WHEEL: {
        // The `direction` field is set to SDL_MOUSEWHEEL_FLIPPED when the OS
        // reports "natural" scrolling — the y/x values are then negated
        // relative to the natural direction. Normalise so `+y` always means
        // "away from user" regardless of OS preference.
        //
        // `integer_y`, not `y`: SDL3's `y` is a float that carries FRACTIONAL
        // ticks from a high-resolution wheel, while `integer_y` is SDL's own
        // accumulation of those into whole detents — which is exactly what
        // SDL2's integer `y` was. Reading `y` here would truncate every
        // fractional tick to zero and break high-resolution wheels outright.
        int y = e.wheel.integer_y;
        if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
            y = -y;
        }
        handle_wheel(y);
        return true;
    }
    default:
        return false;
    }
}
