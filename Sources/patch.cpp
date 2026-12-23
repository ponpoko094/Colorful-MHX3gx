#include "patch.hpp"

#include <CTRPluginFramework.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <optional>
#include <vector>

#include "types.h"

namespace CTRPluginFramework {
namespace {

constexpr const char* kPath = "patch.bin";

using Rgb = std::array<u8, 3>;
static_assert(sizeof(Rgb) == 3, "patch.bin の互換性が崩れます");

// ColorはCTRPF側の定義でunionになっているため、ここだけ許可する
// NOLINTNEXTLINE(cppcoreguidelines-pro-type-union-access)
Rgb ToRgb(const Color& color) { return {color.r, color.g, color.b}; }

Color ToColor(const Rgb& rgb) { return {rgb.at(0), rgb.at(1), rgb.at(2)}; }

// CreateColorEditorFolderのfoldersと同じ並びにする。
enum class Group : u8 { kUi, kKbd, kCkbd };

struct Slot {
  Group group;
  const char* name;
  Color def;
  Color* target;
};

Slot MakeSlot(Group group, const char* name, u32 def, Color& target) {
  return {
      .group = group,
      .name = name,
      .def = ToColor({
          static_cast<u8>(def >> 16U),
          static_cast<u8>(def >> 8U),
          static_cast<u8>(def),
      }),
      .target = &target,
  };
}

// patch.bin内の並び順
const auto& Slots() {
  using enum Group;
  FwkSettings& fwk = FwkSettings::Get();
  auto& kbd = fwk.Keyboard;
  auto& ckbd = fwk.CustomKeyboard;
  static const std::array slots{
      MakeSlot(kUi, "メインテキスト", 0xFFFFFF, fwk.MainTextColor),
      MakeSlot(kUi, "ウィンドウタイトル", 0xFFFFFF, fwk.WindowTitleColor),
      MakeSlot(kUi, "選択中の項目", 0xFFFFFF, fwk.MenuSelectedItemColor),
      MakeSlot(kUi, "非選択の項目", 0xC0C0C0, fwk.MenuUnselectedItemColor),
      MakeSlot(kUi, "背景(メイン)", 0x000000, fwk.BackgroundMainColor),
      MakeSlot(kUi, "背景(サブ)", 0x151515, fwk.BackgroundSecondaryColor),
      MakeSlot(kUi, "枠線", 0xFFFFFF, fwk.BackgroundBorderColor),
      MakeSlot(kKbd, "背景", 0x000000, kbd.Background),
      MakeSlot(kKbd, "キー背景", 0x000000, kbd.KeyBackground),
      MakeSlot(kKbd, "キー背景(押下)", 0xC0C0C0, kbd.KeyBackgroundPressed),
      MakeSlot(kKbd, "キー文字", 0xFFFFFF, kbd.KeyText),
      MakeSlot(kKbd, "キー文字(押下)", 0xFFFFFF, kbd.KeyTextPressed),
      MakeSlot(kKbd, "キー文字(無効)", 0x696969, kbd.KeyTextDisabled),
      MakeSlot(kKbd, "カーソル", 0xFFFFFF, kbd.Cursor),
      MakeSlot(kKbd, "入力文字", 0xFFFFFF, kbd.Input),
      MakeSlot(kCkbd, "背景(メイン)", 0x000000, ckbd.BackgroundMain),
      MakeSlot(kCkbd, "背景(サブ)", 0x151515, ckbd.BackgroundSecondary),
      MakeSlot(kCkbd, "枠線", 0xFFFFFF, ckbd.BackgroundBorder),
      MakeSlot(kCkbd, "キー背景", 0x515151, ckbd.KeyBackground),
      MakeSlot(kCkbd, "キー背景(押下)", 0xDCDCDC, ckbd.KeyBackgroundPressed),
      MakeSlot(kCkbd, "キー文字", 0xFFFFFF, ckbd.KeyText),
      MakeSlot(kCkbd, "キー文字(押下)", 0x000000, ckbd.KeyTextPressed),
      MakeSlot(kCkbd, "スクロールバー背景", 0xC0C0C0, ckbd.ScrollBarBackground),
      MakeSlot(kCkbd, "スクロールバーつまみ", 0xDCDCDC, ckbd.ScrollBarThumb),
  };
  return slots;
}

// 現在の画面の色をpatch.binに書き出す。
void Save() {
  const auto& slots = Slots();
  std::vector<Rgb> data(slots.size());
  std::ranges::transform(slots, data.begin(),
                         [](const Slot& slot) { return ToRgb(*slot.target); });

  File file;
  if (File::Open(file, kPath, File::RWC | File::TRUNCATE) == File::SUCCESS) {
    file.Write(data.data(), data.size() * sizeof(Rgb));
  }
}

// patch.binを読んで画面の色に反映する。
bool Load() {
  const auto& slots = Slots();
  std::vector<Rgb> data(slots.size());
  const std::size_t bytes = data.size() * sizeof(Rgb);

  File file;
  if (File::Open(file, kPath, File::READ) != File::SUCCESS ||
      file.GetSize() != bytes ||
      file.Read(data.data(), bytes) != File::SUCCESS) {
    return false;
  }

  for (std::size_t i = 0; i < slots.size(); ++i) {
    *slots.at(i).target = ToColor(data.at(i));
  }
  return true;
}

void ResetToDefault() {
  for (const Slot& slot : Slots()) {
    *slot.target = slot.def;
  }
  Save();
}

std::optional<Rgb> PickColor(Rgb rgb) {
  const int choice = Keyboard("どの値を変更しますか？", {"R", "G", "B"}).Open();
  if (choice < 0) {
    return std::nullopt;
  }

  u8& value = rgb.at(static_cast<std::size_t>(choice));
  if (Keyboard("値を入力してください").Open(value, value) != 0) {
    return std::nullopt;
  }
  return rgb;
}

void EditColor(MenuEntry* entry) {
  Color& color = *static_cast<Color*>(entry->GetArg());

  const std::optional<Rgb> picked = PickColor(ToRgb(color));
  if (picked.has_value()) {
    color = ToColor(*picked);
    Save();
  }
}

}  // namespace

void LoadPatchColorData() {
  if (!Load()) {
    ResetToDefault();
  }
}

MenuFolder* CreateColorEditorFolder() {
  const std::array folders{
      new MenuFolder("UI"),
      new MenuFolder("キーボード"),
      new MenuFolder("カスタムキーボード"),
  };

  for (const Slot& slot : Slots()) {
    auto* entry = new MenuEntry(slot.name, nullptr, EditColor);
    entry->SetArg(slot.target);
    folders.at(static_cast<std::size_t>(slot.group))->Append(entry);
  }

  auto* root = new MenuFolder("CTRPFの色を変更");
  for (MenuFolder* folder : folders) {
    root->Append(folder);
  }
  root->Append(new MenuEntry("色を初期値に戻す", nullptr, [](MenuEntry*) {
    if (Keyboard("初期値に戻しますか？", {"はい", "いいえ"}).Open() == 0) {
      ResetToDefault();
    }
  }));

  return root;
}

}  // namespace CTRPluginFramework
