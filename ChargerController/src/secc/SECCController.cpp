#include "SECCController.h"
#include "common/Logger.h"

namespace Charger {

static const QString MODULE_NAME = "SECCController";

SECCController::SECCController(CanManager* canManager, QObject* parent)
    : QObject(parent), m_canManager(canManager) {

    m_sendTimer = new QTimer(this);
    connect(m_sendTimer, &QTimer::timeout, this, &SECCController::onSendTimer);

    // Register CAN callbacks for SECC messages
    if (m_canManager) {
        // CCS messages from SECC
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CCS_RX::GQ_Status,
            [this](const CanFrame& frame) { handleCCSStatus(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CCS_RX::GQ_EVStatus,
            [this](const CanFrame& frame) { handleCCSEVStatus(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CCS_RX::GQ_EVParam1,
            [this](const CanFrame& frame) { handleCCSEVParam1(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CCS_RX::GQ_EVParam2,
            [this](const CanFrame& frame) { handleCCSEVParam2(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CCS_RX::GQ_EVParam3,
            [this](const CanFrame& frame) { handleCCSEVParam3(frame); });

        // CHAdeMO messages from SECC
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CHAdeMO_RX::GQ_Status,
            [this](const CanFrame& frame) { handleCHAdeMOStatus(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CHAdeMO_RX::GQ_EVStatus,
            [this](const CanFrame& frame) { handleCHAdeMOEVStatus(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CHAdeMO_RX::GQ_EVParam1,
            [this](const CanFrame& frame) { handleCHAdeMOEVParam1(frame); });
        m_canManager->registerCallback(CanInterface::CAN1_SECC, SECC::CHAdeMO_RX::GQ_EVParam2,
            [this](const CanFrame& frame) { handleCHAdeMOEVParam2(frame); });
    }

    LOG_INFO(MODULE_NAME, "SECCController initialized");
}

SECCController::~SECCController() {
    stop();
}

void SECCController::start() {
    LOG_INFO(MODULE_NAME, "Starting SECC communication");
    m_sendTimer->start(SEND_INTERVAL_MS);
}

void SECCController::stop() {
    LOG_INFO(MODULE_NAME, "Stopping SECC communication");
    m_sendTimer->stop();
}

void SECCController::setEVSEOperate(bool operate) {
    if (m_evseOperate != operate) {
        m_evseOperate = operate;
        LOG_INFO(MODULE_NAME, QString("EVSE Operate: %1").arg(operate ? "ON" : "OFF"));
    }
}

void SECCController::setEVSEInitialize() {
    m_evseInitialize = true;
    LOG_INFO(MODULE_NAME, "EVSE Initialize triggered");
}

void SECCController::setEVSEReset() {
    m_evseReset = true;
    LOG_INFO(MODULE_NAME, "EVSE Reset triggered");
}

void SECCController::setEVSEStatus(SECC::EVSEStatusCode status) {
    if (m_evseStatusCode != status) {
        m_evseStatusCode = status;
        LOG_INFO(MODULE_NAME, QString("EVSE Status: %1").arg(static_cast<int>(status)));
    }
}

void SECCController::setIsolationStatus(SECC::IsolationStatus status) {
    m_isolationStatus = status;
}

void SECCController::setEVSEProcessing(bool processing) {
    m_evseProcessing = processing;
}

void SECCController::setPresentVoltage(float voltage) {
    m_presentVoltage = voltage;
}

void SECCController::setPresentCurrent(float current) {
    m_presentCurrent = current;
}

void SECCController::setMaximumVoltage(float voltage) {
    m_maxVoltage = voltage;
}

void SECCController::setMinimumVoltage(float voltage) {
    m_minVoltage = voltage;
}

void SECCController::setMaximumCurrent(float current) {
    m_maxCurrent = current;
}

void SECCController::setMinimumCurrent(float current) {
    m_minCurrent = current;
}

void SECCController::setMaximumPower(float power) {
    m_maxPower = power;
}

void SECCController::setCurrentLimitAchieved(bool achieved) {
    m_currentLimitAchieved = achieved;
}

void SECCController::setVoltageLimitAchieved(bool achieved) {
    m_voltageLimitAchieved = achieved;
}

void SECCController::setPowerLimitAchieved(bool achieved) {
    m_powerLimitAchieved = achieved;
}

void SECCController::setEVSEID(const QString& evseid) {
    m_evseId = evseid;
}

bool SECCController::isEVConnected() const {
    // PD 라인 미연결 - CP 상태로 차량 연결 판단
    // CP State B(9V) 또는 State C(6V)이면 연결된 것으로 판단
    return m_cpStatus == SECC::CPStatus::State_B_9V ||
           m_cpStatus == SECC::CPStatus::State_C_6V;
}

bool SECCController::isChargingActive() const {
    return m_currentMessageId == SECC::ChargingMessageID::CurrentDemand;
}

void SECCController::onSendTimer() {
    // Send messages based on current protocol
    if (m_currentProtocol == SECC::Protocol::CCS) {
        sendCCSChargerRequest();
        sendCCSEVSEParam1();
        sendCCSEVSEParam2();
        sendCCSEVSEParam3();
    } else {
        sendCHAdeMOChargerRequest();
        sendCHAdeMOEVSEParam1();
        sendCHAdeMOEVSEParam2();
        sendCHAdeMOEVSEParam3();
    }

    // Clear one-shot flags
    m_evseInitialize = false;
    m_evseReset = false;
}

// ============================================================================
// CCS Message Sending
// ============================================================================

void SECCController::sendCCSChargerRequest() {
    CanFrame frame(SECC::CCS_TX::GC_ChargerRequest, true);  // Extended ID

    // Byte 0: Protocol number (4 bits) + flags
    uint8_t byte0 = 1;  // Protocol number = 1
    byte0 |= (m_evseOperate ? (1 << 4) : 0);
    byte0 |= (m_evseInitialize ? (1 << 5) : 0);
    byte0 |= (m_evseReset ? (1 << 6) : 0);
    frame.setByte(0, byte0);

    // Byte 1: Message ID + Processing
    uint8_t byte1 = static_cast<uint8_t>(m_currentMessageId) & 0x7F;
    byte1 |= (m_evseProcessing ? (1 << 7) : 0);
    frame.setByte(1, byte1);

    // Byte 2: EVSEID length + flags
    uint8_t byte2 = (m_evseId.length() & 0x3F);
    frame.setByte(2, byte2);

    // Byte 3: Flags
    uint8_t byte3 = 0;
    byte3 |= (1 << 1);  // EVSEIsolationStatus_isUsed
    byte3 |= (1 << 2);  // EVSEMaximumVoltageLimit_isUsed
    byte3 |= (1 << 3);  // EVSEMaximumCurrentLimit_isUsed
    byte3 |= (1 << 4);  // EVSEMaximumPowerLimit_isUsed
    frame.setByte(3, byte3);

    // Byte 4: Isolation status + EVSE status code
    uint8_t byte4 = static_cast<uint8_t>(m_isolationStatus) & 0x03;
    byte4 |= ((static_cast<uint8_t>(m_evseStatusCode) & 0x3F) << 2);
    frame.setByte(4, byte4);

    // Byte 5: EVSE notification
    frame.setByte(5, 2);

    // Bytes 6-7: Notification max delay
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCCSEVSEParam1() {
    CanFrame frame(SECC::CCS_TX::GC_EVSEParam1, true);  // Extended ID

    // Byte 0: Expected EV service category + energy transfer mode
    frame.setByte(0, 0x30);  // DC_extended

    // Byte 1: bits[0-3]=EVSEEnergyTransferMode(3=DC_extended), bit[4]=PaymentOption(1=ExternalPayment), bits[5-7]=Limit flags
    uint8_t byte1 = 0x13;  // 0b0001_0011 = DC_extended(3) + ExternalPayment(1<<4)
    byte1 |= (m_currentLimitAchieved ? (1 << 5) : 0);
    byte1 |= (m_voltageLimitAchieved ? (1 << 6) : 0);
    byte1 |= (m_powerLimitAchieved ? (1 << 7) : 0);
    frame.setByte(1, byte1);

    // Bytes 2-3: Present voltage (0.1V resolution)
    frame.setUInt16BE(2, static_cast<uint16_t>(m_presentVoltage * 10));

    // Bytes 4-5: Present current (0.1A resolution, signed)
    int16_t currentVal = static_cast<int16_t>(m_presentCurrent * 10);
    frame.setUInt16BE(4, static_cast<uint16_t>(currentVal));

    // Bytes 6-7: Options
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCCSEVSEParam2() {
    CanFrame frame(SECC::CCS_TX::GC_EVSEParam2, true);  // Extended ID

    // Bytes 0-1: Maximum voltage (0.1V resolution)
    frame.setUInt16BE(0, static_cast<uint16_t>(m_maxVoltage * 10));

    // Bytes 2-3: Minimum voltage (0.1V resolution)
    frame.setUInt16BE(2, static_cast<uint16_t>(m_minVoltage * 10));

    // Bytes 4-5: Maximum current (0.1A resolution, signed)
    int16_t maxCurrentVal = static_cast<int16_t>(m_maxCurrent * 10);
    frame.setUInt16BE(4, static_cast<uint16_t>(maxCurrentVal));

    // Bytes 6-7: Minimum current (0.1A resolution, signed)
    int16_t minCurrentVal = static_cast<int16_t>(m_minCurrent * 10);
    frame.setUInt16BE(6, static_cast<uint16_t>(minCurrentVal));

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCCSEVSEParam3() {
    CanFrame frame(SECC::CCS_TX::GC_EVSEParam3, true);  // Extended ID

    // Bytes 0-1: Maximum power (10W resolution, m_maxPower is in kW)
    frame.setUInt16BE(0, static_cast<uint16_t>(m_maxPower * 1000.0f / 10.0f));

    // Bytes 2-3: Current regulation tolerance
    frame.setUInt16BE(2, 0);

    // Bytes 4-5: Peak current ripple
    frame.setUInt16BE(4, 0);

    // Bytes 6-7: Energy to be delivered
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

// ============================================================================
// CHAdeMO Message Sending
// ============================================================================

void SECCController::sendCHAdeMOChargerRequest() {
    CanFrame frame(SECC::CHAdeMO_TX::GC_ChargerRequest, true);  // Extended ID

    // Byte 0: Protocol number (4 bits) + flags
    uint8_t byte0 = 2;  // Protocol number = 2 (CHAdeMO)
    byte0 |= (m_evseOperate ? (1 << 4) : 0);
    byte0 |= (m_evseInitialize ? (1 << 5) : 0);
    frame.setByte(0, byte0);

    // Byte 1: Message ID + Processing
    uint8_t byte1 = static_cast<uint8_t>(m_currentMessageId) & 0x7F;
    byte1 |= (m_evseProcessing ? (1 << 7) : 0);
    frame.setByte(1, byte1);

    // Byte 2: EVSEID length
    frame.setByte(2, 0);

    // Byte 3: Flags
    uint8_t byte3 = 0;
    byte3 |= (1 << 1);  // EVSEIsolationStatus_isUsed
    byte3 |= (1 << 2);  // EVSEMaximumVoltageLimit_isUsed
    byte3 |= (1 << 3);  // EVSEMaximumCurrentLimit_isUsed
    frame.setByte(3, byte3);

    // Byte 4: Isolation status + EVSE status code
    uint8_t byte4 = static_cast<uint8_t>(m_isolationStatus) & 0x03;
    byte4 |= ((static_cast<uint8_t>(m_evseStatusCode) & 0x3F) << 2);
    frame.setByte(4, byte4);

    // Byte 5: Custom version
    frame.setByte(5, 0x03);  // CHAdeMO v2.0

    // Bytes 6-7: Reserved
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCHAdeMOEVSEParam1() {
    CanFrame frame(SECC::CHAdeMO_TX::GC_EVSEParam1, true);  // Extended ID

    // Bytes 0-1: Reserved
    frame.setUInt16BE(0, 0);

    // Bytes 2-3: Present voltage (0.1V resolution)
    frame.setUInt16BE(2, static_cast<uint16_t>(m_presentVoltage * 10));

    // Bytes 4-5: Present current (0.1A resolution, signed)
    int16_t currentVal = static_cast<int16_t>(m_presentCurrent * 10);
    frame.setUInt16BE(4, static_cast<uint16_t>(currentVal));

    // Bytes 6-7: Threshold voltage for discharge
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCHAdeMOEVSEParam2() {
    CanFrame frame(SECC::CHAdeMO_TX::GC_EVSEParam2, true);  // Extended ID

    // Bytes 0-1: Maximum voltage (0.1V resolution)
    frame.setUInt16BE(0, static_cast<uint16_t>(m_maxVoltage * 10));

    // Bytes 2-3: Present cable voltage
    frame.setUInt16BE(2, 0);

    // Bytes 4-5: Maximum current (0.1A resolution)
    int16_t maxCurrentVal = static_cast<int16_t>(m_maxCurrent * 10);
    frame.setUInt16BE(4, static_cast<uint16_t>(maxCurrentVal));

    // Bytes 6-7: Remaining time to full SOC
    frame.setUInt16BE(6, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

void SECCController::sendCHAdeMOEVSEParam3() {
    CanFrame frame(SECC::CHAdeMO_TX::GC_EVSEParam3, true);  // Extended ID

    // Byte 0: Control flags
    frame.setByte(0, 0);

    // Bytes 1-2: Available output current
    frame.setUInt16BE(1, static_cast<uint16_t>(m_maxCurrent * 10));

    // Bytes 3-4: Present charging current
    frame.setUInt16BE(3, static_cast<uint16_t>(m_presentCurrent * 10));

    // Byte 5: More flags
    frame.setByte(5, 0);

    // Byte 6: Permission to reset
    frame.setByte(6, 0);

    // Byte 7: Reserved
    frame.setByte(7, 0);

    m_canManager->sendFrame(CanInterface::CAN1_SECC, frame);
}

// ============================================================================
// CCS Message Handling
// ============================================================================

void SECCController::handleCCSStatus(const CanFrame& frame) {
    // Byte 0: Protocol + flags
    // uint8_t protocolNum = frame.byte(0) & 0x0F;  // Reserved for future use
    m_seccInOperation = (frame.byte(0) >> 4) & 0x01;
    m_pwmInOperation = (frame.byte(0) >> 5) & 0x01;
    // uint8_t pdType = (frame.byte(0) >> 6) & 0x03;  // Reserved for future use

    // Byte 1: PD status + CP status + SLAC status
    SECC::PDStatus newPdStatus = static_cast<SECC::PDStatus>((frame.byte(1) >> 0) & 0x03);
    SECC::CPStatus newCpStatus = static_cast<SECC::CPStatus>((frame.byte(1) >> 2) & 0x03);
    uint8_t prevSlacStatus = m_slacStatus;
    uint8_t prevSdpStatus = m_sdpStatus;
    m_slacStatus = (frame.byte(1) >> 4) & 0x03;
    m_sdpStatus = (frame.byte(1) >> 6) & 0x03;

    // Byte 2: Charging message ID
    SECC::ChargingMessageID newMsgId = static_cast<SECC::ChargingMessageID>(frame.byte(2) & 0x7F);

    // Bytes 3-5: Error codes
    m_slacErrorCode = frame.byte(3);
    m_sdpErrorCode = frame.byte(4);
    uint8_t prevChargingErrorCode = m_chargingErrorCode;
    m_chargingErrorCode = frame.byte(5);

    // Check for PD status change (연결 감지는 CP 상태 기준 - isEVConnected() 참조)
    if (newPdStatus != m_pdStatus) {
        m_pdStatus = newPdStatus;
        emit pdStatusChanged(m_pdStatus);
    }

    if (newCpStatus != m_cpStatus) {
        SECC::CPStatus oldCpStatus = m_cpStatus;
        m_cpStatus = newCpStatus;
        emit cpStatusChanged(m_cpStatus);
        LOG_INFO(MODULE_NAME, QString("CP Status changed to %1").arg(static_cast<int>(m_cpStatus)));

        // PD 라인 미연결 - CP 상태로 연결/해제 판단
        bool wasConnected = (oldCpStatus == SECC::CPStatus::State_B_9V ||
                             oldCpStatus == SECC::CPStatus::State_C_6V);
        bool nowConnected = (newCpStatus == SECC::CPStatus::State_B_9V ||
                             newCpStatus == SECC::CPStatus::State_C_6V);

        if (!wasConnected && nowConnected) {
            LOG_INFO(MODULE_NAME, "EV Connected (CP)");
            emit evConnected();
        } else if (wasConnected && !nowConnected) {
            LOG_INFO(MODULE_NAME, "EV Disconnected (CP)");
            emit evDisconnected();
        }
    }

    if (newMsgId != m_currentMessageId) {
        m_currentMessageId = newMsgId;
        emit messageIdChanged(m_currentMessageId);
        LOG_INFO(MODULE_NAME, QString("Message ID: %1").arg(static_cast<int>(m_currentMessageId)));
    }

    // Check SLAC/SDP completion - 상태 변경 시에만 시그널 발생 (매 프레임 중복 방지)
    if (m_slacStatus != prevSlacStatus) {
        if (m_slacStatus == 2) {  // Done
            emit slacCompleted(true);
        } else if (m_slacStatus == 3) {  // Error
            emit slacCompleted(false);
            LOG_ERROR(MODULE_NAME, QString("SLAC Error: 0x%1").arg(m_slacErrorCode, 2, 16, QChar('0')));
        }
    }

    if (m_sdpStatus != prevSdpStatus) {
        if (m_sdpStatus == 2) {
            emit sdpCompleted(true);
        } else if (m_sdpStatus == 3) {
            emit sdpCompleted(false);
            LOG_ERROR(MODULE_NAME, QString("SDP Error: 0x%1").arg(m_sdpErrorCode, 2, 16, QChar('0')));
        }
    }

    if (m_chargingErrorCode != 0 && m_chargingErrorCode != prevChargingErrorCode) {
        emit errorOccurred(m_chargingErrorCode, QString("Charging error: 0x%1")
                           .arg(m_chargingErrorCode, 2, 16, QChar('0')));
    }
}

void SECCController::handleCCSEVStatus(const CanFrame& frame) {
    // Byte 0: EV Ready + flags
    m_evParams.evReady = (frame.byte(0) & 0x01) != 0;

    // Byte 1: More flags (EV error code, max limits used flags, etc.)
    // Byte 2: More flags + energy transfer mode
    // Reserved for future use

    // Byte 3: Full SOC
    m_evParams.fullSOC = frame.byte(3);

    // Byte 4: Bulk SOC
    m_evParams.bulkSOC = frame.byte(4);

    // Byte 5: Current SOC
    m_evParams.soc = frame.byte(5);

    // Bytes 6-7: Remaining time to full SOC
    m_evParams.remainingTime = frame.getUInt16BE(6);

    emit evParametersUpdated(m_evParams);
}

void SECCController::handleCCSEVParam1(const CanFrame& frame) {
    // Bytes 0-1: Target voltage (0.1V resolution)
    m_evParams.targetVoltage = frame.getUInt16BE(0) * 0.1f;

    // Bytes 2-3: Target current (0.1A resolution, signed)
    int16_t currentVal = static_cast<int16_t>(frame.getUInt16BE(2));
    m_evParams.targetCurrent = currentVal * 0.1f;

    // Bytes 4-5: Maximum voltage (0.1V resolution)
    m_evParams.maxVoltage = frame.getUInt16BE(4) * 0.1f;

    // Bytes 6-7: Maximum current (0.1A resolution, signed)
    int16_t maxCurrentVal = static_cast<int16_t>(frame.getUInt16BE(6));
    m_evParams.maxCurrent = maxCurrentVal * 0.1f;

    emit evParametersUpdated(m_evParams);

    LOG_DEBUG(MODULE_NAME, QString("EV Params: Target=%1V/%2A, Max=%3V/%4A")
              .arg(m_evParams.targetVoltage)
              .arg(m_evParams.targetCurrent)
              .arg(m_evParams.maxVoltage)
              .arg(m_evParams.maxCurrent));
}

void SECCController::handleCCSEVParam2(const CanFrame& frame) {
    // Bytes 0-1: Maximum power (10W resolution)
    m_evParams.maxPower = frame.getUInt16BE(0) * 10.0f;

    // Bytes 2-3: Energy capacity (10Wh resolution)
    m_evParams.energyCapacity = frame.getUInt16BE(2) * 10.0f;

    // Bytes 4-5: Energy request (10Wh resolution)
    m_evParams.energyRequest = frame.getUInt16BE(4) * 10.0f;

    // Bytes 6-7: Remaining time to bulk SOC
    // (not stored in current struct)

    emit evParametersUpdated(m_evParams);
}

void SECCController::handleCCSEVParam3(const CanFrame& frame) {
    // Selected protocol
    uint8_t selectedProtocol = frame.byte(0) & 0x07;

    if (selectedProtocol == 1) {
        m_currentProtocol = SECC::Protocol::CCS;  // DIN
        emit protocolDetected(m_currentProtocol);
    } else if (selectedProtocol == 2) {
        m_currentProtocol = SECC::Protocol::CCS;  // ISO
        emit protocolDetected(m_currentProtocol);
    }
}

// ============================================================================
// CHAdeMO Message Handling
// ============================================================================

void SECCController::handleCHAdeMOStatus(const CanFrame& frame) {
    // Byte 0: Protocol + operation status
    // uint8_t protocolNum = frame.byte(0) & 0x0F;  // Reserved for future use
    m_seccInOperation = ((frame.byte(0) >> 4) & 0x03) > 0;

    // Byte 1: PD status
    SECC::PDStatus newPdStatus = static_cast<SECC::PDStatus>((frame.byte(1) >> 0) & 0x03);

    // Byte 2: Charging message ID
    SECC::ChargingMessageID newMsgId = static_cast<SECC::ChargingMessageID>(frame.byte(2) & 0x7F);

    // Byte 3: CHAdeMO error code
    uint8_t chademoError = frame.byte(3) & 0x1F;

    // Byte 4: EV CHAdeMO version (reserved for future use)
    // Byte 5: Charging error code
    m_chargingErrorCode = frame.byte(5);

    // Check for status changes
    if (newPdStatus != m_pdStatus) {
        SECC::PDStatus oldStatus = m_pdStatus;
        m_pdStatus = newPdStatus;
        emit pdStatusChanged(m_pdStatus);

        if (oldStatus == SECC::PDStatus::Unplug && newPdStatus != SECC::PDStatus::Unplug) {
            m_currentProtocol = SECC::Protocol::CHAdeMO;
            emit protocolDetected(m_currentProtocol);
            LOG_INFO(MODULE_NAME, "EV Connected (CHAdeMO)");
            emit evConnected();
        } else if (oldStatus != SECC::PDStatus::Unplug && newPdStatus == SECC::PDStatus::Unplug) {
            LOG_INFO(MODULE_NAME, "EV Disconnected (CHAdeMO)");
            emit evDisconnected();
        }
    }

    if (newMsgId != m_currentMessageId) {
        m_currentMessageId = newMsgId;
        emit messageIdChanged(m_currentMessageId);
    }

    if (chademoError != 0) {
        emit errorOccurred(chademoError, QString("CHAdeMO error: %1").arg(chademoError));
    }
}

void SECCController::handleCHAdeMOEVStatus(const CanFrame& frame) {
    // Byte 0: EV Ready + error code
    m_evParams.evReady = (frame.byte(0) & 0x01) != 0;

    // Byte 2: Flags
    // Byte 3: Max charging time by 10 sec
    // Byte 4: Max charging time by min

    // Byte 5: Current SOC
    m_evParams.soc = frame.byte(5);

    // Bytes 6-7: Remaining time to full SOC
    m_evParams.remainingTime = frame.getUInt16BE(6);

    emit evParametersUpdated(m_evParams);
}

void SECCController::handleCHAdeMOEVParam1(const CanFrame& frame) {
    // Bytes 0-1: Target voltage (0.1V resolution)
    m_evParams.targetVoltage = frame.getUInt16BE(0) * 0.1f;

    // Bytes 2-3: Target current (0.1A resolution, signed)
    int16_t currentVal = static_cast<int16_t>(frame.getUInt16BE(2));
    m_evParams.targetCurrent = currentVal * 0.1f;

    // Bytes 4-5: Maximum voltage (0.1V resolution)
    m_evParams.maxVoltage = frame.getUInt16BE(4) * 0.1f;

    // Bytes 6-7: Maximum current (0.1A resolution, signed)
    int16_t maxCurrentVal = static_cast<int16_t>(frame.getUInt16BE(6));
    m_evParams.maxCurrent = maxCurrentVal * 0.1f;

    emit evParametersUpdated(m_evParams);
}

void SECCController::handleCHAdeMOEVParam2(const CanFrame& frame) {
    Q_UNUSED(frame);
    // Additional CHAdeMO parameters
    // Minimum charge current, minimum battery voltage, total capacity
    // (Implementation depends on specific requirements)
}

} // namespace Charger
