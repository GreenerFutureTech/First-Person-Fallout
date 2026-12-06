#include "first_person_wall_depth.h"

#include <array>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

using fallout::FirstPersonWallDepthSpan;

static void check(const std::vector<FirstPersonWallDepthSpan>& nearer,
    const std::vector<FirstPersonWallDepthSpan>& farther)
{
    std::vector<FirstPersonWallDepthSpan> merged;
    fallout::firstPersonMergeWallDepthSpans(nearer, farther, merged);

    for (int y = -2; y < 24; y++) {
        double expected = 0.0;
        for (const FirstPersonWallDepthSpan& span : farther) {
            if (span.top <= y && y < span.bottom) {
                expected = span.depth;
                break;
            }
        }
        for (const FirstPersonWallDepthSpan& span : nearer) {
            if (span.top <= y && y < span.bottom) {
                expected = span.depth;
                break;
            }
        }

        double actual = 0.0;
        for (const FirstPersonWallDepthSpan& span : merged) {
            if (span.top <= y && y < span.bottom) {
                actual = span.depth;
                break;
            }
        }
        if (actual != expected) {
            std::abort();
        }
    }

    for (std::size_t index = 0; index < merged.size(); index++) {
        if (merged[index].top >= merged[index].bottom
            || (index > 0 && merged[index - 1].bottom > merged[index].top)
            || (index > 0 && merged[index - 1].bottom == merged[index].top
                && merged[index - 1].depth == merged[index].depth)) {
            std::abort();
        }
    }
}

int main()
{
    constexpr int textureSize = 64;
    std::array<unsigned char, textureSize * textureSize> alpha {};
    for (int y = 0; y < textureSize; y++) {
        for (int x = 0; x < textureSize; x++) {
            alpha[y * textureSize + x] = ((y + 1) & 7) < 2 ? 0 : 255;
        }
    }
    std::mt19937 textureRandom(9023);
    for (int trial = 0; trial < 5000; trial++) {
        const int top = static_cast<int>(textureRandom() % 120);
        const double scale = 1.0 + textureRandom() % 20000;
        const int bottom = std::min(2160,
            top + std::max(1, static_cast<int>(scale / 2.0)));
        const int textureX = static_cast<int>(textureRandom() % textureSize);
        const double depth = 1.0 + textureRandom() % 32;
        std::vector<FirstPersonWallDepthSpan> spans;
        fallout::firstPersonAppendTextureDepthSpans(top, bottom, top, scale,
            textureSize, textureSize * 4, alpha.data(), textureX, depth, spans);
        std::size_t spanIndex = 0;
        for (int y = top; y < bottom; y++) {
            const int textureY = static_cast<int>((y - top) * textureSize / scale)
                % textureSize;
            const bool expected = alpha[textureY * textureSize + textureX] != 0;
            while (spanIndex < spans.size() && spans[spanIndex].bottom <= y) {
                spanIndex++;
            }
            const bool actual = spanIndex < spans.size()
                && spans[spanIndex].top <= y && y < spans[spanIndex].bottom;
            if (actual != expected
                || (actual && spans[spanIndex].depth != depth)) {
                std::abort();
            }
        }
    }

    check({}, {});
    check({ { 2, 5, 1.0 }, { 8, 11, 1.0 } },
        { { 1, 12, 3.0 } });
    check({ { 3, 6, 1.0 }, { 9, 12, 1.0 } },
        { { 1, 14, 2.0 } });
    check({ { 4, 10, 1.0 } }, { { 1, 14, 2.0 } });
    check({}, { { 2, 4, 2.0 }, { 4, 8, 2.0 } });

    std::mt19937 random(2417);
    for (int trial = 0; trial < 20000; trial++) {
        std::vector<FirstPersonWallDepthSpan> nearer;
        std::vector<FirstPersonWallDepthSpan> farther;
        for (std::vector<FirstPersonWallDepthSpan>* spans : { &nearer, &farther }) {
            int y = -2;
            while (y < 20) {
                y += static_cast<int>(random() % 4);
                if (y >= 20) {
                    break;
                }
                const int bottom = std::min(22, y + 1 + static_cast<int>(random() % 5));
                spans->push_back({ y, bottom, 1.0 + random() % 8 });
                y = bottom;
            }
        }
        check(nearer, farther);
    }

    std::puts("First-person wall depth span tests passed");
}
