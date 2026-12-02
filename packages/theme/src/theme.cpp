#include "stubn/theme/theme.hpp"

#include <cstring>

namespace stubn::theme {

void drawTable(gfx::Canvas& canvas, const TableTheme& table) {
    constexpr int kW = gfx::kScreenWidth;
    constexpr int kH = gfx::kScreenHeight;
    static gfx::Color cache[kW * kH];
    static const TableTheme* cached = nullptr;
    const bool fullScreen = canvas.width() == kW && canvas.height() == kH && canvas.stride() == kW &&
                            canvas.clip() == canvas.bounds();
    auto paint = [&](gfx::Canvas& c) {
        if (table.patternPeriod > 0) {
            c.fillPattern(c.bounds(), table.surface, table.pattern, table.patternPeriod);
        } else {
            c.clear(table.surface);
        }
    };
    if (!fullScreen) {
        paint(canvas);
        return;
    }
    if (cached != &table) {
        gfx::Canvas c(cache, kW, kH);
        paint(c);
        cached = &table;
    }
    std::memcpy(canvas.pixels(), cache, sizeof(cache));
}

}  // namespace stubn::theme
