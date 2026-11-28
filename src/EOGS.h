//
// Created by thisdp 2025/8/20.
// Embedded OLED Graphical System (EOGS) - A lightweight OLED GUI library for embedded systems
//
/* =====================================================================
 * EOGS 结构与一帧的流程
 * =====================================================================
 *
 *   EOGS
 *    └─ EOGSScreen（根容器，占满屏幕）
 *         ├─ EOGSLabel / EOGSRectangle / EOGSChart ...
 *         └─ EOGSRow / EOGSColumn / EOGSRectangleContainer（子容器）
 *
 * 每帧调用一次 render()：
 *   1) preRender(EOGS*)       —— 可选钩子，在清屏之前调用（准备数据/切页）
 *   2) updateAnimations()     —— 推进所有动画
 *   3) canvasClear()          —— 清空帧缓冲
 *   4) screen.render(...)     —— 递归绘制整棵控件树
 *   5) postRender(EOGS*)      —— 可选钩子，在送屏之前调用
 *                                （焦点框、状态叠加层画在这里）
 *   6) canvasUpdate()         —— 把帧缓冲送到屏幕（I2C 全屏传输）
 *
 * 帧率：构造时的 targetFPS 只控制 render() 的调用频率（0 = 不限）；
 *      每次真正渲染都是“全屏重绘 + 全屏传输”，没有脏矩形。
 *
 * 坐标：控件默认相对父控件左上角；把 isRelative 置 true 后，
 *      x/y/w/h 变成 0.0~1.0 的比例（详见 widgets/widget.h 顶部说明）。
 *
 * 内存：控件对象通过 create<T>() 用 new 创建，挂到控件树上；
 *      容器析构时统一 delete 子控件。128×64 上建议整页控件 ≤ 40 个。
 * ===================================================================== */
#pragma once

// 包含核心组件
#include <vector>
#include "widgets/widget.h"
#include "eogs_hal/eogs_hal.h"
#include "widgets/screen.h"
#include "animation/animation.h"
#include "input/input.h"

using EventPreRender = void(*)(EOGS*);
using EventPostRender = void(*)(EOGS*);
class EOGSAnimBase;
// EOGS主类
class EOGS {
private:
    int16_t currentWidth, currentHeight;  // 当前屏幕尺寸
    EOGS_HAL* hal;
    EOGSScreen screen;  // 根容器
    std::vector<EOGSAnimBase*> animations;  // 动画列表
    uint32_t lastFrameTime;  // 上一帧的时间戳
    uint32_t frameCount;     // 帧计数器
    uint32_t fps;            // 当前FPS
    uint32_t lastFpsUpdate;  // 上次FPS更新时间 (1s)
    uint32_t targetFrameTime; // 目标帧时间（微秒）
public:
    EventPreRender preRender = 0;    ///< 清屏前回调（0 = 不用）
    EventPostRender postRender = 0;  ///< 送屏前回调（焦点框/叠加层用，0 = 不用；同一时刻只有一个）
    EOGS(EOGS_HAL& _hal, int16_t scrWidth, int16_t scrHeight, uint32_t targetFPS = 0);
    ~EOGS();
    EOGSScreen* getScreen() { return &screen; }
    void addAnimation(EOGSAnimBase* anim) { if (anim != nullptr) animations.push_back(anim); }
    // 渲染根控件
    void render();
    // 动画更新
    void updateAnimations();
    // 清屏
    void clear();
    // 获取HAL实例
    EOGS_HAL* getHAL() const { return hal; }
    // 获取当前屏幕尺寸
    int16_t getCurrentWidth() const { return currentWidth; }
    int16_t getCurrentHeight() const { return currentHeight; }
    // 获取默认字体
    const uint8_t *getDefaultFont();
    // 设置绘制颜色
    void setDrawColor(DrawColor type);
    // 绘制像素点
    void drawPixel(int16_t x, int16_t y);
    // 绘制ASCII文本
    void drawText(int16_t x, int16_t y, const std::string& text);
    // 绘制UTF8文本
    void drawUTF8Text(int16_t x, int16_t y, const std::string& text);
    // 绘制垂直虚线
    void drawVDottedLine(int16_t x, int16_t y, int16_t h);
    // 绘制水平虚线
    void drawHDottedLine(int16_t x, int16_t y, int16_t l);
    // 绘制垂直线
    void drawVLine(int16_t x, int16_t y, int16_t h);
    // 绘制水平线
    void drawHLine(int16_t x, int16_t y, int16_t l);
    // 绘制矩形框
    void drawFrame(int16_t x, int16_t y, int16_t w, int16_t h);
    // 绘制图像
    void drawBMP(int16_t x, int16_t y, int16_t w, int16_t h, const uint8_t* bitMap);
    // 绘制填充矩形
    void drawBox(int16_t x, int16_t y, int16_t w, int16_t h);
    // 绘制圆角矩形框
    void drawRFrame(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);
    // 绘制填充圆角矩形
    void drawRBox(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r);
    // 绘制圆形框
    void drawCircle(int16_t x, int16_t y, int16_t r);
    // 绘制填充圆形
    void drawDisc(int16_t x, int16_t y, int16_t r);
    // 绘制圆弧
    void drawArc(int16_t x, int16_t y, int16_t r, int16_t start, int16_t end);
    // 绘制任意线条
    void drawLine(int16_t x1, int16_t y1, int16_t x2, int16_t y2);
    // 绘制填充三角形
    void drawTriangle(int16_t x1, int16_t y1, int16_t x2, int16_t y2, int16_t x3, int16_t y3);
    // 设置渲染区域
    void setClipWindow(int16_t x0, int16_t y0, int16_t x1, int16_t y1);
    void setMaxClipWindow();
    // 设置字体
    void setFont(const unsigned char* font);
    void setFontMode(uint8_t fontMode);
    void setFontDirection(uint8_t fontDirection);
    void setFontPosBaseline();
    void setFontPosBottom();
    void setFontPosTop();
    void setFontPosCenter();
    // 获取字体宽度
    unsigned char getFontWidth(const std::string& text);
    unsigned char getUTF8FontWidth(const std::string& text);
    // 获取字体高度
    unsigned char getFontHeight();
    
    // 模板方法，用于创建任何类型的Widget
    template<typename WidgetType, typename... Args>
    [[nodiscard]] WidgetType* create(Args&&... args) {
        WidgetType* newWidget = new WidgetType(std::forward<Args>(args)...);
        if(newWidget != nullptr) screen.addChild(newWidget);
        return newWidget;
    }
    template<typename AnimType, typename... Args>
    [[nodiscard]] AnimType* createAnim(Args&&... args) {
        AnimType* newAnim = new AnimType(std::forward<Args>(args)...);
        if (newAnim != nullptr) animations.push_back(newAnim);  //创建动画，但是不启动
        return newAnim;
    }
    
    void setFPSLimit(uint32_t fps);
    inline uint32_t getFPS() const { return fps; }
    
    inline void delay(uint32_t _mill) { hal->delay(_mill); }
    inline uint32_t millis() { return hal->millis(); }
    inline uint32_t micros() { return hal->micros(); }
};
