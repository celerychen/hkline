#include "ChartView.h"
#include <algorithm>
#include <cmath>

void ChartView::SetViewport(int width, int height) {
    width_ = width;
    height_ = height;
    SetPlotRect(0.f, 0.f, (float)width, (float)height);
}

void ChartView::SetPlotRect(float left, float top, float right, float bottom) {
    plotLeft_ = left;
    plotTop_ = top;
    plotRight_ = right;
    plotBottom_ = bottom;
}

float ChartView::MinBarWidth() const {
    // 全部历史刚好铺满一屏所需的柱宽；再小就没有意义了（与通达信一致）
    if (!bars_ || bars_->empty()) return kAbsMinBarWidth;
    const float n = (float)bars_->size();
    const float w = PlotWidth();
    if (n <= 1.f || w <= 0.f) return kAbsMinBarWidth;
    return std::max(w / n, kAbsMinBarWidth);
}

void ChartView::ShowLastBars(int count) {
    if (!bars_ || bars_->empty()) return;
    int n = (int)bars_->size();
    int c = std::max(1, std::min(count, n));
    barWidth_ = PlotWidth() / (float)c;
    barWidth_ = std::clamp(barWidth_, MinBarWidth(), kMaxBarWidth);
    float margin = barWidth_ * 2.f;   // 右侧留一点空
    offsetX_ = PlotRight() - margin - (float)(n - 1) * barWidth_;
    ClampOffset();
    RecalcPriceRange();
}

float ChartView::IndexToX(float index) const {
    return offsetX_ + index * barWidth_;
}

float ChartView::XToIndex(float x) const {
    return (x - offsetX_) / (barWidth_ > 1e-6f ? barWidth_ : 1e-6f);
}

int ChartView::FirstVisibleIndex() const {
    if (!bars_ || bars_->empty()) return 0;
    int i = (int)std::floor(XToIndex(PlotLeft()));
    i = std::max(0, i);
    return std::min(i, (int)bars_->size() - 1);
}

int ChartView::LastVisibleIndex() const {
    if (!bars_ || bars_->empty()) return -1;
    int i = (int)std::ceil(XToIndex(PlotRight()));
    i = std::max(0, i);
    return std::min(i, (int)bars_->size() - 1);
}

void ChartView::ZoomAtPixel(float xPixel, float factor) {
    float idxAtMouse = XToIndex(xPixel);
    float newW = std::clamp(barWidth_ * factor, MinBarWidth(), kMaxBarWidth);
    if (newW == barWidth_) return;
    barWidth_ = newW;
    // 锚点不动：offsetX = mouseX - anchorIndex * newWidth
    offsetX_ = xPixel - idxAtMouse * barWidth_;
    ClampOffset();
    RecalcPriceRange();
}

void ChartView::ZoomToIndexRange(float a, float b) {
    if (b < a) { float t = a; a = b; b = t; }
    float span = b - a;
    if (span < 1.f) span = 1.f;
    barWidth_ = std::clamp(PlotWidth() / span, MinBarWidth(), kMaxBarWidth);
    offsetX_ = PlotLeft() - a * barWidth_;
    ClampOffset();
    RecalcPriceRange();
}

void ChartView::PanByPixels(float dx) {
    offsetX_ += dx;
    ClampOffset();
    RecalcPriceRange();
}

void ChartView::Reflow(int visibleBars, float anchorIndexAtRight) {
    if (!bars_ || bars_->empty()) return;
    if (visibleBars < 1) visibleBars = 1;
    barWidth_ = std::clamp(PlotWidth() / (float)visibleBars, MinBarWidth(), kMaxBarWidth);
    // 让 anchorIndexAtRight 落在当前右边缘（保持用户视点）
    offsetX_ = PlotRight() - anchorIndexAtRight * barWidth_;
    ClampOffset();
}

void ChartView::ClampOffset() {
    if (!bars_ || bars_->empty()) return;
    const float n      = (float)bars_->size();
    const float bw     = std::max(barWidth_, 1e-6f);
    const float data_w = n * bw;              // 全部 K 线占的横向像素
    const float plot_w = PlotWidth();

    if (data_w <= plot_w) {
        // 全部历史都装得下：居中对齐并固定，不再允许左右滑动
        // （与通达信一致：缩到底后整段历史就铺在视图里，不会滑出屏幕）
        offsetX_ = PlotLeft() + (plot_w - data_w) * 0.5f + bw * 0.5f;
        return;
    }

    // 第一根贴左边缘 / 最后一根贴右边缘，两端都不露白
    const float maxOffset = PlotLeft() + bw * 0.5f;
    const float minOffset = PlotRight() - (n - 0.5f) * bw;
    offsetX_ = std::clamp(offsetX_, minOffset, maxOffset);
}

float ChartView::PriceToY(float price) const {
    float range = priceMax_ - priceMin_;
    if (range <= 0.f) range = 1.f;
    return PlotTop() + (priceMax_ - price) / range * PlotHeight();
}

float ChartView::YToPrice(float y) const {
    float range = priceMax_ - priceMin_;
    if (range <= 0.f) range = 1.f;
    float h = PlotHeight() > 1e-6f ? PlotHeight() : 1e-6f;
    return priceMax_ - (y - PlotTop()) / h * range;
}

void ChartView::SetPriceRange(float lo, float hi) {
    if (hi <= lo) hi = lo + 1.f;
    price_zoom_min_ = lo;
    price_zoom_max_ = hi;
    price_zoomed_   = true;
    priceMin_ = lo;
    priceMax_ = hi;
}

void ChartView::ResetPriceRange() {
    price_zoomed_ = false;
    RecalcPriceRange();   // 回到自动量程（内部会同步 price_zoom_min_/max_）
}

void ChartView::VZoomAtPixel(float yAnchor, float factor) {
    float lo = price_zoomed_ ? price_zoom_min_ : priceMin_;
    float hi = price_zoomed_ ? price_zoom_max_ : priceMax_;
    float range = hi - lo;
    if (range <= 0.f) range = 1.f;
    float h = PlotHeight() > 1e-6f ? PlotHeight() : 1e-6f;
    float f = (yAnchor - PlotTop()) / h;
    f = std::clamp(f, 0.f, 1.f);
    // 锚点价格：YToPrice(yAnchor) 反推（与 PriceToY 同源）
    float anchor = hi - f * range;
    float newRange = range / factor;
    // 让锚点价格在新量程里仍落在 yAnchor（缩放环绕锚点，锚点不动）
    price_zoom_min_ = anchor - (1.f - f) * newRange;
    price_zoom_max_ = anchor + f * newRange;
    price_zoomed_   = true;
    priceMin_ = price_zoom_min_;
    priceMax_ = price_zoom_max_;
}

void ChartView::RecalcPriceRange() {
    if (price_zoomed_) {
        // 手动量程优先：水平平移/缩放只改 offsetX_/barWidth_，不动价格轴
        priceMin_ = price_zoom_min_;
        priceMax_ = price_zoom_max_;
        return;
    }
    if (!bars_ || bars_->empty()) {
        priceMin_ = 0.f;
        priceMax_ = 1.f;
        price_zoom_min_ = priceMin_;
        price_zoom_max_ = priceMax_;
        return;
    }
    int a = FirstVisibleIndex();
    int b = LastVisibleIndex();
    if (b < a) {
        priceMin_ = 0.f;
        priceMax_ = 1.f;
        price_zoom_min_ = priceMin_;
        price_zoom_max_ = priceMax_;
        return;
    }
    float lo = 1e30f;
    float hi = -1e30f;
    for (int i = a; i <= b; ++i) {
        const Bar& bar = (*bars_)[i];
        lo = std::min(lo, bar.low);
        hi = std::max(hi, bar.high);
    }
    if (hi <= lo) hi = lo + 1.f;
    float pad = (hi - lo) * kPricePadRatio;
    priceMin_ = lo - pad;
    priceMax_ = hi + pad;
    // 同步缓存：手动缩放的基准从"当前自动量程"出发
    price_zoom_min_ = priceMin_;
    price_zoom_max_ = priceMax_;
}
