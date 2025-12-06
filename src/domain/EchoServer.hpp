#pragma once

#include <QObject>
#include <QTimer>
#include <QSerialPortInfo>
#include <QString>
#include <QByteArray>
#include <optional>

class LoRaWorker;

class EchoServer : public QObject
{
    Q_OBJECT

public:
    enum class Mode {
        ByPortName,
        ByVidPid
    };

    struct Config {
        Mode mode;
        QString portName;
        quint16 vid = 0;
        quint16 pid = 0;
    };

    explicit EchoServer(const Config &config, QObject *parent = nullptr);
    ~EchoServer() override;

    bool start();
    void stop();

signals:
    void finished();

private slots:
    void onPortOpened(bool ok, const QString &error);
    void onPacketReceived(const QByteArray &data);
    void onPacketSent(bool success);
    void onErrorOccurred(const QString &msg);
    void tryConnect();

private:
    Config m_config;
    LoRaWorker *m_worker = nullptr;
    QTimer *m_retryTimer = nullptr;
    bool m_connected = false;
};
