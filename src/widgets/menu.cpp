#include "menu.h"

inline int16_t fastMod(int16_t x, int16_t a) {
    int16_t r = x % a;
    return r+a*(r < 0);
}

// 构造函数
EOGSMenu::EOGSMenu(float _x, float _y, float _w, float _h, bool _isRelative)
    : EOGSMenuItem(_x, _y, _w, _h, _isRelative),
      textColor(DrawColor::WHITE), selectedTextColor(DrawColor::BLACK),
      imageColor(DrawColor::WHITE),selectedImageColor(DrawColor::WHITE),
      selectedBackgroundColor(DrawColor::WHITE),
      navigateLoop(true),
      selectionFill(true),
      scrollBarReference(false),
      scrollBarThumbSizeRatioUpdated(false),
      defaultItemHeight(10),
      selectionAnimation(250,EOGSBuiltInEasing::OutSine()),
      selectionStartX(0),
      selectionStartY(0),
      selectionStartW(0),
      selectionStartH(0),
      selectionX(0),
      selectionY(0),
      selectionW(0),
      selectionH(0),
      selectionHorizontalExpansion(1),
      selectionVerticalExpansion(1),
      selectionRadius(0),
      scrollStartOffset(0),
      scrollTargetOffset(0),
      scrollAnimation(250, EOGSBuiltInEasing::OutSine()),
      subItemMenuNavigationAnimation(400,EOGSBuiltInEasing::InOutSine()),
      currentMenuItem(this), prevMenuItem(this),
      scrollBarVertical(_w-8,0,8,_h,false,true){}

EOGSMenu::~EOGSMenu() {
    delete focus;
    focus = nullptr;
}

/* 第一次渲染时建立 FocusManager：菜单只保留“选中之后做什么”，
   上下移动/跳过不可选项/循环 都交给 EOGSFocusManager。 */
void EOGSMenu::ensureFocus(EOGS* eogs) {
    if (focus != nullptr || eogs == nullptr) return;
    focus = new EOGSFocusManager(*eogs, false);
    focus->setLoop(navigateLoop);
    focus->setFilter([](EOGSWidgetBase* w) {
        return static_cast<EOGSMenuItem*>(w)->getSelectable();
    });
    focus->onFocusChanged([this](EOGSWidgetBase*, int16_t idx) { applySelection(idx); });
    syncFocusLevel();
}

void EOGSMenu::syncFocusLevel() {
    if (focus == nullptr || currentMenuItem == nullptr) return;
    focus->onFocusChanged(nullptr);          // 同步期间不要触发选中动画
    focus->clear();
    for (EOGSMenuItem* item : *currentMenuItem->getChildMenuItems()) {
        if (item != nullptr) focus->add(item);
    }
    focusLevel = currentMenuItem;
    focusItemCount = static_cast<int16_t>(currentMenuItem->getChildMenuItems()->size());
    int16_t idx = currentMenuItem->getSelectedSubItemIndex();
    focus->onFocusChanged([this](EOGSWidgetBase*, int16_t i) { applySelection(i); });
    if (idx < 0) idx = 0;
    focus->setIndex(idx);
    applySelection(idx);   // setIndex 在索引没变时不会回调，这里补一次，保证首帧有选中框
}

/* 选中索引变化后的副作用：强制更新目标项、启动选中框/滚动动画、同步条目颜色 */
void EOGSMenu::applySelection(int16_t index) {
    if (currentMenuItem == nullptr) return;
    const std::vector<EOGSMenuItem*>* items = currentMenuItem->getChildMenuItems();
    if (index < 0 || index >= static_cast<int16_t>(items->size())) return;
    EOGSMenuItem* selectedItem = (*items)[index];
    if (selectedItem == nullptr) return;

    /* 这些更新必须走“下一帧”的流程：先 updateDimension 再算选择区，
       否则会拿上一帧的宽度算，滚动后选中条会宽出滚动条那一截 */
    selectedItem->requestDimensionUpdate();
    selectedItem->requestRenderPosUpdate();
    selectedItem->requestTextUpdate();
    selectedItem->requestTextAlignUpdate();
    selectedItem->requestImageAlignUpdate();
    selectedItem->requestSelectAreaUpdate();

    selectionStartX = selectionX;
    selectionStartY = selectionY;
    selectionStartW = selectionW;
    selectionStartH = selectionH;
    selectionAnimation.start();

    currentMenuItem->setSelectedSubItemIndex(index);

    int16_t itemTop = selectedItem->getAbsY();
    int16_t itemBottom = itemTop + selectedItem->getAbsH();
    int16_t menuHeight = currentMenuItem->getMenuHeight();
    int16_t currentViewOffset = currentMenuItem->getViewOffset();
    int16_t targetViewOffset = currentViewOffset;
    if (itemTop < currentViewOffset) targetViewOffset = itemTop;
    else if (itemBottom - menuHeight > currentViewOffset) targetViewOffset = itemBottom - menuHeight;
    scrollStartOffset = currentViewOffset;
    scrollTargetOffset = targetViewOffset;
    scrollAnimation.start();
}

EOGSMenu* EOGSMenu::stepSelectedValue(int8_t delta) {
    if (!valueStepCb || currentMenuItem == nullptr) return this;
    const int16_t idx = getSelectedSubItemIndex();
    if (idx >= 0) valueStepCb(idx, delta);
    return this;
}

EOGSMenu* EOGSMenu::setSelectedValueFocused(bool on) {
    if (currentMenuItem == nullptr) return this;
    EOGSMenuItem* it = currentMenuItem->getSelectedSubItem();
    if (it != nullptr) static_cast<EOGSMenuSubItem*>(it)->setValueFocused(on);
    return this;
}

bool EOGSMenu::isSelectedValueFocused() {
    if (currentMenuItem == nullptr) return false;
    EOGSMenuItem* it = currentMenuItem->getSelectedSubItem();
    return it != nullptr && static_cast<EOGSMenuSubItem*>(it)->getValueFocused();
}

int16_t EOGSMenu::levelOffset(uint8_t i) {
    if (i >= slideCount) return 0;
    const float p = subItemMenuNavigationAnimation.isRunning()
                        ? subItemMenuNavigationAnimation.getProgress()
                        : 1.0f;
    return (int16_t)(slideStart[i] + (slideEnd[i] - slideStart[i]) * p);
}

bool EOGSMenu::isContainer() const { return true; }
int16_t EOGSMenu::getMenuHeight() { return getAbsH(); }
EOGSMenuItem* EOGSMenu::getParentMenuItem() { return static_cast<EOGSMenuItem*>(this); }
EOGSMenuItem* EOGSMenu::getRootMenuItem() { return static_cast<EOGSMenuItem*>(this); }
EOGSScrollBar* EOGSMenu::getVerticalScrollBar() { return &scrollBarVertical; }

void EOGSMenu::requestScrollBarThumbSizeRatioUpdate(){ scrollBarThumbSizeRatioUpdated = false; }
bool EOGSMenu::updateScrollBarThumbSizeRatio(){
    if(scrollBarThumbSizeRatioUpdated) return false;    //已经最新
    scrollBarThumbSizeRatioUpdated = true;

    if(!scrollBarThumbAutoAdjust) return true;
    scrollBarVertical.setThumbSizeRatio(static_cast<float>(getAbsH())/static_cast<float>(currentMenuItem->getTotalChildrenHeight()));
    return true;
}

bool EOGSMenu::updateRenderPos(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) {
    if (renderPosUpdated) return false;
    renderPosUpdated = true;

    if (eogs == nullptr) return false;
    renderX = parentRX+x;
    renderY = parentRY+y;
    insideOfRenderArea = !isOutsideOfParent(parentW, parentH);
    return true;
}

void EOGSMenu::render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) {
    //渲染菜单子项仅是Menu的职能
    if (!visible || eogs == nullptr) return;
    bool wasDimensionUpdated = updateDimension(parentW, parentH);
    bool wasRenderPosUpdated = updateRenderPos(eogs, parentRX, parentRY, parentW, parentH);
    if(wasDimensionUpdated) {
        currentMenuItem->requestViewRangeUpdate();
        // 更新滚动条的位置和尺寸
        scrollBarVertical.setH(getAbsH(), false);       // 与菜单同高
        scrollBarVertical.updateDimension(w,h);    // 更新长宽
        scrollBarVertical.setX(getAbsW() - scrollBarVertical.getAbsW(), false);  // 计算滚动条的X坐标
    }
    if(wasRenderPosUpdated) scrollBarVertical.requestRenderPosUpdate();
    ensureFocus(eogs);
    if (focus != nullptr && currentMenuItem != nullptr &&
        (currentMenuItem != focusLevel ||
         focusItemCount != static_cast<int16_t>(currentMenuItem->getChildMenuItems()->size()))) {
        syncFocusLevel();
    }
    /* 内容区右边留给滚动条：子项宽度扣掉滚动条宽度，
       数值列右对齐时才不会压到滚动条（滚动条显示与否都不影响布局） */
    int16_t contentW = static_cast<int16_t>(w - scrollBarVertical.getAbsW());
    if (contentW < 1) contentW = static_cast<int16_t>(w);
    currentMenuItem->updateViewRange();  // 更新可见项范围
    int16_t clipEndX = renderX + w;
    int16_t clipEndY = renderY + h;
    eogs->setClipWindow(renderX, renderY, clipEndX, clipEndY); // 设置裁剪区域
    if (insideOfRenderArea || renderOutsideOfRenderArea) {
        if(currentMenuItem == nullptr) return;
        // 更新子菜单切换动画
        subItemMenuNavigationAnimation.update(eogs);
        const float navP = subItemMenuNavigationAnimation.isRunning()
                             ? subItemMenuNavigationAnimation.getProgress() : 1.0f;
        if (!subItemMenuNavigationAnimation.isRunning()) {
            /* 转场结束：栈收敛成当前这一层 */
            slideCount = 1;
            slideLevels[0] = currentMenuItem;
            slideStart[0] = 0;
            slideEnd[0] = 0;
        }

        // 当前菜单（选择框/滚动用）
        int16_t startIndex = currentMenuItem->getTopViewIndex();
        int16_t endIndex = currentMenuItem->getBottomViewIndex();
        const std::vector<EOGSMenuItem*>* currentChildrenItems = currentMenuItem->getChildMenuItems();
        int16_t viewOffset = currentMenuItem->getViewOffset();
        int16_t selected = currentMenuItem->getSelectedSubItemIndex();
        bool selectedAvailable = (selected >= 0 && selected < static_cast<int16_t>(currentChildrenItems->size()));

        /* 渲染滑动栈：从旧到新，每层用各自“起始偏移 → 终点”插值，打断时从当前偏移续接 */
        const int16_t wPix = static_cast<int16_t>(w);
        for (uint8_t li = 0; li < slideCount; ++li) {
            EOGSMenuItem* lvl = slideLevels[li];
            if (lvl == nullptr) continue;
            const int16_t off = static_cast<int16_t>(slideStart[li] + (slideEnd[li] - slideStart[li]) * navP);
            if (off <= -wPix || off >= wPix) continue;   // 完全在屏幕外
            const std::vector<EOGSMenuItem*>* kids = lvl->getChildMenuItems();
            const int16_t viewOff = lvl->getViewOffset();
            const int16_t selIdx = lvl->getSelectedSubItemIndex();
            const int16_t first = lvl->getTopViewIndex();
            const int16_t last = lvl->getBottomViewIndex();
            for (int16_t i = first; i <= last && i < static_cast<int16_t>(kids->size()); i++) {
                EOGSMenuItem* item = (*kids)[i];
                if (item == nullptr) continue;
                item->setSelected(i == selIdx);
                item->setSelectionFullRow(fullRowSelection);
                item->requestRenderPosUpdate();
                eogs->setClipWindow(renderX, renderY, clipEndX, clipEndY);
                item->render(eogs, renderX + off, renderY - viewOff, contentW, h);
            }
        }

        // 更新选择框位置
        selectionAnimation.update(eogs);    //更新选择动画
        if(selectedAvailable){
            EOGSMenuItem *selectedItem = (*currentChildrenItems)[selected];
            if(selectionAnimation.isRunning()){
                selectionX = selectionStartX + selectionAnimation.getProgress() * ( selectedItem->getSelectedX() - selectionStartX - selectionHorizontalExpansion);
                selectionY = selectionStartY + selectionAnimation.getProgress() * ( selectedItem->getAbsY()+renderY-viewOffset - selectionStartY - selectionVerticalExpansion);
                selectionW = selectionStartW + selectionAnimation.getProgress() * ( selectedItem->getSelectedW() - selectionStartW + selectionHorizontalExpansion+selectionHorizontalExpansion);
                selectionH = selectionStartH + selectionAnimation.getProgress() * ( selectedItem->getAbsH() - selectionStartH + selectionVerticalExpansion+selectionVerticalExpansion);
                
            }else{
                selectionX = selectedItem->getSelectedX() - selectionHorizontalExpansion;
                selectionY = selectedItem->getAbsY()+renderY-viewOffset - selectionVerticalExpansion;
                selectionW = selectedItem->getSelectedW() + selectionHorizontalExpansion+selectionHorizontalExpansion;
                selectionH = selectedItem->getAbsH() + selectionVerticalExpansion+selectionVerticalExpansion;
            }
        }
        /* 选择框画在子项之上、用 XOR：跨越行时文字会被反色，
           不会被白色块盖住（选中行文字本身也是 XOR，叠两次正好是黑字白底） */
        if (selectedAvailable && !subItemMenuNavigationAnimation.isRunning()) {
            eogs->setDrawColor(DrawColor::XOR);
            if (selectionRadius > 0) {
                if (selectionFill) eogs->drawRBox(selectionX, selectionY, selectionW, selectionH, selectionRadius);
                else               eogs->drawRFrame(selectionX, selectionY, selectionW, selectionH, selectionRadius);
            } else {
                if (selectionFill) eogs->drawBox(selectionX, selectionY, selectionW, selectionH);
                else               eogs->drawFrame(selectionX, selectionY, selectionW, selectionH);
            }
            eogs->setDrawColor(DrawColor::WHITE);

            /* 聚焦的数值要在选择框之后画，否则会被 XOR 反色掉 */
            EOGSMenuItem* selItem = (*currentChildrenItems)[selected];
            if (selItem != nullptr && static_cast<EOGSMenuSubItem*>(selItem)->getValueFocused()) {
                static_cast<EOGSMenuSubItem*>(selItem)->renderValue(eogs);   /* 只有聚焦时才补画，否则会 XOR 两次 */
            }
        }

        // 更新滚动动画
        scrollAnimation.update(eogs);
        if (scrollAnimation.isRunning()) {
            int16_t newViewOffset = scrollStartOffset + scrollAnimation.getProgress() * (scrollTargetOffset - scrollStartOffset);
            currentMenuItem->setViewOffset(newViewOffset);
        }else{
            currentMenuItem->setViewOffset(scrollTargetOffset);
        }
        float scrollPercent = 0;
        if(scrollBarReference){ //以selectOffset为参考点
            int16_t prevIndex = currentMenuItem->getPreviousSelectedSubItemIndex();
            int16_t index = currentMenuItem->getSelectedSubItemIndex();
            int16_t itemCount = static_cast<int16_t>(currentChildrenItems->size());
            if(prevIndex < 0 || prevIndex >= itemCount){
                prevIndex = index;
            }
            
            if (scrollAnimation.isRunning()) {
                scrollPercent = (static_cast<float>(prevIndex)+scrollAnimation.getProgress()*static_cast<float>(index-prevIndex))/static_cast<float>(itemCount-1);
            }else{
                scrollPercent = static_cast<float>(index)/static_cast<float>(itemCount-1);
            }
        }else{  //以viewOffset为参考点
            int16_t childrenHeight = currentMenuItem->getTotalChildrenHeight();
            if(childrenHeight > 0){
                scrollPercent = static_cast<float>(currentMenuItem->getViewOffset())/static_cast<float>((childrenHeight-getAbsH()));
            }
        }
        scrollBarVertical.setScrollValuePercent(scrollPercent);
        eogs->setMaxClipWindow(); // 设置裁剪区域
        //渲染滚动条（内容没有超出高度时不画，避免挡住数值列）
        updateScrollBarThumbSizeRatio();
        if (currentMenuItem->getTotalChildrenHeight() > getAbsH()) {
            scrollBarVertical.render(eogs, renderX, renderY, w, h);
        }
    }
}

int16_t EOGSMenu::getDefaultItemHeight() { return defaultItemHeight; }
EOGSMenu* EOGSMenu::setDefaultItemHeight(int16_t height) { defaultItemHeight = height; return this; }

int16_t EOGSMenu::getTopViewIndex() const { return currentMenuItem->getTopViewIndex(); }
int16_t EOGSMenu::getBottomViewIndex() const { return currentMenuItem->getBottomViewIndex(); }

// 显示设置方法
EOGSMenu* EOGSMenu::setPadding(uint8_t left, uint8_t right) {
    paddingLeftOrTop = left;
    paddingRightOrBottom = right;
    return this;
}
// 字体
const unsigned char* EOGSMenu::getFont() const { return font; }
EOGSMenu* EOGSMenu::setFont(const unsigned char* _font) { font = _font; return this; }
// 文本颜色 
DrawColor EOGSMenu::getTextColor() const { return textColor; }
EOGSMenu* EOGSMenu::setTextColor(DrawColor color) { textColor = color; return this; }
// 选中项颜色
DrawColor EOGSMenu::getSelectedTextColor() const { return selectedTextColor; }
EOGSMenu* EOGSMenu::setSelectedTextColor(DrawColor color) { selectedTextColor = color; return this; }
// 选中项背景颜色
EOGSMenu* EOGSMenu::setSelectionFullRow(bool fullRow) {
    fullRowSelection = fullRow;
    if (currentMenuItem != nullptr) {
        for (EOGSMenuItem* item : *currentMenuItem->getChildMenuItems()) {
            if (item) item->setSelectionFullRow(fullRow);
        }
    }
    return this;
}

bool EOGSMenu::getSelectionFill() const { return selectionFill; }
EOGSMenu* EOGSMenu::setSelectionFill(bool fill) { selectionFill = fill; return this; }

int16_t EOGSMenu::getSelectionRadius() const { return selectionRadius; }
EOGSMenu* EOGSMenu::setSelectionRadius(int16_t radius) { selectionRadius = radius; return this; }

DrawColor EOGSMenu::getSelectedBackgroundColor() const { return selectedBackgroundColor; }
EOGSMenu* EOGSMenu::setSelectedBackgroundColor(DrawColor color) { selectedBackgroundColor = color; return this; }
// 导航
EOGSMenu* EOGSMenu::setNavigateLoop(bool loop) {
    navigateLoop = loop;
    if (focus != nullptr) focus->setLoop(loop);
    return this;
}
bool EOGSMenu::getNavigateLoop() const { return navigateLoop; }
// 选择
EOGSMenu* EOGSMenu::setSelectedSubItemIndex(int16_t index){ return subItemNavigateTo(index); }
int16_t EOGSMenu::getSelectedSubItemIndex() const {
    if (focus != nullptr) return focus->getIndex();
    return currentMenuItem->getSelectedSubItemIndex();
}
EOGSMenuItem *EOGSMenu::getSelectedSubItem() const { return currentMenuItem->getSelectedSubItem(); }
//选择框水平扩展
int16_t EOGSMenu::getSelectionHorizontalExpansion() const { return selectionHorizontalExpansion; }
EOGSMenu* EOGSMenu::setSelectionHorizontalExpansion(int16_t value) {
    selectionHorizontalExpansion = value;
    return this;
}
//选择框垂直扩展
int16_t EOGSMenu::getSelectionVerticalExpansion() const { return selectionVerticalExpansion; }
EOGSMenu* EOGSMenu::setSelectionVerticalExpansion(int16_t value) {
    selectionVerticalExpansion = value;
    return this;
}
// 导航
EOGSMenu* EOGSMenu::subItemNavigateUp() {
    if (focus != nullptr) { focus->prev(); return this; }
    int16_t currentIndex = getSelectedSubItemIndex();
    int16_t targetIndex = findNextSelectableIndex(currentIndex, false);  // 向前查找
    if(targetIndex != -1) {
        return subItemNavigateTo(targetIndex);
    }
    return this;
}
EOGSMenu* EOGSMenu::subItemNavigateDown() {
    if (focus != nullptr) { focus->next(); return this; }
    int16_t currentIndex = getSelectedSubItemIndex();
    int16_t targetIndex = findNextSelectableIndex(currentIndex, true);  // 向后查找
    if(targetIndex != -1) {
        return subItemNavigateTo(targetIndex);
    }
    return this;
}

// 从指定index开始，查找下一个可选的index
int16_t EOGSMenu::findNextSelectableIndex(int16_t startIndex, bool forward) {
    if(currentMenuItem == nullptr) return -1;
    const std::vector<EOGSMenuItem*>* items = currentMenuItem->getChildMenuItems();
    int16_t itemCount = static_cast<int16_t>(items->size());
    if(itemCount == 0) return -1;
    int16_t currentIndex = startIndex;
    while(true) {
        // 根据方向更新索引
        if(forward) {
            currentIndex++;
            if(currentIndex >= itemCount) {
                if(!navigateLoop) return -1;    // 非循环模式，到达末尾
                currentIndex = 0;  // 循环到开头
            }
        } else {
            currentIndex--;
            if(currentIndex < 0) {
                if(!navigateLoop) return -1;    // 非循环模式，到达开头
                currentIndex = itemCount - 1;  // 循环到末尾
            }
        }
        
        // 检查是否回到起始位置（循环模式）
        if(navigateLoop && currentIndex == startIndex) return -1;  // 已经循环一圈，没有找到可选项
        
        // 检查是否找到可选项
        if(currentIndex >= 0 && currentIndex < itemCount) {
            EOGSMenuItem* item = (*items)[currentIndex];
            if(item != nullptr && item->getSelectable()) return currentIndex;   // 找到了可选项
        }
    }
    return -1;  // 没有找到可选项
}

EOGSMenu* EOGSMenu::subItemNavigateTo(int16_t targetIndex){
    if(currentMenuItem == nullptr) return this;
    const std::vector<EOGSMenuItem*>* items = currentMenuItem->getChildMenuItems();
    if(items->empty()) return this;

    if (focus != nullptr) {
        /* 索引解析（循环/跳过不可选）交给 FocusManager，回调里做选中动画 */
        focus->setIndex(targetIndex);
        return this;
    }

    /* 首次 render 之前还没建立 FocusManager：退化为直接解析 + 应用 */
    int16_t itemCount = static_cast<int16_t>(items->size());
    if(navigateLoop) targetIndex = fastMod(targetIndex, itemCount);
    else if(targetIndex < 0 || targetIndex >= itemCount) return this;
    EOGSMenuItem* targetItem = (*items)[targetIndex];
    if(targetItem == nullptr || !targetItem->getSelectable()) return this;
    applySelection(targetIndex);
    return this;
}

// 导航至菜单
EOGSMenu* EOGSMenu::subItemNavigateInto(EOGSMenuItem* item) {
    if(item == nullptr || item == currentMenuItem) return this;
    if(!item->getEnterable()) return this;  // 不可进入
    if(item->getChildMenuItems()->size() == 0) return this;   //无子项目，不可进入

    subItemMenuNavigationDirection = 0;
    if(currentMenuItem != nullptr){
        subItemMenuNavigationDirection = currentMenuItem->isParentMenuItem(item);    //如果是父级，则往右滑动，否则往左滑动
    }

    const int16_t wPix = static_cast<int16_t>(w);
    const int16_t dir = subItemMenuNavigationDirection ? 1 : -1;   // 去父菜单 +1，去子菜单 -1

    /* 1. 收集在途层级及其当前屏幕偏移；没有动画时只有当前这一层 */
    int16_t offs[MAX_SLIDE_LEVELS];
    uint8_t n = 0;
    if (subItemMenuNavigationAnimation.isRunning() && slideCount > 0) {
        n = slideCount;
        for (uint8_t i = 0; i < n; ++i) offs[i] = levelOffset(i);
    } else {
        n = 1;
        slideLevels[0] = currentMenuItem;
        offs[0] = 0;
    }

    /* 2. 丢掉已经完全滑出屏幕的旧层 */
    uint8_t drop = 0;
    while (drop + 1 < n && (offs[drop] <= -wPix || offs[drop] >= wPix)) ++drop;
    if (drop > 0) {
        for (uint8_t i = drop; i < n; ++i) {
            slideLevels[i - drop] = slideLevels[i];
            offs[i - drop] = offs[i];
        }
        n = static_cast<uint8_t>(n - drop);
    }

    /* 3. 最多保留 MAX_SLIDE_LEVELS-1 层，再压入新层 */
    while (n >= MAX_SLIDE_LEVELS) {
        for (uint8_t i = 1; i < n; ++i) {
            slideLevels[i - 1] = slideLevels[i];
            offs[i - 1] = offs[i];
        }
        --n;
    }

    /* 4. 新层贴着最前面那层滑入；所有层用同一进度插值到各自终点 */
    for (uint8_t i = 0; i < n; ++i) slideStart[i] = offs[i];
    slideLevels[n] = item;
    slideStart[n] = static_cast<int16_t>((n ? offs[n - 1] : 0) - dir * wPix);
    ++n;
    slideCount = n;
    for (uint8_t i = 0; i < n; ++i) {
        slideEnd[i] = static_cast<int16_t>(dir * static_cast<int16_t>(n - 1 - i) * wPix);
    }
    subItemMenuNavigationAnimation.start();

    prevMenuItem = currentMenuItem;
    currentMenuItem = item;
    scrollTargetOffset = currentMenuItem->getViewOffset();  //直接切换
    selectionStartX = selectionX;
    selectionStartY = selectionY;
    selectionStartW = selectionW;
    selectionStartH = selectionH;
    selectionAnimation.start();
    if (focus != nullptr) syncFocusLevel();   // 换层：重新绑定该层的可聚焦项
    return this;
}
// 导航至当前选中菜单
EOGSMenu* EOGSMenu::subItemNavigateIntoCurrent() { 
    subItemNavigateInto(getSelectedSubItem());
    return this;
}
// 返回上级菜单
EOGSMenu* EOGSMenu::subItemNavigateIntoParent() {
    if(currentMenuItem == this) return this;    // 当前菜单为根菜单，不再返回上级菜单
    EOGSMenuItem *parentItem = currentMenuItem->getParentMenuItem();
    //可能需要考虑上级菜单无法进入的问题? todo
    subItemNavigateInto(parentItem);  //导航至目标菜单
    return this;
}

// 查询当前选中菜单是否可进入
bool EOGSMenu::canSelectedSubItemNavigateInto() {
    if(getSelectedSubItem() == this) return true;    // 当前菜单为根菜单，可进入
    if(getSelectedSubItem() == nullptr) return false;
    if(!getSelectedSubItem()->getEnterable()) return false;  // 不可进入
    if(getSelectedSubItem()->getChildMenuItems()->size() == 0) return false;   //无子项目，不可进入
    return true;
}
// 滚动条滑块参考 (ScrollBarRefViewOffset/ScrollBarRefSelectIndex)
bool EOGSMenu::getScrollBarReference() const { return scrollBarReference; }
EOGSMenu* EOGSMenu::setScrollBarReference(bool reference){
    scrollBarReference = reference;
    return this;
}
// 滚动条自动调节 (当ChilrenHeight变化时，自动调节滚动条滑块高度)
void EOGSMenu::onChildrenHeightUpdate() { requestScrollBarThumbSizeRatioUpdate(); }
bool EOGSMenu::getScrollBarAutoAdjust() const { return scrollBarThumbAutoAdjust; }
EOGSMenu* EOGSMenu::setScrollBarAutoAdjust(bool state){
    scrollBarThumbAutoAdjust = state;
    return this;
}