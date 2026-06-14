#pragma once

#include "core/reliablequeue.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QTimer>

namespace qrsq::qt {

class AbstractTransport;

class ReliableSerialController final : public QObject {
    Q_OBJECT

public:
    explicit ReliableSerialController(QObject *parent = nullptr);

    void setTransport(AbstractTransport *transport);
    AbstractTransport *transport() const;

    std::uint32_t enqueuePayload(const QByteArray &payload, int timeoutMs, int maxRetries);
    void clearQueue();
    std::size_t queueDepth() const;

signals:
    void commandQueued(std::uint32_t commandId, const QByteArray &payload);
    void commandSent(std::uint32_t commandId, int attempt, const QByteArray &frame);
    void commandAcknowledged(std::uint32_t commandId, int attempt);
    void commandRetrying(std::uint32_t commandId, int attempt);
    void commandFailed(std::uint32_t commandId, int attempts, const QString &reason);
    void ackIgnored(std::uint32_t commandId);
    void queueDepthChanged(int depth);
    void logMessage(const QString &message);

private slots:
    void onTick();
    void onBytesReceived(const QByteArray &bytes);

private:
    void applyEvents(const std::vector<qrsq::Event> &events);
    void sendCommand(const qrsq::Command &command, int attempt, bool retry);
    qint64 nowMs() const;

    QPointer<AbstractTransport> m_transport;
    qrsq::ReliableQueue m_queue;
    QElapsedTimer m_clock;
    QTimer m_tickTimer;
    QByteArray m_receiveBuffer;
    std::uint32_t m_nextCommandId = 1;
};

} // namespace qrsq::qt
