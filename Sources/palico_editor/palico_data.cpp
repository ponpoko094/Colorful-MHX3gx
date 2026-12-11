#include "palico_editor/palico_data.hpp"

#include <cstring>

namespace CTRPluginFramework::palico_editor {

u32 PalicoData::AddressOf(int index) {
  return kPalicoBaseAddress + static_cast<u32>(index) * kPalicoStride;
}

bool PalicoData::IsUsed(int index) {
  if (index < 0 || index >= kPalicoCount) {
    return false;
  }
  u8 first = 0;
  Process::Read8(AddressOf(index) + text_field::kName.offset, first);
  return first != 0;
}

std::string PalicoData::ReadName(int index) {
  std::string name;
  Process::ReadString(AddressOf(index) + text_field::kName.offset, name,
                      text_field::kName.max_bytes, StringFormat::Utf8);
  return name;
}

bool PalicoData::ReadBuffer(int index, Buffer& out) {
  const u32 address = AddressOf(index);
  for (u32 i = 0; i < kPalicoStride; i += 4) {
    u32 word = 0;
    if (!Process::Read32(address + i, word)) {
      return false;
    }
    std::memcpy(&out.at(i), &word, sizeof(word));
  }
  return true;
}

bool PalicoData::Load(int index) {
  if (index < 0 || index >= kPalicoCount || !ReadBuffer(index, current_)) {
    return false;
  }
  index_ = index;
  edit_ = current_;
  return true;
}

bool PalicoData::Apply() {
  if (index_ < 0) {
    return false;
  }
  const u32 address = AddressOf(index_);
  for (u32 i = 0; i < kPalicoStride; ++i) {
    if (edit_.at(i) != current_.at(i)) {
      Process::Write8(address + i, edit_.at(i));
    }
  }
  const Buffer expected = edit_;
  if (!Load(index_)) {
    return false;
  }
  return current_ == expected;
}

void PalicoData::Revert() { edit_ = current_; }

bool PalicoData::HasChanges() const { return edit_ != current_; }

bool PalicoData::IsChanged(u32 offset, u32 size) const {
  return std::memcmp(&edit_.at(offset), &current_.at(offset), size) != 0;
}

bool PalicoData::IsChanged(const TextField& field) const {
  return IsChanged(field.offset, field.capacity);
}

u32 PalicoData::Read32From(const Buffer& buffer, u32 offset) {
  u32 value = 0;
  std::memcpy(&value, &buffer.at(offset), sizeof(value));
  return value;
}

u32 PalicoData::Get32(u32 offset) const { return Read32From(edit_, offset); }

u32 PalicoData::Current32(u32 offset) const {
  return Read32From(current_, offset);
}

void PalicoData::Set32(u32 offset, u32 value) {
  std::memcpy(&edit_.at(offset), &value, sizeof(value));
}

std::string PalicoData::ReadTextFrom(const Buffer& buffer,
                                     const TextField& field) {
  const char* begin = reinterpret_cast<const char*>(&buffer.at(field.offset));
  return std::string(begin, strnlen(begin, field.max_bytes));
}

std::string PalicoData::GetText(const TextField& field) const {
  return ReadTextFrom(edit_, field);
}

std::string PalicoData::CurrentText(const TextField& field) const {
  return ReadTextFrom(current_, field);
}

bool PalicoData::SetText(const TextField& field, const std::string& text) {
  if (text.size() > field.max_bytes) {
    return false;
  }
  std::memset(&edit_.at(field.offset), 0, field.capacity);
  std::memcpy(&edit_.at(field.offset), text.data(), text.size());
  return true;
}

}  // namespace CTRPluginFramework::palico_editor
