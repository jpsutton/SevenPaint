// Shared image comparison helpers for golden tests.
#pragma once

#include <QImage>

#include <algorithm>
#include <cmath>

namespace testutil {

struct DiffResult {
    bool sameSize = false;
    double meanAbsDifference = 0.0;
    int maxDifference = 0;
};

inline DiffResult compareImages(const QImage &a, const QImage &b)
{
    DiffResult result;
    if (a.size() != b.size())
        return result;
    result.sameSize = true;
    const QImage ia = a.convertToFormat(QImage::Format_ARGB32);
    const QImage ib = b.convertToFormat(QImage::Format_ARGB32);
    long long total = 0;
    long long count = 0;
    for (int y = 0; y < ia.height(); ++y) {
        const QRgb *pa = reinterpret_cast<const QRgb *>(ia.constScanLine(y));
        const QRgb *pb = reinterpret_cast<const QRgb *>(ib.constScanLine(y));
        for (int x = 0; x < ia.width(); ++x) {
            const int dr = std::abs(qRed(pa[x]) - qRed(pb[x]));
            const int dg = std::abs(qGreen(pa[x]) - qGreen(pb[x]));
            const int db = std::abs(qBlue(pa[x]) - qBlue(pb[x]));
            const int da = std::abs(qAlpha(pa[x]) - qAlpha(pb[x]));
            const int d = std::max({ dr, dg, db, da });
            result.maxDifference = std::max(result.maxDifference, d);
            total += dr + dg + db + da;
            count += 4;
        }
    }
    result.meanAbsDifference = count ? double(total) / double(count) : 0.0;
    return result;
}

} // namespace testutil
