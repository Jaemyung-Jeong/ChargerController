#include "PowerModuleController.h"
#include "common/Logger.h"
#include <QDateTime>
#include <cmath>

namespace Charger {

static const QString MODULE_NAME = "PowerModule";

PowerModuleController::PowerModuleController(CanManager* canManager, QObject* parent)
    : QObject(parent), m_canManager(canManager) {

    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &PowerModuleController::onPollTimer);

    m_timeoutTimer = new QTimer(this);
    connect(m_timeoutTimer, &QTimer::timeout, this, &PowerModuleController::onTimeoutCheck);

    // Initialize modules to poll (addresses 0x00-0x3F for power modules)
    for (uint8_t addr = 0; addr <= 63; ++addr) {
        m_modulesToPoll.append(addr);
    }

    // Register CAN callback for power module responses
    if (m_canManager) {
        m_canManager->registerCallbackRange(
            CanInterface::CAN0_POWER_MODULE,
            0x00000000, 0x1FFFFFFF,  // All extended frames
            [this](const CanFrame& frame) {
                handleCanFrame(frame);
            }
        );
    }

    LOG_INFO(MODULE_NAME, "PowerModuleController initialized");
}

PowerModuleController::~PowerModuleController() {
    stop();
}

void PowerModuleController::start() {
    LOG_INFO(MODULE_NAME, "Starting power module communication");
    m_pollTimer->start(POLL_INTERVAL_MS);
    m_timeoutTimer->start(TIMEOUT_CHECK_MS);
}

void PowerModuleController::stop() {
    LOG_INFO(MODULE_NAME, "Stopping power module communication");
    m_pollTimer->stop();
    m_timeoutTimer->stop();
}

CanFrame PowerModuleController::buildTxFrame(uint8_t dstAddr, uint8_t srcAddr) {
    uint32_t id = CanFrame::buildPowerModuleId(
        PowerModule::PROTNO,    // Protocol number
        true,                    // Point-to-point
        dstAddr,                 // Destination address
        srcAddr,                 // Source address
        0                        // Group
    );

    CanFrame frame(id, true);  // Extended frame
    return frame;
}

bool PowerModuleController::sendSetCommand(uint8_t moduleAddr, PowerModule::Register reg, uint32_t value) {
    CanFrame frame = buildTxFrame(moduleAddr);

    // Set command format: 03 00 REG_H REG_L VALUE[4]
    frame.setByte(0, PowerModule::FUNC_SET_PARAM);
    frame.setByte(1, 0x00);
    frame.setUInt16BE(2, static_cast<uint16_t>(reg));
    frame.setUInt32BE(4, value);

    LOG_DEBUG(MODULE_NAME, QString("Set command to 0x%1, reg=0x%2, value=0x%3")
              .arg(moduleAddr, 2, 16, QChar('0'))
              .arg(static_cast<uint16_t>(reg), 4, 16, QChar('0'))
              .arg(value, 8, 16, QChar('0')));

    return m_canManager->sendFrame(CanInterface::CAN0_POWER_MODULE, frame);
}

bool PowerModuleController::sendSetCommandFloat(uint8_t moduleAddr, PowerModule::Register reg, float value) {
    CanFrame frame = buildTxFrame(moduleAddr);

    // Set command format: 03 00 REG_H REG_L FLOAT[4]
    frame.setByte(0, PowerModule::FUNC_SET_PARAM);
    frame.setByte(1, 0x00);
    frame.setUInt16BE(2, static_cast<uint16_t>(reg));
    frame.setFloatBE(4, value);

    LOG_DEBUG(MODULE_NAME, QString("Set command to 0x%1, reg=0x%2, value=%3")
              .arg(moduleAddr, 2, 16, QChar('0'))
              .arg(static_cast<uint16_t>(reg), 4, 16, QChar('0'))
              .arg(value));

    return m_canManager->sendFrame(CanInterface::CAN0_POWER_MODULE, frame);
}

bool PowerModuleController::sendReadCommand(uint8_t moduleAddr, PowerModule::Register reg) {
    CanFrame frame = buildTxFrame(moduleAddr);

    // Read command format: 10 00 REG_H REG_L 00 00 00 00
    frame.setByte(0, PowerModule::FUNC_READ_DATA);
    frame.setByte(1, 0x00);
    frame.setUInt16BE(2, static_cast<uint16_t>(reg));
    frame.setUInt32BE(4, 0x00000000);

    return m_canManager->sendFrame(CanInterface::CAN0_POWER_MODULE, frame);
}

bool PowerModuleController::setOutputVoltage(float voltage, uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Setting output voltage to %1V for module 0x%2")
             .arg(voltage).arg(moduleAddr, 2, 16, QChar('0')));

    voltage = qBound(PowerModule::MIN_VOLTAGE, voltage, PowerModule::MAX_VOLTAGE);
    return sendSetCommandFloat(moduleAddr, PowerModule::Register::SET_OUTPUT_VOLTAGE, voltage);
}

bool PowerModuleController::setCurrentLimit(float currentRatio, uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Setting current limit ratio to %1 for module 0x%2")
             .arg(currentRatio).arg(moduleAddr, 2, 16, QChar('0')));

    currentRatio = qBound(0.0f, currentRatio, 1.0f);
    return sendSetCommandFloat(moduleAddr, PowerModule::Register::SET_CURRENT_LIMIT, currentRatio);
}

bool PowerModuleController::setModuleOn(uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Turning ON module 0x%1").arg(moduleAddr, 2, 16, QChar('0')));

    // Start up: 03 00 00 30 00 00 00 00
    return sendSetCommand(moduleAddr, PowerModule::Register::SET_ON_OFF, 0x00000000);
}

bool PowerModuleController::setModuleOff(uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Turning OFF module 0x%1").arg(moduleAddr, 2, 16, QChar('0')));

    // Shut down: 03 00 00 30 00 01 00 00
    return sendSetCommand(moduleAddr, PowerModule::Register::SET_ON_OFF, 0x00010000);
}

bool PowerModuleController::resetOvervoltage(uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Resetting overvoltage for module 0x%1").arg(moduleAddr, 2, 16, QChar('0')));
    return sendSetCommand(moduleAddr, PowerModule::Register::SET_OV_RESET, 0x00010000);
}

bool PowerModuleController::resetShortCircuit(uint8_t moduleAddr) {
    LOG_INFO(MODULE_NAME, QString("Resetting short circuit for module 0x%1").arg(moduleAddr, 2, 16, QChar('0')));
    return sendSetCommand(moduleAddr, PowerModule::Register::SET_SHORT_RESET, 0x00010000);
}

bool PowerModuleController::requestVoltage(uint8_t moduleAddr) {
    return sendReadCommand(moduleAddr, PowerModule::Register::GET_VOLTAGE);
}

bool PowerModuleController::requestCurrent(uint8_t moduleAddr) {
    return sendReadCommand(moduleAddr, PowerModule::Register::GET_CURRENT);
}

bool PowerModuleController::requestCurrentLimit(uint8_t moduleAddr) {
    return sendReadCommand(moduleAddr, PowerModule::Register::GET_CURRENT_LIMIT);
}

bool PowerModuleController::requestTemperature(uint8_t moduleAddr) {
    return sendReadCommand(moduleAddr, PowerModule::Register::GET_DC_BOARD_TEMP);
}

bool PowerModuleController::requestAlarmStatus(uint8_t moduleAddr) {
    return sendReadCommand(moduleAddr, PowerModule::Register::GET_ALARM_STATUS);
}

bool PowerModuleController::requestAllStatus(uint8_t moduleAddr) {
    requestVoltage(moduleAddr);
    requestCurrent(moduleAddr);
    requestTemperature(moduleAddr);
    requestAlarmStatus(moduleAddr);
    return true;
}

void PowerModuleController::handleCanFrame(const CanFrame& frame) {
    // Parse frame ID
    uint16_t protno;
    bool ptp;
    uint8_t dstAddr, srcAddr, group;
    frame.parsePowerModuleId(protno, ptp, dstAddr, srcAddr, group);

    // Check if it's from a power module
    if (protno != PowerModule::PROTNO) {
        return;
    }

    // Check if it's addressed to us
    if (dstAddr != PowerModule::CONTROLLER_ADDR) {
        return;
    }

    // Get module address from source
    uint8_t moduleAddr = srcAddr;

    // Update last response time
    m_lastResponseTime[moduleAddr] = QDateTime::currentMSecsSinceEpoch();

    // Check if module is newly online
    if (!m_moduleStatus.contains(moduleAddr)) {
        m_moduleStatus[moduleAddr] = PowerModuleStatus();
        m_moduleStatus[moduleAddr].moduleAddress = moduleAddr;
        emit moduleOnline(moduleAddr);
        LOG_INFO(MODULE_NAME, QString("Module 0x%1 online").arg(moduleAddr, 2, 16, QChar('0')));
    }

    m_moduleStatus[moduleAddr].isOnline = true;

    // Parse response
    uint8_t respType = frame.byte(0);
    uint8_t errorCode = frame.byte(1);
    uint16_t regAddr = frame.getUInt16BE(2);

    if (errorCode != PowerModule::RESP_OK) {
        LOG_WARNING(MODULE_NAME, QString("Module 0x%1 returned error 0x%2 for register 0x%3")
                    .arg(moduleAddr, 2, 16, QChar('0'))
                    .arg(errorCode, 2, 16, QChar('0'))
                    .arg(regAddr, 4, 16, QChar('0')));
        return;
    }

    PowerModuleStatus& status = m_moduleStatus[moduleAddr];

    // Parse data based on response type
    if (respType == PowerModule::RESP_FLOAT) {
        float value = frame.getFloatBE(4);

        switch (static_cast<PowerModule::Register>(regAddr)) {
            case PowerModule::Register::GET_VOLTAGE:
                status.outputVoltage = value;
                break;
            case PowerModule::Register::GET_CURRENT:
                status.outputCurrent = value;
                break;
            case PowerModule::Register::GET_CURRENT_LIMIT:
                status.currentLimit = value;
                break;
            case PowerModule::Register::GET_DC_BOARD_TEMP:
                status.dcBoardTemp = value;
                break;
            case PowerModule::Register::GET_AMBIENT_TEMP:
                status.ambientTemp = value;
                break;
            case PowerModule::Register::GET_AC_PHASE_A:
                status.inputVoltageA = value;
                break;
            case PowerModule::Register::GET_AC_PHASE_B:
                status.inputVoltageB = value;
                break;
            case PowerModule::Register::GET_AC_PHASE_C:
                status.inputVoltageC = value;
                break;
            default:
                break;
        }
    }
    else if (respType == PowerModule::RESP_INT) {
        uint32_t value = frame.getUInt32BE(4);

        switch (static_cast<PowerModule::Register>(regAddr)) {
            case PowerModule::Register::GET_ALARM_STATUS: {
                uint32_t prevAlarm = status.alarmStatus;
                status.alarmStatus = value;

                // Check DCDC on/off status (bit 22)
                status.isRunning = (value & PowerModule::ALARM_DCDC_OFF) == 0;

                // Check for new alarms
                uint32_t newAlarms = value & ~prevAlarm;
                if (newAlarms != 0) {
                    if (value & PowerModule::ALARM_MODULE_FAULT) {
                        emit moduleFault(moduleAddr, value);
                        LOG_ERROR(MODULE_NAME, QString("Module 0x%1 FAULT: 0x%2")
                                  .arg(moduleAddr, 2, 16, QChar('0'))
                                  .arg(value, 8, 16, QChar('0')));
                    } else {
                        emit moduleAlarm(moduleAddr, value);
                        LOG_WARNING(MODULE_NAME, QString("Module 0x%1 alarm: 0x%2")
                                    .arg(moduleAddr, 2, 16, QChar('0'))
                                    .arg(value, 8, 16, QChar('0')));
                    }
                }
                break;
            }
            case PowerModule::Register::GET_GROUP_ADDR: {
                status.groupNumber = (value >> 16) & 0xFF;
                status.moduleAddress = value & 0xFF;
                break;
            }
            default:
                break;
        }
    }

    emit moduleStatusUpdated(moduleAddr, status);
}

void PowerModuleController::onPollTimer() {
    if (m_modulesToPoll.isEmpty()) {
        return;
    }

    // Poll one module per timer tick
    uint8_t moduleAddr = m_modulesToPoll[m_pollIndex];

    // Request status from known online modules or scan for new ones
    if (m_moduleStatus.contains(moduleAddr) && m_moduleStatus[moduleAddr].isOnline) {
        // Request all status for online modules
        requestVoltage(moduleAddr);
        requestCurrent(moduleAddr);
        requestAlarmStatus(moduleAddr);
    } else {
        // Scan for new modules
        requestAlarmStatus(moduleAddr);
    }

    m_pollIndex = (m_pollIndex + 1) % m_modulesToPoll.size();
}

void PowerModuleController::onTimeoutCheck() {
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (auto it = m_moduleStatus.begin(); it != m_moduleStatus.end(); ++it) {
        uint8_t moduleAddr = it.key();
        PowerModuleStatus& status = it.value();

        if (status.isOnline) {
            qint64 lastTime = m_lastResponseTime.value(moduleAddr, 0);
            if (now - lastTime > MODULE_TIMEOUT_MS) {
                status.isOnline = false;
                emit moduleOffline(moduleAddr);
                LOG_WARNING(MODULE_NAME, QString("Module 0x%1 offline (timeout)")
                            .arg(moduleAddr, 2, 16, QChar('0')));
            }
        }
    }
}

PowerModuleStatus PowerModuleController::getModuleStatus(uint8_t moduleAddr) const {
    return m_moduleStatus.value(moduleAddr, PowerModuleStatus());
}

QList<uint8_t> PowerModuleController::getOnlineModules() const {
    QList<uint8_t> onlineList;
    for (auto it = m_moduleStatus.constBegin(); it != m_moduleStatus.constEnd(); ++it) {
        if (it.value().isOnline) {
            onlineList.append(it.key());
        }
    }
    return onlineList;
}

int PowerModuleController::getOnlineModuleCount() const {
    int count = 0;
    for (auto it = m_moduleStatus.constBegin(); it != m_moduleStatus.constEnd(); ++it) {
        if (it.value().isOnline) {
            ++count;
        }
    }
    return count;
}

float PowerModuleController::getTotalMaxCurrent() const {
    return getOnlineModuleCount() * PowerModule::RATED_CURRENT;
}

float PowerModuleController::getTotalMaxPower() const {
    return getOnlineModuleCount() * PowerModule::RATED_POWER;
}

} // namespace Charger
