#ifndef CANMANAGER_H
#define CANMANAGER_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QMap>
#include <QElapsedTimer>
#include <functional>
#include "CanFrame.h"
#include "common/Types.h"

#ifdef __linux__
#include <linux/can.h>
#include <linux/can/raw.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace Charger {

class CanReceiveThread;

class CanManager : public QObject {
    Q_OBJECT

public:
    explicit CanManager(QObject* parent = nullptr);
    ~CanManager();

    // Initialize CAN interfaces
    bool initialize(const QString& can0Interface = "can0", const QString& can1Interface = "can1");
    bool initializeCan0(const QString& interface = "can0", uint32_t baudrate = PowerModule::CAN_BAUDRATE);
    bool initializeCan1(const QString& interface = "can1", uint32_t baudrate = SECC::CAN_BAUDRATE);

    // Start/Stop communication threads
    void start();
    void stop();

    // Check if interfaces are ready
    bool isCan0Ready() const { return m_can0Socket >= 0; }
    bool isCan1Ready() const { return m_can1Socket >= 0; }

    // Check if using virtual CAN
    bool isCan0Virtual() const { return m_can0Virtual; }
    bool isCan1Virtual() const { return m_can1Virtual; }
    bool isVirtualMode() const { return m_can0Virtual || m_can1Virtual; }

    // Get actual interface names
    QString getCan0Interface() const { return m_can0InterfaceName; }
    QString getCan1Interface() const { return m_can1InterfaceName; }

    // Send frames
    bool sendFrame(CanInterface interface, const CanFrame& frame);

    // Bus state check
    bool isBusOk(CanInterface interface) const;

    // Register callback for received frames
    using FrameCallback = std::function<void(const CanFrame&)>;
    void registerCallback(CanInterface interface, uint32_t canId, FrameCallback callback);
    void registerCallbackRange(CanInterface interface, uint32_t idStart, uint32_t idEnd, FrameCallback callback);

    // Close interfaces
    void close();

signals:
    void frameReceived(CanInterface interface, const CanFrame& frame);
    void errorOccurred(CanInterface interface, const QString& error);
    void busStateChanged(CanInterface interface, bool ok);

private slots:
    void onFrameReceived(int socket, const CanFrame& frame);

private:
    bool initializeSocket(const QString& interface, uint32_t baudrate, int& socket);
    bool tryCreateVirtualCan(const QString& vcanName);
    void startReceiveThread(int socket, CanInterface interface);

    int m_can0Socket = -1;
    int m_can1Socket = -1;

    CanReceiveThread* m_can0Thread = nullptr;
    CanReceiveThread* m_can1Thread = nullptr;

    // Virtual CAN status
    bool m_can0Virtual = false;
    bool m_can1Virtual = false;
    QString m_can0InterfaceName;
    QString m_can1InterfaceName;

    QMutex m_mutex;

    // Bus error tracking per interface
    struct BusState {
        bool busOk = true;
        uint32_t consecutiveErrors = 0;
        QElapsedTimer lastErrorLogTime;
        bool lastErrorLogTimeStarted = false;
        static constexpr uint32_t ERROR_THRESHOLD = 10;       // 연속 N회 실패 시 bus error 판정
        static constexpr int ERROR_LOG_INTERVAL_MS = 5000;     // 에러 로그 5초 간격 제한
    };
    QMap<CanInterface, BusState> m_busState;

    // Callbacks storage
    struct CallbackEntry {
        uint32_t idStart;
        uint32_t idEnd;
        FrameCallback callback;
    };
    QMap<CanInterface, QList<CallbackEntry>> m_callbacks;
};

// Receive thread for non-blocking CAN reception
class CanReceiveThread : public QThread {
    Q_OBJECT

public:
    CanReceiveThread(int socket, CanInterface interface, QObject* parent = nullptr);
    ~CanReceiveThread();

    void stop();

signals:
    void frameReceived(int socket, const CanFrame& frame);
    void errorOccurred(const QString& error);

protected:
    void run() override;

private:
    int m_socket;
    CanInterface m_interface;
    volatile bool m_running = true;
};

} // namespace Charger

#endif // CANMANAGER_H
