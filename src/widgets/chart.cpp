//
// EOGSChart 实现
//
#include "chart.h"
#include <algorithm>
#include <cstdio>

EOGSChart::EOGSChart(float _x, float _y, float _w, float _h, bool _isRelative, uint16_t _maxPoints)
    : EOGSWidget<EOGSChart>(_x, _y, _w, _h, _isRelative),
      maxPoints(_maxPoints == 0 ? 1 : _maxPoints) {
}

int8_t EOGSChart::addSeries(DrawColor color) {
    if (series.size() >= MAX_SERIES) return -1;
    Series s;
    s.color = color;
    s.buf.assign(maxPoints, 0.0f);
    series.push_back(std::move(s));
    return static_cast<int8_t>(series.size() - 1);
}

void EOGSChart::push(uint8_t seriesIndex, float value) {
    if (seriesIndex >= series.size()) return;
    Series& s = series[seriesIndex];
    s.buf[s.head] = value;
    s.head = static_cast<uint16_t>((s.head + 1) % maxPoints);
    if (s.count < maxPoints) s.count++;
}

void EOGSChart::clear() {
    for (Series& s : series) {
        s.head = 0;
        s.count = 0;
    }
}

uint16_t EOGSChart::getPointCount() const {
    uint16_t n = 0;
    for (const Series& s : series) n = std::max(n, s.count);
    return n;
}

float EOGSChart::sampleAt(const Series& s, uint16_t i) const {
    if (s.count == 0 || i >= s.count) return 0.0f;
    uint16_t idx = static_cast<uint16_t>((s.head + maxPoints - s.count + i) % maxPoints);
    return s.buf[idx];
}

EOGSChart* EOGSChart::setAutoScale(bool on) {
    autoScale = on;
    return this;
}

EOGSChart* EOGSChart::setYRange(float minV, float maxV) {
    fixedMin = minV;
    fixedMax = maxV;
    autoScale = false;
    return this;
}

EOGSChart* EOGSChart::setGrid(bool on) {
    grid = on;
    return this;
}

EOGSChart* EOGSChart::setBorder(bool on) {
    border = on;
    return this;
}

EOGSChart* EOGSChart::setShowScale(bool on) {
    showScale = on;
    return this;
}

void EOGSChart::render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) {
    if (!visible || eogs == nullptr) return;

    updateDimension(parentW, parentH);
    updateRenderPos(eogs, parentRX, parentRY, parentW, parentH);
    if (!insideOfRenderArea && !renderOutsideOfRenderArea) return;

    const int16_t bw = static_cast<int16_t>(w);
    const int16_t bh = static_cast<int16_t>(h);
    if (bw < 4 || bh < 4) return;

    const int16_t inset = border ? 1 : 0;
    const int16_t x0 = renderX + inset;
    const int16_t y0 = renderY + inset;
    const int16_t pw = static_cast<int16_t>(bw - inset * 2);
    const int16_t ph = static_cast<int16_t>(bh - inset * 2);
    if (pw < 2 || ph < 2) return;

    /* ---- 1. 计算量程 ---- */
    float lo = 1e9f, hi = -1e9f;
    for (const Series& s : series) {
        for (uint16_t i = 0; i < s.count; ++i) {
            const float v = sampleAt(s, i);
            lo = std::min(lo, v);
            hi = std::max(hi, v);
        }
    }
    if (!autoScale) {
        lo = fixedMin;
        hi = fixedMax;
    } else if (lo > hi) {
        lo = 0.0f;
        hi = 100.0f;
    }
    if (hi - lo < 1e-3f) {          /* 全平：撑开一点，避免除零 */
        lo -= 1.0f;
        hi += 1.0f;
    }
    const float pad = (hi - lo) * 0.08f;
    lo -= pad;
    hi += pad;

    /* ---- 2. 网格（水平虚线，避免和数据线混淆） ---- */
    if (grid) {
        eogs->setDrawColor(DrawColor::WHITE);
        for (int i = 1; i < 4; ++i) {
            const int16_t gy = static_cast<int16_t>(y0 + (int32_t)ph * i / 4);
            eogs->drawHDottedLine(x0, gy, pw);
        }
    }

    /* ---- 3. 数据线（裁剪到绘图区） ---- */
    eogs->setClipWindow(x0, y0, static_cast<int16_t>(x0 + pw - 1), static_cast<int16_t>(y0 + ph - 1));
    for (const Series& s : series) {
        if (s.count == 0) continue;
        eogs->setDrawColor(s.color);

        if (s.count == 1) {
            const float t = (sampleAt(s, 0) - lo) / (hi - lo);
            const int16_t cy = static_cast<int16_t>(y0 + ph - 1 - t * (ph - 1));
            eogs->drawPixel(x0, static_cast<int16_t>(std::max((int)y0, std::min((int)(y0 + ph - 1), (int)cy))));
            continue;
        }

        int16_t px = 0, py = 0;
        for (uint16_t i = 0; i < s.count; ++i) {
            const float t = (sampleAt(s, i) - lo) / (hi - lo);
            const int16_t cx = static_cast<int16_t>(x0 + (int32_t)i * (pw - 1) / (s.count - 1));
            const int16_t cy = static_cast<int16_t>(y0 + ph - 1 - t * (ph - 1));
            if (i > 0) eogs->drawLine(px, py, cx, cy);
            px = cx;
            py = cy;
        }
    }
    eogs->setMaxClipWindow();

    /* ---- 4. 边框 / 量程标注 ---- */
    if (border) {
        eogs->setDrawColor(DrawColor::WHITE);
        eogs->drawFrame(renderX, renderY, bw, bh);
    }
    if (showScale) {
        eogs->setFont(eogs->getDefaultFont());
        eogs->setDrawColor(DrawColor::WHITE);
        char buf[12];
        const int16_t fh = static_cast<int16_t>(eogs->getHAL()->getFontHeight());
        std::snprintf(buf, sizeof(buf), "%.0f", hi);
        eogs->drawText(static_cast<int16_t>(x0 + 1), static_cast<int16_t>(y0 + 1), buf);
        std::snprintf(buf, sizeof(buf), "%.0f", lo);
        eogs->drawText(static_cast<int16_t>(x0 + 1),
                       static_cast<int16_t>(y0 + ph - fh - 1), buf);
    }
}
