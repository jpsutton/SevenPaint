// Headless --convert entry point.
#pragma once

#include <QString>

namespace lp {

bool convertImage(const QString &input, const QString &output,
                  const QString &format, QString *error);
int runConvert(int argc, char **argv);

} // namespace lp
