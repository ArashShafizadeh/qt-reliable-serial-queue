#pragma once

#include "qt/abstracttransport.h"

#include <QTimer>

namespace qrsq::qt {

class MockTransport final : public AbstractTransport {
    Q_OBJECT

public:
    explicit MockTransport(QObject *parent = nullptr);

    void setAckDelayMs(int delayMs);
    void setDropEvery(int dropEvery);

    bool open() override;
    void close() override;
    bool isOpen() const override;
    qint64 writeBytes(const QByteArray &bytes) override;
    QString displayName() const override;

private:
    bool m_open = false;
    int m_ackDelayMs = 180;
    int m_dropEvery = 0;
    int m_writeCount = 0;
};

} // namespace qrsq::qt
