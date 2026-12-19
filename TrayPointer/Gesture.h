#pragma once
#include <cmath>
#include <cstdint>

struct Gesture {
    using Time = std::uint64_t;
    Time start{}, last{}, end{}, cooldown{};
    double dx{}, dy{};
    int direction{}, reversals{}, steps{};
    bool vertical{}, tracking{}, manual{};

    void cancel() {
        *this = {};
    }

    void find(Time now, int duration) {
        cancel();
        manual = true;
        end = now + duration;
    }

    void expire(Time now) {
        if (end && now >= end) {
            Time ready = end + 1000;
            cancel();
            cooldown = ready;
        }
    }

    // Consume desktop deltas in DIP. Keep only the current stroke and its extrema.
    void move(double x, double y, Time now, int level, int duration, bool grow) {
        expire(now);
        if (now < cooldown || manual || (end && !grow)) return;
        if (end && now - last > 700) return;
        if (!tracking || (!end && now - start > 700)) {
            tracking = true;
            start = now;
            dx = dy = 0;
            reversals = direction = 0;
        }
        dx += x;
        dy += y;
        constexpr int distance[] = {72,48,28};
        if (!direction) {
            vertical = std::abs(dy) > std::abs(dx);
            double first = vertical ? dy : dx;
            if (std::abs(first) < distance[level]) return;
            direction = first > 0 ? 1 : -1;
        } else {
            double along = (vertical ? dy : dx) * direction;
            if (along > 0) dx = dy = 0;
            if (along > -distance[level]) return;
            direction = -direction;
            ++reversals;
            if (reversals >= (level == 0 ? 4 : 3)) {
                if (end && steps < 12) ++steps;
                end = now + duration;
            }
        }
        last = now;
        dx = dy = 0;
    }
};
