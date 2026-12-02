// Application identity. The fork uses its own reverse-DNS id; the binary and
// user-visible name stay linpaint / Paint.
#pragma once

#include <QString>

namespace lp {

inline constexpr const char *AppId = "io.github.jpsutton.Linpaint";
inline constexpr const char *AppName = "linpaint";
inline constexpr const char *AppDisplayName = "Paint";
inline constexpr const char *AppVersion = "7.0";

} // namespace lp
