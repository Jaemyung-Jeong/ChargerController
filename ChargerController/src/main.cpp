#include <QApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QMessageBox>
#include <QMetaType>
#include <csignal>

#include "ui/MainWindow.h"
#include "charger/ChargerStateMachine.h"
#include "can/CanManager.h"
#include "can/CanFrame.h"
#include "common/Logger.h"

using namespace Charger;

static const QString APP_NAME = "ChargerController";
static const QString APP_VERSION = "1.0.0";

// Global pointer for signal handler
static ChargerStateMachine* g_stateMachine = nullptr;
static MainWindow* g_mainWindow = nullptr;

void signalHandler(int signal) {
    Q_UNUSED(signal);
    if (g_stateMachine) {
        g_stateMachine->stop();
    }
    QApplication::quit();
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(APP_NAME);
    QApplication::setApplicationVersion(APP_VERSION);

    // Register custom types for signal/slot
    qRegisterMetaType<CanFrame>("CanFrame");

    // Command line parser
    QCommandLineParser parser;
    parser.setApplicationDescription("EV Charger Controller for Raspberry Pi");
    parser.addHelpOption();
    parser.addVersionOption();

    // CAN interface options
    QCommandLineOption can0Option(
        QStringList() << "c" << "can0",
        "CAN0 interface name for power modules (default: can0)",
        "interface", "can0");
    parser.addOption(can0Option);

    QCommandLineOption can1Option(
        QStringList() << "s" << "can1",
        "CAN1 interface name for SECC (default: can1)",
        "interface", "can1");
    parser.addOption(can1Option);

    // Power configuration options
    QCommandLineOption maxVoltageOption(
        QStringList() << "V" << "max-voltage",
        "Maximum output voltage in V (default: 1000)",
        "voltage", "1000");
    parser.addOption(maxVoltageOption);

    QCommandLineOption maxCurrentOption(
        QStringList() << "I" << "max-current",
        "Maximum output current in A (default: 500)",
        "current", "500");
    parser.addOption(maxCurrentOption);

    QCommandLineOption maxPowerOption(
        QStringList() << "P" << "max-power",
        "Maximum output power in kW (default: 360)",
        "power", "360");
    parser.addOption(maxPowerOption);

    // Debug option
    QCommandLineOption debugOption(
        QStringList() << "d" << "debug",
        "Enable debug logging");
    parser.addOption(debugOption);

    // Power meter options
    QCommandLineOption meterPortOption(
        QStringList() << "m" << "meter-port",
        "Serial port for power meter (default: /dev/ttyS0)",
        "port", "/dev/ttyS0");
    parser.addOption(meterPortOption);

    QCommandLineOption meterBaudOption(
        QStringList() << "b" << "meter-baud",
        "Baud rate for power meter (default: 9600)",
        "baud", "9600");
    parser.addOption(meterBaudOption);

    QCommandLineOption meterAddrOption(
        QStringList() << "a" << "meter-addr",
        "Modbus address for power meter (default: 1)",
        "address", "1");
    parser.addOption(meterAddrOption);

    parser.process(app);

    // Get options
    QString can0Interface = parser.value(can0Option);
    QString can1Interface = parser.value(can1Option);
    float maxVoltage = parser.value(maxVoltageOption).toFloat();
    float maxCurrent = parser.value(maxCurrentOption).toFloat();
    float maxPower = parser.value(maxPowerOption).toFloat();
    bool debug = parser.isSet(debugOption);

    // Power meter options
    QString meterPort = parser.value(meterPortOption);
    int meterBaud = parser.value(meterBaudOption).toInt();
    uint8_t meterAddr = static_cast<uint8_t>(parser.value(meterAddrOption).toInt());

    // Initialize logging
    if (debug) {
        Logger::instance().setLogLevel(LogLevel::Debug);
    } else {
        Logger::instance().setLogLevel(LogLevel::Info);
    }

    LOG_INFO(APP_NAME, QString("Starting %1 v%2").arg(APP_NAME, APP_VERSION));
    LOG_INFO(APP_NAME, QString("CAN0 (Power): %1").arg(can0Interface));
    LOG_INFO(APP_NAME, QString("CAN1 (SECC): %1").arg(can1Interface));
    LOG_INFO(APP_NAME, QString("Max Voltage: %1 V").arg(maxVoltage));
    LOG_INFO(APP_NAME, QString("Max Current: %1 A").arg(maxCurrent));
    LOG_INFO(APP_NAME, QString("Max Power: %1 kW").arg(maxPower));
    LOG_INFO(APP_NAME, QString("Power Meter: %1 @ %2 baud, addr=%3").arg(meterPort).arg(meterBaud).arg(meterAddr));

    // Create main window
    MainWindow mainWindow;
    g_mainWindow = &mainWindow;

    // Create state machine
    ChargerStateMachine stateMachine;
    g_stateMachine = &stateMachine;

    // Configure
    stateMachine.setMaxVoltage(maxVoltage);
    stateMachine.setMaxCurrent(maxCurrent);
    stateMachine.setMaxPower(maxPower);

    // Initialize
    if (!stateMachine.initialize(can0Interface, can1Interface, meterPort, meterBaud, meterAddr)) {
        QMessageBox::critical(&mainWindow, "Initialization Error",
            "Failed to initialize charger.\n\n"
            "Please check CAN interfaces and try again.\n"
            "You may need to run with sudo for virtual CAN.");
        LOG_ERROR(APP_NAME, "Failed to initialize charger");
        return 1;
    }

    // Get CAN manager to check virtual status
    // Note: We need to expose this from ChargerStateMachine
    // For now, we'll set it based on interface names
    bool can0Virtual = stateMachine.getCanManager()->isCan0Virtual();
    bool can1Virtual = stateMachine.getCanManager()->isCan1Virtual();
    QString can0Name = stateMachine.getCanManager()->getCan0Interface();
    QString can1Name = stateMachine.getCanManager()->getCan1Interface();

    mainWindow.setVirtualCanStatus(can0Virtual, can1Virtual, can0Name, can1Name);
    mainWindow.setStateMachine(&stateMachine);

    // Setup signal handlers
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // Start the state machine
    stateMachine.start();

    // Show main window in fullscreen
    mainWindow.showFullScreen();

    LOG_INFO(APP_NAME, "Charger controller GUI started");

    return app.exec();
}
