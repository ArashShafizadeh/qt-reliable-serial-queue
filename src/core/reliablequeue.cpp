#include "core/reliablequeue.h"

#include <stdexcept>

namespace qrsq {

std::vector<Event> ReliableQueue::enqueue(Command command, const std::int64_t nowMs)
{
    if (command.id == 0) {
        throw std::invalid_argument("command id must be non-zero");
    }
    if (command.timeoutMs <= 0) {
        throw std::invalid_argument("timeout must be greater than zero");
    }
    if (command.maxRetries < 0) {
        throw std::invalid_argument("maxRetries cannot be negative");
    }

    m_pending.push_back(std::move(command));
    std::vector<Event> events;
    events.push_back(depthEvent());
    if (!m_active) {
        auto next = beginNext(nowMs);
        events.insert(events.end(), next.begin(), next.end());
    }
    return events;
}

std::vector<Event> ReliableQueue::acknowledge(const std::uint32_t commandId, const std::int64_t nowMs)
{
    std::vector<Event> events;
    if (!m_active || m_active->id != commandId) {
        Event ignored;
        ignored.type = EventType::IgnoredAck;
        ignored.command.id = commandId;
        ignored.queueDepth = depth();
        ignored.message = "ACK does not match the active command";
        events.push_back(std::move(ignored));
        return events;
    }

    Event acked;
    acked.type = EventType::Acked;
    acked.command = *m_active;
    acked.attempt = m_attempt;
    acked.queueDepth = depth();
    acked.message = "command acknowledged";
    events.push_back(std::move(acked));

    m_active.reset();
    m_attempt = 0;
    m_deadlineMs = 0;
    events.push_back(depthEvent());

    auto next = beginNext(nowMs);
    events.insert(events.end(), next.begin(), next.end());
    return events;
}

std::vector<Event> ReliableQueue::tick(const std::int64_t nowMs)
{
    if (!m_active || nowMs < m_deadlineMs) {
        return {};
    }

    std::vector<Event> events;
    if (m_attempt <= m_active->maxRetries) {
        ++m_attempt;
        m_deadlineMs = nowMs + m_active->timeoutMs;

        Event retry;
        retry.type = EventType::Retry;
        retry.command = *m_active;
        retry.attempt = m_attempt;
        retry.queueDepth = depth();
        retry.message = "ACK timeout; retrying command";
        events.push_back(std::move(retry));
        return events;
    }

    Event failed;
    failed.type = EventType::Failed;
    failed.command = *m_active;
    failed.attempt = m_attempt;
    failed.queueDepth = depth();
    failed.message = "retry limit reached";
    events.push_back(std::move(failed));

    m_active.reset();
    m_attempt = 0;
    m_deadlineMs = 0;
    events.push_back(depthEvent());

    auto next = beginNext(nowMs);
    events.insert(events.end(), next.begin(), next.end());
    return events;
}

std::vector<Event> ReliableQueue::clear()
{
    m_pending.clear();
    m_active.reset();
    m_attempt = 0;
    m_deadlineMs = 0;
    return {depthEvent()};
}

std::size_t ReliableQueue::depth() const
{
    return m_pending.size() + (m_active ? 1U : 0U);
}

bool ReliableQueue::waitingForAck() const
{
    return m_active.has_value();
}

std::optional<Command> ReliableQueue::activeCommand() const
{
    return m_active;
}

int ReliableQueue::activeAttempt() const
{
    return m_attempt;
}

std::vector<Event> ReliableQueue::beginNext(const std::int64_t nowMs, const EventType sendType)
{
    if (m_active || m_pending.empty()) {
        return {};
    }

    m_active = std::move(m_pending.front());
    m_pending.pop_front();
    m_attempt = 1;
    m_deadlineMs = nowMs + m_active->timeoutMs;

    Event send;
    send.type = sendType;
    send.command = *m_active;
    send.attempt = m_attempt;
    send.queueDepth = depth();
    send.message = "send command and wait for ACK";
    return {std::move(send), depthEvent()};
}

Event ReliableQueue::depthEvent() const
{
    Event event;
    event.type = EventType::QueueDepthChanged;
    event.queueDepth = depth();
    return event;
}

} // namespace qrsq
