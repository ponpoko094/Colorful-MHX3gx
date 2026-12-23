#ifndef COLORFUL_MHX3GX_INCLUDES_PATCH_HPP_
#define COLORFUL_MHX3GX_INCLUDES_PATCH_HPP_

#include <CTRPluginFramework.hpp>

namespace CTRPluginFramework {

// patch.binを読み込んでFwkSettingsに反映する
// 読めない・サイズが違う場合は初期値に戻してpatch.binを作り直す
void LoadPatchColorData();

// 色編集メニュー一式を作って返す
MenuFolder* CreateColorEditorFolder();

}  // namespace CTRPluginFramework

#endif  // COLORFUL_MHX3GX_INCLUDES_PATCH_HPP_
