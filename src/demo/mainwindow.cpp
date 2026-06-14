#include "demo/mainwindow.h"

#include "qt/mocktransport.h"
#include "qt/reliableserialcontroller.h"
#include "qt/serialtransport.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDateTime>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_controller(new qrsq::qt::ReliableSerialController(this))
    , m_serialTransport(new qrsq::qt::SerialTransport(this))
    , m_mockTransport(new qrsq::qt::MockTransport(this))
{
    setWindowTitle(QStringLiteral("Qt Reliable Serial Queue"));
    resize(1420, 880);
    setMinimumSize(1120, 720);

    buildUi();
    applyTheme();
    refreshPorts();

    connect(m_mockButton, &QPushButton::clicked, this, &MainWindow::useMockTransport);
    connect(m_serialButton, &QPushButton::clicked, this, &MainWindow::connectSerial);
    connect(m_disconnectButton, &QPushButton::clicked, this, &MainWindow::disconnectTransport);

    connect(m_controller, &qrsq::qt::ReliableSerialController::commandQueued,
            this, [this](const quint32 id, const QByteArray &payload) {
                const int row = m_table->rowCount();
                m_table->insertRow(row);
                m_table->setItem(row, 0, new QTableWidgetItem(QString::number(id)));
                m_table->setItem(row, 1, new QTableWidgetItem(QString::fromLatin1(payload.toHex(' '))));
                m_table->setItem(row, 2, new QTableWidgetItem(QStringLiteral("0")));
                m_table->setItem(row, 3, new QTableWidgetItem(QStringLiteral("Queued")));
            });
    connect(m_controller, &qrsq::qt::ReliableSerialController::commandSent,
            this, [this](const quint32 id, const int attempt, const QByteArray &) {
                ++m_sentCount;
                m_sentLabel->setText(QString::number(m_sentCount));
                setCommandStatus(id, attempt > 1 ? QStringLiteral("Retrying") : QStringLiteral("Waiting ACK"), attempt);
            });
    connect(m_controller, &qrsq::qt::ReliableSerialController::commandAcknowledged,
            this, [this](const quint32 id, const int attempt) {
                ++m_ackedCount;
                m_ackedLabel->setText(QString::number(m_ackedCount));
                setCommandStatus(id, QStringLiteral("Acknowledged"), attempt);
            });
    connect(m_controller, &qrsq::qt::ReliableSerialController::commandFailed,
            this, [this](const quint32 id, const int attempts, const QString &) {
                ++m_failedCount;
                m_failedLabel->setText(QString::number(m_failedCount));
                setCommandStatus(id, QStringLiteral("Failed"), attempts);
            });
    connect(m_controller, &qrsq::qt::ReliableSerialController::queueDepthChanged,
            this, [this](const int depth) { m_depthLabel->setText(QString::number(depth)); });
    connect(m_controller, &qrsq::qt::ReliableSerialController::logMessage,
            this, &MainWindow::appendLog);

    useMockTransport();
}

void MainWindow::buildUi()
{
    auto *central = new QWidget(this);
    auto *root = new QVBoxLayout(central);
    root->setContentsMargins(16, 14, 16, 16);
    root->setSpacing(12);

    auto *topBar = new QHBoxLayout();
    m_mockButton = new QPushButton(QStringLiteral("▶ Start Mock Device"));
    m_serialButton = new QPushButton(QStringLiteral("Connect Serial"));
    m_disconnectButton = new QPushButton(QStringLiteral("Disconnect"));
    auto *refreshButton = new QPushButton(QStringLiteral("Refresh Ports"));
    m_transportLabel = new QLabel(QStringLiteral("Transport: disconnected"));
    m_transportLabel->setObjectName(QStringLiteral("transportLabel"));
    topBar->addWidget(m_mockButton);
    topBar->addWidget(m_serialButton);
    topBar->addWidget(m_disconnectButton);
    topBar->addWidget(refreshButton);
    topBar->addStretch();
    topBar->addWidget(m_transportLabel);
    connect(refreshButton, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    root->addLayout(topBar);

    auto *splitter = new QSplitter(Qt::Horizontal);

    auto *left = new QWidget();
    auto *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(12);

    auto *serialBox = new QGroupBox(QStringLiteral("SERIAL CONNECTION"));
    auto *serialForm = new QFormLayout(serialBox);
    m_portCombo = new QComboBox();
    m_baudCombo = new QComboBox();
    m_baudCombo->addItems({QStringLiteral("9600"), QStringLiteral("19200"), QStringLiteral("38400"),
                            QStringLiteral("57600"), QStringLiteral("115200"), QStringLiteral("230400")});
    m_baudCombo->setCurrentText(QStringLiteral("115200"));
    serialForm->addRow(QStringLiteral("Port"), m_portCombo);
    serialForm->addRow(QStringLiteral("Baud rate"), m_baudCombo);

    auto *reliabilityBox = new QGroupBox(QStringLiteral("RELIABILITY"));
    auto *reliabilityForm = new QFormLayout(reliabilityBox);
    m_timeoutSpin = new QSpinBox();
    m_timeoutSpin->setRange(50, 10000);
    m_timeoutSpin->setValue(800);
    m_timeoutSpin->setSuffix(QStringLiteral(" ms"));
    m_retrySpin = new QSpinBox();
    m_retrySpin->setRange(0, 20);
    m_retrySpin->setValue(3);
    reliabilityForm->addRow(QStringLiteral("ACK timeout"), m_timeoutSpin);
    reliabilityForm->addRow(QStringLiteral("Max retries"), m_retrySpin);

    auto *mockBox = new QGroupBox(QStringLiteral("MOCK DEVICE"));
    auto *mockForm = new QFormLayout(mockBox);
    m_ackDelaySpin = new QSpinBox();
    m_ackDelaySpin->setRange(0, 5000);
    m_ackDelaySpin->setValue(180);
    m_ackDelaySpin->setSuffix(QStringLiteral(" ms"));
    m_dropEverySpin = new QSpinBox();
    m_dropEverySpin->setRange(0, 100);
    m_dropEverySpin->setValue(3);
    m_dropEverySpin->setSpecialValueText(QStringLiteral("Never"));
    mockForm->addRow(QStringLiteral("ACK delay"), m_ackDelaySpin);
    mockForm->addRow(QStringLiteral("Drop every Nth TX"), m_dropEverySpin);

    auto *payloadBox = new QGroupBox(QStringLiteral("COMMAND PAYLOAD"));
    auto *payloadLayout = new QVBoxLayout(payloadBox);
    m_payloadEdit = new QLineEdit(QStringLiteral("SET FREQ 125000000"));
    m_hexCheck = new QCheckBox(QStringLiteral("Interpret input as hexadecimal bytes"));
    auto *payloadButtons = new QHBoxLayout();
    auto *enqueueButton = new QPushButton(QStringLiteral("Enqueue Command"));
    auto *burstButton = new QPushButton(QStringLiteral("Enqueue 10 Commands"));
    auto *clearButton = new QPushButton(QStringLiteral("Clear Queue"));
    payloadButtons->addWidget(enqueueButton);
    payloadButtons->addWidget(burstButton);
    payloadLayout->addWidget(m_payloadEdit);
    payloadLayout->addWidget(m_hexCheck);
    payloadLayout->addLayout(payloadButtons);
    payloadLayout->addWidget(clearButton);
    connect(enqueueButton, &QPushButton::clicked, this, &MainWindow::enqueueOne);
    connect(burstButton, &QPushButton::clicked, this, &MainWindow::enqueueBurst);
    connect(clearButton, &QPushButton::clicked, m_controller,
            &qrsq::qt::ReliableSerialController::clearQueue);

    auto *statsBox = new QGroupBox(QStringLiteral("STATISTICS"));
    auto *statsForm = new QFormLayout(statsBox);
    m_depthLabel = new QLabel(QStringLiteral("0"));
    m_sentLabel = new QLabel(QStringLiteral("0"));
    m_ackedLabel = new QLabel(QStringLiteral("0"));
    m_failedLabel = new QLabel(QStringLiteral("0"));
    for (QLabel *label : {m_depthLabel, m_sentLabel, m_ackedLabel, m_failedLabel}) {
        label->setObjectName(QStringLiteral("valueLabel"));
    }
    statsForm->addRow(QStringLiteral("Queue depth"), m_depthLabel);
    statsForm->addRow(QStringLiteral("Frames sent"), m_sentLabel);
    statsForm->addRow(QStringLiteral("ACKed"), m_ackedLabel);
    statsForm->addRow(QStringLiteral("Failed"), m_failedLabel);

    leftLayout->addWidget(serialBox);
    leftLayout->addWidget(reliabilityBox);
    leftLayout->addWidget(mockBox);
    leftLayout->addWidget(payloadBox);
    leftLayout->addWidget(statsBox);
    leftLayout->addStretch();

    auto *right = new QWidget();
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(12);

    auto *queueBox = new QGroupBox(QStringLiteral("COMMAND QUEUE"));
    auto *queueLayout = new QVBoxLayout(queueBox);
    m_table = new QTableWidget(0, 4);
    m_table->setHorizontalHeaderLabels({QStringLiteral("ID"), QStringLiteral("Payload (hex)"),
                                        QStringLiteral("Attempts"), QStringLiteral("Status")});
    m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    m_table->setAlternatingRowColors(true);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    queueLayout->addWidget(m_table);

    auto *logBox = new QGroupBox(QStringLiteral("LIVE PROTOCOL LOG"));
    auto *logLayout = new QVBoxLayout(logBox);
    m_log = new QPlainTextEdit();
    m_log->setReadOnly(true);
    m_log->setMaximumBlockCount(1000);
    logLayout->addWidget(m_log);

    rightLayout->addWidget(queueBox, 3);
    rightLayout->addWidget(logBox, 2);

    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({340, 1000});
    root->addWidget(splitter, 1);

    setCentralWidget(central);
    statusBar()->showMessage(QStringLiteral("Ready"));
}

void MainWindow::applyTheme()
{
    setStyleSheet(QStringLiteral(R"(
QMainWindow, QWidget { background:#081523; color:#dbe7ff; font-size:13px; }
QPushButton, QComboBox, QSpinBox, QLineEdit {
    background:#10233b; border:1px solid #2b496b; border-radius:6px;
    color:#edf5ff; min-height:29px; padding:4px 9px;
}
QPushButton:hover, QComboBox:hover, QSpinBox:hover, QLineEdit:hover { border-color:#3f9cff; }
QGroupBox {
    background:#0b1829; border:1px solid #203a58; border-radius:10px;
    margin-top:14px; padding-top:10px; color:#4ea1ff; font-weight:700;
}
QGroupBox::title { subcontrol-origin:margin; left:12px; padding:0 4px; }
QTableWidget, QPlainTextEdit {
    background:#07111e; alternate-background-color:#0b1a2c; border:1px solid #203a58;
    gridline-color:#203a58; color:#dbe7ff;
}
QHeaderView::section { background:#10233b; color:#8fc8ff; border:1px solid #203a58; padding:7px; }
QLabel#valueLabel { color:#7ef36a; font-size:16px; font-weight:700; }
QLabel#transportLabel { color:#7ef36a; font-weight:700; }
QStatusBar { background:#0b1728; color:#a9c4e8; border-top:1px solid #203a58; }
)"));
}

void MainWindow::refreshPorts()
{
    m_portCombo->clear();
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        m_portCombo->addItem(QStringLiteral("%1 — %2").arg(info.portName(), info.description()), info.portName());
    }
}

void MainWindow::useMockTransport()
{
    disconnectTransport();
    m_mockTransport->setAckDelayMs(m_ackDelaySpin->value());
    m_mockTransport->setDropEvery(m_dropEverySpin->value());
    m_controller->setTransport(m_mockTransport);
    m_mockTransport->open();
    m_transportLabel->setText(QStringLiteral("Transport: Mock device"));
    appendLog(QStringLiteral("Mock device opened; every %1th write will drop its ACK")
                  .arg(m_dropEverySpin->value() == 0 ? QStringLiteral("no")
                                                    : QString::number(m_dropEverySpin->value())));
}

void MainWindow::connectSerial()
{
    if (m_portCombo->currentIndex() < 0) {
        QMessageBox::warning(this, QStringLiteral("Serial Port"), QStringLiteral("No serial port is available."));
        return;
    }
    disconnectTransport();
    m_serialTransport->configure(m_portCombo->currentData().toString(), m_baudCombo->currentText().toInt());
    m_controller->setTransport(m_serialTransport);
    if (m_serialTransport->open()) {
        m_transportLabel->setText(QStringLiteral("Transport: %1").arg(m_serialTransport->displayName()));
        appendLog(QStringLiteral("Serial port opened: %1").arg(m_serialTransport->displayName()));
    }
}

void MainWindow::disconnectTransport()
{
    if (m_serialTransport->isOpen()) {
        m_serialTransport->close();
    }
    if (m_mockTransport->isOpen()) {
        m_mockTransport->close();
    }
    m_transportLabel->setText(QStringLiteral("Transport: disconnected"));
}

void MainWindow::enqueueOne()
{
    const QByteArray payload = currentPayload();
    if (payload.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("Payload"), QStringLiteral("The command payload is empty or invalid."));
        return;
    }
    m_mockTransport->setAckDelayMs(m_ackDelaySpin->value());
    m_mockTransport->setDropEvery(m_dropEverySpin->value());
    m_controller->enqueuePayload(payload, m_timeoutSpin->value(), m_retrySpin->value());
}

void MainWindow::enqueueBurst()
{
    for (int index = 0; index < 10; ++index) {
        const QByteArray payload = QStringLiteral("COMMAND_%1 VALUE=%2")
            .arg(index + 1, 2, 10, QLatin1Char('0'))
            .arg(100 + index * 25)
            .toUtf8();
        m_controller->enqueuePayload(payload, m_timeoutSpin->value(), m_retrySpin->value());
    }
}

QByteArray MainWindow::currentPayload() const
{
    if (!m_hexCheck->isChecked()) {
        return m_payloadEdit->text().toUtf8();
    }
    QString clean = m_payloadEdit->text();
    clean.remove(' ');
    clean.remove(':');
    if (clean.size() % 2 != 0) {
        return {};
    }
    return QByteArray::fromHex(clean.toLatin1());
}

int MainWindow::rowForCommand(const quint32 id) const
{
    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (m_table->item(row, 0)->text().toUInt() == id) {
            return row;
        }
    }
    return -1;
}

void MainWindow::setCommandStatus(const quint32 id, const QString &status, const int attempt)
{
    const int row = rowForCommand(id);
    if (row < 0) {
        return;
    }
    if (attempt >= 0) {
        m_table->item(row, 2)->setText(QString::number(attempt));
    }
    m_table->item(row, 3)->setText(status);
    if (status == QStringLiteral("Acknowledged")) {
        m_table->item(row, 3)->setForeground(QColor(QStringLiteral("#7ef36a")));
    } else if (status == QStringLiteral("Failed")) {
        m_table->item(row, 3)->setForeground(QColor(QStringLiteral("#ff6b6b")));
    } else if (status == QStringLiteral("Retrying")) {
        m_table->item(row, 3)->setForeground(QColor(QStringLiteral("#f4c430")));
    }
}

void MainWindow::appendLog(const QString &message)
{
    m_log->appendPlainText(QStringLiteral("[%1] %2")
                               .arg(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss.zzz")), message));
}
