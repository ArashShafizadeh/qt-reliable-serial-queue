#include "qt/reliableserialcontroller.h"

#include "core/protocol.h"
#include "qt/abstracttransport.h"

#include <QDateTime>

namespace qrsq::qt {

ReliableSerialController::ReliableSerialController(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
    m_tickTimer.setInterval(20);
    connect(&m_tickTimer, &QTimer::timeout, this, &ReliableSerialController::onTick);
    m_tickTimer.start();
}

void ReliableSerialController::setTransport(AbstractTransport *transport)
{
    if (m_transport) {
        disconnect(m_transport, nullptr, this, nullptr);
    }
    m_transport = transport;
    m_receiveBuffer.clear();
    if (m_transport) {
        connect(m_transport, &AbstractTransport::bytesReceived,
                this, &ReliableSerialController::onBytesReceived);
        connect(m_transport, &AbstractTransport::transportError,
                this, [this](const QString &message) {
                    emit logMessage(QStringLiteral("Transport error: %1").arg(message));
                });
    }
}

AbstractTransport *ReliableSerialController::transport() const
{
    return m_transport;
}

std::uint32_t ReliableSerialController::enqueuePayload(
    const QByteArray &payload,
    const int timeoutMs,
    const int maxRetries)
{
    qrsq::Command command;
    command.id = m_nextCommandId++;
    command.payload.assign(payload.begin(), payload.end());
    command.timeoutMs = timeoutMs;
    command.maxRetries = maxRetries;

    emit commandQueued(command.id, payload);
    applyEvents(m_queue.enqueue(std::move(command), nowMs()));
    return m_nextCommandId - 1U;
}

void ReliableSerialController::clearQueue()
{
    applyEvents(m_queue.clear());
    emit logMessage(QStringLiteral("Queue cleared"));
}

std::size_t ReliableSerialController::queueDepth() const
{
    return m_queue.depth();
}

void ReliableSerialController::onTick()
{
    applyEvents(m_queue.tick(nowMs()));
}

void ReliableSerialController::onBytesReceived(const QByteArray &bytes)
{
    m_receiveBuffer.append(bytes);
    constexpr int AckSize = 9;

    while (m_receiveBuffer.size() >= AckSize) {
        const int magicIndex = m_receiveBuffer.indexOf(char(0x55));
        if (magicIndex < 0) {
            m_receiveBuffer.clear();
            return;
        }
        if (magicIndex > 0) {
            m_receiveBuffer.remove(0, magicIndex);
        }
        if (m_receiveBuffer.size() < AckSize) {
            return;
        }

        const QByteArray candidate = m_receiveBuffer.left(AckSize);
        std::vector<std::uint8_t> raw(candidate.begin(), candidate.end());
        const auto ack = qrsq::decodeAckFrame(raw);
        if (!ack) {
            m_receiveBuffer.remove(0, 1);
            continue;
        }

        m_receiveBuffer.remove(0, AckSize);
        emit logMessage(QStringLiteral("RX ACK id=%1 status=%2")
                            .arg(ack->commandId)
                            .arg(ack->status));
        applyEvents(m_queue.acknowledge(ack->commandId, nowMs()));
    }
}

void ReliableSerialController::applyEvents(const std::vector<qrsq::Event> &events)
{
    for (const auto &event : events) {
        switch (event.type) {
        case qrsq::EventType::Send:
            sendCommand(event.command, event.attempt, false);
            break;
        case qrsq::EventType::Retry:
            emit commandRetrying(event.command.id, event.attempt);
            sendCommand(event.command, event.attempt, true);
            break;
        case qrsq::EventType::Acked:
            emit commandAcknowledged(event.command.id, event.attempt);
            emit logMessage(QStringLiteral("ACK accepted for id=%1 after attempt %2")
                                .arg(event.command.id)
                                .arg(event.attempt));
            break;
        case qrsq::EventType::Failed:
            emit commandFailed(event.command.id, event.attempt,
                               QString::fromStdString(event.message));
            emit logMessage(QStringLiteral("FAILED id=%1 after %2 attempts")
                                .arg(event.command.id)
                                .arg(event.attempt));
            break;
        case qrsq::EventType::IgnoredAck:
            emit ackIgnored(event.command.id);
            emit logMessage(QStringLiteral("Ignored unmatched ACK id=%1").arg(event.command.id));
            break;
        case qrsq::EventType::QueueDepthChanged:
            emit queueDepthChanged(static_cast<int>(event.queueDepth));
            break;
        }
    }
}

void ReliableSerialController::sendCommand(
    const qrsq::Command &command,
    const int attempt,
    const bool retry)
{
    if (!m_transport || !m_transport->isOpen()) {
        emit logMessage(QStringLiteral("Cannot send id=%1: transport is closed").arg(command.id));
        return;
    }

    const auto frameVector = qrsq::encodeCommandFrame(command.id, command.payload);
    const QByteArray frame(reinterpret_cast<const char *>(frameVector.data()),
                           static_cast<int>(frameVector.size()));
    const qint64 written = m_transport->writeBytes(frame);
    if (written != frame.size()) {
        emit logMessage(QStringLiteral("Partial write for id=%1 (%2/%3 bytes)")
                            .arg(command.id)
                            .arg(written)
                            .arg(frame.size()));
        return;
    }

    emit commandSent(command.id, attempt, frame);
    emit logMessage(QStringLiteral("%1 id=%2 attempt=%3 bytes=%4")
                        .arg(retry ? QStringLiteral("RETRY") : QStringLiteral("TX"))
                        .arg(command.id)
                        .arg(attempt)
                        .arg(frame.size()));
}

qint64 ReliableSerialController::nowMs() const
{
    return m_clock.elapsed();
}

} // namespace qrsq::qt
