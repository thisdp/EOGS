//
// 布局容器实现
//
#include "layout.h"
#include <algorithm>

EOGSLayoutBase::EOGSLayoutBase(float _x, float _y, float _w, float _h, bool _isRelative,
                               int16_t _padding, int16_t _gap)
    : EOGSWidgetBase(_x, _y, _w, _h, _isRelative),
      gap(_gap < 0 ? 0 : _gap) {
    setPadding(_padding);
}

EOGSLayoutBase::~EOGSLayoutBase() {
    for (EOGSWidgetBase* child : children) {
        if (child) delete child;
    }
    children.clear();
}

float EOGSLayoutBase::alignFactor(EOGSLayoutAlign a) {
    switch (a) {
        case EOGSLayoutAlign::Center: return 0.5f;
        case EOGSLayoutAlign::End:    return 1.0f;
        default:                      return 0.0f;
    }
}

void EOGSLayoutBase::place(EOGSWidgetBase* child, int16_t cx, int16_t cy, int16_t cw, int16_t ch) {
    if (child == nullptr) return;
    if (child->getX() != cx || child->getY() != cy) {
        child->setPosition(cx, cy, false, false);
    }
    if (child->getW() != cw || child->getH() != ch) {
        child->setSize(cw, ch, false, false);
    }
}

void EOGSLayoutBase::setFocused(bool f) {
    focused = f;
    for (EOGSWidgetBase* c : children) {
        if (c) c->setForegroundColor(f ? DrawColor::BLACK : DrawColor::WHITE);
    }
}

void EOGSLayoutBase::render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) {
    if (!visible || eogs == nullptr) return;

    updateDimension(parentW, parentH);
    updateRenderPos(eogs, parentRX, parentRY, parentW, parentH);

    const int16_t innerW = static_cast<int16_t>(w - padLeft - padRight);
    const int16_t innerH = static_cast<int16_t>(h - padTop - padBottom);
    if (innerW > 0 && innerH > 0) layoutChildren(innerW, innerH);

    /* 选中：先把整行刷成白底，子控件的文字随后用黑色画上去 */
    if (focused) {
        eogs->setDrawColor(DrawColor::WHITE);
        eogs->drawBox(renderX, renderY, static_cast<int16_t>(w), static_cast<int16_t>(h));
    }

    renderChildren(eogs, false);
}

void EOGSRow::layoutChildren(int16_t innerW, int16_t innerH) {
    int16_t n = 0;
    for (EOGSWidgetBase* c : children) {
        if (c && c->isVisible()) ++n;
    }
    if (n <= 0) return;

    int16_t cellW = static_cast<int16_t>((innerW - gap * (n - 1)) / n);
    if (cellW < 1) cellW = 1;
    const float k = alignFactor(crossAlign);

    int16_t idx = 0;
    for (EOGSWidgetBase* c : children) {
        if (c == nullptr || !c->isVisible()) continue;

        const int16_t cx = static_cast<int16_t>(padLeft + idx * (cellW + gap));
        int16_t ch = innerH;
        int16_t cy = padTop;
        if (crossAlign != EOGSLayoutAlign::Stretch) {
            ch = c->getH();
            if (ch <= 0 || ch > innerH) ch = innerH;
            cy = static_cast<int16_t>(padTop + (innerH - ch) * k);
        }
        place(c, cx, cy, cellW, ch);
        ++idx;
    }
}

void EOGSColumn::layoutChildren(int16_t innerW, int16_t innerH) {
    int16_t n = 0;
    for (EOGSWidgetBase* c : children) {
        if (c && c->isVisible()) ++n;
    }
    if (n <= 0) return;

    int16_t cellH = static_cast<int16_t>((innerH - gap * (n - 1)) / n);
    if (cellH < 1) cellH = 1;
    const float k = alignFactor(crossAlign);

    int16_t idx = 0;
    for (EOGSWidgetBase* c : children) {
        if (c == nullptr || !c->isVisible()) continue;

        const int16_t cy = static_cast<int16_t>(padTop + idx * (cellH + gap));
        int16_t cw = innerW;
        int16_t cx = padLeft;
        if (crossAlign != EOGSLayoutAlign::Stretch) {
            cw = c->getW();
            if (cw <= 0 || cw > innerW) cw = innerW;
            cx = static_cast<int16_t>(padLeft + (innerW - cw) * k);
        }
        place(c, cx, cy, cw, cellH);
        ++idx;
    }
}
