/*
 * ps5-native-app-boilerplate - Eclipse UDP 48100 streaming network test.
 * Copyright (C) 2026 shad0w77-code
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <pthread.h>

namespace eclipse
{

inline constexpr std::uint16_t kNetTestPort = 48100u;
inline constexpr int kNetTestStepCount = 5;
inline constexpr std::uint32_t kNetTestStepsKbps[kNetTestStepCount] = {20000u, 50000u, 80000u,
                                                                       120000u, 150000u};
inline constexpr std::uint32_t kNetTestStepMs = 3000u;
inline constexpr std::uint32_t kNetTestPacketSize = 1200u;

struct NetTestStep
{
    std::uint32_t target_kbps = 0;
    float achieved_mbps = 0.0f;
    float loss_pct = 0.0f;
    std::uint32_t max_gap_ms = 0;
    bool started = false;
    bool done = false;
    bool passed = false;
};

struct NetTestRecommendation
{
    std::uint32_t resolution = 0;
    std::uint32_t fps = 60u;
    std::uint32_t codec = 0;
    std::uint32_t bitrate_mbps = 10u;
    const char *summary_key = "";
};

enum class NetTestPhase : std::uint8_t
{
    idle = 0,
    pinging,
    testing,
    finished,
    no_helper,
    error,
    cancelled,
};

struct NetTestSnapshot
{
    NetTestPhase phase = NetTestPhase::idle;
    char host[64] = {};
    int current_step = -1;
    float live_mbps = 0.0f;
    float latency_ms = 0.0f;
    float jitter_ms = 0.0f;
    bool latency_valid = false;
    std::uint32_t best_passed_kbps = 0;
    NetTestStep steps[kNetTestStepCount]{};
    char error[128] = {};
};

// Pure helpers exposed for unit testing.
NetTestRecommendation recommend_from_kbps(std::uint32_t best_passed_kbps);
bool parse_pccd_header(const std::uint8_t *buf, std::size_t len, std::uint32_t *id,
                       std::uint32_t *seq, std::uint32_t *total);
bool parse_done_packet(const std::uint8_t *buf, std::size_t len, std::uint32_t *id,
                       std::uint32_t *total);

class NetTestRunner
{
  public:
    NetTestRunner();
    NetTestRunner(const NetTestRunner &) = delete;
    NetTestRunner &operator=(const NetTestRunner &) = delete;
    ~NetTestRunner();

    bool start(const char *host, void (*worker_start)() = nullptr,
               std::uint16_t port = kNetTestPort);
    void cancel();
    void stop_and_join();
    NetTestSnapshot snapshot() const;
    bool running() const;

  private:
    struct RunArgs
    {
        NetTestRunner *self = nullptr;
        char host[64] = {};
        std::uint16_t port = kNetTestPort;
        void (*worker_start)() = nullptr;
    };

    static void *worker_entry(void *arg);
    void run_worker(const RunArgs &args);
    NetTestStep run_step(int sock, const void *peer_addr, std::uint32_t peer_len, std::uint32_t id,
                         std::uint32_t kbps);

    mutable pthread_mutex_t mutex_{};
    NetTestSnapshot state_{};
    std::atomic<bool> cancel_{false};
    std::atomic<bool> active_{false};
    bool thread_created_ = false;
    pthread_t thread_{};
};

} // namespace eclipse
