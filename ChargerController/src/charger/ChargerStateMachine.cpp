#include "ChargerStateMachine.h"
#include "common/Logger.h"
#include <QDateTime>
#include <cmath>

namespace Charger {

static const QString MODULE_NAME = "StateMachine";

ChargerStateMachine::ChargerStateMachine(QObject* parent)
    : QObject(parent) {

    m_stateMachineTimer = new QTimer(this);
    connect(m_stateMachineTimer, &QTimer::timeout, this, &ChargerStateMachine::onStateMachineTimer);

    LOG_INFO(MODULE_NAME, "ChargerStateMachine created");
}

ChargerStateMachine::~ChargerStateMachine() {
    stop();

    delete m_seccController;
    delete m_powerController;
    delete m_canManager;
    delete m_relayController;
    delete m_digitalInput;
    delete m_powerMeter;
}

bool ChargerStateMachine::initialize(const QString& can0Interface, const QString& can1Interface,
                                     const QString& meterPort, int meterBaudRate, uint8_t meterAddress) {
    LOG_INFO(MODULE_NAME, QString("Initializing with CAN0=%1, CAN1=%2, Meter=%3")
             .arg(can0Interface, can1Interface, meterPort));

    // Create CAN manager
    m_canManager = new CanManager(this);

    // Initialize CAN interfaces
    if (!m_canManager->initialize(can0Interface, can1Interface)) {
        LOG_ERROR(MODULE_NAME, "Failed to initialize CAN manager");
        return false;
    }

    // Create Power Module Controller (on CAN0)
    m_powerController = new PowerModuleController(m_canManager, this);
    connect(m_powerController, &PowerModuleController::moduleStatusUpdated,
            this, &ChargerStateMachine::onModuleStatusUpdated);
    connect(m_powerController, &PowerModuleController::moduleAlarm,
            this, &ChargerStateMachine::onModuleAlarm);
    connect(m_powerController, &PowerModuleController::moduleFault,
            this, &ChargerStateMachine::onModuleFault);

    // Create SECC Controller (on CAN1)
    m_seccController = new SECCController(m_canManager, this);
    connect(m_seccController, &SECCController::evConnected,
            this, &ChargerStateMachine::onEVConnected);
    connect(m_seccController, &SECCController::evDisconnected,
            this, &ChargerStateMachine::onEVDisconnected);
    connect(m_seccController, &SECCController::messageIdChanged,
            this, &ChargerStateMachine::onMessageIdChanged);
    connect(m_seccController, &SECCController::evParametersUpdated,
            this, &ChargerStateMachine::onEVParametersUpdated);
    connect(m_seccController, &SECCController::errorOccurred,
            this, &ChargerStateMachine::onSECCError);
    connect(m_seccController, &SECCController::cpStatusChanged,
            this, &ChargerStateMachine::onCPStatusChanged);

    // Create Relay Controller
    m_relayController = new RelayController(this);
    if (!m_relayController->initialize()) {
        LOG_WARNING(MODULE_NAME, "Relay controller initialization failed, running in simulation mode");
    }

    // Create Digital Input Controller
    m_digitalInput = new DigitalInputController(this);
    if (!m_digitalInput->initialize()) {
        LOG_WARNING(MODULE_NAME, "Digital input initialization failed, running in simulation mode");
    }
    // Connect emergency input to emergency stop
    connect(m_digitalInput, &DigitalInputController::emergencyInputActivated,
            this, &ChargerStateMachine::requestEmergencyStop);

    // Create Power Meter Controller (RS-485)
    m_powerMeter = new PowerMeterController(this);
    if (!m_powerMeter->initialize(meterPort, meterBaudRate, meterAddress)) {
        LOG_WARNING(MODULE_NAME, "Power meter initialization failed - meter will not be available");
    }

    LOG_INFO(MODULE_NAME, "Initialization complete");
    return true;
}

void ChargerStateMachine::start() {
    LOG_INFO(MODULE_NAME, "Starting charger state machine");

    // Start CAN communication
    m_canManager->start();

    // Start controllers
    m_powerController->start();
    m_seccController->start();

    // Start power meter
    if (m_powerMeter) {
        m_powerMeter->start();
    }

    // Start digital input monitoring
    if (m_digitalInput) {
        m_digitalInput->start();
    }

    // Start state machine timer
    m_stateMachineTimer->start(STATE_MACHINE_INTERVAL_MS);

    // Initialize session
    m_session = ChargingSession();
    m_session.startTime = QDateTime::currentDateTime();

    setState(ChargerState::Idle);
}

void ChargerStateMachine::stop() {
    LOG_INFO(MODULE_NAME, "Stopping charger state machine");

    m_stateMachineTimer->stop();

    // Turn off power modules
    turnOffPowerModules();

    // Stop controllers
    if (m_seccController) {
        m_seccController->stop();
    }
    if (m_powerController) {
        m_powerController->stop();
    }
    if (m_canManager) {
        m_canManager->stop();
    }
    if (m_powerMeter) {
        m_powerMeter->stop();
    }
    if (m_digitalInput) {
        m_digitalInput->stop();
    }

    setState(ChargerState::Idle);
}

void ChargerStateMachine::requestStartCharging() {
    LOG_INFO(MODULE_NAME, "Charging start requested");
    m_startRequested = true;
}

void ChargerStateMachine::requestStopCharging() {
    LOG_INFO(MODULE_NAME, "Charging stop requested");
    m_stopRequested = true;
}

void ChargerStateMachine::requestEmergencyStop() {
    LOG_ERROR(MODULE_NAME, "EMERGENCY STOP requested");
    m_emergencyStopRequested = true;

    // Immediate power off
    turnOffPowerModules();

    // Notify SECC
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::EmergencyShutdown);

    setState(ChargerState::Error);
    emit errorOccurred(ChargerError::EmergencyStop, "Emergency stop activated");
}

QString ChargerStateMachine::getStateString() const {
    switch (m_state) {
        case ChargerState::Idle: return "Idle";
        case ChargerState::WaitingForVehicle: return "WaitingForVehicle";
        case ChargerState::Initializing: return "Initializing";
        case ChargerState::CableCheck: return "CableCheck";
        case ChargerState::PreCharge: return "PreCharge";
        case ChargerState::Charging: return "Charging";
        case ChargerState::StoppingCharge: return "StoppingCharge";
        case ChargerState::WeldingDetection: return "WeldingDetection";
        case ChargerState::SessionStop: return "SessionStop";
        case ChargerState::Error: return "Error";
        case ChargerState::ManualMode: return "ManualMode";
        default: return "Unknown";
    }
}

// Manual mode methods
void ChargerStateMachine::enterManualMode() {
    if (m_state != ChargerState::Idle && m_state != ChargerState::Error) {
        LOG_WARNING(MODULE_NAME, "Cannot enter manual mode from current state");
        return;
    }

    LOG_INFO(MODULE_NAME, "Entering manual mode");

    // Reset manual mode values
    m_manualVoltage = 0.0f;
    m_manualCurrent = 0.0f;
    m_manualOutputOn = false;

    setState(ChargerState::ManualMode);
    emit manualModeChanged(true);
}

void ChargerStateMachine::exitManualMode() {
    if (m_state != ChargerState::ManualMode) {
        return;
    }

    LOG_INFO(MODULE_NAME, "Exiting manual mode");

    // Turn off output first
    if (m_manualOutputOn) {
        setManualOutputOn(false);
    }

    setState(ChargerState::Idle);
    emit manualModeChanged(false);
}

void ChargerStateMachine::setManualVoltage(float voltage) {
    m_manualVoltage = qBound(0.0f, voltage, m_configMaxVoltage);
    LOG_INFO(MODULE_NAME, QString("Manual voltage set to %1V").arg(m_manualVoltage));

    if (m_state == ChargerState::ManualMode && m_manualOutputOn) {
        m_powerController->setOutputVoltage(m_manualVoltage);
    }
    emit manualOutputChanged(m_manualOutputOn, m_manualVoltage, m_manualCurrent);
}

void ChargerStateMachine::setManualCurrent(float current) {
    m_manualCurrent = qBound(0.0f, current, m_configMaxCurrent);
    LOG_INFO(MODULE_NAME, QString("Manual current set to %1A").arg(m_manualCurrent));

    if (m_state == ChargerState::ManualMode && m_manualOutputOn) {
        float maxModuleCurrent = m_powerController->getTotalMaxCurrent();
        float currentRatio = (maxModuleCurrent > 0) ? (m_manualCurrent / maxModuleCurrent) : 0.0f;
        currentRatio = qBound(0.0f, currentRatio, 1.0f);
        m_powerController->setCurrentLimit(currentRatio);
    }
    emit manualOutputChanged(m_manualOutputOn, m_manualVoltage, m_manualCurrent);
}

void ChargerStateMachine::setManualOutputOn(bool on) {
    if (m_state != ChargerState::ManualMode) {
        LOG_WARNING(MODULE_NAME, "Cannot control output outside manual mode");
        return;
    }

    m_manualOutputOn = on;
    LOG_INFO(MODULE_NAME, QString("Manual output %1").arg(on ? "ON" : "OFF"));

    // Control output relay
    if (m_relayController) {
        m_relayController->onManualOutputChanged(on);
    }

    if (on) {
        // Apply voltage and current settings
        m_powerController->setOutputVoltage(m_manualVoltage);

        float maxModuleCurrent = m_powerController->getTotalMaxCurrent();
        float currentRatio = (maxModuleCurrent > 0) ? (m_manualCurrent / maxModuleCurrent) : 0.0f;
        currentRatio = qBound(0.0f, currentRatio, 1.0f);
        m_powerController->setCurrentLimit(currentRatio);

        m_powerController->setModuleOn();
    } else {
        turnOffPowerModules();
    }

    emit manualOutputChanged(m_manualOutputOn, m_manualVoltage, m_manualCurrent);
}

SECC::CPStatus ChargerStateMachine::getCPStatus() const {
    return m_lastCPStatus;
}

void ChargerStateMachine::setMaxVoltage(float voltage) {
    m_configMaxVoltage = qBound(PowerModule::MIN_VOLTAGE, voltage, PowerModule::MAX_VOLTAGE);
    LOG_INFO(MODULE_NAME, QString("Max voltage set to %1V").arg(m_configMaxVoltage));
}

void ChargerStateMachine::setMaxCurrent(float current) {
    // 시스템 전체 최대 전류 (다중 모듈 합산) - 커맨드라인 입력값 그대로 사용
    // 실제 제한은 calculateTargetCurrent()에서 온라인 모듈 수 기반으로 처리
    m_configMaxCurrent = qBound(0.0f, current, 600.0f);  // 시스템 절대 상한 600A
    LOG_INFO(MODULE_NAME, QString("Max current set to %1A").arg(m_configMaxCurrent));
}

void ChargerStateMachine::setMaxPower(float power) {
    // 시스템 전체 최대 전력 (다중 모듈 합산) - 커맨드라인 입력값 그대로 사용 (kW 단위)
    m_configMaxPower = qBound(0.0f, power, 600.0f);  // 시스템 절대 상한 600kW
    LOG_INFO(MODULE_NAME, QString("Max power set to %1kW").arg(m_configMaxPower));
}

void ChargerStateMachine::setState(ChargerState newState) {
    if (m_state != newState) {
        ChargerState oldState = m_state;
        m_state = newState;
        m_stateEntryTime = QDateTime::currentMSecsSinceEpoch();

        // CableCheck 진입 시 초기화: 절연 플래그 리셋, IsolationStatus=Valid 설정 (PDF 스펙)
        if (newState == ChargerState::CableCheck && m_seccController) {
            m_isolationCheckDone = false;
            m_seccController->setIsolationStatus(SECC::IsolationStatus::Valid);
        }

        // PreCharge 진입 시: EVSEProcessing=1 (전압 상승 중, PDF 스펙)
        // CableCheck 완료 시 Processing=false로 남아있으므로 여기서 명시적으로 설정
        if (newState == ChargerState::PreCharge && m_seccController) {
            m_seccController->setEVSEProcessing(true);
        }

        // WeldingDetection 진입 시: EVSEProcessing=1 (용착 점검 중, PDF 스펙)
        if (newState == ChargerState::WeldingDetection && m_seccController) {
            m_seccController->setEVSEProcessing(true);
        }

        LOG_INFO(MODULE_NAME, QString("State changed: %1 -> %2")
                 .arg(static_cast<int>(oldState))
                 .arg(static_cast<int>(newState)));

        emit stateChanged(newState, oldState);
    }
}

void ChargerStateMachine::onStateMachineTimer() {
    m_lastUpdateTime = QDateTime::currentMSecsSinceEpoch();

    // Check for emergency stop
    if (m_emergencyStopRequested) {
        return;  // Already handled in requestEmergencyStop
    }

    // Check for stop request
    if (m_stopRequested && m_state == ChargerState::Charging) {
        m_stopRequested = false;
        setState(ChargerState::StoppingCharge);
        return;
    }

    // Process current state
    processState();
}

void ChargerStateMachine::processState() {
    switch (m_state) {
        case ChargerState::Idle:
            handleIdleState();
            break;
        case ChargerState::WaitingForVehicle:
            handleWaitingForVehicleState();
            break;
        case ChargerState::Initializing:
            handleInitializingState();
            break;
        case ChargerState::CableCheck:
            handleCableCheckState();
            break;
        case ChargerState::PreCharge:
            handlePreChargeState();
            break;
        case ChargerState::Charging:
            handleChargingState();
            break;
        case ChargerState::StoppingCharge:
            handleStoppingChargeState();
            break;
        case ChargerState::WeldingDetection:
            handleWeldingDetectionState();
            break;
        case ChargerState::SessionStop:
            handleSessionStopState();
            break;
        case ChargerState::Error:
            handleErrorState();
            break;
        case ChargerState::ManualMode:
            handleManualModeState();
            break;
    }
}

void ChargerStateMachine::handleIdleState() {
    // Set EVSE to ready and waiting for EV
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::Ready);
    m_seccController->setEVSEOperate(false);

    // Initialize EVSE parameters
    m_seccController->setMaximumVoltage(m_configMaxVoltage);
    m_seccController->setMaximumCurrent(m_configMaxCurrent);
    m_seccController->setMaximumPower(m_configMaxPower);
    m_seccController->setMinimumVoltage(PowerModule::MIN_VOLTAGE);
    m_seccController->setMinimumCurrent(0.0f);

    // Check if EV is connected (auto-start when EV plugs in)
    if (m_seccController->isEVConnected()) {
        LOG_INFO(MODULE_NAME, "EV connected - auto starting charging sequence");
        m_seccController->setEVSEOperate(true);
        m_seccController->setEVSEInitialize();
        setState(ChargerState::Initializing);
    }
    // Also support manual start request (for admin mode)
    else if (m_startRequested) {
        m_startRequested = false;
        setState(ChargerState::WaitingForVehicle);
    }
}

void ChargerStateMachine::handleWaitingForVehicleState() {
    // Check if EV is connected
    if (m_seccController->isEVConnected()) {
        LOG_INFO(MODULE_NAME, "EV connected, starting initialization");
        m_seccController->setEVSEOperate(true);
        m_seccController->setEVSEInitialize();
        setState(ChargerState::Initializing);
    }
}

void ChargerStateMachine::handleInitializingState() {
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_stateEntryTime;

    // Timeout check - SLAC/SDP 완료 대기
    if (elapsed > INITIALIZING_TIMEOUT_MS) {
        LOG_ERROR(MODULE_NAME, "Initialization timeout (SLAC/SDP failed)");
        m_seccController->setEVSEOperate(false);
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::CommunicationError, "SLAC/SDP initialization timeout");
        return;
    }

    // Set EVSE operate to signal SECC that charger is ready
    m_seccController->setEVSEOperate(true);
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::Ready);

    // Wait for SLAC and SDP to complete (for CCS)
    SECC::ChargingMessageID msgId = m_seccController->getCurrentMessageID();

    // Move to cable check when we reach ChargeParameterDiscovery or later
    if (msgId >= SECC::ChargingMessageID::ChargeParameterDiscovery) {
        LOG_INFO(MODULE_NAME, "Initialization complete, starting cable check");

        setState(ChargerState::CableCheck);
    }
}

void ChargerStateMachine::handleCableCheckState() {
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_stateEntryTime;

    // Timeout check
    if (elapsed > CABLE_CHECK_TIMEOUT_MS) {
        LOG_ERROR(MODULE_NAME, "Cable check timeout");
        turnOffPowerModules();
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::CableCheckTimeout, "Cable check timeout");
        return;
    }

    SECC::ChargingMessageID msgId = m_seccController->getCurrentMessageID();

    // 절연 측정 미완료 상태에서 SECC가 CableCheck 단계인 경우 측정 수행
    if (msgId == SECC::ChargingMessageID::CableCheck && !m_isolationCheckDone) {
        // ISO 15118: 절연 측정 진행 중 → IsolationMonitoringActive(4), Processing=1
        m_seccController->setEVSEStatus(SECC::EVSEStatusCode::IsolationMonitoringActive);
        m_seccController->setEVSEProcessing(true);

        // Apply test voltage for isolation measurement
        float testVoltage = 500.0f;
        m_powerController->setOutputVoltage(testVoltage);
        m_powerController->setCurrentLimit(0.0f);  // No current during cable check
        m_powerController->setModuleOn();

        // Check isolation
        if (checkIsolation()) {
            m_isolationCheckDone = true;
            // 절연 측정 완료: EVSEStatus=Ready(1), Processing=0 으로 전환
            // SECC는 이 상태를 받아야 PreCharge(msgID=8)로 진행 가능
            m_seccController->setEVSEStatus(SECC::EVSEStatusCode::Ready);
            m_seccController->setEVSEProcessing(false);
            LOG_INFO(MODULE_NAME, "Isolation check passed");
        } else {
            m_seccController->setIsolationStatus(SECC::IsolationStatus::Fault);
            LOG_ERROR(MODULE_NAME, "Isolation check failed");
            turnOffPowerModules();
            setState(ChargerState::Error);
            emit errorOccurred(ChargerError::IsolationFault, "Isolation check failed");
            return;
        }
    }

    // Move to precharge when EV requests it
    if (msgId >= SECC::ChargingMessageID::PreCharge) {
        LOG_INFO(MODULE_NAME, "Cable check complete, starting precharge");
        setState(ChargerState::PreCharge);
    }
}

void ChargerStateMachine::handlePreChargeState() {
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_stateEntryTime;

    // Timeout check
    if (elapsed > PRECHARGE_TIMEOUT_MS) {
        LOG_ERROR(MODULE_NAME, "Precharge timeout");
        turnOffPowerModules();
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::PrechargeTimeout, "Precharge timeout");
        return;
    }

    // Get EV target voltage
    EVParameters evParams = m_seccController->getEVParameters();
    float targetVoltage = evParams.targetVoltage;

    // Set output voltage to match EV battery voltage
    m_powerController->setOutputVoltage(targetVoltage);
    m_powerController->setCurrentLimit(0.1f);  // Low current during precharge
    m_powerController->setModuleOn();

    // Update present voltage to SECC
    float presentVoltage = getTotalPresentVoltage();
    m_seccController->setPresentVoltage(presentVoltage);
    m_seccController->setPresentCurrent(0.0f);

    // Check if precharge is complete (voltage within threshold)
    if (std::abs(presentVoltage - targetVoltage) < PRECHARGE_VOLTAGE_THRESHOLD) {
        LOG_INFO(MODULE_NAME, QString("Precharge complete: present=%1V, target=%2V")
                 .arg(presentVoltage).arg(targetVoltage));
        m_seccController->setEVSEProcessing(false);
    }

    // Move to charging when EV requests it
    SECC::ChargingMessageID msgId = m_seccController->getCurrentMessageID();
    if (msgId >= SECC::ChargingMessageID::CurrentDemand) {
        LOG_INFO(MODULE_NAME, "Precharge complete, starting charging");

        // Reset session data
        m_session.energyDelivered = 0.0f;
        m_session.startTime = QDateTime::currentDateTime();

        // Turn on output relay for charging
        if (m_relayController) {
            m_relayController->onChargingStateChanged(true);
        }

        emit chargingStarted();
        setState(ChargerState::Charging);
    }
}

void ChargerStateMachine::handleChargingState() {
    EVParameters evParams = m_seccController->getEVParameters();

    // Calculate and apply power output
    updatePowerModuleOutput();

    // Update session data
    float presentVoltage = getTotalPresentVoltage();
    float presentCurrent = getTotalPresentCurrent();
    float power = presentVoltage * presentCurrent / 1000.0f;  // kW

    m_session.presentVoltage = presentVoltage;
    m_session.presentCurrent = presentCurrent;
    m_session.presentPower = power;

    // Calculate energy delivered (kWh)
    float deltaTime = STATE_MACHINE_INTERVAL_MS / 3600000.0f;  // Convert ms to hours
    m_session.energyDelivered += power * deltaTime;

    // Update SECC with present values
    m_seccController->setPresentVoltage(presentVoltage);
    m_seccController->setPresentCurrent(presentCurrent);

    // Check limit flags
    float targetCurrent = calculateTargetCurrent();
    float targetVoltage = calculateTargetVoltage();

    m_seccController->setCurrentLimitAchieved(presentCurrent >= targetCurrent * 0.98f);
    m_seccController->setVoltageLimitAchieved(presentVoltage >= targetVoltage * 0.98f);
    m_seccController->setPowerLimitAchieved(power >= m_configMaxPower * 0.98f);

    emit sessionUpdated(m_session);

    // Check for charging stop request from EV
    SECC::ChargingMessageID msgId = m_seccController->getCurrentMessageID();
    if (msgId >= SECC::ChargingMessageID::PowerDeliveryStop) {
        LOG_INFO(MODULE_NAME, "EV requested charging stop");
        setState(ChargerState::StoppingCharge);
    }

    // Check EV ready status
    if (!evParams.evReady) {
        LOG_INFO(MODULE_NAME, "EV not ready, stopping charge");
        setState(ChargerState::StoppingCharge);
    }
}

void ChargerStateMachine::handleStoppingChargeState() {
    // ISO 15118: 정상 종료 시 Shutdown 상태
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::Shutdown);

    // Ramp down current
    float presentCurrent = getTotalPresentCurrent();

    if (presentCurrent > 5.0f) {
        // Reduce current gradually
        float newCurrentRatio = (presentCurrent - 10.0f) / PowerModule::MAX_CURRENT;
        newCurrentRatio = qMax(0.0f, newCurrentRatio);
        m_powerController->setCurrentLimit(newCurrentRatio);
    } else {
        // Current low enough, turn off
        turnOffPowerModules();

        // Turn off output relay
        if (m_relayController) {
            m_relayController->onChargingStateChanged(false);
        }

        // Update session
        m_session.endTime = QDateTime::currentDateTime();

        LOG_INFO(MODULE_NAME, "Charging stopped, starting welding detection");
        emit chargingStopped(ChargerError::None);
        setState(ChargerState::WeldingDetection);
    }

    // Update present values
    m_seccController->setPresentVoltage(getTotalPresentVoltage());
    m_seccController->setPresentCurrent(getTotalPresentCurrent());
}

void ChargerStateMachine::handleWeldingDetectionState() {
    qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - m_stateEntryTime;

    // Timeout check
    if (elapsed > WELDING_DETECTION_TIMEOUT_MS) {
        LOG_WARNING(MODULE_NAME, "Welding detection timeout");
        setState(ChargerState::SessionStop);
        return;
    }

    // Apply small voltage to check for welding
    m_powerController->setOutputVoltage(50.0f);
    m_powerController->setCurrentLimit(0.0f);

    float presentCurrent = getTotalPresentCurrent();

    // If current is detected, contactor may be welded
    if (presentCurrent > 1.0f) {
        LOG_ERROR(MODULE_NAME, "Possible contactor welding detected");
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::ContactorWelding, "Contactor welding detected");
        return;
    }

    // Welding check complete
    SECC::ChargingMessageID msgId = m_seccController->getCurrentMessageID();
    if (msgId >= SECC::ChargingMessageID::WeldingDetection) {
        // Wait for welding detection message from EV
        if (elapsed > 2000) {  // Wait at least 2 seconds
            // 용착 점검 완료: EVSEProcessing=0 (PDF 스펙)
            m_seccController->setEVSEProcessing(false);
            turnOffPowerModules();
            setState(ChargerState::SessionStop);
        }
    }
}

void ChargerStateMachine::handleSessionStopState() {
    // Turn off everything
    turnOffPowerModules();

    // Set EVSE to not ready
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::NotReady);
    m_seccController->setEVSEOperate(false);

    // Wait for EV to disconnect
    if (!m_seccController->isEVConnected()) {
        LOG_INFO(MODULE_NAME, "EV disconnected, session complete");

        // Log session summary
        LOG_INFO(MODULE_NAME, QString("Session summary: Energy=%1 kWh, Duration=%2 minutes")
                 .arg(m_session.energyDelivered, 0, 'f', 2)
                 .arg(m_session.startTime.secsTo(m_session.endTime) / 60.0, 0, 'f', 1));

        setState(ChargerState::Idle);
    }
}

void ChargerStateMachine::handleErrorState() {
    // Ensure power is off
    turnOffPowerModules();

    // Set EVSE error status
    m_seccController->setEVSEStatus(SECC::EVSEStatusCode::Malfunction);

    // Clear control flags
    m_startRequested = false;
    m_stopRequested = false;

    // EV 분리 확인 후 Idle로 복귀
    if (!m_seccController->isEVConnected()) {
        LOG_INFO(MODULE_NAME, "EV disconnected after error, returning to Idle");
        m_emergencyStopRequested = false;
        setState(ChargerState::Idle);
    }
}

void ChargerStateMachine::handleManualModeState() {
    // Update session display with actual output values
    if (m_manualOutputOn) {
        float presentVoltage = getTotalPresentVoltage();
        float presentCurrent = getTotalPresentCurrent();
        float power = presentVoltage * presentCurrent / 1000.0f;

        m_session.presentVoltage = presentVoltage;
        m_session.presentCurrent = presentCurrent;
        m_session.presentPower = power;

        // Calculate energy delivered (kWh)
        float deltaTime = STATE_MACHINE_INTERVAL_MS / 3600000.0f;
        m_session.energyDelivered += power * deltaTime;

        emit sessionUpdated(m_session);
    } else {
        m_session.presentVoltage = 0.0f;
        m_session.presentCurrent = 0.0f;
        m_session.presentPower = 0.0f;
    }
}

void ChargerStateMachine::onCPStatusChanged(SECC::CPStatus status) {
    if (m_lastCPStatus != status) {
        QString statusStr;
        switch (status) {
            case SECC::CPStatus::State_A_12V: statusStr = "A (12V) - Not Connected"; break;
            case SECC::CPStatus::State_B_9V:  statusStr = "B (9V) - Connected"; break;
            case SECC::CPStatus::State_C_6V:  statusStr = "C (6V) - Charging"; break;
            case SECC::CPStatus::Unknown_F:   statusStr = "F - Error"; break;
            default: statusStr = "Unknown"; break;
        }
        LOG_INFO(MODULE_NAME, QString("CP status changed: %1").arg(statusStr));

        m_lastCPStatus = status;
        emit cpStatusChanged(status);
    }
}

void ChargerStateMachine::updatePowerModuleOutput() {
    float targetVoltage = calculateTargetVoltage();
    float targetCurrent = calculateTargetCurrent();

    // Calculate current ratio
    float maxModuleCurrent = m_powerController->getTotalMaxCurrent();
    float currentRatio = (maxModuleCurrent > 0) ? (targetCurrent / maxModuleCurrent) : 0.0f;
    currentRatio = qBound(0.0f, currentRatio, 1.0f);

    // Apply to all modules
    m_powerController->setOutputVoltage(targetVoltage);
    m_powerController->setCurrentLimit(currentRatio);
    m_powerController->setModuleOn();
}

void ChargerStateMachine::turnOffPowerModules() {
    m_powerController->setCurrentLimit(0.0f);
    m_powerController->setModuleOff();
}

float ChargerStateMachine::calculateTargetCurrent() {
    EVParameters evParams = m_seccController->getEVParameters();

    // Take minimum of EV request and charger capability
    float evRequestCurrent = evParams.targetCurrent;
    float chargerMaxCurrent = m_configMaxCurrent;
    float moduleMaxCurrent = m_powerController->getTotalMaxCurrent();

    float targetCurrent = qMin(evRequestCurrent, qMin(chargerMaxCurrent, moduleMaxCurrent));

    // Power limit check
    float presentVoltage = getTotalPresentVoltage();
    if (presentVoltage > 0) {
        float powerLimitCurrent = (m_configMaxPower * 1000.0f) / presentVoltage;
        targetCurrent = qMin(targetCurrent, powerLimitCurrent);
    }

    return qMax(0.0f, targetCurrent);
}

float ChargerStateMachine::calculateTargetVoltage() {
    EVParameters evParams = m_seccController->getEVParameters();

    // Take minimum of EV request and charger capability
    float evRequestVoltage = evParams.targetVoltage;
    float chargerMaxVoltage = m_configMaxVoltage;

    return qBound(PowerModule::MIN_VOLTAGE, evRequestVoltage, chargerMaxVoltage);
}

float ChargerStateMachine::getTotalPresentVoltage() {
    // Get voltage from first online module (all modules should have same output)
    QList<uint8_t> onlineModules = m_powerController->getOnlineModules();
    if (onlineModules.isEmpty()) {
        return 0.0f;
    }

    PowerModuleStatus status = m_powerController->getModuleStatus(onlineModules.first());
    return status.outputVoltage;
}

float ChargerStateMachine::getTotalPresentCurrent() {
    // Sum current from all online modules
    float totalCurrent = 0.0f;
    QList<uint8_t> onlineModules = m_powerController->getOnlineModules();

    for (uint8_t addr : onlineModules) {
        PowerModuleStatus status = m_powerController->getModuleStatus(addr);
        totalCurrent += status.outputCurrent;
    }

    return totalCurrent;
}

bool ChargerStateMachine::checkIsolation() {
    // Get present voltage and current
    float voltage = getTotalPresentVoltage();
    float current = getTotalPresentCurrent();

    // Calculate isolation resistance (simplified)
    // In a real implementation, this would use dedicated isolation monitoring
    if (current > 0.001f) {
        float resistance = voltage / current / 1000.0f;  // kOhm
        return resistance > ISOLATION_THRESHOLD;
    }

    // If no current flowing, assume isolation is OK
    return true;
}

// SECC event handlers
void ChargerStateMachine::onEVConnected() {
    LOG_INFO(MODULE_NAME, "EV connected event received");
}

void ChargerStateMachine::onEVDisconnected() {
    LOG_INFO(MODULE_NAME, "EV disconnected event received");

    if (m_state == ChargerState::Charging) {
        LOG_WARNING(MODULE_NAME, "EV disconnected during charging!");
        turnOffPowerModules();
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::EVDisconnected, "EV disconnected during charging");
    }
}

void ChargerStateMachine::onMessageIdChanged(SECC::ChargingMessageID msgId) {
    LOG_DEBUG(MODULE_NAME, QString("SECC message ID changed to %1").arg(static_cast<int>(msgId)));
}

void ChargerStateMachine::onEVParametersUpdated(const EVParameters& params) {
    LOG_DEBUG(MODULE_NAME, QString("EV parameters updated: V=%1, I=%2, SOC=%3%")
              .arg(params.targetVoltage).arg(params.targetCurrent).arg(params.soc));

    // Update session data
    m_session.evMaxVoltage = params.maxVoltage;
    m_session.evMaxCurrent = params.maxCurrent;
    m_session.soc = params.soc;
}

void ChargerStateMachine::onSECCError(int errorCode, const QString& description) {
    LOG_ERROR(MODULE_NAME, QString("SECC error %1: %2").arg(errorCode).arg(description));

    if (m_state == ChargerState::Charging || m_state == ChargerState::PreCharge) {
        turnOffPowerModules();
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::CommunicationError, description);
    }
}

// Power module event handlers
void ChargerStateMachine::onModuleStatusUpdated(uint8_t moduleAddr, const PowerModuleStatus& status) {
    Q_UNUSED(moduleAddr);
    Q_UNUSED(status);
    // Status is automatically tracked by PowerModuleController
}

void ChargerStateMachine::onModuleAlarm(uint8_t moduleAddr, uint32_t alarmBits) {
    LOG_WARNING(MODULE_NAME, QString("Module 0x%1 alarm: 0x%2")
                .arg(moduleAddr, 2, 16, QChar('0'))
                .arg(alarmBits, 8, 16, QChar('0')));

    // Handle specific alarms
    if (alarmBits & PowerModule::ALARM_OVER_TEMP) {
        LOG_WARNING(MODULE_NAME, "Over temperature warning");
    }
    if (alarmBits & PowerModule::ALARM_FAN_FAIL) {
        LOG_WARNING(MODULE_NAME, "Fan failure warning");
    }
}

void ChargerStateMachine::onModuleFault(uint8_t moduleAddr, uint32_t alarmBits) {
    LOG_ERROR(MODULE_NAME, QString("Module 0x%1 FAULT: 0x%2")
              .arg(moduleAddr, 2, 16, QChar('0'))
              .arg(alarmBits, 8, 16, QChar('0')));

    // Critical faults require immediate stop
    if (alarmBits & PowerModule::ALARM_MODULE_FAULT) {
        turnOffPowerModules();
        setState(ChargerState::Error);
        emit errorOccurred(ChargerError::PowerModuleFault,
                          QString("Power module 0x%1 fault").arg(moduleAddr, 2, 16, QChar('0')));
    }
}

} // namespace Charger
