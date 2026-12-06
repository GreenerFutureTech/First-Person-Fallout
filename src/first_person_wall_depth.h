#ifndef FALLOUT_FIRST_PERSON_WALL_DEPTH_H_
#define FALLOUT_FIRST_PERSON_WALL_DEPTH_H_

#include <algorithm>
#include <cstddef>
#include <limits>
#include <vector>

#include "first_person_texture_runs.h"

namespace fallout {

struct FirstPersonWallDepthSpan {
    int top;
    int bottom;
    double depth;
};

inline void firstPersonAppendTextureDepthSpans(int top, int bottom,
    double textureOrigin, double textureScale, int textureSize,
    int minimumRunScale, const unsigned char* alpha, int textureX,
    double depth, std::vector<FirstPersonWallDepthSpan>& spans)
{
    const bool magnified = textureScale >= minimumRunScale;
    for (int y = top; y < bottom;) {
        int textureY = firstPersonTextureRow(y, textureOrigin, textureScale, textureSize)
            % textureSize;
        if (textureY < 0) {
            textureY += textureSize;
        }
        const int end = magnified
            ? firstPersonTextureRunEnd(
                  y, bottom, textureOrigin, textureScale, textureSize)
            : y + 1;
        if (alpha[textureY * textureSize + textureX] != 0) {
            if (!spans.empty() && spans.back().bottom == y
                && spans.back().depth == depth) {
                spans.back().bottom = end;
            } else {
                spans.push_back({ y, end, depth });
            }
        }
        y = end;
    }
}

// Inputs are sorted, non-overlapping spans. The nearer list wins overlaps;
// gaps stay empty so transparent texels can reveal the next surface.
inline void firstPersonMergeWallDepthSpans(
    const std::vector<FirstPersonWallDepthSpan>& nearer,
    const std::vector<FirstPersonWallDepthSpan>& farther,
    std::vector<FirstPersonWallDepthSpan>& merged)
{
    merged.clear();
    std::size_t nearerIndex = 0;
    std::size_t fartherIndex = 0;
    int y = std::numeric_limits<int>::max();
    if (!nearer.empty()) {
        y = std::min(y, nearer.front().top);
    }
    if (!farther.empty()) {
        y = std::min(y, farther.front().top);
    }
    if (y == std::numeric_limits<int>::max()) {
        return;
    }

    while (nearerIndex < nearer.size() || fartherIndex < farther.size()) {
        while (nearerIndex < nearer.size()
            && nearer[nearerIndex].bottom <= y) {
            ++nearerIndex;
        }
        while (fartherIndex < farther.size()
            && farther[fartherIndex].bottom <= y) {
            ++fartherIndex;
        }

        const bool hasNearer = nearerIndex < nearer.size()
            && nearer[nearerIndex].top <= y;
        const bool hasFarther = fartherIndex < farther.size()
            && farther[fartherIndex].top <= y;
        if (!hasNearer && !hasFarther) {
            const int nextNearer = nearerIndex < nearer.size()
                ? nearer[nearerIndex].top
                : std::numeric_limits<int>::max();
            const int nextFarther = fartherIndex < farther.size()
                ? farther[fartherIndex].top
                : std::numeric_limits<int>::max();
            y = std::min(nextNearer, nextFarther);
            continue;
        }

        int nextY = std::numeric_limits<int>::max();
        if (hasNearer) {
            nextY = std::min(nextY, nearer[nearerIndex].bottom);
        } else if (nearerIndex < nearer.size()) {
            nextY = std::min(nextY, nearer[nearerIndex].top);
        }
        if (hasFarther) {
            nextY = std::min(nextY, farther[fartherIndex].bottom);
        } else if (fartherIndex < farther.size()) {
            nextY = std::min(nextY, farther[fartherIndex].top);
        }

        const double depth = hasNearer
            ? nearer[nearerIndex].depth
            : farther[fartherIndex].depth;
        if (!merged.empty() && merged.back().bottom == y
            && merged.back().depth == depth) {
            merged.back().bottom = nextY;
        } else {
            merged.push_back({ y, nextY, depth });
        }
        y = nextY;
    }
}

} // namespace fallout

#endif // FALLOUT_FIRST_PERSON_WALL_DEPTH_H_
