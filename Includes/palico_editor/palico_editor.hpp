#ifndef COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_EDITOR_HPP_
#define COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_EDITOR_HPP_

#include <CTRPluginFramework.hpp>

#include <string>
#include <vector>

#include "palico_editor/gui.hpp"
#include "palico_editor/palico_data.hpp"

namespace CTRPluginFramework {

// メニュー項目から呼ぶ入口
void PalicoEditorGui(MenuEntry* entry);

namespace palico_editor {

class PalicoEditor {
 public:
  explicit PalicoEditor(int start_index);
  void Run();

 private:
  enum Tab { kBasic, kSkill, kAppearance, kColor, kName, kTabCount };

  void DrawTop(const Screen& screen);
  void DrawTopBasic(const Screen& screen, int y);
  void DrawTopAppearance(const Screen& screen, int y);
  void DrawBottom(gui::Ui& ui);
  void BasicTab(gui::Ui& ui);
  void AppearanceTab(gui::Ui& ui);
  void PlaceholderTab(gui::Ui& ui);
  void Footer(gui::Ui& ui);
  void HandleKeys(gui::Input& input);

  // リストの値(u8)を◀▶で切り替える行。中央タップで一覧から選ぶ。
  void ListRow(gui::Ui& ui, int row, const std::string& label, u32 offset,
               const std::vector<std::string>& list);
  // 数値(u8)を◀▶で増減する行。中央タップでテンキー入力。
  void NumberRow(gui::Ui& ui, int row, const std::string& label, u32 offset,
                 int min, int max, int display_offset);

  bool SwitchTo(int index);
  int FindUsed(int from, int direction) const;
  void ChoosePalicoFromList(gui::Input& input);
  void ApplyChanges();
  void RequestClose();
  void ShowStatus(const std::string& message);

  PalicoData data_;
  int tab_ = kBasic;
  bool running_ = true;
  std::string status_;
  int status_frames_ = 0;
};

}  // namespace palico_editor
}  // namespace CTRPluginFramework

#endif  // COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_EDITOR_HPP_
