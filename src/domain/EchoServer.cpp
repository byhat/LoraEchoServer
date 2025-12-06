#include "EchoServer.hpp"
#include "src/LoRaWorker.hpp"
#include <QCoreApplication>
#include <QSerialPortInfo>
#include <QDebug>
#include <QTimer>
#include <QRegularExpression>
#include <QString>
#include <iostream>

EchoServer::EchoServer(const Config &config, QObject *parent)
    : QObject(parent), m_config(config)
{
    m_worker = new LoRaWorker(this);
    m_retryTimer = new QTimer(this);
    m_retryTimer->setInterval(1000);

    connect(m_worker, &LoRaWorker::portOpened, this, &EchoServer::onPortOpened);
    connect(m_worker, &LoRaWorker::packetReceived, this, &EchoServer::onPacketReceived);
    connect(m_worker, &LoRaWorker::packetSent, this, &EchoServer::onPacketSent);
    connect(m_worker, &LoRaWorker::errorOccurred, this, &EchoServer::onErrorOccurred);
    connect(m_retryTimer, &QTimer::timeout, this, &EchoServer::tryConnect);
}

EchoServer::~EchoServer()
{
    stop();
}

bool EchoServer::start()
{
    tryConnect();
    return true;
}

void EchoServer::stop()
{
    m_retryTimer->stop();
    if (m_worker) {
        m_worker->closePort();
    }
    m_connected = false;
}

void EchoServer::tryConnect()
{
    if (m_connected) return;

    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    std::optional<QString> targetPort;

    if (m_config.mode == Mode::ByPortName) {
        for (const auto &portInfo : ports) {
            if (portInfo.portName() == m_config.portName ||
                portInfo.systemLocation() == m_config.portName) {
                targetPort = portInfo.portName();
                break;
            }
        }
    } else if (m_config.mode == Mode::ByVidPid) {
        for (const auto &portInfo : ports) {
            if (portInfo.vendorIdentifier() == m_config.vid &&
                portInfo.productIdentifier() == m_config.pid) {
                targetPort = portInfo.portName();
                break;
            }
        }
    }

    if (targetPort.has_value()) {
        qDebug() << "Attempting to open port:" << targetPort.value();
        m_worker->openPort(targetPort.value(), 9600);
    } else {
        if (m_config.mode == Mode::ByPortName) {
            std::cerr << "Port not found: " << qPrintable(m_config.portName) << ". Retrying...\n";
        } else {
            std::cerr << "Device not found (VID:0x"
                      << QString::number(m_config.vid, 16).toStdString()
                      << ", PID:0x"
                      << QString::number(m_config.pid, 16).toStdString()
                      << "). Retrying...\n";
        }
    }
}

void EchoServer::onPortOpened(bool ok, const QString &error)
{
    if (ok) {
        std::cout << "✅ LoRa port opened successfully.\n";
        m_connected = true;
        m_retryTimer->stop();
    } else {
        std::cerr << "❌ Failed to open port: " << qPrintable(error) << "\n";
        if (!m_retryTimer->isActive())
            m_retryTimer->start();
    }
}

void EchoServer::onPacketReceived(const QByteArray &data)
{
    QString hexStr = data.toHex(':').toUpper();
    QString asciiStr;
    for (char c : data) {
        if (c >= 32 && c <= 126) asciiStr += c;
        else asciiStr += '.';
    }

    std::cout << "📥 RX [" << data.size() << "B]: " << qPrintable(hexStr)
              << " | \"" << qPrintable(asciiStr) << "\"\n";

    m_worker->sendPacket(data);
}

void EchoServer::onPacketSent(bool success)
{
    if (!success) {
        std::cerr << "⚠️  Echo send failed.\n";
    }
}

void EchoServer::onErrorOccurred(const QString &msg)
{
    std::cerr << "❗ LoRa error: " << qPrintable(msg) << "\n";
    m_connected = false;
    if (!m_retryTimer->isActive())
        m_retryTimer->start();
}
