//
// Created by thisdp 2025/8/22.
// Primitive Widget for EOGS
//
#pragma once

#include "../EOGS.h"
#include "widget.h"
#include <vector>

// Flag 1
#define filled generalFlag1
// Flag 2~3
#define drawColor generalColor2

// 图元类型枚举
enum class EOGSPrimitive2DType {
    POINT_LIST,      // 点列表
    LINE_LIST,       // 线段列表
    LINE_STRIP,      // 连续线段
    TRIANGLE_LIST,   // 三角形列表
    TRIANGLE_STRIP,  // 三角形带
    TRIANGLE_FAN     // 三角形扇
};

// 点结构体，用于表示图元上的点
struct EOGSVertex2D {
    float x;          // x坐标
    float y;          // y坐标
    bool relative;    // 是否为相对坐标（相对于primitive的w和h）
    
    EOGSVertex2D(float _x, float _y, bool _relative = true) 
        : x(_x), y(_y), relative(_relative) {}
};

class EOGSPrimitive2D : public EOGSWidget<EOGSPrimitive2D> {
protected:
    std::vector<EOGSVertex2D> points;  // 点集
    EOGSPrimitive2DType primitiveType;         // 图元类型

public:
    // 构造函数
    EOGSPrimitive2D(float _x, float _y, float _w, float _h, bool _isRelative = false, EOGSPrimitive2DType _type = EOGSPrimitive2DType::LINE_LIST);

    ~EOGSPrimitive2D() = default;
    
    // 更新控件尺寸和位置
    bool updateRenderPos(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) override;
    
    void render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) override;
    
private:
    // 根据图元类型绘制
    void drawPrimitive(EOGS* eogs);
    
    // 将相对坐标转换为绝对坐标
    int16_t getXCoord(float x, bool relative);
    
    int16_t getYCoord(float y, bool relative);
    
    // 绘制点列表
    void drawPointList(EOGS* eogs);
    
    // 绘制线段列表
    void drawLineList(EOGS* eogs);
    
    // 绘制连续线段
    void drawLineStrip(EOGS* eogs);
    
    // 绘制三角形列表
    void drawTriangleList(EOGS* eogs);
    
    // 绘制三角形带
    void drawTriangleStrip(EOGS* eogs);
    
    // 绘制三角形扇
    void drawTriangleFan(EOGS* eogs);
    
public:
    // 颜色设置
    DrawColor getColor() const;
    EOGSPrimitive2D* setColor(DrawColor _drawColor);
    
    // 填充设置 仅对triangle有效
    bool isFilled() const;
    EOGSPrimitive2D* setFilled(bool _filled);
    
    // 图元类型设置
    EOGSPrimitive2DType getPrimitiveType() const;
    EOGSPrimitive2D* setPrimitiveType(EOGSPrimitive2DType _type);
    
    // 点集操作
    EOGSPrimitive2D* clearPoints();
    
    EOGSPrimitive2D* addPoint(float x, float y, bool relative);
    
    EOGSPrimitive2D* addPoint(const EOGSVertex2D& point);
    
    EOGSPrimitive2D* removePoint(size_t index);

    EOGSPrimitive2D* setPointPosition(uint16_t index, float x, float y, bool relative);
    
    size_t getPointCount() const;
    
    EOGSVertex2D* getPoint(size_t index);
};

#undef filled
#undef drawColor
