/**
 * @file      touchpad.cpp
 * @copyright Jason Howard. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 * See LICENSE file in the project root folder for license information.
 *
 * The pointer events a touch screen makes (devplan/input.md §5a).
 */

#include <algorithm>
#include <cstdlib>
#include <bmds/touchpad.h>

BMDS_NAMESPACE_BEGIN

void TouchPad::setSettings(const Settings &settings) {
        _settings.store(pack(settings), std::memory_order_relaxed);
        _tapDragSetting.store(settings.tapDragMs, std::memory_order_relaxed);
        return;
}

// False for a contact that jumped too far from @p from to be one finger's: the first such one is
// ignored; if the next one is near it the finger really moved, and it is taken (as a new start).
bool TouchPad::plausible(int32_t x, int32_t y, int32_t fromX, int32_t fromY) {
        const int32_t dx = x - fromX, dy = y - fromY;
        if (std::abs(dx) <= JumpPx && std::abs(dy) <= JumpPx && dx * dx + dy * dy <= JumpPx * JumpPx) {
                _jumpPending = false;
                return true;
        }
        if (_jumpPending && std::abs(x - _jump.x) <= TapSlop && std::abs(y - _jump.y) <= TapSlop) {
                _jumpPending = false;
                return true; // two polls agree: it is where the finger is now
        }
        _jumpPending = true;
        _jump = {x, y};
        _rejectedAt = _jump;
        ++_rejected;
        return false;
}

void TouchPad::frame(const Frame &frame, Emit emit, void *arg) {
        if (frame.count == 0) {
                if (_active) end(frame, emit, arg);
                return;
        }
        if (!_active) begin(frame, emit, arg);
        if (_trackpad) {
                trackpad(frame, emit, arg);
        } else {
                direct(frame, emit, arg);
        }
        return;
}

void TouchPad::begin(const Frame &frame, Emit emit, void *arg) {
        const uint32_t s = _settings.load(std::memory_order_relaxed);
        _trackpad = (s & 1u) != 0;
        _accelerate = (s & 2u) != 0;
        _natural = (s & 4u) != 0;
        _gain = static_cast<int32_t>((s >> 16) * 256u / 100u);
        _tapDragMs = _tapDragSetting.load(std::memory_order_relaxed);
        _jumpPending = false;
        _active = true;
        _startMs = frame.ms;
        _startX = _lastX = frame.contact[0].x;
        _startY = _lastY = frame.contact[0].y;
        _maxFingers = 1;
        _moved = _scrolled = _twoStarted = false;
        _scrollAcc = 0;
        _remX = _remY = 0;
        if (!_tapHeld) _held = 0; // a tap's press is the next touch's to go on with, or to let go
        _directDown = false;
        // A touch soon after a tap goes on with the tap's press: a drag, or a double click if let go.
        _dragTouch = false;
        if (_tapHeld) {
                _tapHeld = false;
                if (_trackpad && frame.count == 1 && frame.ms - _tapMs <= _tapDragMs) {
                        _dragTouch = true; // _held is still the left button
                } else {
                        button(0, emit, arg); // the time was up, or it isn't a one finger touch: the click ends
                }
        }
        return;
}

void TouchPad::tick(uint32_t ms, Emit emit, void *arg) {
        if (_tapHeld && !_active && ms - _tapMs > _tapDragMs) {
                _tapHeld = false;
                button(0, emit, arg); // nobody touched again: it was a click
        }
        return;
}

void TouchPad::end(const Frame &frame, Emit emit, void *arg) {
        _active = false;
        if (!_trackpad) {
                if (_directDown) {
                        PointerEvent e;
                        e.absolute = true;
                        e.x = static_cast<uint16_t>(_directX);
                        e.y = static_cast<uint16_t>(_directY);
                        emit(arg, e);
                }
                _directDown = false;
                return;
        }
        const bool quick = frame.ms - _startMs <= TapMs;
        if (_dragTouch) {
                _dragTouch = false;
                button(0, emit, arg); // the tap's press, let go: the end of a drag
                if (_maxFingers == 1 && !_moved && quick) click(PointerEvent::Left, emit, arg); // a second tap: a double click
        } else if (_held != 0) {
                button(0, emit, arg);
        } else if (_maxFingers == 1 && !_moved && quick) {
                if (_tapDragMs == 0) {
                        click(PointerEvent::Left, emit, arg);
                } else {
                        button(PointerEvent::Left, emit, arg); // pressed; let go when the time is up, or taken on
                        _tapHeld = true;
                        _tapMs = frame.ms;
                }
        } else if (_maxFingers == 2 && !_scrolled && !_moved && quick) {
                click(PointerEvent::Right, emit, arg);
        }
        return;
}

void TouchPad::direct(const Frame &frame, Emit emit, void *arg) {
        if (_directDown && !plausible(frame.contact[0].x, frame.contact[0].y, _directX, _directY)) return;
        const auto x = static_cast<uint16_t>(frame.contact[0].x), y = static_cast<uint16_t>(frame.contact[0].y);
        PointerEvent e;
        e.absolute = true;
        e.x = x;
        e.y = y;
        if (!_directDown) emit(arg, e); // the pointer first goes there, then presses
        e.buttons = PointerEvent::Left;
        emit(arg, e);
        _directDown = true;
        _directX = x;
        _directY = y;
        return;
}

void TouchPad::trackpad(const Frame &frame, Emit emit, void *arg) {
        if (frame.count > _maxFingers) _maxFingers = std::min<uint8_t>(frame.count, 3);
        if (_maxFingers >= 3) return; // three fingers or more: nothing
        if (_maxFingers == 1) {
                const Contact &c = frame.contact[0];
                if (!plausible(c.x, c.y, _lastX, _lastY)) return;
                const bool     near = std::abs(c.x - _lastX) <= JumpPx && std::abs(c.y - _lastY) <= JumpPx;
                const int32_t  dx = near ? c.x - _lastX : 0, dy = near ? c.y - _lastY : 0; // else a new start
                _lastX = c.x;
                _lastY = c.y;
                if (!_moved) {
                        const int32_t tx = c.x - _startX, ty = c.y - _startY;
                        if (tx * tx + ty * ty > TapSlop * TapSlop) _moved = true;
                }
                move(dx, dy, emit, arg);
                return;
        }
        // Two fingers: the middle of them scrolls.
        if (frame.count < 2) return; // one lifted first: the rest of the touch is still
        const int32_t cx = (frame.contact[0].x + frame.contact[1].x) / 2;
        const int32_t cy = (frame.contact[0].y + frame.contact[1].y) / 2;
        if (!_twoStarted) {
                _twoStarted = true;
                _twoStartX = _twoX = cx;
                _twoStartY = _twoY = cy;
                return;
        }
        if (!plausible(cx, cy, _twoX, _twoY)) return;
        if (std::abs(cx - _twoX) > JumpPx || std::abs(cy - _twoY) > JumpPx) { // two polls agreed: a new start
                _twoStartX = _twoX = cx;
                _twoStartY = _twoY = cy;
                return;
        }
        int32_t dy = cy - _twoY;
        _twoX = cx;
        _twoY = cy;
        if (!_scrolled) {
                if (std::abs(cy - _twoStartY) > ScrollSlop) {
                        _scrolled = true;
                        dy = cy - _twoStartY; // the travel so far counts: the slop only decides it is a scroll
                } else if (std::abs(cx - _twoStartX) > TapSlop) {
                        _moved = true; // sideways: no scroll here, and no longer a tap
                }
        }
        if (!_scrolled) return;
        _scrollAcc += _natural ? dy : -dy;
        while (std::abs(_scrollAcc) >= ScrollStep) {
                const int8_t step = _scrollAcc > 0 ? 1 : -1;
                _scrollAcc -= step * ScrollStep;
                PointerEvent e;
                e.wheel = step;
                e.buttons = _held;
                emit(arg, e);
        }
        return;
}

// The finger's travel as the pointer's: scaled by the speed and, if asked, by how fast it went.
void TouchPad::move(int32_t dx, int32_t dy, Emit emit, void *arg) {
        if (dx == 0 && dy == 0) return;
        int32_t scale = _gain;
        if (_accelerate) {
                // A slow finger is 1:1; from 3 pixels a poll up, each one adds an eighth, up to 4 times.
                const int32_t speed = std::max(std::abs(dx), std::abs(dy)); // pixels in one poll
                scale = scale * (256 + std::min<int32_t>(768, std::max<int32_t>(0, speed - 2) * 32)) / 256;
        }
        _remX += dx * scale;
        _remY += dy * scale;
        const int32_t ox = _remX / 256, oy = _remY / 256;
        _remX -= ox * 256;
        _remY -= oy * 256;
        if (ox == 0 && oy == 0) return;
        PointerEvent e;
        e.dx = static_cast<int16_t>(std::clamp<int32_t>(ox, INT16_MIN, INT16_MAX));
        e.dy = static_cast<int16_t>(std::clamp<int32_t>(oy, INT16_MIN, INT16_MAX));
        e.buttons = _held;
        emit(arg, e);
        return;
}

void TouchPad::button(uint8_t buttons, Emit emit, void *arg) {
        _held = buttons;
        PointerEvent e;
        e.buttons = buttons;
        emit(arg, e);
        return;
}

void TouchPad::click(uint8_t button, Emit emit, void *arg) {
        PointerEvent e;
        e.buttons = button;
        emit(arg, e);
        e.buttons = 0;
        emit(arg, e);
        return;
}

BMDS_NAMESPACE_END
