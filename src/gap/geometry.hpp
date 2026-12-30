#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace HyprBehind {

    inline bool workspaceShown(bool visible, bool animating, float alpha) {
        return visible || (alpha > 0 && (animating || alpha < 1));
    }

    struct Cut {
        float dx = 0, dy = 0, radius = 0;
        float top = 0, bottom = 0;
        float cut   = 0;
        float half_ = 0;
    };

    struct Shift {
        double x = 0, y = 0;
        bool   open = false;
    };

    template <class C> Shift shiftAt(const std::vector<C>& cuts, double x, double y, double lo = -1e9, double hi = 1e9) {
        double from[2] = {-1e9, -1e9}, to[2] = {1e9, 1e9}, right[2] = {0, 0}, left[2] = {0, 0};
        Shift  out;
        for (const Cut& c : cuts) {
            if (c.half_ <= 0)
                continue;
            const double tall = std::max(1.f, c.bottom - c.top), t = c.half_ / std::max(1.f, c.radius);
            const int    axis  = c.dx == 0 && c.dy != 0;
            const bool   split = c.dx == 0 && c.dy == 0;
            const double pos   = axis ? y : x;
            double       a, b, back = 0, forth = 0;
            if (axis ? x < c.cut - c.radius || x >= c.cut + c.radius : y < c.top || y >= c.bottom)
                continue;
            if (split) {
                a = c.cut - c.half_, b = c.cut + c.half_;
                back = forth = c.half_;
            } else {
                double e = axis ? t * tall : 2 * c.half_;
                if (c.dx != 0 && c.dy != 0)
                    e = std::clamp(t * (2 * c.radius + tall) - (c.dy > 0 ? y - c.top : c.bottom - y), 0., 2. * c.radius);
                const double first = axis ? c.top : c.cut - c.radius, last = axis ? c.bottom : c.cut + c.radius;
                const bool   ahead = (axis ? c.dy : c.dx) > 0;
                a = ahead ? first : last - e, b = ahead ? first + e : last;
                (ahead ? forth : back) = e;
            }
            const bool inside = pos > a && pos < b;
            out.open |= inside;
            int dir = pos >= b ? 1 : pos <= a ? -1 : split ? (pos < c.cut ? -1 : 1) : forth > 0 ? 1 : -1;
            if (split && hi <= c.cut + 1)
                dir = -1;
            else if (split && lo >= c.cut - 1)
                dir = 1;
            if (dir > 0 && b >= from[axis])
                from[axis] = b, right[axis] = forth;
            if (dir < 0 && a <= to[axis])
                to[axis] = a, left[axis] = back;
        }
        out.x = std::round(right[0] - left[0]);
        out.y = std::round(right[1] - left[1]);
        return out;
    }

    struct VerticalSpan {
        double y, height;
    };

    inline VerticalSpan verticalSpan(double screen, double top, double bottom, double fraction, double anchor) {
        const double available = std::max(1., screen - top - bottom);
        const double height    = std::clamp(std::round(available * fraction), 1., available);
        return {top + std::round((available - height) * anchor), height};
    }
}
