/*
 * ps5-native-app-boilerplate - Eclipse UDP 48100 streaming network test.
 * Copyright (C) 2026 shad0w77-code
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "eclipse_net_test.hpp"

#include "moonlight_config.hpp"

#include <arpa/inet.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#if defined(__FreeBSD__)
extern "C"
{
    int ps5_socket_close(int socket);
    int ps5_socket_fcntl(int socket, int command, ...);
    int ps5_socket_poll(struct pollfd *descriptors, nfds_t count, int timeout_milliseconds);
}
#define ECLIPSE_CLOSE_SOCKET ps5_socket_close
#define ECLIPSE_FCNTL ps5_socket_fcntl
#define ECLIPSE_POLL ps5_socket_poll
#else
#define ECLIPSE_CLOSE_SOCKET close
#define ECLIPSE_FCNTL fcntl
#define ECLIPSE_POLL poll
#endif

namespace eclipse
{

namespace
{

std::uint64_t now_us()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(now).count());
}

void sleep_ms(std::uint32_t ms)
{
    usleep(ms * 1000u);
}

std::uint32_t read_u32_le(const std::uint8_t *p)
{
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8u) |
           (static_cast<std::uint32_t>(p[2]) << 16u) | (static_cast<std::uint32_t>(p[3]) << 24u);
}

bool resolve_ipv4_endpoint(const char *host, std::uint16_t port, sockaddr_in *out)
{
    if (!host || !host[0] || !out)
        return false;
    std::memset(out, 0, sizeof(*out));
    out->sin_family = AF_INET;
    out->sin_port = htons(port);
    if (inet_pton(AF_INET, host, &out->sin_addr) == 1)
        return true;

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_protocol = IPPROTO_UDP;
    addrinfo *results = nullptr;
    if (getaddrinfo(host, nullptr, &hints, &results) != 0 || !results)
        return false;

    bool found = false;
    for (addrinfo *it = results; it != nullptr; it = it->ai_next)
    {
        if (it->ai_family == AF_INET && it->ai_addr && it->ai_addrlen >= sizeof(sockaddr_in))
        {
            const auto *addr = reinterpret_cast<const sockaddr_in *>(it->ai_addr);
            out->sin_addr = addr->sin_addr;
            found = true;
            break;
        }
    }
    freeaddrinfo(results);
    return found;
}

bool wait_readable(int sock, int timeout_ms)
{
    pollfd pfd{};
    pfd.fd = sock;
    pfd.events = POLLIN;
    return ECLIPSE_POLL(&pfd, 1, timeout_ms) > 0 && (pfd.revents & POLLIN) != 0;
}

} // namespace

NetTestRecommendation recommend_from_kbps(std::uint32_t best_passed_kbps)
{
    if (best_passed_kbps >= 120000u)
        return {MOONLIGHT_STREAM_RESOLUTION_2160P, MOONLIGHT_STREAM_FPS_60,
                MOONLIGHT_VIDEO_CODEC_HEVC, 100u, "4K 60 FPS · 100 Mbps · HEVC"};
    if (best_passed_kbps >= 80000u)
        return {MOONLIGHT_STREAM_RESOLUTION_2160P, MOONLIGHT_STREAM_FPS_60,
                MOONLIGHT_VIDEO_CODEC_HEVC, 80u, "4K 60 FPS · 80 Mbps · HEVC"};
    if (best_passed_kbps >= 50000u)
        return {MOONLIGHT_STREAM_RESOLUTION_1440P, MOONLIGHT_STREAM_FPS_60,
                MOONLIGHT_VIDEO_CODEC_HEVC, 50u, "1440p 60 FPS · 50 Mbps · HEVC"};
    if (best_passed_kbps >= 20000u)
        return {MOONLIGHT_STREAM_RESOLUTION_1080P, MOONLIGHT_STREAM_FPS_60,
                MOONLIGHT_VIDEO_CODEC_HEVC, 20u, "1080p 60 FPS · 20 Mbps · HEVC"};
    return {MOONLIGHT_STREAM_RESOLUTION_1080P, MOONLIGHT_STREAM_FPS_60, MOONLIGHT_VIDEO_CODEC_H264,
            10u, "1080p 60 FPS · 10 Mbps · H.264"};
}

bool parse_pccd_header(const std::uint8_t *buf, std::size_t len, std::uint32_t *id,
                       std::uint32_t *seq, std::uint32_t *total)
{
    if (!buf || len < 16u)
        return false;
    if (buf[0] != 'P' || buf[1] != 'C' || buf[2] != 'C' || buf[3] != 'D')
        return false;
    if (id)
        *id = read_u32_le(buf + 4);
    if (seq)
        *seq = read_u32_le(buf + 8);
    if (total)
        *total = read_u32_le(buf + 12);
    return true;
}

bool parse_done_packet(const std::uint8_t *buf, std::size_t len, std::uint32_t *id,
                       std::uint32_t *total)
{
    if (!buf || len < 7u || len >= 96u)
        return false;
    if (buf[0] != 'D' || buf[1] != 'O' || buf[2] != 'N' || buf[3] != 'E')
        return false;
    char text[96];
    std::memcpy(text, buf, len);
    text[len] = '\0';
    unsigned long parsed_id = 0;
    unsigned long parsed_total = 0;
    if (std::sscanf(text, "DONE %lu %lu", &parsed_id, &parsed_total) != 2)
        return false;
    if (id)
        *id = static_cast<std::uint32_t>(parsed_id);
    if (total)
        *total = static_cast<std::uint32_t>(parsed_total);
    return true;
}

NetTestRunner::NetTestRunner()
{
    pthread_mutex_init(&mutex_, nullptr);
}

NetTestRunner::~NetTestRunner()
{
    stop_and_join();
    pthread_mutex_destroy(&mutex_);
}

bool NetTestRunner::start(const char *host, void (*worker_start)(), std::uint16_t port)
{
    if (!host || !host[0])
        return false;
    stop_and_join();

    pthread_mutex_lock(&mutex_);
    state_ = NetTestSnapshot{};
    state_.phase = NetTestPhase::pinging;
    std::snprintf(state_.host, sizeof(state_.host), "%s", host);
    for (int i = 0; i < kNetTestStepCount; ++i)
        state_.steps[i].target_kbps = kNetTestStepsKbps[i];
    pthread_mutex_unlock(&mutex_);

    auto *args = new RunArgs{};
    args->self = this;
    std::snprintf(args->host, sizeof(args->host), "%s", host);
    args->port = port;
    args->worker_start = worker_start;

    cancel_.store(false, std::memory_order_relaxed);
    active_.store(true, std::memory_order_relaxed);
    if (pthread_create(&thread_, nullptr, &NetTestRunner::worker_entry, args) != 0)
    {
        delete args;
        active_.store(false, std::memory_order_relaxed);
        pthread_mutex_lock(&mutex_);
        state_.phase = NetTestPhase::error;
        std::snprintf(state_.error, sizeof(state_.error), "Could not start network test");
        pthread_mutex_unlock(&mutex_);
        return false;
    }
    thread_created_ = true;
    return true;
}

void NetTestRunner::cancel()
{
    cancel_.store(true, std::memory_order_relaxed);
}

void NetTestRunner::stop_and_join()
{
    cancel();
    if (thread_created_)
    {
        (void)pthread_join(thread_, nullptr);
        thread_created_ = false;
    }
    active_.store(false, std::memory_order_relaxed);
}

NetTestSnapshot NetTestRunner::snapshot() const
{
    pthread_mutex_lock(&mutex_);
    const NetTestSnapshot copy = state_;
    pthread_mutex_unlock(&mutex_);
    return copy;
}

bool NetTestRunner::running() const
{
    return active_.load(std::memory_order_relaxed);
}

void *NetTestRunner::worker_entry(void *arg)
{
    auto *args = static_cast<RunArgs *>(arg);
    const RunArgs copy = *args;
    delete args;
    if (copy.worker_start)
        copy.worker_start();
    copy.self->run_worker(copy);
    copy.self->active_.store(false, std::memory_order_relaxed);
    return nullptr;
}

void NetTestRunner::run_worker(const RunArgs &args)
{
    sockaddr_in peer{};
    if (!resolve_ipv4_endpoint(args.host, args.port, &peer))
    {
        pthread_mutex_lock(&mutex_);
        state_.phase = NetTestPhase::error;
        std::snprintf(state_.error, sizeof(state_.error), "Could not resolve PC address");
        pthread_mutex_unlock(&mutex_);
        return;
    }

    const int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0)
    {
        pthread_mutex_lock(&mutex_);
        state_.phase = NetTestPhase::error;
        std::snprintf(state_.error, sizeof(state_.error), "Could not open UDP socket");
        pthread_mutex_unlock(&mutex_);
        return;
    }

    const int rcvbuf = 4 * 1024 * 1024;
    (void)setsockopt(sock, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf));
    (void)ECLIPSE_FCNTL(sock, F_SETFL, O_NONBLOCK);

    // 1) Measure latency with 10 PING / PONG round-trips.
    std::uint8_t buf[2048];
    float sum_ms = 0.0f;
    float jitter_sum = 0.0f;
    float last_ms = -1.0f;
    int ok_pings = 0;

    for (int i = 0; i < 10 && !cancel_.load(std::memory_order_relaxed); ++i)
    {
        char ping[32];
        const int plen = std::snprintf(ping, sizeof(ping), "PING %d", i);
        const std::uint64_t t0 = now_us();
        (void)sendto(sock, ping, static_cast<std::size_t>(plen), 0,
                     reinterpret_cast<const sockaddr *>(&peer), sizeof(peer));

        const std::uint64_t wait_until = t0 + 350000u;
        while (!cancel_.load(std::memory_order_relaxed))
        {
            const std::uint64_t now = now_us();
            if (now >= wait_until)
                break;
            const int rem_ms = static_cast<int>((wait_until - now + 999u) / 1000u);
            if (!wait_readable(sock, rem_ms))
                break;
            sockaddr_in from{};
            socklen_t from_len = sizeof(from);
            const ssize_t n = recvfrom(sock, buf, sizeof(buf) - 1u, 0,
                                       reinterpret_cast<sockaddr *>(&from), &from_len);
            if (n <= 0)
                continue;
            buf[n] = '\0';
            if (std::strncmp(reinterpret_cast<const char *>(buf), "PONG", 4) == 0)
            {
                const float ms = static_cast<float>(now_us() - t0) / 1000.0f;
                sum_ms += ms;
                if (last_ms >= 0.0f)
                    jitter_sum += std::fabs(ms - last_ms);
                last_ms = ms;
                ++ok_pings;
                break;
            }
        }
        sleep_ms(30u);
    }

    if (cancel_.load(std::memory_order_relaxed))
    {
        ECLIPSE_CLOSE_SOCKET(sock);
        pthread_mutex_lock(&mutex_);
        state_.phase = NetTestPhase::cancelled;
        pthread_mutex_unlock(&mutex_);
        return;
    }

    if (ok_pings == 0)
    {
        ECLIPSE_CLOSE_SOCKET(sock);
        pthread_mutex_lock(&mutex_);
        state_.phase = NetTestPhase::no_helper;
        pthread_mutex_unlock(&mutex_);
        return;
    }

    pthread_mutex_lock(&mutex_);
    state_.latency_valid = true;
    state_.latency_ms = sum_ms / static_cast<float>(ok_pings);
    state_.jitter_ms = ok_pings > 1 ? jitter_sum / static_cast<float>(ok_pings - 1) : 0.0f;
    state_.phase = NetTestPhase::testing;
    pthread_mutex_unlock(&mutex_);

    // 2) Throughput ladder; retry a failed step once before stopping.
    std::uint32_t next_id = 1u;
    for (int i = 0; i < kNetTestStepCount && !cancel_.load(std::memory_order_relaxed); ++i)
    {
        const std::uint32_t kbps = kNetTestStepsKbps[i];
        pthread_mutex_lock(&mutex_);
        state_.current_step = i;
        state_.steps[i].started = true;
        state_.live_mbps = 0.0f;
        pthread_mutex_unlock(&mutex_);

        NetTestStep result =
            run_step(sock, &peer, static_cast<std::uint32_t>(sizeof(peer)), next_id++, kbps);
        if (!result.passed && !cancel_.load(std::memory_order_relaxed))
        {
            sleep_ms(400u);
            result =
                run_step(sock, &peer, static_cast<std::uint32_t>(sizeof(peer)), next_id++, kbps);
        }

        pthread_mutex_lock(&mutex_);
        state_.steps[i] = result;
        state_.live_mbps = result.achieved_mbps;
        if (result.passed)
            state_.best_passed_kbps = kbps;
        pthread_mutex_unlock(&mutex_);

        if (!result.passed)
            break;
        sleep_ms(250u);
    }

    ECLIPSE_CLOSE_SOCKET(sock);
    pthread_mutex_lock(&mutex_);
    state_.phase =
        cancel_.load(std::memory_order_relaxed) ? NetTestPhase::cancelled : NetTestPhase::finished;
    pthread_mutex_unlock(&mutex_);
}

NetTestStep NetTestRunner::run_step(int sock, const void *peer_addr, std::uint32_t peer_len,
                                    std::uint32_t id, std::uint32_t kbps)
{
    char req[64];
    const int req_len = std::snprintf(req, sizeof(req), "TEST %u %u %u %u", id, kbps,
                                      kNetTestStepMs, kNetTestPacketSize);
    (void)sendto(sock, req, static_cast<std::size_t>(req_len), 0,
                 static_cast<const sockaddr *>(peer_addr), peer_len);

    std::uint8_t buf[2048];
    std::uint64_t received = 0;
    std::uint64_t bytes = 0;
    std::uint64_t window_bytes = 0;
    std::uint32_t expected_total = 0;
    bool have_total = false;
    std::uint64_t first_us = 0;
    std::uint64_t last_us = 0;
    std::uint64_t window_start_us = now_us();
    std::uint32_t max_gap_ms = 0;
    const std::uint64_t deadline_us = window_start_us + (kNetTestStepMs + 1800u) * 1000ull;

    while (!cancel_.load(std::memory_order_relaxed))
    {
        const std::uint64_t now = now_us();
        if (now >= deadline_us)
            break;
        if (!wait_readable(sock, 80))
            continue;

        for (;;)
        {
            sockaddr_in from{};
            socklen_t from_len = sizeof(from);
            const ssize_t n =
                recvfrom(sock, buf, sizeof(buf), 0, reinterpret_cast<sockaddr *>(&from), &from_len);
            if (n <= 0)
                break;

            std::uint32_t pkt_id = 0;
            std::uint32_t pkt_total = 0;
            if (parse_done_packet(buf, static_cast<std::size_t>(n), &pkt_id, &pkt_total))
            {
                if (pkt_id == id)
                {
                    expected_total = pkt_total;
                    have_total = true;
                    goto step_done;
                }
                continue;
            }

            std::uint32_t seq = 0;
            if (!parse_pccd_header(buf, static_cast<std::size_t>(n), &pkt_id, &seq, &pkt_total) ||
                pkt_id != id)
                continue;

            expected_total = pkt_total;
            have_total = true;
            const std::uint64_t pkt_us = now_us();
            if (first_us == 0)
                first_us = pkt_us;
            else if (pkt_us > last_us)
                max_gap_ms =
                    std::max(max_gap_ms, static_cast<std::uint32_t>((pkt_us - last_us) / 1000u));
            last_us = pkt_us;
            ++received;
            bytes += static_cast<std::uint64_t>(n);
            window_bytes += static_cast<std::uint64_t>(n);

            if (pkt_us - window_start_us >= 100000u)
            {
                const float live = static_cast<float>(window_bytes) * 8.0f /
                                   static_cast<float>(pkt_us - window_start_us);
                pthread_mutex_lock(&mutex_);
                state_.live_mbps = live;
                pthread_mutex_unlock(&mutex_);
                window_bytes = 0;
                window_start_us = pkt_us;
            }
        }
    }

step_done:
    NetTestStep step{};
    step.target_kbps = kbps;
    step.started = true;
    step.done = true;
    const float seconds = first_us > 0 && last_us > first_us
                              ? static_cast<float>(last_us - first_us) / 1e6f
                              : static_cast<float>(kNetTestStepMs) / 1000.0f;
    step.achieved_mbps = static_cast<float>(bytes) * 8.0f / seconds / 1e6f;
    step.loss_pct = have_total && expected_total > 0u
                        ? std::max(0.0f, (1.0f - static_cast<float>(received) /
                                                     static_cast<float>(expected_total)) *
                                             100.0f)
                        : 100.0f;
    step.max_gap_ms = max_gap_ms;
    step.passed = have_total && expected_total > 0u && step.loss_pct <= 1.0f &&
                  step.achieved_mbps >= static_cast<float>(kbps) / 1000.0f * 0.9f &&
                  max_gap_ms < 100u;
    return step;
}

} // namespace eclipse
