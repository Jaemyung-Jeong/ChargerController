#include "CanManager.h"
#include "common/Logger.h"
#include <QProcess>

#ifdef __linux__
#include <fcntl.h>
#include <poll.h>
#include <errno.h>
#include <cstring>
#endif

namespace Charger {

static const QString MODULE_NAME = "CanManager";

// ============================================================================
// CanManager Implementation
// ============================================================================

CanManager::CanManager(QObject* parent) : QObject(parent) {
}

CanManager::~CanManager() {
    close();
}

bool CanManager::initialize(const QString& can0Interface, const QString& can1Interface) {
    LOG_INFO(MODULE_NAME, "Initializing CAN interfaces");

    bool can0Ok = initializeCan0(can0Interface, PowerModule::CAN_BAUDRATE);
    bool can1Ok = initializeCan1(can1Interface, SECC::CAN_BAUDRATE);

    // Log virtual CAN status
    if (m_can0Virtual || m_can1Virtual) {
        LOG_WARNING(MODULE_NAME, "========================================");
        LOG_WARNING(MODULE_NAME, "  RUNNING IN VIRTUAL CAN MODE");
        if (m_can0Virtual) {
            LOG_WARNING(MODULE_NAME, QString("  CAN0: %1 (VIRTUAL)").arg(m_can0InterfaceName));
        }
        if (m_can1Virtual) {
            LOG_WARNING(MODULE_NAME, QString("  CAN1: %1 (VIRTUAL)").arg(m_can1InterfaceName));
        }
        LOG_WARNING(MODULE_NAME, "  Hardware CAN not detected!");
        LOG_WARNING(MODULE_NAME, "========================================");
    }

    return can0Ok && can1Ok;
}

void CanManager::start() {
    LOG_INFO(MODULE_NAME, "Starting CAN communication");
    // Threads are already started in initializeSocket
}

void CanManager::stop() {
    LOG_INFO(MODULE_NAME, "Stopping CAN communication");
    close();
}

bool CanManager::initializeCan0(const QString& interface, uint32_t baudrate) {
    LOG_INFO(MODULE_NAME, QString("Initializing CAN0 (%1) at %2 bps").arg(interface).arg(baudrate));

    m_can0Virtual = false;
    m_can0InterfaceName = interface;

    // Try real CAN first
    if (initializeSocket(interface, baudrate, m_can0Socket)) {
        startReceiveThread(m_can0Socket, CanInterface::CAN0_POWER_MODULE);
        LOG_INFO(MODULE_NAME, QString("CAN0 (%1) initialized successfully").arg(interface));
        return true;
    }

    // Fallback to virtual CAN
    LOG_WARNING(MODULE_NAME, QString("Hardware CAN0 (%1) not available, trying virtual CAN...").arg(interface));

    QString vcanName = "vcan0";
    if (tryCreateVirtualCan(vcanName)) {
        if (initializeSocket(vcanName, 0, m_can0Socket)) {  // baudrate ignored for vcan
            m_can0Virtual = true;
            m_can0InterfaceName = vcanName;
            startReceiveThread(m_can0Socket, CanInterface::CAN0_POWER_MODULE);
            LOG_INFO(MODULE_NAME, QString("CAN0 using virtual interface (%1)").arg(vcanName));
            return true;
        }
    }

    LOG_ERROR(MODULE_NAME, "Failed to initialize CAN0 (both hardware and virtual)");
    return false;
}

bool CanManager::initializeCan1(const QString& interface, uint32_t baudrate) {
    LOG_INFO(MODULE_NAME, QString("Initializing CAN1 (%1) at %2 bps").arg(interface).arg(baudrate));

    m_can1Virtual = false;
    m_can1InterfaceName = interface;

    // Try real CAN first
    if (initializeSocket(interface, baudrate, m_can1Socket)) {
        startReceiveThread(m_can1Socket, CanInterface::CAN1_SECC);
        LOG_INFO(MODULE_NAME, QString("CAN1 (%1) initialized successfully").arg(interface));
        return true;
    }

    // Fallback to virtual CAN
    LOG_WARNING(MODULE_NAME, QString("Hardware CAN1 (%1) not available, trying virtual CAN...").arg(interface));

    QString vcanName = "vcan1";
    if (tryCreateVirtualCan(vcanName)) {
        if (initializeSocket(vcanName, 0, m_can1Socket)) {  // baudrate ignored for vcan
            m_can1Virtual = true;
            m_can1InterfaceName = vcanName;
            startReceiveThread(m_can1Socket, CanInterface::CAN1_SECC);
            LOG_INFO(MODULE_NAME, QString("CAN1 using virtual interface (%1)").arg(vcanName));
            return true;
        }
    }

    LOG_ERROR(MODULE_NAME, "Failed to initialize CAN1 (both hardware and virtual)");
    return false;
}

bool CanManager::tryCreateVirtualCan(const QString& vcanName) {
#ifdef __linux__
    QProcess process;

    // Load vcan kernel module
    process.start("modprobe", QStringList() << "vcan");
    process.waitForFinished(3000);

    // Check if interface already exists
    process.start("ip", QStringList() << "link" << "show" << vcanName);
    process.waitForFinished(3000);

    if (process.exitCode() != 0) {
        // Create virtual CAN interface
        LOG_INFO(MODULE_NAME, QString("Creating virtual CAN interface %1").arg(vcanName));

        process.start("ip", QStringList() << "link" << "add" << "dev" << vcanName << "type" << "vcan");
        process.waitForFinished(3000);

        if (process.exitCode() != 0) {
            LOG_WARNING(MODULE_NAME, QString("Failed to create %1 (may need root): %2")
                        .arg(vcanName).arg(QString(process.readAllStandardError())));
            return false;
        }
    }

    // Bring up the interface
    process.start("ip", QStringList() << "link" << "set" << "up" << vcanName);
    process.waitForFinished(3000);

    if (process.exitCode() != 0) {
        LOG_WARNING(MODULE_NAME, QString("Failed to bring up %1: %2")
                    .arg(vcanName).arg(QString(process.readAllStandardError())));
        return false;
    }

    LOG_INFO(MODULE_NAME, QString("Virtual CAN interface %1 is ready").arg(vcanName));
    return true;
#else
    Q_UNUSED(vcanName);
    return false;
#endif
}

bool CanManager::initializeSocket(const QString& interface, uint32_t baudrate, int& socket) {
#ifdef __linux__
    QProcess process;
    bool isVirtualCan = interface.startsWith("vcan");

    if (!isVirtualCan && baudrate > 0) {
        // Configure real CAN interface using ip command
        // Bring down the interface first
        process.start("ip", QStringList() << "link" << "set" << interface << "down");
        process.waitForFinished(3000);

        // Set bitrate
        process.start("ip", QStringList() << "link" << "set" << interface
                      << "type" << "can" << "bitrate" << QString::number(baudrate));
        process.waitForFinished(3000);

        // Set TX queue length
        process.start("ip", QStringList() << "link" << "set" << interface << "txqueuelen" << "1000");
        process.waitForFinished(3000);

        // Bring up the interface
        process.start("ip", QStringList() << "link" << "set" << interface << "up");
        process.waitForFinished(3000);

        if (process.exitCode() != 0) {
            LOG_WARNING(MODULE_NAME, QString("Failed to configure %1: %2")
                        .arg(interface).arg(QString(process.readAllStandardError())));
            // Continue anyway - interface might already be configured
        }
    }

    // Create socket
    socket = ::socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (socket < 0) {
        LOG_ERROR(MODULE_NAME, QString("Failed to create socket: %1").arg(strerror(errno)));
        return false;
    }

    // Get interface index
    struct ifreq ifr;
    std::strncpy(ifr.ifr_name, interface.toStdString().c_str(), IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';

    if (ioctl(socket, SIOCGIFINDEX, &ifr) < 0) {
        LOG_ERROR(MODULE_NAME, QString("Failed to get interface index: %1").arg(strerror(errno)));
        ::close(socket);
        socket = -1;
        return false;
    }

    // Bind socket to CAN interface
    struct sockaddr_can addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(socket, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        LOG_ERROR(MODULE_NAME, QString("Failed to bind socket: %1").arg(strerror(errno)));
        ::close(socket);
        socket = -1;
        return false;
    }

    // Set non-blocking mode
    int flags = fcntl(socket, F_GETFL, 0);
    fcntl(socket, F_SETFL, flags | O_NONBLOCK);

    return true;
#else
    // Non-Linux: simulation mode
    LOG_WARNING(MODULE_NAME, "CAN not supported on this platform - running in simulation mode");
    socket = 1000;  // Fake socket for simulation
    return true;
#endif
}

void CanManager::startReceiveThread(int socket, CanInterface interface) {
    CanReceiveThread** threadPtr = (interface == CanInterface::CAN0_POWER_MODULE)
                                    ? &m_can0Thread : &m_can1Thread;

    if (*threadPtr) {
        (*threadPtr)->stop();
        (*threadPtr)->wait();
        delete *threadPtr;
    }

    *threadPtr = new CanReceiveThread(socket, interface, this);
    connect(*threadPtr, &CanReceiveThread::frameReceived,
            this, &CanManager::onFrameReceived);
    (*threadPtr)->start();
}

bool CanManager::isBusOk(CanInterface interface) const {
    return m_busState.value(interface).busOk;
}

bool CanManager::sendFrame(CanInterface interface, const CanFrame& frame) {
    int socket = (interface == CanInterface::CAN0_POWER_MODULE) ? m_can0Socket : m_can1Socket;

    if (socket < 0) {
        LOG_ERROR(MODULE_NAME, "Socket not initialized");
        return false;
    }

#ifdef __linux__
    struct can_frame canFrame;
    std::memset(&canFrame, 0, sizeof(canFrame));

    canFrame.can_id = frame.id();
    if (frame.isExtended()) {
        canFrame.can_id |= CAN_EFF_FLAG;
    }
    canFrame.can_dlc = frame.dataLength();
    std::memcpy(canFrame.data, frame.data(), frame.dataLength());

    BusState& bus = m_busState[interface];
    QString canName = (interface == CanInterface::CAN0_POWER_MODULE) ? "CAN0" : "CAN1";

    ssize_t nbytes = write(socket, &canFrame, sizeof(canFrame));
    if (nbytes != sizeof(canFrame)) {
        bus.consecutiveErrors++;

        // Bus OK → Error 전환 시 1회 로그
        if (bus.busOk && bus.consecutiveErrors >= BusState::ERROR_THRESHOLD) {
            bus.busOk = false;
            LOG_ERROR(MODULE_NAME, QString("%1 bus error - no ACK from remote device (EAGAIN). "
                      "Suppressing repeated logs, will notify on recovery.")
                      .arg(canName));
            emit busStateChanged(interface, false);
            emit errorOccurred(interface, QString("%1 bus error: no remote device").arg(canName));
            bus.lastErrorLogTime.start();
            bus.lastErrorLogTimeStarted = true;
        }
        // 이미 에러 상태면 5초 간격으로만 요약 로그
        else if (!bus.busOk && bus.lastErrorLogTimeStarted &&
                 bus.lastErrorLogTime.elapsed() >= BusState::ERROR_LOG_INTERVAL_MS) {
            LOG_WARNING(MODULE_NAME, QString("%1 bus still down (%2 consecutive send failures)")
                        .arg(canName).arg(bus.consecutiveErrors));
            bus.lastErrorLogTime.restart();
        }

        return false;
    }

    // 전송 성공 - 에러 상태였으면 복구 로그
    if (!bus.busOk) {
        LOG_INFO(MODULE_NAME, QString("%1 bus recovered after %2 failures")
                 .arg(canName).arg(bus.consecutiveErrors));
        bus.busOk = true;
        emit busStateChanged(interface, true);
    }
    bus.consecutiveErrors = 0;

    LOG_DEBUG(MODULE_NAME, QString("TX [%1]: %2")
              .arg(canName).arg(frame.toString()));
    return true;
#else
    // Simulation mode
    LOG_DEBUG(MODULE_NAME, QString("TX [CAN%1] (SIM): %2")
              .arg(static_cast<int>(interface)).arg(frame.toString()));
    return true;
#endif
}

void CanManager::registerCallback(CanInterface interface, uint32_t canId, FrameCallback callback) {
    registerCallbackRange(interface, canId, canId, callback);
}

void CanManager::registerCallbackRange(CanInterface interface, uint32_t idStart, uint32_t idEnd,
                                        FrameCallback callback) {
    QMutexLocker locker(&m_mutex);

    CallbackEntry entry;
    entry.idStart = idStart;
    entry.idEnd = idEnd;
    entry.callback = callback;

    m_callbacks[interface].append(entry);

    LOG_DEBUG(MODULE_NAME, QString("Registered callback for CAN%1 ID range 0x%2-0x%3")
              .arg(static_cast<int>(interface))
              .arg(idStart, 8, 16, QChar('0'))
              .arg(idEnd, 8, 16, QChar('0')));
}

void CanManager::onFrameReceived(int socket, const CanFrame& frame) {
    CanInterface interface = (socket == m_can0Socket)
                              ? CanInterface::CAN0_POWER_MODULE
                              : CanInterface::CAN1_SECC;

    LOG_DEBUG(MODULE_NAME, QString("RX [CAN%1]: %2")
              .arg(static_cast<int>(interface)).arg(frame.toString()));

    emit frameReceived(interface, frame);

    // Call registered callbacks
    QMutexLocker locker(&m_mutex);
    for (const auto& entry : m_callbacks[interface]) {
        if (frame.id() >= entry.idStart && frame.id() <= entry.idEnd) {
            if (entry.callback) {
                entry.callback(frame);
            }
        }
    }
}

void CanManager::close() {
    LOG_INFO(MODULE_NAME, "Closing CAN interfaces");

    if (m_can0Thread) {
        m_can0Thread->stop();
        m_can0Thread->wait();
        delete m_can0Thread;
        m_can0Thread = nullptr;
    }

    if (m_can1Thread) {
        m_can1Thread->stop();
        m_can1Thread->wait();
        delete m_can1Thread;
        m_can1Thread = nullptr;
    }

#ifdef __linux__
    if (m_can0Socket >= 0) {
        ::close(m_can0Socket);
        m_can0Socket = -1;
    }

    if (m_can1Socket >= 0) {
        ::close(m_can1Socket);
        m_can1Socket = -1;
    }
#endif
}

// ============================================================================
// CanReceiveThread Implementation
// ============================================================================

CanReceiveThread::CanReceiveThread(int socket, CanInterface interface, QObject* parent)
    : QThread(parent), m_socket(socket), m_interface(interface), m_running(true) {
}

CanReceiveThread::~CanReceiveThread() {
    stop();
    wait();
}

void CanReceiveThread::stop() {
    m_running = false;
}

void CanReceiveThread::run() {
#ifdef __linux__
    struct pollfd pfd;
    pfd.fd = m_socket;
    pfd.events = POLLIN;

    while (m_running) {
        int ret = poll(&pfd, 1, 100);  // 100ms timeout

        if (ret < 0) {
            if (errno != EINTR) {
                emit errorOccurred(QString("Poll error: %1").arg(strerror(errno)));
            }
            continue;
        }

        if (ret == 0) {
            // Timeout, no data
            continue;
        }

        if (pfd.revents & POLLIN) {
            struct can_frame canFrame;
            ssize_t nbytes = read(m_socket, &canFrame, sizeof(canFrame));

            if (nbytes == sizeof(canFrame)) {
                CanFrame frame;
                frame.setId(canFrame.can_id & CAN_EFF_MASK);
                frame.setExtended((canFrame.can_id & CAN_EFF_FLAG) != 0);
                frame.setData(canFrame.data, canFrame.can_dlc);

                emit frameReceived(m_socket, frame);
            }
        }
    }
#else
    // Simulation mode - just sleep
    while (m_running) {
        QThread::msleep(100);
    }
#endif
}

} // namespace Charger
