// VKey browser native-messaging host
// SPDX-License-Identifier: GPL-3.0-only

#include "NativeMessaging.h"
#include "core/ipc/BrowserContextManager.h"

#include <Windows.h>
#include <fcntl.h>
#include <io.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>

namespace {

bool ReadFrame(std::string& payload) {
    std::uint32_t size = 0;
    if (!std::cin.read(reinterpret_cast<char*>(&size), sizeof(size))) return false;
    if (size == 0 || size > NextKey::BrowserHost::kMaxNativeMessageBytes) return false;
    payload.resize(size);
    return static_cast<bool>(std::cin.read(payload.data(), size));
}

void WriteFrame(std::string_view payload) {
    const auto size = static_cast<std::uint32_t>(payload.size());
    std::cout.write(reinterpret_cast<const char*>(&size), sizeof(size));
    std::cout.write(payload.data(), static_cast<std::streamsize>(payload.size()));
    std::cout.flush();
}

/// How soon an accepted hotkey reaches the extension. Each check is one memory
/// read, and none happen while the browser is in the background.
constexpr auto kModeEventPollInterval = std::chrono::milliseconds(50);

/// Everything the stdin loop and the push thread share. `mutex` also covers
/// stdout and is held from publishing a context to writing its reply, so a
/// pushed event always belongs to the last context that was answered.
struct Session {
    NextKey::BrowserContextManager context;
    std::uint32_t processId{0};
    std::uint64_t nonce{0};
    std::mutex mutex;
    std::condition_variable changed;
    std::uint32_t lastModeEventSequence{0};
    bool pushEnabled{false};
    bool stopping{false};

    [[nodiscard]] bool TakeModeEvent(const NextKey::BrowserContextState& state,
                                     NextKey::BrowserHost::NativeModeEvent& event) {
        if (!NextKey::BrowserHost::TryReadModeEvent(
                state, processId, nonce, lastModeEventSequence, event))
            return false;
        lastModeEventSequence = event.sequence;
        return true;
    }
};

void PushModeEvents(Session& session) {
    std::uint32_t seenGeneration = 0;
    std::unique_lock lock(session.mutex);
    while (!session.stopping) {
        if (!session.pushEnabled) {
            session.changed.wait(lock, [&] {
                return session.stopping || session.pushEnabled;
            });
            continue;
        }
        session.changed.wait_for(lock, kModeEventPollInterval,
                                 [&] { return session.stopping; });
        if (session.stopping || !session.pushEnabled) continue;

        const std::uint32_t generation = session.context.ReadGeneration();
        if (generation == seenGeneration) continue;
        NextKey::BrowserContextState state{};
        if (!session.context.Read(state)) continue;
        seenGeneration = state.generation;
        NextKey::BrowserHost::NativeModeEvent event{};
        if (session.TakeModeEvent(state, event))
            WriteFrame(NextKey::BrowserHost::SerializeModeEvent(event, true));
    }
}

} // namespace

int main() {
    (void)_setmode(_fileno(stdin), _O_BINARY);
    (void)_setmode(_fileno(stdout), _O_BINARY);

    // A tied cin flushes cout from the stdin loop, outside the session mutex.
    std::cin.tie(nullptr);

    Session session;
    auto& context = session.context;
    if (!context.Create()) return 2;

    const std::uint32_t processId = GetCurrentProcessId();
    LARGE_INTEGER counter{};
    QueryPerformanceCounter(&counter);
    const std::uint64_t nonce = static_cast<std::uint64_t>(counter.QuadPart)
        ^ (static_cast<std::uint64_t>(processId) << 32);
    session.processId = processId;
    session.nonce = nonce;
    std::thread pushThread(PushModeEvents, std::ref(session));

    std::string payload;
    while (ReadFrame(payload)) {
        NextKey::BrowserHost::NativeMessage message;
        std::string error;
        const std::lock_guard lock(session.mutex);
        if (!NextKey::BrowserHost::ParseNativeMessage(payload, message, error)) {
            WriteFrame("{\"ok\":false,\"error\":\"" + error + "\"}");
            continue;
        }
        bool ok = true;
        if (message.focused) {
            ok = context.Publish(processId, nonce, GetTickCount64(), true,
                                 message.route, message.mode, message.browserExe,
                                 message.hostname);
        } else {
            // An unfocused Chrome profile must not overwrite the route most
            // recently published by a focused Firefox/Edge profile. Clear is
            // owner-conditional for exactly this multi-browser heartbeat race.
            context.ClearIfOwned(processId, nonce, GetTickCount64());
        }
        const bool pushEnabled = ok && message.focused && message.protocol >= 2;
        if (pushEnabled != session.pushEnabled) {
            session.pushEnabled = pushEnabled;
            session.changed.notify_one();
        }
        if (!ok) {
            WriteFrame("{\"ok\":false,\"error\":\"publish\"}");
            continue;
        }
        NextKey::BrowserContextState state{};
        NextKey::BrowserHost::NativeModeEvent event{};
        if (message.protocol >= 2 && context.Read(state)
            && session.TakeModeEvent(state, event)) {
            WriteFrame(NextKey::BrowserHost::SerializeModeEvent(event));
        } else {
            WriteFrame("{\"ok\":true}");
        }
    }

    {
        const std::lock_guard lock(session.mutex);
        session.stopping = true;
    }
    session.changed.notify_one();
    pushThread.join();
    context.ClearIfOwned(processId, nonce, GetTickCount64());
    return 0;
}
