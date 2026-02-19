#ifndef SECCCONTROLLER_H
#define SECCCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QByteArray>
#include "can/CanManager.h"
#include "can/CanFrame.h"
#include "common/Types.h"

namespace Charger {

class SECCController : public QObject {
    Q_OBJECT

public:
    explicit SECCController(CanManager* canManager, QObject* parent = nullptr);
    ~SECCController();

    // Start/Stop communication
    void start();
    void stop();

    // EVSE Control
    void setEVSEOperate(bool operate);
    void setEVSEInitialize();
    void setEVSEReset();

    // Set EVSE parameters
    void setEVSEStatus(SECC::EVSEStatusCode status);
    void setIsolationStatus(SECC::IsolationStatus status);
    void setEVSEProcessing(bool processing);

    void setPresentVoltage(float voltage);
    void setPresentCurrent(float current);
    void setMaximumVoltage(float voltage);
    void setMinimumVoltage(float voltage);
    void setMaximumCurrent(float current);
    void setMinimumCurrent(float current);
    void setMaximumPower(float power);

    void setCurrentLimitAchieved(bool achieved);
    void setVoltageLimitAchieved(bool achieved);
    void setPowerLimitAchieved(bool achieved);

    void setEVSEID(const QString& evseid);

    // Get current status
    SECC::Protocol getCurrentProtocol() const { return m_currentProtocol; }
    SECC::ChargingMessageID getCurrentMessageID() const { return m_currentMessageId; }
    SECC::CPStatus getCPStatus() const { return m_cpStatus; }
    SECC::PDStatus getPDStatus() const { return m_pdStatus; }
    bool isEVConnected() const;
    bool isChargingActive() const;

    // Get EV parameters
    EVParameters getEVParameters() const { return m_evParams; }

signals:
    void protocolDetected(SECC::Protocol protocol);
    void messageIdChanged(SECC::ChargingMessageID msgId);
    void cpStatusChanged(SECC::CPStatus status);
    void pdStatusChanged(SECC::PDStatus status);
    void evConnected();
    void evDisconnected();
    void evParametersUpdated(const EVParameters& params);
    void chargingStartRequested();
    void chargingStopRequested(int reason);
    void errorOccurred(int errorCode, const QString& description);
    void slacCompleted(bool success);
    void sdpCompleted(bool success);

private slots:
    void onSendTimer();

private:
    void handleCanFrame(const CanFrame& frame);

    // CCS message handlers
    void handleCCSStatus(const CanFrame& frame);
    void handleCCSEVStatus(const CanFrame& frame);
    void handleCCSEVParam1(const CanFrame& frame);
    void handleCCSEVParam2(const CanFrame& frame);
    void handleCCSEVParam3(const CanFrame& frame);

    // CHAdeMO message handlers
    void handleCHAdeMOStatus(const CanFrame& frame);
    void handleCHAdeMOEVStatus(const CanFrame& frame);
    void handleCHAdeMOEVParam1(const CanFrame& frame);
    void handleCHAdeMOEVParam2(const CanFrame& frame);

    // Send messages
    void sendCCSChargerRequest();
    void sendCCSEVSEParam1();
    void sendCCSEVSEParam2();
    void sendCCSEVSEParam3();

    void sendCHAdeMOChargerRequest();
    void sendCHAdeMOEVSEParam1();
    void sendCHAdeMOEVSEParam2();
    void sendCHAdeMOEVSEParam3();

    CanManager* m_canManager;
    QTimer* m_sendTimer;

    // Protocol state
    SECC::Protocol m_currentProtocol = SECC::Protocol::CCS;
    SECC::ChargingMessageID m_currentMessageId = SECC::ChargingMessageID::SupportedAppProtocol;
    SECC::CPStatus m_cpStatus = SECC::CPStatus::State_A_12V;
    SECC::PDStatus m_pdStatus = SECC::PDStatus::Unplug;

    // EVSE status (to send to SECC)
    bool m_evseOperate = false;
    bool m_evseInitialize = false;
    bool m_evseReset = false;
    bool m_evseProcessing = false;
    SECC::EVSEStatusCode m_evseStatusCode = SECC::EVSEStatusCode::NotReady;
    SECC::IsolationStatus m_isolationStatus = SECC::IsolationStatus::Invalid;

    float m_presentVoltage = 0.0f;
    float m_presentCurrent = 0.0f;
    float m_maxVoltage = PowerModule::MAX_VOLTAGE;
    float m_minVoltage = PowerModule::MIN_VOLTAGE;
    float m_maxCurrent = PowerModule::MAX_CURRENT;
    float m_minCurrent = 0.0f;
    float m_maxPower = PowerModule::RATED_POWER;

    bool m_currentLimitAchieved = false;
    bool m_voltageLimitAchieved = false;
    bool m_powerLimitAchieved = false;

    QString m_evseId;

    // EV parameters (received from SECC)
    EVParameters m_evParams;

    // SECC status
    bool m_seccInOperation = false;
    bool m_pwmInOperation = false;
    uint8_t m_slacStatus = 0;
    uint8_t m_sdpStatus = 0;
    uint8_t m_slacErrorCode = 0;
    uint8_t m_sdpErrorCode = 0;
    uint8_t m_chargingErrorCode = 0;

    static constexpr int SEND_INTERVAL_MS = 100;
};

} // namespace Charger

#endif // SECCCONTROLLER_H
