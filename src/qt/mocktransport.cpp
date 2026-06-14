#include "qt/mocktransport.h"

#include "core/protocol.h"

#include <QByteArray>

namespace qrsq::qt {

MockTransport::MockTransport(QObject *parent)
    : AbstractTransport(parent)
{
}

void MockTransport::setAckDelayMs(const int delayMs)
{
    m_ackDelayMs = qMax(0, delayMs);
}

void MockTransport::setDropEvery(const int dropEvery)
{
    m_dropEvery = qMax(0, dropEvery);
}

bool MockTransport::open()
{
    m_open = true;
    m_writeCount = 0;
    emit openChanged(true);
    return true;
}

void MockTransport::close()
{
    m_open = false;
    emit openChanged(false);
}

bool MockTransport::isOpen() const
{
    return m_open;
}

qint64 MockTransport::writeBytes(const QByteArray &bytes)
{
    if (!m_open) {
        emit transportError(QStringLiteral("Mock transport is closed"));
        return -1;
    }

    ++m_writeCount;
    std::vector<std::uint8_t> raw(bytes.begin(), bytes.end());
    const auto id = qrsq::decodeCommandId(raw);
    if (!id) {
        emit transportError(QStringLiteral("Mock transport received an invalid command frame"));
        return -1;
    }

    const bool drop = m_dropEvery > 0 && (m_writeCount % m_dropEvery) == 0;
    if (!drop) {
        const auto ack = qrsq::encodeAckFrame(*id, 0);
        const QByteArray ackBytes(reinterpret_cast<const char *>(ack.data()), static_cast<int>(ack.size()));
        QTimer::singleShot(m_ackDelayMs, this, [this, ackBytes] {
            if (m_open) {
                emit bytesReceived(ackBytes);
            }
        });
    }

    return bytes.size();
}

QString MockTransport::displayName() const
{
    return QStringLiteral("Mock device");
}

} // namespace qrsq::qt
