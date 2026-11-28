//
// Created by Roo 2025/9/19.
// EOGS Input Controller - A lightweight input handling library for embedded systems
//
/* =====================================================================
 * 输入抽象（与“屏幕上的按钮控件”无关）
 * =====================================================================
 *
 *   EOGSDigitalInput   数字输入 + 消抖
 *       update(bool)   每帧/每 loop 喂一次电平（true = 按下/高电平）
 *       只有电平稳定超过 filterInterval(ms) 才认为状态改变，避免抖动误触。
 *
 *   EOGSDigitalButton  在 DigitalInput 上加“按下/松开/长按/连击”
 *       onPress(btn, times)      每次按下触发；times 是 clickInterval 内的连击次数
 *       onRelease(btn, times)    松开
 *       onHold(btn)              按住超过 holdThreshold(ms) 触发一次
 *       onHolding(btn, heldMs)   按住期间每 holdingTriggerInterval(ms) 触发一次
 *                                （做“长按加速加减”就靠它）
 *
 *   典型接法（低电平有效的按键）：
 *       pinMode(PIN_KEY, INPUT_PULLUP);
 *       key.update(!digitalRead(PIN_KEY));
 *
 *   注意：这里的 Button 是“物理按键”，不是屏幕控件；
 *         屏幕上的开关/选择框是 widgets/switchbutton.h、checkbox.h。
 *         需要“按键 → 焦点 → 控件”的导航，用 input/focus.h 的 EOGSFocusManager。
 *
 *   EOGSAnalogHysteresis  模拟量迟滞（比如摇杆/光敏），给上下阈值防抖。
 * ===================================================================== */
#pragma once

#include "eogs_hal/eogs_hal.h"
#include <Arduino.h>
#include <vector>
#include <functional>

/**
 * @brief 模拟量迟滞比较器：低于 lowerBound 置 false，高于 upperBound 置 true，
 *        中间保持原状态。适合摇杆、光敏、电池电压这类带噪声的模拟输入。
 */
template <typename T>
class EOGSAnalogHysteresis {
    T lowerBound;
    T upperBound;
    bool state;
public:
    EOGSAnalogHysteresis(T _lowerBound, T _upperBound, bool _state = false) : lowerBound(_lowerBound), upperBound(_upperBound), state(_state) {}

    void update(T value) {
        if(value <= lowerBound){
            if(state) state = false;
        }else if(value >= upperBound){
            if(!state) state = true;
        }
    }

    bool getState() const { return state; }
    void setState(bool _state) { state = _state; }
    void setLowerBound(T lowBound) { lowerBound = lowBound; }
    void setUpperBound(T upBound) { upperBound = upBound; }
    T getLowerBound() const { return lowerBound; }
    T getUpperBound() const { return upperBound; }
};

/**
 * @brief 带消抖的数字输入。
 *        状态机：STABLE --(电平变化)--> WAITING --(保持 filterInterval)--> STABLE 并回调 onStateChange。
 */
class EOGSDigitalInput{
public:
    constexpr static uint8_t STABLE = 0;
    constexpr static uint8_t WAITING = 1;
protected:
    EOGS_MCU *hal;
    uint32_t previousTime;
    uint16_t filterInterval;
    uint8_t stateMachine;
    bool state;
    virtual void onStateChange() {}
public:
    EOGSDigitalInput(EOGS_MCU& eogsHAL, uint16_t _filterInterval = 10)
    :   hal(&eogsHAL),
        previousTime(0),
        filterInterval(_filterInterval),
        stateMachine(STABLE),
        state(false){}
    /// 喂入当前电平（true = 按下）；需要周期性调用（建议 >= 100 Hz）
    void update(bool inputState){
        if(hal == nullptr) return;
        if(stateMachine == STABLE){
            if(inputState != state){    //开始检测
                stateMachine = WAITING;
                previousTime = hal->millis();
            }
        }else{
            if(inputState == state){    //如果状态相同
                stateMachine = STABLE;  //恢复状态
            }else{  //如果状态不同
                if(hal->millis()-previousTime >= static_cast<uint16_t>(filterInterval)){ //并且保持到间隔时间
                    state = inputState;
                    stateMachine = STABLE;  //稳定
                    onStateChange();
                }
            }
        }
    }
    bool getState() const { return state; }
    void setState(bool _state) { state = _state; }
    void setFilterInterval(uint16_t _interval) { filterInterval = _interval; }
    uint16_t getFilterInterval() const { return filterInterval; }
};

/**
 * @brief 按键：在消抖基础上提供 按下/松开/长按/按住重复/连击 事件。
 *        回调是普通函数指针（无捕获），需要上下文时用静态指针或 EOGSFocusManager。
 */
class EOGSDigitalButton : public EOGSDigitalInput {
public: //事件
    using EventOnPress = void(*)(EOGSDigitalButton* theButton, uint16_t pressTimes);
    using EventOnRelease = void(*)(EOGSDigitalButton* theButton, uint16_t releaseTimes);
    using EventOnHold = void(*)(EOGSDigitalButton* theButton);
    using EventOnHolding = void(*)(EOGSDigitalButton* theButton, uint32_t holdingTime);

protected:
    uint32_t pressStartTime;// 按下开始时间
    uint32_t holdingLastTime;   // 上一次按住触发间隔
    uint16_t clickCount;    // 连续点击次数
    uint16_t clickInterval; // 点击间隔
    uint16_t holdThreshold;   // 按住持续时间
    uint16_t holdingTriggerInterval;
    uint8_t holdTriggered : 1;
    uint8_t reserved:7;
public:
    EOGSDigitalButton(EOGS_MCU &eogsHAL, uint16_t _clickInterval = 500, uint16_t _holdThreshold = 500, uint16_t _holdingTriggerInterval = 100)
        : EOGSDigitalInput(eogsHAL),
          pressStartTime(0),
          clickCount(0),
          clickInterval(_clickInterval),
          holdThreshold(_holdThreshold),
          holdingTriggerInterval(_holdingTriggerInterval),
          holdTriggered(false),
          reserved(0) {}
    void update(bool inputState) {
        if(hal == nullptr) return;
        EOGSDigitalInput::update(inputState);
        if(state){
            if(!holdTriggered){
                uint32_t ms = hal->millis();
                if(ms - pressStartTime >= holdThreshold){
                    holdTriggered = true;
                    holdingLastTime = ms;   //记录触发时间
                    if(onHold) onHold(this);
                }
            }
            if(holdTriggered){
                if(onHolding){
                    uint32_t ms = hal->millis();
                    if(ms-holdingLastTime >= holdingTriggerInterval){ 
                        holdingLastTime += holdingTriggerInterval;
                        onHolding(this,ms-pressStartTime);
                    }
                }
            }
        }
    }
    void clear() {  //清除状态
        clickCount = 0;
        pressStartTime = 0;
        holdTriggered = false;
    }
    uint16_t getholdThreshold() const { return holdThreshold; }
    void setholdThreshold(uint16_t _holdThreshold) {
        holdThreshold = _holdThreshold;
    }
    uint16_t getClickInterval() const { return clickInterval; }
    void setClickInterval(uint16_t _clickInterval) {
        clickInterval = _clickInterval;
    }
    void onStateChange() override{
        if(hal == nullptr) return;
        holdTriggered = false;
        if(getState()){ //当按下
            uint32_t ms = hal->millis();
            if(ms - pressStartTime <= clickInterval){ // 如果持续时间未超过clickInterval
                clickCount++;
            }else{  // 否则
                clickCount = 1;
            }
            pressStartTime = ms;
            if(onPress) onPress(this, clickCount);
        }else{
            if(onRelease) onRelease(this,1);
        }
    }
    bool isPressed() { return getState(); }
    bool isReleased() { return !getState(); }

    EventOnPress onPress = nullptr;
    EventOnRelease onRelease = nullptr;
    EventOnHold onHold = nullptr;
    EventOnHolding onHolding = nullptr;

};

