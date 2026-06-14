#include "qt/serialtransport.h"

namespace qrsq::qt {

SerialTransport::SerialTransport(QObject *parent)
    : AbstractTransport(parent)
{
    connect(&m_port, &QSerialPort::readyRead, this, [this] {
        emit bytesReceived(m_port.readAll());
    });
    connect(&m_port, &QSerialPort::errorOccurred, this,
            [this](const QSerialPort::SerialPortError error) {
                if (error != QSerialPort::NoError) {
                    emit transportError(m_port.errorString());
                }
            });
}

void SerialTransport::configure(const QString &portName, const qint32 baudRate)
{
    m_portName = portName;
    m_baudRate = baudRate;
}

bool SerialTransport::open()
{
    if (m_port.isOpen()) {
        m_port.close();
    }
    m_port.setPortName(m_portName);
    m_port.setBaudRate(m_baudRate);
    m_port.setDataBits(QSerialPort::Data8);
    m_port.setParity(QSerialPort::NoParity);
    m_port.setStopBits(QSerialPort::OneStop);
    m_port.setFlowControl(QSerialPort::NoFlowControl);

    const bool ok = m_port.open(QIODevice::ReadWrite);
    if (!ok) {
        emit transportError(m_port.errorString());
    }
    emit openChanged(ok);
    return ok;
}

void SerialTransport::close()
{
    if (m_port.isOpen()) {
        m_port.close();
    }
    emit openChanged(false);
}

bool SerialTransport::isOpen() const
{
    return m_port.isOpen();
}

qint64 SerialTransport::writeBytes(const QByteArray &bytes)
{
    return m_port.write(bytes);
}

QString SerialTransport::displayName() const
{
    return QStringLiteral("%1 @ %2").arg(m_portName).arg(m_baudRate);
}

} // namespace qrsq::qt
