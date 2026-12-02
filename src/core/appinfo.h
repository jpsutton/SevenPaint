// Application identity. The window title says "Paint", like the original; the
// product, its packages and its settings are SevenPaint / sevenpaint.
#pragma once

#include <QString>

namespace lp {

inline constexpr const char *AppId = "io.github.jpsutton.SevenPaint";
inline constexpr const char *AppName = "sevenpaint";
inline constexpr const char *AppDisplayName = "SevenPaint";
#ifndef SEVENPAINT_VERSION
#define SEVENPAINT_VERSION "0.0.0"
#endif
inline constexpr const char *AppVersion = SEVENPAINT_VERSION;

} // namespace lp
