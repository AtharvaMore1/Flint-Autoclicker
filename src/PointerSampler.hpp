#pragma once
#include <optional>

class PointerSampler {
public:
    struct Point { int x, y; long long time; };
    explicit PointerSampler(bool enabled = false) : enabled_(enabled) {}

    bool enabled() const { return enabled_; }

    std::optional<Point> observe(int x, int y, long long time) {
        if (!enabled_) return {};
        if (last_ && last_->x == x && last_->y == y) {
            pending_.reset();
            return {};
        }
        pending_ = Point{x, y, time};
        if (last_ && time - last_->time < 33) return {};
        return flush();
    }

    // Preserve the endpoint before a key, button, wheel or stop event.
    std::optional<Point> flush() {
        auto point = pending_;
        if (point) last_ = point;
        pending_.reset();
        return point;
    }
private:
    bool enabled_;
    std::optional<Point> last_, pending_;
};
