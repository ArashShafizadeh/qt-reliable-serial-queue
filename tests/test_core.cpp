#include "core/protocol.h"
#include "core/reliablequeue.h"

#include <cassert>
#include <iostream>
#include <vector>

namespace {

void testOrderedAck()
{
    qrsq::ReliableQueue queue;
    qrsq::Command a{1, {1, 2, 3}, 100, 2};
    qrsq::Command b{2, {4, 5}, 100, 2};

    auto events = queue.enqueue(a, 0);
    assert(queue.depth() == 1);
    assert(queue.waitingForAck());
    assert(events.size() >= 2);

    queue.enqueue(b, 0);
    assert(queue.depth() == 2);

    events = queue.acknowledge(1, 10);
    assert(queue.waitingForAck());
    assert(queue.activeCommand()->id == 2);

    events = queue.acknowledge(2, 20);
    assert(queue.depth() == 0);
    assert(!queue.waitingForAck());
}

void testRetryAndFailure()
{
    qrsq::ReliableQueue queue;
    qrsq::Command command{7, {0xAA}, 50, 2};
    queue.enqueue(command, 0);
    assert(queue.activeAttempt() == 1);

    auto events = queue.tick(50);
    assert(events.size() == 1);
    assert(events.front().type == qrsq::EventType::Retry);
    assert(queue.activeAttempt() == 2);

    events = queue.tick(100);
    assert(events.front().type == qrsq::EventType::Retry);
    assert(queue.activeAttempt() == 3);

    events = queue.tick(150);
    assert(events.front().type == qrsq::EventType::Failed);
    assert(queue.depth() == 0);
}

void testIgnoredAck()
{
    qrsq::ReliableQueue queue;
    queue.enqueue(qrsq::Command{9, {1}, 100, 1}, 0);
    const auto events = queue.acknowledge(99, 10);
    assert(events.size() == 1);
    assert(events.front().type == qrsq::EventType::IgnoredAck);
    assert(queue.activeCommand()->id == 9);
}

void testProtocol()
{
    const std::vector<std::uint8_t> payload = {0x10, 0x20, 0x30};
    const auto frame = qrsq::encodeCommandFrame(42, payload);
    const auto id = qrsq::decodeCommandId(frame);
    assert(id && *id == 42);

    auto ack = qrsq::encodeAckFrame(42, 0);
    const auto parsed = qrsq::decodeAckFrame(ack);
    assert(parsed && parsed->commandId == 42 && parsed->status == 0);

    ack.back() ^= 0xFF;
    assert(!qrsq::decodeAckFrame(ack));
}

} // namespace

int main()
{
    testOrderedAck();
    testRetryAndFailure();
    testIgnoredAck();
    testProtocol();
    std::cout << "All reliable serial queue tests passed.\n";
    return 0;
}
