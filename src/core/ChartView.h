#pragma once
// 坐标与视口层（路线 B 的核心算法）
// 职责对应通达信：
//   CChartAxis::ValueToScreen / ScreenToValue  -> PriceToY / YToPrice、IndexToX / XToIndex
//   CChartShift / CChartScrollBar / 鼠标滚轮   -> ZoomAtPixel / PanByPixels
//   CChartAxis::Recalculate / GetSeriesMinMax  -> RecalcPriceRange
#include "KLineData.h"

class ChartView {
public:
    void SetData(const KLineSeries* bars) { bars_ = bars; }
    const KLineSeries* Data() const { return bars_; }

    void SetViewport(int width, int height);
    // 绘图区（默认铺满，可留出坐标轴/GUI 边距）
    void SetPlotRect(float left, float top, float right, float bottom);

    // factor > 1 放大（K 线变宽），以 xPixel 处为锚点保持索引不动
    void ZoomAtPixel(float xPixel, float factor);
    // 平移：拖动 dx 像素
    void PanByPixels(float dx);
    // 初始视图：显示最后 count 根
    void ShowLastBars(int count);

    // 框选缩放：把 [idxStart, idxEnd] 这段索引铺满绘图区
    void ZoomToIndexRange(float idxStart, float idxEnd);

    // 视口尺寸变化后重铺：按 visibleBars 根数铺满当前绘图区宽度，
    // 并保持 anchorIndexAtRight 仍落在右边缘（不丢失用户已滚动到的位置）
    void Reflow(int visibleBars, float anchorIndexAtRight);

    int FirstVisibleIndex() const;
    int LastVisibleIndex() const;
    int VisibleCount() const { return LastVisibleIndex() - FirstVisibleIndex() + 1; }

    // 索引 <-> X（返回 K 线中心像素）
    float IndexToX(float index) const;
    float XToIndex(float x) const;
    // 价格 <-> Y
    float PriceToY(float price) const;
    float YToPrice(float y) const;

    // 按可见区自动计算价格范围（含上下留白）
    void RecalcPriceRange();

    // 主图价格轴手动量程（上下拖动缩放）：开启后 RecalcPriceRange 不再自动重算，
    // 直到 ResetPriceRange。水平平移/缩放/换股都不会把它冲掉（与通达信一致：
    // 手动缩放价格轴后，左右拖动 K 线时价格尺度保持不变）。
    void  SetPriceRange(float lo, float hi);   // 直接设定手动量程（zoomed=true）
    void  ResetPriceRange();                    // 退回自动量程
    bool  PriceZoomed() const { return price_zoomed_; }
    // 以 yAnchor 处价格为锚点，沿价格轴缩放 factor 倍（>1 放大→量程变窄；<1 缩小）
    void  VZoomAtPixel(float yAnchor, float factor);

    float PriceMin() const { return priceMin_; }
    float PriceMax() const { return priceMax_; }
    float BarWidth() const { return barWidth_; }

    // 最小柱宽：放开到"全部历史刚好铺满一屏"（与通达信一致：
    // 缩小可以一直缩到把历史上所有 K 线都塞进视图里）。
    // 数据很少时给一个绝对下限，避免柱宽趋 0 导致坐标换算失去精度。
    float MinBarWidth() const;

    float PlotLeft()   const { return plotLeft_; }
    float PlotTop()    const { return plotTop_; }
    float PlotRight()  const { return plotRight_; }
    float PlotBottom() const { return plotBottom_; }
    float PlotWidth()  const { return plotRight_ - plotLeft_; }
    float PlotHeight() const { return plotBottom_ - plotTop_; }

    // 十字光标
    void  SetCrosshair(float x, float y) { crossX_ = x; crossY_ = y; hasCross_ = true; }
    void  ClearCrosshair() { hasCross_ = false; }
    bool  HasCrosshair() const { return hasCross_; }
    float CrossX() const { return crossX_; }
    float CrossY() const { return crossY_; }
    int   CrossIndex() const { return (int)XToIndex(crossX_); }
    float CrossPrice() const { return YToPrice(crossY_); }

private:
    const KLineSeries* bars_ = nullptr;
    int   width_ = 0, height_ = 0;
    float plotLeft_ = 0.f, plotTop_ = 0.f, plotRight_ = 0.f, plotBottom_ = 0.f;
    float barWidth_ = 8.f;    // 每根 K 线占据的像素宽度（缩放对象）
    float offsetX_  = 0.f;    // index 0 的 X 位置（平移对象）
    float priceMin_ = 0.f, priceMax_ = 1.f;
    float crossX_ = 0.f, crossY_ = 0.f;
    bool  hasCross_ = false;

    // 主图价格轴手动量程（垂直缩放）：zoomed 时 priceMin_/priceMax_ 由下面这对缓存驱动
    bool  price_zoomed_  = false;
    float price_zoom_min_ = 0.f, price_zoom_max_ = 1.f;

    static constexpr float kAbsMinBarWidth = 0.02f;   // 绝对下限（数据极少时兜底）
    static constexpr float kMaxBarWidth = 60.f;
    static constexpr float kPricePadRatio = 0.06f;

    void ClampOffset();
};
