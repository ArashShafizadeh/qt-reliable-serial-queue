#pragma once

#include "qt/abstracttransport.h"

#include <QSerialPort>

namespace qrsq::qt {

class SerialTransport final : public AbstractTransport {
    Q_OBJECT

public:
    explicit SerialTransport(QObject *parent = nullptr);

    void configure(const QString &portName, qint32 baudRate);
    bool open() override;
    void close() override;
    bool isOpen() const override;
    qint64 writeBytes(const QByteArray &bytes) override;
    QString displayName() const override;

private:
    QSerialPort m_port;
    QString m_portName;
    qint32 m_baudRate = 115200;
};

} // namespace qrsq::qt
