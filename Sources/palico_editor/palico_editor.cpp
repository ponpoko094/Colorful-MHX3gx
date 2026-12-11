#include "palico_editor/palico_editor.hpp"

namespace CTRPluginFramework {

namespace palico_editor {

namespace {

// ---- 表示用の一覧(cheats.cppの各関数と同じ並び) ----
const std::vector<std::string> kSupportTrends{
    "カリスマ", "ファイト", "ガード", "アシスト", "回復", "ボマー", "コレクト"};
const std::vector<std::string> kTargets{"指定なし", "小型一筋", "小型優先",
                                        "バランス", "大型優先", "大型一筋"};
const std::vector<std::string> kVoices{"なし", "TYPE1", "TYPE2", "TYPE3"};
const std::vector<std::string> kEyes{"ふつう",   "ほそ目", "つり目", "ニヤケ目",
                                     "閉じ目", "キズ目", "透明"};
const std::vector<std::string> kInners{"TYPE1", "TYPE2",    "ファラオ",
                                       "ゴア",  "シャガル", "透明"};
const std::vector<std::string> kFurCoats{"アイルー",   "メラルー", "アメショ",
                                         "ワントーン", "ツートーン", "ミケ",
                                         "ハンテン"};
const std::vector<std::string> kEars{"ふつう", "たれ耳", "聞き耳",
                                     "立ち耳", "まる耳", "透明"};
const std::vector<std::string> kTails{"ふつう",   "ダンゴ",   "カギ",
                                      "ふさふさ", "ながまる", "透明"};
const std::vector<std::string> kTabLabels{"基本", "スキル", "見た目", "色",
                                          "名前"};

constexpr int kMaxLevelRaw = 49;
constexpr u8 kCommentEditable = 0x20;
constexpr u8 kCommentLocked = 0xA0;
constexpr int kStatusFrames = 120;

// ---- 下画面のレイアウト(実寸) ----
constexpr gui::Rect kTabBarRect{4, 4, 312, 26};
constexpr int kRowTop = 36;
constexpr int kRowHeight = 24;
constexpr int kRowPitch = 27;
constexpr int kLabelX = 6;
constexpr int kLabelWidth = 74;
constexpr int kValueX = 84;
constexpr int kValueWidth = 230;
constexpr int kContentBottom = 201;
constexpr int kFooterY = 207;
constexpr int kFooterHeight = 28;
constexpr gui::Rect kPreviousRect{4, kFooterY, 36, kFooterHeight};
constexpr gui::Rect kNameRect{42, kFooterY, 92, kFooterHeight};
constexpr gui::Rect kNextRect{136, kFooterY, 36, kFooterHeight};
constexpr gui::Rect kRevertRect{182, kFooterY, 64, kFooterHeight};
constexpr gui::Rect kApplyRect{250, kFooterY, 66, kFooterHeight};

// ---- 上画面のレイアウト ----
constexpr int kTopMargin = 8;
constexpr int kTopLinePitch = 20;
constexpr int kTopValueX = 130;

gui::Rect LabelRect(int row) {
  return {kLabelX, kRowTop + row * kRowPitch, kLabelWidth, kRowHeight};
}

gui::Rect ValueRect(int row) {
  return {kValueX, kRowTop + row * kRowPitch, kValueWidth, kRowHeight};
}

gui::Rect HalfValueRect(int row, int column) {
  const int half = (kValueWidth - 2) / 2;
  return {kValueX + column * (half + 2), kRowTop + row * kRowPitch, half,
          kRowHeight};
}

const std::string& SafeAt(const std::vector<std::string>& list, int index) {
  static std::string unknown;
  if (index >= 0 && index < static_cast<int>(list.size())) {
    return list.at(index);
  }
  unknown = "不明(" + std::to_string(index) + ")";
  return unknown;
}

std::string CommentEditText(u8 value) {
  return value < 0x80 ? "可能" : "不可";
}

std::string SpecialDeliveryText(u8 value) {
  return value == 1 ? "あり" : "なし";
}

int Wrap(int value, int min, int max) {
  if (value < min) {
    return max;
  }
  if (value > max) {
    return min;
  }
  return value;
}

int Clamp(int value, int min, int max) {
  if (value < min) {
    return min;
  }
  if (value > max) {
    return max;
  }
  return value;
}

}  // namespace

PalicoEditor::PalicoEditor(int start_index) {
  const int index = PalicoData::IsUsed(start_index)
                        ? start_index
                        : FindUsed(start_index, 1);
  data_.Load(index < 0 ? 0 : index);
}

void PalicoEditor::Run() {
  gui::Input input;
  input.BlockUntilRelease();  // メニューで項目を選んだタッチを拾わない

  while (running_) {
    Controller::Update();
    input.Update();
    HandleKeys(input);
    if (!running_) {
      break;
    }

    const Screen& top = OSD::GetTopScreen();
    const Screen& bottom = OSD::GetBottomScreen();
    gui::ClearScreen(top);
    gui::ClearScreen(bottom);
    DrawTop(top);
    gui::Ui ui(bottom, input);
    DrawBottom(ui);
    OSD::SwapBuffers();

    if (status_frames_ > 0) {
      --status_frames_;
    }
  }

  // 閉じたときのBボタンやタッチがメニュー側に伝わらないよう、離すまで待つ
  while (Controller::IsKeyDown(Key::B) || Touch::IsDown()) {
    Controller::Update();
    OSD::SwapBuffers();
  }
}

// ---------------------------------------------------------------- 上画面

void PalicoEditor::DrawTop(const Screen& screen) {
  const std::string header =
      Utils::Format("ねこ %02d/%d  ", data_.index() + 1, kPalicoCount) +
      data_.CurrentText(text_field::kName);
  gui::DrawText(screen, header, kTopMargin, kTopMargin);
  const std::string tab_name = "現在の値 / " + kTabLabels.at(tab_);
  const int width = static_cast<int>(OSD::GetTextWidth(true, tab_name));
  gui::DrawText(screen, tab_name, gui::kTopWidth - kTopMargin - width,
                kTopMargin, gui::palette::kSubText);
  gui::DrawHorizontalLine(screen, kTopMargin + 20);

  const int y = kTopMargin + 28;
  switch (tab_) {
    case kBasic:
      DrawTopBasic(screen, y);
      break;
    case kAppearance:
      DrawTopAppearance(screen, y);
      break;
    default:
      gui::DrawText(screen, "このタブは次の段階で実装します", kTopMargin, y,
                    gui::palette::kSubText);
      break;
  }

  if (status_frames_ > 0) {
    gui::DrawHorizontalLine(screen, gui::kScreenHeight - 28);
    gui::DrawText(screen, status_, kTopMargin, gui::kScreenHeight - 22,
                  gui::palette::kChanged);
  } else if (data_.HasChanges()) {
    gui::DrawText(screen, "未適用の変更があります(Aで適用)", kTopMargin,
                  gui::kScreenHeight - 22, gui::palette::kChanged);
  }
}

void PalicoEditor::DrawTopBasic(const Screen& screen, int y) {
  using namespace offset;
  const std::vector<std::pair<std::string, std::string>> lines{
      {"レベル", std::to_string(data_.Current8(kLevel) + 1)},
      {"経験値", std::to_string(data_.Current32(kExperience))},
      {"サポート傾向", SafeAt(kSupportTrends, data_.Current8(kSupportTrend))},
      {"ターゲット", SafeAt(kTargets, data_.Current8(kTarget))},
      {"親密度", std::to_string(data_.Current8(kCloseness))},
      {"コメント編集", CommentEditText(data_.Current8(kCommentEditFlag))},
      {"特別配信", SpecialDeliveryText(data_.Current8(kSpecialDelivery))},
  };
  for (const auto& [label, value] : lines) {
    gui::DrawText(screen, label, kTopMargin, y, gui::palette::kSubText);
    gui::DrawText(screen, value, kTopValueX, y);
    y += kTopLinePitch;
  }
}

void PalicoEditor::DrawTopAppearance(const Screen& screen, int y) {
  using namespace offset;
  const std::vector<std::pair<std::string, std::string>> lines{
      {"声", SafeAt(kVoices, data_.Current8(kVoice))},
      {"目", SafeAt(kEyes, data_.Current8(kEye))},
      {"インナー", SafeAt(kInners, data_.Current8(kInner))},
      {"毛並み", SafeAt(kFurCoats, data_.Current8(kFurCoat))},
      {"耳", SafeAt(kEars, data_.Current8(kEar))},
      {"尻尾", SafeAt(kTails, data_.Current8(kTail))},
  };
  for (const auto& [label, value] : lines) {
    gui::DrawText(screen, label, kTopMargin, y, gui::palette::kSubText);
    gui::DrawText(screen, value, kTopValueX, y);
    y += kTopLinePitch;
  }
}

// ---------------------------------------------------------------- 下画面

void PalicoEditor::DrawBottom(gui::Ui& ui) {
  ui.TabBar(kTabBarRect, kTabLabels, tab_);
  gui::DrawHorizontalLine(ui.screen(), kTabBarRect.y + kTabBarRect.h + 2);

  switch (tab_) {
    case kBasic:
      BasicTab(ui);
      break;
    case kAppearance:
      AppearanceTab(ui);
      break;
    default:
      PlaceholderTab(ui);
      break;
  }

  gui::DrawHorizontalLine(ui.screen(), kContentBottom);
  Footer(ui);
}

void PalicoEditor::ListRow(gui::Ui& ui, int row, const std::string& label,
                           u32 offset, const std::vector<std::string>& list) {
  ui.Label(LabelRect(row), label);
  const int value = data_.Get8(offset);
  const int last = static_cast<int>(list.size()) - 1;
  switch (ui.Spinner(ValueRect(row), SafeAt(list, value),
                     {.changed = data_.IsChanged(offset)})) {
    case gui::SpinnerResult::kPrevious:
      data_.Set8(offset, static_cast<u8>(Wrap(value - 1, 0, last)));
      break;
    case gui::SpinnerResult::kNext:
      data_.Set8(offset, static_cast<u8>(Wrap(value + 1, 0, last)));
      break;
    case gui::SpinnerResult::kCenter: {
      Keyboard keyboard(label + "を選んでください。\n現在[" +
                            SafeAt(list, value) + "]",
                        list);
      const int choice = keyboard.Open();
      if (choice >= 0) {
        data_.Set8(offset, static_cast<u8>(choice));
      }
      ui.input().BlockUntilRelease();
      break;
    }
    case gui::SpinnerResult::kNone:
      break;
  }
}

void PalicoEditor::NumberRow(gui::Ui& ui, int row, const std::string& label,
                             u32 offset, int min, int max,
                             int display_offset) {
  ui.Label(LabelRect(row), label);
  const int value = data_.Get8(offset);
  switch (ui.Spinner(ValueRect(row), std::to_string(value + display_offset),
                     {.changed = data_.IsChanged(offset)})) {
    case gui::SpinnerResult::kPrevious:
      data_.Set8(offset, static_cast<u8>(Clamp(value - 1, min, max)));
      break;
    case gui::SpinnerResult::kNext:
      data_.Set8(offset, static_cast<u8>(Clamp(value + 1, min, max)));
      break;
    case gui::SpinnerResult::kCenter: {
      u8 input = static_cast<u8>(value + display_offset);
      Keyboard keyboard(Utils::Format("%sを入力してください。(%d~%d)",
                                      label.c_str(), min + display_offset,
                                      max + display_offset));
      keyboard.IsHexadecimal(false);
      if (keyboard.Open(input) == 0) {
        data_.Set8(offset, static_cast<u8>(Clamp(input - display_offset, min,
                                                 max)));
      }
      ui.input().BlockUntilRelease();
      break;
    }
    case gui::SpinnerResult::kNone:
      break;
  }
}

void PalicoEditor::BasicTab(gui::Ui& ui) {
  using namespace offset;
  NumberRow(ui, 0, "レベル", kLevel, 0, kMaxLevelRaw, 1);

  ui.Label(LabelRect(1), "経験値");
  const u32 experience = data_.Get32(kExperience);
  if (ui.Button(ValueRect(1), std::to_string(experience),
                {.changed = data_.IsChanged(kExperience, 4)})) {
    u32 input = experience;
    Keyboard keyboard("経験値を入力してください。");
    keyboard.IsHexadecimal(false);
    if (keyboard.Open(input) == 0) {
      data_.Set32(kExperience, input);
    }
    ui.input().BlockUntilRelease();
  }

  ListRow(ui, 2, "サポート傾向", kSupportTrend, kSupportTrends);
  ListRow(ui, 3, "ターゲット", kTarget, kTargets);
  NumberRow(ui, 4, "親密度", kCloseness, 0, 255, 0);

  ui.Label(LabelRect(5), "切り替え");
  const u8 comment = data_.Get8(kCommentEditFlag);
  if (ui.Button(HalfValueRect(5, 0), "コメ編集:" + CommentEditText(comment),
                {.changed = data_.IsChanged(kCommentEditFlag)})) {
    data_.Set8(kCommentEditFlag,
               comment < 0x80 ? kCommentLocked : kCommentEditable);
  }
  const u8 special = data_.Get8(kSpecialDelivery);
  if (ui.Button(HalfValueRect(5, 1), "特別配信:" + SpecialDeliveryText(special),
                {.changed = data_.IsChanged(kSpecialDelivery)})) {
    data_.Set8(kSpecialDelivery, special == 1 ? 0 : 1);
  }
}

void PalicoEditor::AppearanceTab(gui::Ui& ui) {
  using namespace offset;
  ListRow(ui, 0, "声", kVoice, kVoices);
  ListRow(ui, 1, "目", kEye, kEyes);
  ListRow(ui, 2, "インナー", kInner, kInners);
  ListRow(ui, 3, "毛並み", kFurCoat, kFurCoats);
  ListRow(ui, 4, "耳", kEar, kEars);
  ListRow(ui, 5, "尻尾", kTail, kTails);
}

void PalicoEditor::PlaceholderTab(gui::Ui& ui) {
  ui.Label(LabelRect(0), "次の段階で実装します");
}

void PalicoEditor::Footer(gui::Ui& ui) {
  if (ui.Button(kPreviousRect, "L◀")) {
    SwitchTo(FindUsed(data_.index(), -1));
  }
  if (ui.Button(kNameRect, data_.CurrentText(text_field::kName) + "▼")) {
    ChoosePalicoFromList(ui.input());
  }
  if (ui.Button(kNextRect, "▶R")) {
    SwitchTo(FindUsed(data_.index(), 1));
  }
  if (ui.Button(kRevertRect, "破棄") && data_.HasChanges()) {
    data_.Revert();
    ShowStatus("変更を破棄しました");
  }
  if (ui.Button(kApplyRect, "A 適用", {.accent = true})) {
    ApplyChanges();
  }
}

// ---------------------------------------------------------------- 操作

void PalicoEditor::HandleKeys(gui::Input& input) {
  if (Controller::IsKeyPressed(Key::A)) {
    ApplyChanges();
  }
  if (Controller::IsKeyPressed(Key::L)) {
    SwitchTo(FindUsed(data_.index(), -1));
    input.BlockUntilRelease();
  }
  if (Controller::IsKeyPressed(Key::R)) {
    SwitchTo(FindUsed(data_.index(), 1));
    input.BlockUntilRelease();
  }
  if (Controller::IsKeyPressed(Key::B)) {
    RequestClose();
    input.BlockUntilRelease();
  }
}

int PalicoEditor::FindUsed(int from, int direction) const {
  for (int step = 1; step <= kPalicoCount; ++step) {
    const int index =
        ((from + direction * step) % kPalicoCount + kPalicoCount) %
        kPalicoCount;
    if (PalicoData::IsUsed(index)) {
      return index;
    }
  }
  return -1;
}

bool PalicoEditor::SwitchTo(int index) {
  if (index < 0 || index == data_.index()) {
    return false;
  }
  if (data_.HasChanges() &&
      !MessageBox("未適用の変更があります。\n破棄して切り替えますか？",
                  DialogType::DialogYesNo)()) {
    return false;
  }
  return data_.Load(index);
}

void PalicoEditor::ChoosePalicoFromList(gui::Input& input) {
  std::vector<std::string> names;
  std::vector<int> indices;
  for (int i = 0; i < kPalicoCount; ++i) {
    if (PalicoData::IsUsed(i)) {
      names.emplace_back(Utils::Format("%02d ", i + 1) +
                         PalicoData::ReadName(i));
      indices.emplace_back(i);
    }
  }
  Keyboard keyboard("ねこを選んでください。", names);
  const int choice = keyboard.Open();
  if (choice >= 0) {
    SwitchTo(indices.at(choice));
  }
  input.BlockUntilRelease();
}

void PalicoEditor::ApplyChanges() {
  if (!data_.HasChanges()) {
    ShowStatus("変更はありません");
    return;
  }
  ShowStatus(data_.Apply() ? "適用しました" : "書き込みを確認できませんでした");
}

void PalicoEditor::RequestClose() {
  if (data_.HasChanges() &&
      !MessageBox("未適用の変更があります。\n破棄して閉じますか？",
                  DialogType::DialogYesNo)()) {
    return;
  }
  running_ = false;
}

void PalicoEditor::ShowStatus(const std::string& message) {
  status_ = message;
  status_frames_ = kStatusFrames;
}

}  // namespace palico_editor

void PalicoEditorGui(MenuEntry* /*entry*/) {
  palico_editor::PalicoEditor editor(0);
  editor.Run();
}

}  // namespace CTRPluginFramework
