#pragma once

#include <QMainWindow>

QT_BEGIN_NAMESPACE
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;
QT_END_NAMESPACE

namespace qrsq::qt {
class MockTransport;
class ReliableSerialController;
class SerialTransport;
}

class MainWindow final : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    void buildUi();
    void applyTheme();
    void refreshPorts();
    void useMockTransport();
    void connectSerial();
    void disconnectTransport();
    void enqueueOne();
    void enqueueBurst();
    QByteArray currentPayload() const;
    int rowForCommand(quint32 id) const;
    void setCommandStatus(quint32 id, const QString &status, int attempt = -1);
    void appendLog(const QString &message);

    qrsq::qt::ReliableSerialController *m_controller = nullptr;
    qrsq::qt::SerialTransport *m_serialTransport = nullptr;
    qrsq::qt::MockTransport *m_mockTransport = nullptr;

    QComboBox *m_portCombo = nullptr;
    QComboBox *m_baudCombo = nullptr;
    QSpinBox *m_timeoutSpin = nullptr;
    QSpinBox *m_retrySpin = nullptr;
    QSpinBox *m_ackDelaySpin = nullptr;
    QSpinBox *m_dropEverySpin = nullptr;
    QLineEdit *m_payloadEdit = nullptr;
    QCheckBox *m_hexCheck = nullptr;
    QPushButton *m_mockButton = nullptr;
    QPushButton *m_serialButton = nullptr;
    QPushButton *m_disconnectButton = nullptr;
    QLabel *m_transportLabel = nullptr;
    QLabel *m_depthLabel = nullptr;
    QLabel *m_sentLabel = nullptr;
    QLabel *m_ackedLabel = nullptr;
    QLabel *m_failedLabel = nullptr;
    QTableWidget *m_table = nullptr;
    QPlainTextEdit *m_log = nullptr;

    int m_sentCount = 0;
    int m_ackedCount = 0;
    int m_failedCount = 0;
};
