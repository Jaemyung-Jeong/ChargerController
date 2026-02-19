#ifndef POWERMODULECONTROLLER_H
#define POWERMODULECONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QMap>
#include "can/CanManager.h"
#include "can/CanFrame.h"
#include "common/Types.h"

namespace Charger {

class PowerModuleController : public QObject {
    Q_OBJECT

public:
    explicit PowerModuleController(CanManager* canManager, QObject* parent = nullptr);
    ~PowerModuleController();

    // Start/Stop periodic communication
    void start();
    void stop();

    // Module control
    bool setOutputVoltage(float voltage, uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);
    bool setCurrentLimit(float currentRatio, uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);
    bool setModuleOn(uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);
    bool setModuleOff(uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);
    bool resetOvervoltage(uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);
    bool resetShortCircuit(uint8_t moduleAddr = PowerModule::BROADCAST_ADDR);

    // Read module data
    bool requestVoltage(uint8_t moduleAddr);
    bool requestCurrent(uint8_t moduleAddr);
    bool requestCurrentLimit(uint8_t moduleAddr);
    bool requestTemperature(uint8_t moduleAddr);
    bool requestAlarmStatus(uint8_t moduleAddr);
    bool requestAllStatus(uint8_t moduleAddr);

    // Module status
    PowerModuleStatus getModuleStatus(uint8_t moduleAddr) const;
    QList<uint8_t> getOnlineModules() const;
    int getOnlineModuleCount() const;

    // Calculate total capacity
    float getTotalMaxCurrent() const;
    float getTotalMaxPower() const;

signals:
    void moduleStatusUpdated(uint8_t moduleAddr, const PowerModuleStatus& status);
    void moduleOnline(uint8_t moduleAddr);
    void moduleOffline(uint8_t moduleAddr);
    void moduleAlarm(uint8_t moduleAddr, uint32_t alarmBits);
    void moduleFault(uint8_t moduleAddr, uint32_t alarmBits);

private slots:
    void onPollTimer();
    void onTimeoutCheck();

private:
    void handleCanFrame(const CanFrame& frame);
    bool sendSetCommand(uint8_t moduleAddr, PowerModule::Register reg, uint32_t value);
    bool sendSetCommandFloat(uint8_t moduleAddr, PowerModule::Register reg, float value);
    bool sendReadCommand(uint8_t moduleAddr, PowerModule::Register reg);

    CanFrame buildTxFrame(uint8_t dstAddr, uint8_t srcAddr = PowerModule::CONTROLLER_ADDR);

    CanManager* m_canManager;
    QTimer* m_pollTimer;
    QTimer* m_timeoutTimer;

    QMap<uint8_t, PowerModuleStatus> m_moduleStatus;
    QMap<uint8_t, qint64> m_lastResponseTime;

    int m_pollIndex = 0;
    QList<uint8_t> m_modulesToPoll;

    static constexpr int POLL_INTERVAL_MS = 100;
    static constexpr int TIMEOUT_CHECK_MS = 1000;
    static constexpr int MODULE_TIMEOUT_MS = 5000;
};

} // namespace Charger

#endif // POWERMODULECONTROLLER_H
