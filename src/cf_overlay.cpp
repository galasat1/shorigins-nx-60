// Me 21/12/2026: FPS "that/hien thi" cho Status Monitor (khoi NX-FPS cua SaltyNX). Thread rieng cap nhat moi giay.
#include <switch.h>

#include <atomic>
#include <cstdint>

#include "rex/ui/switch_saltynx.h"

namespace {
std::atomic<uint64_t> g_frames{0};
std::atomic<uint32_t> g_res{0};
Thread g_thread;
bool g_started = false;

void Loop(void*) {
    uint64_t prev = 0, prev_tick = armGetSystemTick(), start_tick = prev_tick;
    for (;;) {
        svcSleepThread(1'000'000'000);
        const uint64_t n = g_frames.load(std::memory_order_relaxed), now = armGetSystemTick(), f = armGetSystemTickFreq();
        const double sec = double(now - prev_tick) / double(f), all = double(now - start_tick) / double(f);
        const uint32_t r = g_res.load(std::memory_order_relaxed);
        rex::ui::switch_saltynx::Update(double(n - prev) / sec, double(n) / all, r >> 16, r & 0xFFFF, n);
        prev = n;
        prev_tick = now;
    }
}
}  // namespace

extern "C" void cf_overlay_beat(uint32_t w, uint32_t h) {
    g_res.store((w << 16) | (h & 0xFFFF), std::memory_order_relaxed);
    g_frames.fetch_add(1, std::memory_order_relaxed);
    if (!g_started) {
        g_started = true;
        if (R_SUCCEEDED(threadCreate(&g_thread, Loop, nullptr, nullptr, 0x8000, 0x3B, -2))) threadStart(&g_thread);
    }
    rex::ui::switch_saltynx::Beat(w, h);
}
