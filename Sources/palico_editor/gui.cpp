#include "palico_editor/gui.hpp"

namespace CTRPluginFramework::gui {

namespace {
constexpr int kRepeatDelayFrames = 20;
constexpr int kRepeatIntervalFrames = 4;
constexpr int kSpinnerArrowWidth = 32;
}  // namespace

void Input::Update() {
  touch_pressed_ = false;
  touch_released_ = false;
  const bool down = Touch::IsDown();
  if (down) {
    const UIntVector position = Touch::GetPosition();
    x_ = static_cast<int>(position.x);
    y_ = static_cast<int>(position.y);
    if (!touch_down_) {
      start_x_ = x_;
      start_y_ = y_;
      hold_frames_ = 0;
      touch_pressed_ = true;
    } else {
      ++hold_frames_;
    }
  } else if (touch_down_) {
    // 離したフレームは座標が取れないので、最後に取れた座標を使う
    touch_released_ = true;
  }
  touch_down_ = down;

  if (blocked_) {
    touch_pressed_ = false;
    touch_released_ = false;
    if (!down) {
      blocked_ = false;
    }
  }
}

bool Input::Tapped(const Rect& rect) const {
  return touch_released_ && rect.Contains(start_x_, start_y_) &&
         rect.Contains(x_, y_);
}

bool Input::Holding(const Rect& rect) const {
  return touch_down_ && !blocked_ && rect.Contains(start_x_, start_y_) &&
         rect.Contains(x_, y_);
}

bool Input::PressedOrRepeat(const Rect& rect) const {
  if (touch_pressed_ && rect.Contains(x_, y_)) {
    return true;
  }
  return Holding(rect) && hold_frames_ >= kRepeatDelayFrames &&
         (hold_frames_ - kRepeatDelayFrames) % kRepeatIntervalFrames == 0;
}

void DrawText(const Screen& screen, const std::string& text, int x, int y,
              const Color& color) {
  screen.DrawSysfont(text, static_cast<u32>(x), static_cast<u32>(y), color);
}

void DrawTextCentered(const Screen& screen, const Rect& rect,
                      const std::string& text, const Color& color) {
  const int width = static_cast<int>(OSD::GetTextWidth(true, text));
  // 入りきらないときは左寄せにする
  const int x = width < rect.w ? rect.x + (rect.w - width) / 2 : rect.x + 2;
  const int y = rect.y + (rect.h - kFontHeight) / 2;
  DrawText(screen, text, x, y, color);
}

void DrawBox(const Screen& screen, const Rect& rect, const Color& fill,
             const Color& border) {
  screen.DrawRect(rect.x, rect.y, rect.w, rect.h, border, true);
  screen.DrawRect(rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2, fill, true);
}

void ClearScreen(const Screen& screen) {
  const int width = screen.IsTop ? kTopWidth : kBottomWidth;
  screen.DrawRect(0, 0, width, kScreenHeight, palette::kBackground, true);
}

void DrawHorizontalLine(const Screen& screen, int y) {
  const int width = screen.IsTop ? kTopWidth : kBottomWidth;
  screen.DrawRect(0, y, width, 1, palette::kLine, true);
}

bool Ui::Button(const Rect& rect, const std::string& label, Style style) {
  const bool pressed = input_.Holding(rect);
  Color fill = style.selected ? palette::kSelected : palette::kButton;
  if (pressed) {
    fill = palette::kButtonPressed;
  }
  Color border = palette::kBorder;
  if (style.selected) {
    border = palette::kBorderSelected;
  }
  if (style.accent) {
    border = palette::kAccent;
  }
  if (style.changed) {
    border = palette::kChanged;
  }
  DrawBox(screen_, rect, fill, border);
  DrawTextCentered(screen_, rect, label,
                   style.changed ? palette::kChanged : palette::kText);
  return input_.Tapped(rect);
}

SpinnerResult Ui::Spinner(const Rect& rect, const std::string& value,
                          Style style) {
  const Rect previous{rect.x, rect.y, kSpinnerArrowWidth, rect.h};
  const Rect next{rect.x + rect.w - kSpinnerArrowWidth, rect.y,
                  kSpinnerArrowWidth, rect.h};
  const Rect center{rect.x + kSpinnerArrowWidth + 2, rect.y,
                    rect.w - (kSpinnerArrowWidth + 2) * 2, rect.h};

  // 矢印は押した瞬間とリピートで反応させるので、Buttonの戻り値は使わない
  Button(previous, "◀");
  Button(next, "▶");
  const bool center_tapped = Button(center, value, style);

  if (input_.PressedOrRepeat(previous)) {
    return SpinnerResult::kPrevious;
  }
  if (input_.PressedOrRepeat(next)) {
    return SpinnerResult::kNext;
  }
  if (center_tapped) {
    return SpinnerResult::kCenter;
  }
  return SpinnerResult::kNone;
}

bool Ui::TabBar(const Rect& rect, const std::vector<std::string>& labels,
                int& current) {
  if (labels.empty()) {
    return false;
  }
  const int count = static_cast<int>(labels.size());
  const int gap = 2;
  const int width = (rect.w - gap * (count - 1)) / count;
  bool changed = false;
  for (int i = 0; i < count; ++i) {
    const Rect tab{rect.x + i * (width + gap), rect.y, width, rect.h};
    if (Button(tab, labels.at(i), {.selected = i == current}) &&
        i != current) {
      current = i;
      changed = true;
    }
  }
  return changed;
}

void Ui::Label(const Rect& rect, const std::string& text, const Color& color) {
  DrawText(screen_, text, rect.x, rect.y + (rect.h - kFontHeight) / 2, color);
}

}  // namespace CTRPluginFramework::gui
