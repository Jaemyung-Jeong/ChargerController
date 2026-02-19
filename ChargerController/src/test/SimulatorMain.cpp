/**
 * @file SimulatorMain.cpp
 * @brief Simple EV Simulator for testing ChargerController
 *
 * This simulator emulates the behavior of an EV during CCS charging.
 * It can be used to test the ChargerController without actual hardware.
 *
 * Usage: EVSimulator [can_interface]
 */

#include <QCoreApplication>
#include <QTimer>
#include <QCommandLineParser>
#include <QTextStream>
#include <cstdint>
#include <cstring>

#include <sys/socket.h>
#include <sys/ioctl.h>
#include <net/if.h>
#include <linux/can.h>
#include <linux/can/raw.h>
#include <unistd.h>

// CCS CAN Message IDs (SECC -> Controller)
static const uint32_t CCS_STATUS_ID = 0x11010001;
static const uint32_t CCS_EV_STATUS_ID = 0x11010002;
static const uint32_t CCS_EV_PARAM1_ID = 0x11010003;
static const uint32_t CCS_EV_PARAM2_ID = 0x11010004;
static const uint32_t CCS_EV_PARAM3_ID = 0x11010005;

// Simulation states
enum class SimState {
    Disconnected,
    Connected,
    SLAC,
    SDP,
    SessionSetup,
    ChargeParameterDiscovery,
    CableCheck,
    PreCharge,
    Charging,
    StoppingCharge,
    SessionStop
};

class EVSimulator : public QObject {
    Q_OBJECT

public:
    EVSimulator(const QString& canInterface, QObject* parent = nullptr)
        : QObject(parent), m_interface(canInterface) {
        m_sendTimer = new QTimer(this);
        connect(m_sendTimer, &QTimer::timeout, this, &EVSimulator::onSendTimer);
    }

    bool initialize() {
        // Create socket
        m_socket = socket(PF_CAN, SOCK_RAW, CAN_RAW);
        if (m_socket < 0) {
            qCritical() << "Failed to create CAN socket";
            return false;
        }

        // Get interface index
        struct ifreq ifr;
        std::strncpy(ifr.ifr_name, m_interface.toUtf8().constData(), IFNAMSIZ - 1);
        if (ioctl(m_socket, SIOCGIFINDEX, &ifr) < 0) {
            qCritical() << "Failed to get interface index for" << m_interface;
            close(m_socket);
            return false;
        }

        // Bind socket
        struct sockaddr_can addr;
        addr.can_family = AF_CAN;
        addr.can_ifindex = ifr.ifr_ifindex;
        if (bind(m_socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
            qCritical() << "Failed to bind CAN socket";
            close(m_socket);
            return false;
        }

        qInfo() << "EV Simulator initialized on" << m_interface;
        return true;
    }

    void start() {
        m_state = SimState::Disconnected;
        m_sendTimer->start(100);  // 100ms interval
        qInfo() << "Simulation started";
    }

    void stop() {
        m_sendTimer->stop();
        if (m_socket >= 0) {
            close(m_socket);
            m_socket = -1;
        }
    }

    void connectEV() {
        qInfo() << "EV connecting...";
        m_state = SimState::Connected;
    }

    void disconnectEV() {
        qInfo() << "EV disconnecting...";
        m_state = SimState::Disconnected;
    }

    void startCharging() {
        if (m_state == SimState::Connected) {
            qInfo() << "Starting charge sequence...";
            m_state = SimState::SLAC;
        }
    }

    void stopCharging() {
        if (m_state == SimState::Charging) {
            qInfo() << "Stopping charge...";
            m_state = SimState::StoppingCharge;
        }
    }

private slots:
    void onSendTimer() {
        updateSimulation();
        sendMessages();
    }

private:
    void updateSimulation() {
        qint64 elapsed = m_stateTimer.elapsed();

        switch (m_state) {
            case SimState::Disconnected:
                break;

            case SimState::Connected:
                break;

            case SimState::SLAC:
                if (elapsed > 2000) {
                    qInfo() << "SLAC complete";
                    m_state = SimState::SDP;
                    m_stateTimer.restart();
                }
                break;

            case SimState::SDP:
                if (elapsed > 1000) {
                    qInfo() << "SDP complete";
                    m_state = SimState::SessionSetup;
                    m_stateTimer.restart();
                }
                break;

            case SimState::SessionSetup:
                if (elapsed > 500) {
                    m_state = SimState::ChargeParameterDiscovery;
                    m_stateTimer.restart();
                }
                break;

            case SimState::ChargeParameterDiscovery:
                if (elapsed > 1000) {
                    m_state = SimState::CableCheck;
                    m_stateTimer.restart();
                }
                break;

            case SimState::CableCheck:
                if (elapsed > 3000) {
                    qInfo() << "Cable check complete";
                    m_state = SimState::PreCharge;
                    m_stateTimer.restart();
                }
                break;

            case SimState::PreCharge:
                // Wait for voltage match
                if (m_presentVoltage > m_targetVoltage - 20.0f) {
                    qInfo() << "PreCharge complete, starting charge";
                    m_state = SimState::Charging;
                    m_stateTimer.restart();
                }
                break;

            case SimState::Charging:
                // Simulate SOC increase
                if (m_soc < 100.0f) {
                    m_soc += 0.01f;  // Slow SOC increase
                }
                // Auto-stop at 80%
                if (m_soc >= 80.0f) {
                    qInfo() << "Target SOC reached";
                    m_state = SimState::StoppingCharge;
                }
                break;

            case SimState::StoppingCharge:
                if (elapsed > 2000) {
                    m_state = SimState::SessionStop;
                    m_stateTimer.restart();
                }
                break;

            case SimState::SessionStop:
                if (elapsed > 3000) {
                    qInfo() << "Session complete";
                    m_state = SimState::Connected;
                }
                break;
        }
    }

    void sendMessages() {
        if (m_state == SimState::Disconnected) {
            return;
        }

        // Send status message
        sendStatusMessage();

        // Send EV status
        sendEVStatusMessage();

        // Send EV parameters
        sendEVParamMessages();
    }

    void sendStatusMessage() {
        struct can_frame frame;
        frame.can_id = CCS_STATUS_ID | CAN_EFF_FLAG;
        frame.can_dlc = 8;

        // Byte 0: Protocol (0x01 = CCS)
        frame.data[0] = 0x01;

        // Byte 1: Message ID
        frame.data[1] = static_cast<uint8_t>(getMessageId());

        // Byte 2: CP Status
        frame.data[2] = (m_state != SimState::Disconnected) ? 0x03 : 0x01;  // State C or A

        // Byte 3: PD Status
        frame.data[3] = (m_state >= SimState::Connected) ? 0x01 : 0x00;

        // Byte 4-7: Reserved
        frame.data[4] = 0x00;
        frame.data[5] = 0x00;
        frame.data[6] = 0x00;
        frame.data[7] = 0x00;

        sendFrame(frame);
    }

    void sendEVStatusMessage() {
        struct can_frame frame;
        frame.can_id = CCS_EV_STATUS_ID | CAN_EFF_FLAG;
        frame.can_dlc = 8;

        // Byte 0: EV Ready
        frame.data[0] = (m_state >= SimState::CableCheck) ? 0x01 : 0x00;

        // Byte 1: EV Error
        frame.data[1] = 0x00;

        // Byte 2: EVRESSSOC (0-100%)
        frame.data[2] = static_cast<uint8_t>(m_soc);

        // Byte 3-4: Reserved
        frame.data[3] = 0x00;
        frame.data[4] = 0x00;

        // Byte 5: Charging complete
        frame.data[5] = (m_soc >= 80.0f) ? 0x01 : 0x00;

        // Byte 6-7: Reserved
        frame.data[6] = 0x00;
        frame.data[7] = 0x00;

        sendFrame(frame);
    }

    void sendEVParamMessages() {
        // EV Param 1: Target voltage/current
        {
            struct can_frame frame;
            frame.can_id = CCS_EV_PARAM1_ID | CAN_EFF_FLAG;
            frame.can_dlc = 8;

            // Target voltage (2 bytes, 0.1V resolution)
            uint16_t targetV = static_cast<uint16_t>(m_targetVoltage * 10);
            frame.data[0] = (targetV >> 8) & 0xFF;
            frame.data[1] = targetV & 0xFF;

            // Target current (2 bytes, 0.1A resolution)
            uint16_t targetI = static_cast<uint16_t>(m_targetCurrent * 10);
            frame.data[2] = (targetI >> 8) & 0xFF;
            frame.data[3] = targetI & 0xFF;

            // Reserved
            frame.data[4] = 0x00;
            frame.data[5] = 0x00;
            frame.data[6] = 0x00;
            frame.data[7] = 0x00;

            sendFrame(frame);
        }

        // EV Param 2: Max voltage/current
        {
            struct can_frame frame;
            frame.can_id = CCS_EV_PARAM2_ID | CAN_EFF_FLAG;
            frame.can_dlc = 8;

            // Max voltage (2 bytes, 0.1V resolution)
            uint16_t maxV = static_cast<uint16_t>(m_maxVoltage * 10);
            frame.data[0] = (maxV >> 8) & 0xFF;
            frame.data[1] = maxV & 0xFF;

            // Max current (2 bytes, 0.1A resolution)
            uint16_t maxI = static_cast<uint16_t>(m_maxCurrent * 10);
            frame.data[2] = (maxI >> 8) & 0xFF;
            frame.data[3] = maxI & 0xFF;

            // Max power (2 bytes, 0.1kW resolution)
            uint16_t maxP = static_cast<uint16_t>(m_maxPower * 10);
            frame.data[4] = (maxP >> 8) & 0xFF;
            frame.data[5] = maxP & 0xFF;

            frame.data[6] = 0x00;
            frame.data[7] = 0x00;

            sendFrame(frame);
        }
    }

    uint8_t getMessageId() {
        switch (m_state) {
            case SimState::Disconnected: return 0x00;
            case SimState::Connected: return 0x01;
            case SimState::SLAC: return 0x02;
            case SimState::SDP: return 0x03;
            case SimState::SessionSetup: return 0x04;
            case SimState::ChargeParameterDiscovery: return 0x05;
            case SimState::CableCheck: return 0x06;
            case SimState::PreCharge: return 0x08;
            case SimState::Charging: return 0x09;
            case SimState::StoppingCharge: return 0x0A;
            case SimState::SessionStop: return 0x0C;
            default: return 0x00;
        }
    }

    void sendFrame(const struct can_frame& frame) {
        if (m_socket >= 0) {
            write(m_socket, &frame, sizeof(frame));
        }
    }

    QString m_interface;
    int m_socket = -1;
    QTimer* m_sendTimer;
    QElapsedTimer m_stateTimer;

    SimState m_state = SimState::Disconnected;

    // EV Parameters
    float m_targetVoltage = 400.0f;
    float m_targetCurrent = 200.0f;
    float m_maxVoltage = 500.0f;
    float m_maxCurrent = 250.0f;
    float m_maxPower = 100.0f;
    float m_soc = 20.0f;
    float m_presentVoltage = 0.0f;
};

#include "SimulatorMain.moc"

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    app.setApplicationName("EVSimulator");
    app.setApplicationVersion("1.0.0");

    QCommandLineParser parser;
    parser.setApplicationDescription("EV Simulator for ChargerController testing");
    parser.addHelpOption();
    parser.addVersionOption();

    parser.addPositionalArgument("interface", "CAN interface (default: vcan0)", "[interface]");

    parser.process(app);

    QString canInterface = "vcan0";
    QStringList args = parser.positionalArguments();
    if (!args.isEmpty()) {
        canInterface = args.first();
    }

    EVSimulator simulator(canInterface);

    if (!simulator.initialize()) {
        return 1;
    }

    simulator.start();

    // Auto-connect and start charging after 2 seconds
    QTimer::singleShot(2000, [&simulator]() {
        simulator.connectEV();
    });

    QTimer::singleShot(4000, [&simulator]() {
        simulator.startCharging();
    });

    QTextStream out(stdout);
    out << "EV Simulator running on " << canInterface << "\n";
    out << "Press Ctrl+C to stop.\n";
    out.flush();

    return app.exec();
}
