//
// EOGSChart —— 轻量折线图控件 for EOGS
//
// 设计目标：128×64 单色 OLED 上画趋势线（温度、功率、ADC 采样等），
// 只做“折线 + 可选网格/边框/量程标注”，不做坐标轴刻度、图例、交互缩放，
// 这些交给上层（网页端才需要那些）。
//
// 用法（每个采样周期 push 一次）：
//     EOGSChart* chart = eogs.create<EOGSChart>(8, 24, 112, 30, false, 64);
//     int8_t s0 = chart->addSeries(DrawColor::WHITE);
//     int8_t s1 = chart->addSeries(DrawColor::WHITE);
//     ...
//     chart->push(s0, temperature);
//     chart->push(s1, target);
//
// 说明：
//  - 每个 series 独立环形缓冲，容量 = 构造时的 maxPoints（建议 32~128，
//    128 点时 4 条线约占 2 KB RAM）；
//  - 默认自动量程（取所有 series 在当前窗口内的 min/max，上下各留 8% 边距），
//    也可以 setYRange() 固定；
//  - 数据不足 2 个点时只画一个像素；没有数据时只画网格/边框；
//  - 绘制时会临时设置裁剪窗口，画完恢复，不会画出控件边界。
//
#pragma once

#include "../EOGS.h"
#include "widget.h"
#include <vector>

class EOGSChart : public EOGSWidget<EOGSChart> {
public:
    static constexpr uint8_t MAX_SERIES = 4;   ///< 最多 4 条曲线

    /**
     * @param _maxPoints 每条曲线保留的采样点数（环形缓冲容量）
     */
    EOGSChart(float _x, float _y, float _w, float _h, bool _isRelative = false, uint16_t _maxPoints = 64);
    ~EOGSChart() = default;

    /// 追加一条曲线，返回索引；超过 MAX_SERIES 返回 -1
    int8_t addSeries(DrawColor color = DrawColor::WHITE);

    /// 向指定曲线推入一个采样值（超出索引忽略）。由上层按自己的采样周期调用。
    void push(uint8_t seriesIndex, float value);

    /// 清空所有曲线的数据（保留曲线配置）
    void clear();

    /// 当前可视采样点数（取所有曲线中的最大值）
    uint16_t getPointCount() const;

    // ---- 显示选项（链式调用） ----
    EOGSChart* setAutoScale(bool on);            ///< 自动量程（默认开）
    EOGSChart* setYRange(float minV, float maxV);///< 固定量程；设置后自动关闭自动量程
    EOGSChart* setGrid(bool on);                 ///< 水平网格线（默认开）
    EOGSChart* setBorder(bool on);               ///< 外边框（默认关）
    EOGSChart* setShowScale(bool on);            ///< 左上/左下标注量程（默认关）

    bool isAutoScale() const { return autoScale; }
    bool hasGrid() const { return grid; }
    bool hasBorder() const { return border; }

    // 控件接口
    void render(EOGS* eogs, int16_t parentRX, int16_t parentRY, int16_t parentW, int16_t parentH) override;

protected:
    struct Series {
        DrawColor color = DrawColor::WHITE;
        std::vector<float> buf;   ///< 环形缓冲，长度 = maxPoints
        uint16_t head = 0;        ///< 下一个写入位置
        uint16_t count = 0;       ///< 已有数据点数（<= maxPoints）
    };

    /// 取第 i 个点（0 = 最旧）
    float sampleAt(const Series& s, uint16_t i) const;

    std::vector<Series> series;
    uint16_t maxPoints;
    bool autoScale = true;
    bool grid = true;
    bool border = false;
    bool showScale = false;
    float fixedMin = 0.0f;
    float fixedMax = 100.0f;
};
