//
// EOGS 焦点/导航管理：EOGSFocusManager
//
// 解决的问题：EOGS 的控件本身没有“焦点”概念，做菜单/参数页时每个项目都要
// 自己维护 index、自己画选中框、自己处理按键循环。这个类把这几件事收在一起：
//
//   - 维护一组可聚焦控件（顺序 = 添加顺序）；
//   - next()/prev() 循环切换，自动跳过隐藏控件；
//   - 切换时调用控件的 setFocused()：EOGSLabel 反色高亮、EOGSRow 整行反白，
//     由控件自己画选中效果，不需要额外的焦点框，也不会盖住相邻内容；
//   - 需要外框的控件（没实现 setFocused）可以 setRing(true)，在
//     EOGS::postRender 阶段叠加画一个框；
//   - activate() 给焦点控件发一个 Confirm 事件（走 EOGS 事件系统），
//     同时回调 onActivate()，方便直接写业务；
//   - bindKeys() 把三个 EOGSDigitalButton 直接绑成“上一个/下一个/确认”。
//
// 用法：
//   EOGSFocusManager focus(eogs);
//   focus.add(btn1)->add(btn2)->add(btn3);
//   focus.bindKeys(keyNext, keyPrev, keyOk);
//   focus.onActivate([](EOGSWidgetBase* w, int16_t i){ ... });
//
// 注意：
//  - 同一时刻只支持一个 EOGSFocusManager 接管 postRender（静态单例）；
//  - autoRenderRing=false 时不接管 postRender，可自己调 focus.drawRing(eogs)；
//  - 焦点控件需要是“可见”的，隐藏的会被跳过；删除控件前先 remove()。
//
#pragma once

#include "../EOGS.h"
#include "input.h"
#include <vector>
#include <functional>

class EOGSFocusManager {
public:
    /**
     * @param autoRenderRing true = 自动接管 EOGS::postRender 画焦点框
     */
    explicit EOGSFocusManager(EOGS& eogs, bool autoRenderRing = true);
    ~EOGSFocusManager();

    EOGSFocusManager* add(EOGSWidgetBase* widget);
    EOGSFocusManager* remove(EOGSWidgetBase* widget);
    void clear();

    int16_t getIndex() const { return index; }
    EOGSWidgetBase* getFocused() const;

    /// 直接设置焦点（越界/隐藏会被修正），返回是否成功
    bool setIndex(int16_t i);

    /// 循环切换焦点，返回是否发生了切换
    bool next();
    bool prev();

    /// 给当前焦点控件发 Confirm 事件，并触发 onActivate 回调
    void activate();

    // ---- 焦点框 ----
    EOGSFocusManager* setRing(bool on) { ringEnabled = on; return this; }
    EOGSFocusManager* setRingColor(DrawColor c) { ringColor = c; return this; }
    EOGSFocusManager* setRingPadding(int16_t p) { ringPadding = p < 0 ? 0 : p; return this; }
    bool isRingEnabled() const { return ringEnabled; }

    EOGSFocusManager* onActivate(std::function<void(EOGSWidgetBase*, int16_t)> cb) {
        activateCb = std::move(cb);
        return this;
    }

    /// 是否循环：false 时 next()/prev() 到两端停住
    EOGSFocusManager* setLoop(bool on) { loop = on; return this; }
    bool isLoop() const { return loop; }

    /// 可聚焦过滤：返回 false 的项会被跳过（例如菜单里 isSelectable=false 的项）
    EOGSFocusManager* setFilter(std::function<bool(EOGSWidgetBase*)> f) {
        filter = std::move(f);
        return this;
    }

    /// 焦点变化回调：在 setFocused 切换之后调用，参数是新焦点控件与索引
    EOGSFocusManager* onFocusChanged(std::function<void(EOGSWidgetBase*, int16_t)> cb) {
        focusCb = std::move(cb);
        return this;
    }

    /// 把按键直接绑成导航：nextKey 短按下一个、prevKey 短按上一个、okKey 短按确认
    void bindKeys(EOGSDigitalButton& nextKey, EOGSDigitalButton& prevKey, EOGSDigitalButton& okKey);

    /// 画焦点框（postRender 阶段调用；叠加在控件之上、送屏之前）
    void drawRing(EOGS* eogs);

    static EOGSFocusManager* active() { return s_active; }

private:
    void syncFocus(EOGSWidgetBase* previous);
    static void postRenderTrampoline(EOGS* eogs);
    static void keyNextCb(EOGSDigitalButton* b, uint16_t times);
    static void keyPrevCb(EOGSDigitalButton* b, uint16_t times);
    static void keyOkCb(EOGSDigitalButton* b, uint16_t times);

    EOGS* eogs;
    std::vector<EOGSWidgetBase*> items;
    int16_t index = -1;
    bool ringEnabled = false;
    DrawColor ringColor = DrawColor::WHITE;
    int16_t ringPadding = 1;
    std::function<void(EOGSWidgetBase*, int16_t)> activateCb;
    std::function<bool(EOGSWidgetBase*)> filter;
    std::function<void(EOGSWidgetBase*, int16_t)> focusCb;
    bool loop = true;

    /// 可见且通过 filter 才算可聚焦
    bool isSelectable(EOGSWidgetBase* w) const;

    static EOGSFocusManager* s_active;
};
