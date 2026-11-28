//
// EOGS 轻量布局容器：EOGSRow / EOGSColumn
//
// 目的：128×64 上用绝对坐标手摆控件太费劲，这里提供“等分 + 间距 + 内边距”的
// 两个最常用容器，不引入 flex/grid 那一套（代码量、RAM 都不划算）。
//
//   EOGSRow    —— 横向等分 N 列
//   EOGSColumn —— 纵向等分 N 行
//
// 每个子控件占据均等的一格（宽度/高度由容器算好并写回子控件的 x/y/w/h），
// 子控件自己的相对标志会被清掉（布局容器接管尺寸）。
//
// 例子：一行三个统计值
//   auto* row = eogs.create<EOGSRow>(0, 0, 128, 16, false);
//   row->setPadding(2)->setGap(4);
//   row->create<EOGSLabel>(0, 0, 0, 0)->setText("T");
//   row->create<EOGSLabel>(0, 0, 0, 0)->setText("P");
//   row->create<EOGSLabel>(0, 0, 0, 0)->setText("I");
//
// 注意：
//  - 子控件的 x/y/w/h 会被布局覆盖，创建时随便填 0 即可；
//  - 默认 crossAlign = Stretch（行内子控件拉满高度 / 列内拉满宽度）；
//  - 隐藏（setVisible(false)）的子控件不参与等分；
//  - 容器析构会 delete 所有子控件（和 EOGSRectangleContainer 一致）。
//
#pragma once

#include "../EOGS.h"
#include "widget.h"
#include <vector>

/// 交叉轴对齐方式
enum class EOGSLayoutAlign : uint8_t {
    Start,    ///< 行：顶部对齐；列：左侧对齐
    Center,   ///< 居中
    End,      ///< 行：底部对齐；列：右侧对齐
    Stretch,  ///< 拉伸铺满（默认）
};

class EOGSLayoutBase : public EOGSWidgetBase {
public:
    EOGSLayoutBase(float _x, float _y, float _w, float _h, bool _isRelative,
                   int16_t _padding = 0, int16_t _gap = 0);
    ~EOGSLayoutBase() override;

    // 容器接口
    bool isContainer() const override { return true; }
    std::vector<EOGSWidgetBase*>* getChildren() override { return &children; }
    void render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) override;

    /// 焦点：整行刷白底，并把子控件文字切成黑色（反色选中条）
    void setFocused(bool focused) override;
    bool isFocused() const { return focused; }

    // 布局参数（链式）
    /// 四边相同内边距
    EOGSLayoutBase* setPadding(int16_t p) { padTop = padRight = padBottom = padLeft = p; return this; }
    /// 四边独立内边距（上、右、下、左）
    EOGSLayoutBase* setPadding(int16_t t, int16_t r, int16_t b, int16_t l) {
        padTop = t; padRight = r; padBottom = b; padLeft = l; return this;
    }
    EOGSLayoutBase* setGap(int16_t g) { gap = g; return this; }
    EOGSLayoutBase* setCrossAlign(EOGSLayoutAlign a) { crossAlign = a; return this; }

    int16_t getPadding() const { return padLeft; }
    int16_t getGap() const { return gap; }
    EOGSLayoutAlign getCrossAlign() const { return crossAlign; }

protected:
    /// 由子类实现：把 children 安排到 (innerW × innerH) 的内区里
    virtual void layoutChildren(int16_t innerW, int16_t innerH) = 0;

    /// 只在位置/尺寸真的变化时才调用 setPosition/setSize，避免每帧重置子控件的更新标志
    void place(EOGSWidgetBase* child, int16_t cx, int16_t cy, int16_t cw, int16_t ch);

    /// 按对齐方式计算交叉轴偏移（0.0 ~ 1.0）
    static float alignFactor(EOGSLayoutAlign a);

    std::vector<EOGSWidgetBase*> children;
    int16_t padTop = 0;
    int16_t padRight = 0;
    int16_t padBottom = 0;
    int16_t padLeft = 0;
    int16_t gap;
    EOGSLayoutAlign crossAlign = EOGSLayoutAlign::Stretch;
    bool focused = false;
};

/// 横向等分容器
class EOGSRow : public EOGSLayoutBase {
public:
    EOGSRow(float _x, float _y, float _w, float _h, bool _isRelative = false,
            int16_t _padding = 0, int16_t _gap = 0)
        : EOGSLayoutBase(_x, _y, _w, _h, _isRelative, _padding, _gap) {}

protected:
    void layoutChildren(int16_t innerW, int16_t innerH) override;
};

/// 纵向等分容器
class EOGSColumn : public EOGSLayoutBase {
public:
    EOGSColumn(float _x, float _y, float _w, float _h, bool _isRelative = false,
               int16_t _padding = 0, int16_t _gap = 0)
        : EOGSLayoutBase(_x, _y, _w, _h, _isRelative, _padding, _gap) {}

protected:
    void layoutChildren(int16_t innerW, int16_t innerH) override;
};
