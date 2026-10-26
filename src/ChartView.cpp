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

void ChartView::ShowLastBars(int count) {
    if (!bars_ || bars_->empty()) return;
    int n = (int)bars_->size();
    int c = std::max(1, std::min(count, n));
    barWidth_ = PlotWidth() / (float)c;
    barWidth_ = std::clamp(barWidth_, kMinBarWidth, kMaxBarWidth);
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
    float newW = std::clamp(barWidth_ * factor, kMinBarWidth, kMaxBarWidth);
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
    barWidth_ = std::clamp(PlotWidth() / span, kMinBarWidth, kMaxBarWidth);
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
    barWidth_ = std::clamp(PlotWidth() / (float)visibleBars, kMinBarWidth, kMaxBarWidth);
    // 让 anchorIndexAtRight 落在当前右边缘（保持用户视点）
    offsetX_ = PlotRight() - anchorIndexAtRight * barWidth_;
    ClampOffset();
}

void ChartView::ClampOffset() {
    if (!bars_ || bars_->empty()) return;
    float n = (float)bars_->size();
    // 最左：最后一根刚好在绘图区左边；最右：第一根刚好在绘图区右边
    float minOffset = PlotLeft() - (n - 1) * barWidth_;
    float maxOffset = PlotRight() - barWidth_;
    if (minOffset > maxOffset) {   // 数据不足一屏
        offsetX_ = std::clamp(offsetX_, maxOffset, minOffset);
    } else {
        offsetX_ = std::clamp(offsetX_, minOffset, maxOffset);
    }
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

void ChartView::RecalcPriceRange() {
    if (!bars_ || bars_->empty()) {
        priceMin_ = 0.f;
        priceMax_ = 1.f;
        return;
    }
    int a = FirstVisibleIndex();
    int b = LastVisibleIndex();
    if (b < a) {
        priceMin_ = 0.f;
        priceMax_ = 1.f;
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
}
