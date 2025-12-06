#include <QCoreApplication>
#include <QCommandLineParser>
#include <QSerialPortInfo>
#include <iostream>
#include <cstdlib>
#include <csignal>
#include <qregularexpression.h>
#include "domain/EchoServer.hpp"

static EchoServer *g_server = nullptr;

extern "C" void handleInterrupt(int sig)
{
    const char msg1[] = "\n\033[33m Received signal ";
    const char msg2[] = ". Shutting down...\033[0m\n";
    write(STDOUT_FILENO, msg1, sizeof(msg1) - 1);
    if (sig == SIGINT)  write(STDOUT_FILENO, "SIGINT", 6);
    else if (sig == SIGTERM) write(STDOUT_FILENO, "SIGTERM", 7);
    else { char buf[8]; int n = snprintf(buf, sizeof(buf), "%d", sig); write(STDOUT_FILENO, buf, n); }
    write(STDOUT_FILENO, msg2, sizeof(msg2) - 1);

    if (g_server) {
        g_server->stop();
    }
    QCoreApplication::quit();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("LoRaEchoServer");
    app.setApplicationVersion("1.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("LoRa Echo Server — receives packets and echoes them back");
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption portOpt(
        {"p", "port"},
        "Serial port name (e.g. /dev/ttyUSB0, COM3)",
        "port"
        );
    QCommandLineOption vidpidOpt(
        {"v", "vidpid"},
        "USB VID:PID in hex (e.g. 1A86:7523)",
        "vid:pid"
        );

    parser.addOption(portOpt);
    parser.addOption(vidpidOpt);
    parser.process(app);

    EchoServer::Config cfg;

    if (parser.isSet(portOpt) && parser.isSet(vidpidOpt)) {
        std::cerr << "Error: --port and --vidpid are mutually exclusive.\n";
        return 1;
    }

    if (parser.isSet(portOpt)) {
        cfg.mode = EchoServer::Mode::ByPortName;
        cfg.portName = parser.value(portOpt);
        std::cout << "Using explicit port: " << qPrintable(cfg.portName) << "\n";

    } else if (parser.isSet(vidpidOpt)) {
        cfg.mode = EchoServer::Mode::ByVidPid;
        QString vidpid = parser.value(vidpidOpt);
        QRegularExpression re(R"(^([0-9a-fA-F]{1,4}):([0-9a-fA-F]{1,4})$)");
        QRegularExpressionMatch match = re.match(vidpid);
        if (!match.hasMatch()) {
            std::cerr << "❌ Invalid VID:PID format. Use 'VID:PID' in hex (e.g. 1A86:7523)\n";
            return 1;
        }
        bool ok1, ok2;
        cfg.vid = match.captured(1).toUShort(&ok1, 16);
        cfg.pid = match.captured(2).toUShort(&ok2, 16);
        if (!ok1 || !ok2) {
            std::cerr << "Failed to parse VID or PID as hex.\n";
            return 1;
        }
        std::cout << "Using VID:PID = 0x"
                  << QString::number(cfg.vid, 16).rightJustified(4, '0').toUpper().toStdString() << ":0x"
                  << QString::number(cfg.pid, 16).rightJustified(4, '0').toUpper().toStdString() << "\n";

    } else {
#if defined(Q_OS_WIN)
        bool com3Exists = false;
        for (const auto &info : QSerialPortInfo::availablePorts()) {
            if (info.portName().compare("COM3", Qt::CaseInsensitive) == 0) {
                com3Exists = true;
                break;
            }
        }
        if (com3Exists) {
            cfg.mode = EchoServer::Mode::ByPortName;
            cfg.portName = "COM3";
            std::cout << "No port/VID:PID specified. Using default: COM3 (Windows)\n";
        } else {
            cfg.mode = EchoServer::Mode::ByVidPid;
            cfg.vid = 0x1A86;
            cfg.pid = 0x7523;
            std::cout << "No port/VID:PID specified. COM3 not found → using default VID:PID 1A86:7523 (CH340)\n";
        }
#else
        cfg.mode = EchoServer::Mode::ByVidPid;
        cfg.vid = 0x1A86;
        cfg.pid = 0x7523;
        std::cout << "No port/VID:PID specified. Using default VID:PID 1A86:7523 (CH340, Linux)\n";
#endif
    }

    EchoServer server(cfg);
    g_server = &server;

    std::signal(SIGINT,  handleInterrupt);
    std::signal(SIGTERM, handleInterrupt);

    std::cout << "Starting LoRa Echo Server...\n";
    server.start();

    int result = app.exec();
    g_server = nullptr;
    return result;
}
