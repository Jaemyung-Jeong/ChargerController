#ifndef CHARGERSTATEMACHINE_H
#define CHARGERSTATEMACHINE_H

#include <QObject>
#include <QTimer>
#include "can/CanManager.h"
#include "power/PowerModuleController.h"
#include "secc/SECCController.h"
#include "gpio/RelayController.h"
#include "gpio/DigitalInputController.h"
#include "meter/PowerMeterController.h"
#include "common/Types.h"

namespace Charger {

class ChargerStateMachine : public QObject {
    Q_OBJECT

public:
    explicit ChargerStateMachine(QObject* parent = nullptr);
    ~ChargerStateMachine();

    // Initialize and start
    bool initialize(const QString& can0Interface = "can0",
                    const QString& can1Interface = "can1",
                    const QString& meterPort = "/dev/ttyS0",
                    int meterBaudRate = 9600,
                    uint8_t meterAddress = 1);
    void start();
    void stop();

    // Manual control
    void requestStartCharging();
    void requestStopCharging();
    void requestEmergencyStop();

    // Manual mode (for testing without EV)
    void enterManualMode();
    void exitManualMode();
    bool isManualMode() const { return m_state == ChargerState::ManualMode; }
    void setManualVoltage(float voltage);
    void setManualCurrent(float current);
    void setManualOutputOn(bool on);
    float getManualVoltage() const { return m_manualVoltage; }
    float getManualCurrent() const { return m_manualCurrent; }
    bool isManualOutputOn() const { return m_manualOutputOn; }

    // CP Status
    SECC::CPStatus getCPStatus() const;

    // Status
    ChargerState getState() const { return m_state; }
    ChargingSession getSession() const { return m_session; }
    QString getStateString() const;
    CanManager* getCanManager() const { return m_canManager; }
    RelayController* getRelayController() const { return m_relayController; }
    DigitalInputController* getDigitalInput() const { return m_digitalInput; }
    PowerMeterController* getPowerMeter() const { return m_powerMeter; }

    // Configuration
    void setMaxVoltage(float voltage);
    void setMaxCurrent(float current);
    void setMaxPower(float power);

signals:
    void stateChanged(ChargerState newState, ChargerState oldState);
    void chargingStarted();
    void chargingStopped(ChargerError reason);
    void sessionUpdated(const ChargingSession& session);
    void errorOccurred(ChargerError error, const QString& description);
    void cpStatusChanged(SECC::CPStatus status);
    void manualModeChanged(bool enabled);
    void manualOutputChanged(bool on, float voltage, float current);

private slots:
    void onStateMachineTimer();

    // SECC events
    void onEVConnected();
    void onEVDisconnected();
    void onMessageIdChanged(SECC::ChargingMessageID msgId);
    void onEVParametersUpdated(const EVParameters& params);
    void onSECCError(int errorCode, const QString& description);
    void onCPStatusChanged(SECC::CPStatus status);

    // Power module events
    void onModuleStatusUpdated(uint8_t moduleAddr, const PowerModuleStatus& status);
    void onModuleAlarm(uint8_t moduleAddr, uint32_t alarmBits);
    void onModuleFault(uint8_t moduleAddr, uint32_t alarmBits);

private:
    void setState(ChargerState newState);
    void processState();

    // State handlers
    void handleIdleState();
    void handleWaitingForVehicleState();
    void handleInitializingState();
    void handleCableCheckState();
    void handlePreChargeState();
    void handleChargingState();
    void handleStoppingChargeState();
    void handleWeldingDetectionState();
    void handleSessionStopState();
    void handleErrorState();
    void handleManualModeState();

    // Power control
    void updatePowerModuleOutput();
    void turnOffPowerModules();
    float calculateTargetCurrent();
    float calculateTargetVoltage();

    // Utility
    float getTotalPresentVoltage();
    float getTotalPresentCurrent();
    bool checkIsolation();

    // Components
    CanManager* m_canManager = nullptr;
    PowerModuleController* m_powerController = nullptr;
    SECCController* m_seccController = nullptr;
    RelayController* m_relayController = nullptr;
    DigitalInputController* m_digitalInput = nullptr;
    PowerMeterController* m_powerMeter = nullptr;

    // State machine
    QTimer* m_stateMachineTimer = nullptr;
    ChargerState m_state = ChargerState::Idle;
    ChargingSession m_session;

    // Timing
    qint64 m_stateEntryTime = 0;
    qint64 m_lastUpdateTime = 0;

    // Configuration (시스템 전체 - 다중 모듈 합산값)
    float m_configMaxVoltage = PowerModule::MAX_VOLTAGE;  // 전압은 모듈 단위 (병렬)
    float m_configMaxCurrent = 500.0f;   // 시스템 최대 전류 (커맨드라인 기본값)
    float m_configMaxPower = 360.0f;     // 시스템 최대 전력 kW (커맨드라인 기본값)

    // Control flags
    bool m_startRequested = false;
    bool m_stopRequested = false;
    bool m_emergencyStopRequested = false;
    bool m_isolationCheckDone = false;

    // Manual mode
    float m_manualVoltage = 0.0f;
    float m_manualCurrent = 0.0f;
    bool m_manualOutputOn = false;
    SECC::CPStatus m_lastCPStatus = SECC::CPStatus::State_A_12V;

    // Constants
    static constexpr int STATE_MACHINE_INTERVAL_MS = 50;
    static constexpr int INITIALIZING_TIMEOUT_MS = 60000;   // SLAC/SDP 60초
    static constexpr int CABLE_CHECK_TIMEOUT_MS = 20000;
    static constexpr int PRECHARGE_TIMEOUT_MS = 30000;
    static constexpr int WELDING_DETECTION_TIMEOUT_MS = 10000;
    static constexpr float PRECHARGE_VOLTAGE_THRESHOLD = 20.0f;  // Within 20V
    static constexpr float ISOLATION_THRESHOLD = 100.0f;  // kOhm
};

} // namespace Charger

#endif // CHARGERSTATEMACHINE_H
