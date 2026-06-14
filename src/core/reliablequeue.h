#pragma once

#include <cstdint>
#include <deque>
#include <optional>
#include <string>
#include <vector>

namespace qrsq {

struct Command {
    std::uint32_t id = 0;
    std::vector<std::uint8_t> payload;
    int timeoutMs = 800;
    int maxRetries = 3;
};

enum class EventType {
    Send,
    Acked,
    Retry,
    Failed,
    IgnoredAck,
    QueueDepthChanged
};

struct Event {
    EventType type = EventType::QueueDepthChanged;
    Command command;
    int attempt = 0;
    std::size_t queueDepth = 0;
    std::string message;
};

class ReliableQueue {
public:
    std::vector<Event> enqueue(Command command, std::int64_t nowMs);
    std::vector<Event> acknowledge(std::uint32_t commandId, std::int64_t nowMs);
    std::vector<Event> tick(std::int64_t nowMs);
    std::vector<Event> clear();

    [[nodiscard]] std::size_t depth() const;
    [[nodiscard]] bool waitingForAck() const;
    [[nodiscard]] std::optional<Command> activeCommand() const;
    [[nodiscard]] int activeAttempt() const;

private:
    std::vector<Event> beginNext(std::int64_t nowMs, EventType sendType = EventType::Send);
    Event depthEvent() const;

    std::deque<Command> m_pending;
    std::optional<Command> m_active;
    std::int64_t m_deadlineMs = 0;
    int m_attempt = 0;
};

} // namespace qrsq
