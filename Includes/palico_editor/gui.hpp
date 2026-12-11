#ifndef COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_GUI_HPP_
#define COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_GUI_HPP_

#include <CTRPluginFramework.hpp>

#include <string>
#include <vector>

// ゲーム停止中(メニューのコールバック内)で使う、即時モードの小さなGUI部品。
// 毎フレーム「Input::Update → 描画とウィジェット判定 → OSD::SwapBuffers」の順で使う。
namespace CTRPluginFramework::gui {

constexpr int kTopWidth = 400;
constexpr int kBottomWidth = 320;
constexpr int kScreenHeight = 240;
constexpr int kFontHeight = 16;

struct Rect {
  int x;
  int y;
  int w;
  int h;
  bool Contains(int px, int py) const {
    return px >= x && px < x + w && py >= y && py < y + h;
  }
};

namespace palette {
inline const Color kBackground(0, 0, 0);
inline const Color kButton(28, 28, 28);
inline const Color kButtonPressed(70, 70, 70);
inline const Color kSelected(58, 58, 58);
inline const Color kBorder(138, 138, 138);
inline const Color kBorderSelected(255, 255, 255);
inline const Color kChanged(240, 208, 64);
inline const Color kAccent(127, 208, 127);
inline const Color kText(255, 255, 255);
inline const Color kSubText(154, 154, 154);
inline const Color kLine(90, 90, 90);
}  // namespace palette

class Input {
 public:
  // Controller::Update()のあとに毎フレーム1回呼ぶ
  void Update();
  // キーボードやダイアログを開いた後に呼ぶ。指が離れるまでタッチを無視する。
  void BlockUntilRelease() { blocked_ = true; }

  bool Tapped(const Rect& rect) const;
  bool Holding(const Rect& rect) const;
  // 押した瞬間と、押し続けたときのリピートでtrue
  bool PressedOrRepeat(const Rect& rect) const;
  bool AnyTouch() const { return touch_down_; }

 private:
  bool touch_down_ = false;
  bool touch_pressed_ = false;
  bool touch_released_ = false;
  bool blocked_ = false;
  int x_ = 0;
  int y_ = 0;
  int start_x_ = 0;
  int start_y_ = 0;
  int hold_frames_ = 0;
};

struct Style {
  bool selected = false;  // タブなどで選択中
  bool changed = false;   // 未適用の変更あり(黄色)
  bool accent = false;    // 適用ボタン(緑)
};

enum class SpinnerResult { kNone, kPrevious, kNext, kCenter };

void DrawText(const Screen& screen, const std::string& text, int x, int y,
              const Color& color = palette::kText);
void DrawTextCentered(const Screen& screen, const Rect& rect,
                      const std::string& text,
                      const Color& color = palette::kText);
void DrawBox(const Screen& screen, const Rect& rect, const Color& fill,
             const Color& border);
void ClearScreen(const Screen& screen);
void DrawHorizontalLine(const Screen& screen, int y);

class Ui {
 public:
  Ui(const Screen& screen, Input& input) : screen_(screen), input_(input) {}

  const Screen& screen() const { return screen_; }
  Input& input() { return input_; }

  bool Button(const Rect& rect, const std::string& label, Style style = {});
  SpinnerResult Spinner(const Rect& rect, const std::string& value,
                        Style style = {});
  // 選択中のタブが変わったらtrue
  bool TabBar(const Rect& rect, const std::vector<std::string>& labels,
              int& current);
  void Label(const Rect& rect, const std::string& text,
             const Color& color = palette::kSubText);

 private:
  const Screen& screen_;
  Input& input_;
};

}  // namespace CTRPluginFramework::gui

#endif  // COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_GUI_HPP_
