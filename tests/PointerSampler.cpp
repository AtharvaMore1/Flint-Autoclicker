#undef NDEBUG
#include "../src/PointerSampler.hpp"
#include <cassert>

int main() {
    PointerSampler off;
    assert(!off.observe(1, 2, 0) && !off.flush());
    PointerSampler sampler(true);
    auto first = sampler.observe(-100, 4, 0);
    assert(first && first->x == -100);
    assert(!sampler.observe(-99, 4, 10));
    assert(!sampler.observe(-98, 4, 32));
    auto end = sampler.flush();
    assert(end && end->time == 32 && end->x == -98);
    assert(!sampler.flush());
    assert(!sampler.observe(-97, 4, 34));
    assert(!sampler.observe(-98, 4, 35));
    assert(!sampler.flush());
    assert(!sampler.observe(-98, 4, 1000));
    PointerSampler dense(true);
    int count = 0;
    for (int t = 0; t < 1000; ++t)
        if (dense.observe(t, 5, t)) ++count;
    assert(count == 31);
    assert(dense.flush()->x == 999);
}
