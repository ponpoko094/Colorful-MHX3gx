#ifndef COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_DATA_HPP_
#define COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_DATA_HPP_

#include <CTRPluginFramework.hpp>

#include <array>
#include <string>

namespace CTRPluginFramework::palico_editor {

constexpr u32 kPalicoBaseAddress = 0x83388E0;
constexpr u32 kPalicoStride = 0x494;
constexpr int kPalicoCount = 60;

// ねこ1匹分のデータ(0x494バイト)の中のオフセット
namespace offset {
constexpr u32 kExperience = 0x00;              // u32
constexpr u32 kLevel = 0x04;                   // 0~49(表示は+1)
constexpr u32 kSupportTrend = 0x05;            // サポート傾向
constexpr u32 kCloseness = 0x06;               // 親密度
constexpr u32 kTarget = 0x07;                  // ターゲット
constexpr u32 kEquipmentSupportAction = 0x08;  // 8枠
constexpr u32 kEquipmentSkill = 0x10;          // 8枠
constexpr u32 kLearnSupportAction = 0x18;      // 16枠
constexpr u32 kLearnSkill = 0x28;              // 12枠
constexpr u32 kCommentEditFlag = 0xC0;         // 0x80未満で編集可能
constexpr u32 kSpecialDelivery = 0xC1;         // 1で特別配信表示
constexpr u32 kVoice = 0x1E1;
constexpr u32 kEye = 0x1E2;
constexpr u32 kInner = 0x1E3;
constexpr u32 kFurCoat = 0x1E6;
constexpr u32 kEar = 0x1E7;
constexpr u32 kTail = 0x1E8;
constexpr u32 kBodyHairColor = 0x1EC;  // R,G,B
constexpr u32 kRightEyeColor = 0x1F0;  // R,G,B
constexpr u32 kLeftEyeColor = 0x1F4;   // R,G,B
constexpr u32 kInnerColor = 0x1F8;     // R,G,B
}  // namespace offset

// 文字列の欄。capacityは0で埋める範囲、max_bytesは書き込める最大バイト数。
// max_bytesは旧実装から推定した値なので、実機でゲーム側の上限を確認すること。
struct TextField {
  u32 offset;
  u32 capacity;
  u32 max_bytes;
};

namespace text_field {
constexpr TextField kName{0x21E, 32, 30};
constexpr TextField kComment{0x40, 60, 59};
constexpr TextField kGodParent{0x7C, 32, 30};
constexpr TextField kPredecessorHusband{0x9C, 32, 30};
}  // namespace text_field

// ゲーム中の値(current)と編集中の値(edit)を両方持つ。
// 書き込みはApply()のときだけ行う。
class PalicoData {
 public:
  static u32 AddressOf(int index);
  static bool IsUsed(int index);
  static std::string ReadName(int index);

  bool Load(int index);
  // 変更のあったバイトだけ書き込み、読み直す。読み直した値が編集内容と一致すればtrue。
  bool Apply();
  void Revert();

  int index() const { return index_; }
  bool HasChanges() const;
  bool IsChanged(u32 offset, u32 size = 1) const;
  bool IsChanged(const TextField& field) const;

  u8 Get8(u32 offset) const { return edit_.at(offset); }
  void Set8(u32 offset, u8 value) { edit_.at(offset) = value; }
  u32 Get32(u32 offset) const;
  void Set32(u32 offset, u32 value);
  std::string GetText(const TextField& field) const;
  // max_bytesを超える場合は何もせずfalse
  bool SetText(const TextField& field, const std::string& text);

  u8 Current8(u32 offset) const { return current_.at(offset); }
  u32 Current32(u32 offset) const;
  std::string CurrentText(const TextField& field) const;

 private:
  using Buffer = std::array<u8, kPalicoStride>;
  static bool ReadBuffer(int index, Buffer& out);
  static u32 Read32From(const Buffer& buffer, u32 offset);
  static std::string ReadTextFrom(const Buffer& buffer, const TextField& field);

  int index_ = -1;
  Buffer current_{};
  Buffer edit_{};
};

}  // namespace CTRPluginFramework::palico_editor

#endif  // COLORFUL_MHX3GX_INCLUDES_PALICO_EDITOR_PALICO_DATA_HPP_
