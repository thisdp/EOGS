//
// EOGSFocusManager 实现
//
#include "focus.h"
#include <algorithm>

EOGSFocusManager* EOGSFocusManager::s_active = nullptr;

EOGSFocusManager::EOGSFocusManager(EOGS& _eogs, bool autoRenderRing) : eogs(&_eogs) {
    if (autoRenderRing) {
        s_active = this;
        eogs->postRender = &EOGSFocusManager::postRenderTrampoline;
    }
}

EOGSFocusManager::~EOGSFocusManager() {
    if (s_active == this) {
        s_active = nullptr;
        if (eogs != nullptr && eogs->postRender == &EOGSFocusManager::postRenderTrampoline) {
            eogs->postRender = nullptr;
        }
    }
}

EOGSFocusManager* EOGSFocusManager::add(EOGSWidgetBase* widget) {
    if (widget == nullptr) return this;
    if (std::find(items.begin(), items.end(), widget) != items.end()) return this;
    items.push_back(widget);
    if (index < 0) { index = 0; syncFocus(nullptr); }
    return this;
}

EOGSFocusManager* EOGSFocusManager::remove(EOGSWidgetBase* widget) {
    EOGSWidgetBase* prev = getFocused();
    auto it = std::find(items.begin(), items.end(), widget);
    if (it != items.end()) {
        const int16_t at = static_cast<int16_t>(it - items.begin());
        items.erase(it);
        if (items.empty()) {
            index = -1;
        } else if (index >= static_cast<int16_t>(items.size())) {
            index = static_cast<int16_t>(items.size() - 1);
        } else if (at < index) {
            --index;
        }
        if (prev == widget) prev = nullptr;   // 被删掉的控件不能再 setFocused
        syncFocus(prev);
    }
    return this;
}

void EOGSFocusManager::clear() {
    if (EOGSWidgetBase* w = getFocused()) w->setFocused(false);
    items.clear();
    index = -1;
}

void EOGSFocusManager::syncFocus(EOGSWidgetBase* previous) {
    EOGSWidgetBase* now = getFocused();
    if (previous == now) return;
    if (previous) previous->setFocused(false);
    if (now) now->setFocused(true);
}

EOGSWidgetBase* EOGSFocusManager::getFocused() const {
    if (index < 0 || index >= static_cast<int16_t>(items.size())) return nullptr;
    return items[static_cast<size_t>(index)];
}

bool EOGSFocusManager::setIndex(int16_t i) {
    EOGSWidgetBase* prev = getFocused();
    if (items.empty()) {
        index = -1;
        return false;
    }
    if (i < 0) i = static_cast<int16_t>(items.size() - 1);
    if (i >= static_cast<int16_t>(items.size())) i = 0;
    /* 跳过隐藏项，最多绕一圈 */
    int16_t tries = static_cast<int16_t>(items.size());
    while (tries-- > 0 && !items[static_cast<size_t>(i)]->isVisible()) {
        i = static_cast<int16_t>((i + 1) % items.size());
    }
    if (!items[static_cast<size_t>(i)]->isVisible()) return false;
    index = i;
    syncFocus(prev);
    return true;
}

bool EOGSFocusManager::next() {
    if (items.size() < 2) return false;
    EOGSWidgetBase* prev = getFocused();
    const int16_t before = index;
    int16_t i = index;
    for (size_t n = 0; n < items.size(); ++n) {
        i = static_cast<int16_t>((i + 1) % items.size());
        if (items[static_cast<size_t>(i)]->isVisible()) break;
    }
    index = i;
    syncFocus(prev);
    return index != before;
}

bool EOGSFocusManager::prev() {
    if (items.size() < 2) return false;
    EOGSWidgetBase* prev = getFocused();
    const int16_t before = index;
    int16_t i = index;
    for (size_t n = 0; n < items.size(); ++n) {
        i = static_cast<int16_t>((i - 1 + items.size()) % items.size());
        if (items[static_cast<size_t>(i)]->isVisible()) break;
    }
    index = i;
    syncFocus(prev);
    return index != before;
}

void EOGSFocusManager::activate() {
    EOGSWidgetBase* w = getFocused();
    if (w == nullptr || !w->isVisible()) return;

    EOGSEventConfirm ev(w);
    w->triggerEvent(&ev);
    if (activateCb) activateCb(w, index);
}

void EOGSFocusManager::bindKeys(EOGSDigitalButton& nextKey, EOGSDigitalButton& prevKey,
                                EOGSDigitalButton& okKey) {
    nextKey.onPress = &EOGSFocusManager::keyNextCb;
    prevKey.onPress = &EOGSFocusManager::keyPrevCb;
    okKey.onPress  = &EOGSFocusManager::keyOkCb;
}

void EOGSFocusManager::drawRing(EOGS* eogs) {
    if (!ringEnabled || eogs == nullptr) return;
    EOGSWidgetBase* w = getFocused();
    if (w == nullptr || !w->isVisible()) return;

    const int16_t x = static_cast<int16_t>(w->getRenderX() - ringPadding);
    const int16_t y = static_cast<int16_t>(w->getRenderY() - ringPadding);
    const int16_t ww = static_cast<int16_t>(w->getAbsW() + ringPadding * 2);
    const int16_t hh = static_cast<int16_t>(w->getAbsH() + ringPadding * 2);
    if (ww <= 0 || hh <= 0) return;

    eogs->setDrawColor(ringColor);
    eogs->drawFrame(x, y, ww, hh);
}

void EOGSFocusManager::postRenderTrampoline(EOGS* eogs) {
    if (s_active != nullptr) s_active->drawRing(eogs);
}

void EOGSFocusManager::keyNextCb(EOGSDigitalButton*, uint16_t) {
    if (s_active != nullptr) s_active->next();
}

void EOGSFocusManager::keyPrevCb(EOGSDigitalButton*, uint16_t) {
    if (s_active != nullptr) s_active->prev();
}

void EOGSFocusManager::keyOkCb(EOGSDigitalButton*, uint16_t) {
    if (s_active != nullptr) s_active->activate();
}
