#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>

namespace qrsq::qt {

class AbstractTransport : public QObject {
    Q_OBJECT

public:
    explicit AbstractTransport(QObject *parent = nullptr) : QObject(parent) {}
    ~AbstractTransport() override = default;

    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool isOpen() const = 0;
    virtual qint64 writeBytes(const QByteArray &bytes) = 0;
    virtual QString displayName() const = 0;

signals:
    void bytesReceived(const QByteArray &bytes);
    void openChanged(bool open);
    void transportError(const QString &message);
};

} // namespace qrsq::qt
