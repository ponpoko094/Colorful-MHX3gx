#ifndef COLORFUL_MHX3GX_INCLUDES_VERSION_HPP_
#define COLORFUL_MHX3GX_INCLUDES_VERSION_HPP_

#include <cstdint>

namespace CTRPluginFramework {

// release-pleaseが行末のコメントを目印にして書き換えるので消さないこと
inline constexpr std::uint32_t kVersionMajor = 4;     // x-release-please-major
inline constexpr std::uint32_t kVersionMinor = 2;     // x-release-please-minor
inline constexpr std::uint32_t kVersionRevision = 0;  // x-release-please-patch

}  // namespace CTRPluginFramework

#endif  // COLORFUL_MHX3GX_INCLUDES_VERSION_HPP_
