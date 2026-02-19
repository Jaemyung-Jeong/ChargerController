#include "RelayController.h"
#include "common/Logger.h"
#include <QFile>
#include <QDir>

#ifdef Q_OS_LINUX
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <cerrno>
#endif

namespace Charger {

static const QString MODULE_NAME = "RelayController";

RelayController::RelayController(QObject* parent)
    : QObject(parent) {

    // Initialize relay info - MCP23017 pin mapping from liben.h
    m_relays[0] = {"OUTPUT_12V", 0, false, false};
    m_relays[1] = {"LED-R", 1, false, false};
    m_relays[2] = {"LED-G", 2, false, false};
    m_relays[3] = {"LED-B", 3, false, false};
    m_relays[4] = {"LED", 4, false, false};
    m_relays[5] = {"MC", 5, false, false};              // Main Contactor
    m_relays[6] = {"OUTPUT_RELAY", 6, false, true};     // Auto control
    m_relays[7] = {"RESET_RELAY", 7, false, false};
    m_relays[8] = {"RESERVE0", 8, false, false};
    m_relays[9] = {"RESERVE1", 9, false, false};
    m_relays[10] = {"RESERVE2", 10, false, false};

    LOG_INFO(MODULE_NAME, "RelayController created (MCP23017 I2C mode)");
}

RelayController::~RelayController() {
    // Turn off all relays
    if (m_initialized && !m_simulationMode) {
        allOff();
#ifdef Q_OS_LINUX
        if (m_i2cFd >= 0) {
            close(m_i2cFd);
            m_i2cFd = -1;
        }
#endif
    }
}

bool RelayController::initialize() {
    LOG_INFO(MODULE_NAME, "Initializing relay controller (MCP23017 via I2C)...");

#ifdef Q_OS_LINUX
    // Open I2C device
    m_i2cFd = open(I2C_DEV, O_RDWR);
    if (m_i2cFd < 0) {
        LOG_WARNING(MODULE_NAME, QString("Failed to open I2C device %1, running in simulation mode").arg(I2C_DEV));
        m_simulationMode = true;
        m_initialized = true;
        return true;
    }

    // Set I2C slave address (use I2C_SLAVE_FORCE in case device is already in use)
    if (ioctl(m_i2cFd, I2C_SLAVE_FORCE, MCP23017_ADDR) < 0) {
        LOG_WARNING(MODULE_NAME, QString("Failed to set I2C address 0x%1, running in simulation mode").arg(MCP23017_ADDR, 2, 16, QChar('0')));
        close(m_i2cFd);
        m_i2cFd = -1;
        m_simulationMode = true;
        m_initialized = true;
        return true;
    }

    LOG_INFO(MODULE_NAME, QString("I2C connected to MCP23017 at address 0x%1").arg(MCP23017_ADDR, 2, 16, QChar('0')));

    // Configure MCP23017 - Set pins 0-10 as outputs (IODIR bit 0 = output)
    // Port A (pins 0-7): All outputs = 0x00
    // Port B (pins 8-15): pins 8-10 outputs, 11-15 inputs = 0xE0
    if (!i2cWriteReg8(MCP23017_IODIRA, 0x00)) {
        LOG_ERROR(MODULE_NAME, "Failed to configure MCP23017 Port A direction");
        m_simulationMode = true;
    }

    if (!i2cWriteReg8(MCP23017_IODIRB, 0xE0)) {  // 0xE0 = 11100000 (pins 13-15 input for HW_VER)
        LOG_ERROR(MODULE_NAME, "Failed to configure MCP23017 Port B direction");
        m_simulationMode = true;
    }

    // Initialize all outputs to OFF
    m_olatA = 0x00;
    m_olatB = 0x00;
    i2cWriteReg8(MCP23017_OLATA, m_olatA);
    i2cWriteReg8(MCP23017_OLATB, m_olatB);

    for (int i = 0; i < static_cast<int>(RelayIndex::RELAY_COUNT); i++) {
        m_relays[i].state = false;
    }
#else
    LOG_WARNING(MODULE_NAME, "Not on Linux, running in simulation mode");
    m_simulationMode = true;
#endif

    if (m_simulationMode) {
        LOG_WARNING(MODULE_NAME, "Running in simulation mode (no actual I2C/MCP23017 control)");
    } else {
        LOG_INFO(MODULE_NAME, "MCP23017 I2C initialization complete");
    }

    m_initialized = true;
    return true;
}

bool RelayController::setRelayState(int relayIndex, bool on) {
    if (relayIndex < 0 || relayIndex >= static_cast<int>(RelayIndex::RELAY_COUNT)) {
        LOG_ERROR(MODULE_NAME, QString("Invalid relay index: %1").arg(relayIndex));
        return false;
    }

    if (!m_initialized) {
        LOG_ERROR(MODULE_NAME, "RelayController not initialized");
        return false;
    }

    // Check if this relay is under auto control and block manual control
    if (m_relays[relayIndex].autoControl && m_outputRelayAutoControl) {
        LOG_WARNING(MODULE_NAME, QString("Relay %1 is under auto control").arg(m_relays[relayIndex].name));
        return false;
    }

    return setRelayStateInternal(relayIndex, on);
}

bool RelayController::setRelayState(RelayIndex relay, bool on) {
    return setRelayState(static_cast<int>(relay), on);
}

bool RelayController::setRelayStateInternal(int relayIndex, bool on) {
    RelayInfo& relay = m_relays[relayIndex];

    if (m_simulationMode) {
        relay.state = on;
        LOG_INFO(MODULE_NAME, QString("[SIM] Relay %1 (%2) -> %3")
                 .arg(relayIndex).arg(relay.name).arg(on ? "ON" : "OFF"));
        emit relayStateChanged(relayIndex, on);
        return true;
    }

    if (mcpWritePin(relay.mcpPin, on)) {
        relay.state = on;
        LOG_INFO(MODULE_NAME, QString("Relay %1 (%2) -> %3")
                 .arg(relayIndex).arg(relay.name).arg(on ? "ON" : "OFF"));
        emit relayStateChanged(relayIndex, on);
        return true;
    }

    LOG_ERROR(MODULE_NAME, QString("Failed to set relay %1").arg(relay.name));
    return false;
}

bool RelayController::getRelayState(int relayIndex) const {
    if (relayIndex < 0 || relayIndex >= static_cast<int>(RelayIndex::RELAY_COUNT)) {
        return false;
    }
    return m_relays[relayIndex].state;
}

bool RelayController::getRelayState(RelayIndex relay) const {
    return getRelayState(static_cast<int>(relay));
}

QString RelayController::getRelayName(int relayIndex) const {
    if (relayIndex < 0 || relayIndex >= static_cast<int>(RelayIndex::RELAY_COUNT)) {
        return "Unknown";
    }
    return m_relays[relayIndex].name;
}

void RelayController::setOutputRelayAutoControl(bool enable) {
    m_outputRelayAutoControl = enable;
    LOG_INFO(MODULE_NAME, QString("Output relay auto control: %1").arg(enable ? "enabled" : "disabled"));
}

void RelayController::onChargingStateChanged(bool charging) {
    if (!m_outputRelayAutoControl) return;

    int outputRelayIndex = static_cast<int>(RelayIndex::OUTPUT_RELAY);

    if (charging) {
        LOG_INFO(MODULE_NAME, "Charging started - turning ON output relay");
        setRelayStateInternal(outputRelayIndex, true);
    } else {
        LOG_INFO(MODULE_NAME, "Charging stopped - turning OFF output relay");
        setRelayStateInternal(outputRelayIndex, false);
    }
}

void RelayController::onManualOutputChanged(bool outputOn) {
    if (!m_outputRelayAutoControl) return;

    int outputRelayIndex = static_cast<int>(RelayIndex::OUTPUT_RELAY);

    if (outputOn) {
        LOG_INFO(MODULE_NAME, "Manual output ON - turning ON output relay");
        setRelayStateInternal(outputRelayIndex, true);
    } else {
        LOG_INFO(MODULE_NAME, "Manual output OFF - turning OFF output relay");
        setRelayStateInternal(outputRelayIndex, false);
    }
}

void RelayController::allOff() {
    LOG_INFO(MODULE_NAME, "Turning off all relays");
    for (int i = 0; i < static_cast<int>(RelayIndex::RELAY_COUNT); i++) {
        setRelayStateInternal(i, false);
    }
}

// MCP23017 I2C operations
bool RelayController::mcpWritePin(int pin, bool value) {
#ifdef Q_OS_LINUX
    if (m_i2cFd < 0) return false;

    if (pin < 0 || pin > 15) return false;

    if (pin < 8) {
        // Port A
        if (value) {
            m_olatA |= (1 << pin);
        } else {
            m_olatA &= ~(1 << pin);
        }
        return i2cWriteReg8(MCP23017_OLATA, m_olatA);
    } else {
        // Port B
        int bit = pin - 8;
        if (value) {
            m_olatB |= (1 << bit);
        } else {
            m_olatB &= ~(1 << bit);
        }
        return i2cWriteReg8(MCP23017_OLATB, m_olatB);
    }
#else
    Q_UNUSED(pin);
    Q_UNUSED(value);
    return false;
#endif
}

bool RelayController::mcpReadPin(int pin, bool& value) {
#ifdef Q_OS_LINUX
    if (m_i2cFd < 0) return false;

    if (pin < 0 || pin > 15) return false;

    int regVal;
    if (pin < 8) {
        regVal = i2cReadReg8(MCP23017_GPIOA);
        if (regVal < 0) return false;
        value = (regVal >> pin) & 0x01;
    } else {
        int bit = pin - 8;
        regVal = i2cReadReg8(MCP23017_GPIOB);
        if (regVal < 0) return false;
        value = (regVal >> bit) & 0x01;
    }
    return true;
#else
    Q_UNUSED(pin);
    Q_UNUSED(value);
    return false;
#endif
}

bool RelayController::mcpSetDirection(int pin, bool output) {
    Q_UNUSED(pin);
    Q_UNUSED(output);
    // Direction is set during initialization
    return true;
}

int RelayController::i2cReadReg8(int reg) {
#ifdef Q_OS_LINUX
    if (m_i2cFd < 0) return -1;

    uint8_t regBuf = static_cast<uint8_t>(reg);
    if (write(m_i2cFd, &regBuf, 1) != 1) {
        return -1;
    }

    uint8_t data;
    if (read(m_i2cFd, &data, 1) != 1) {
        return -1;
    }

    return data;
#else
    Q_UNUSED(reg);
    return -1;
#endif
}

bool RelayController::i2cWriteReg8(int reg, uint8_t value) {
#ifdef Q_OS_LINUX
    if (m_i2cFd < 0) {
        LOG_ERROR(MODULE_NAME, "i2cWriteReg8: fd is invalid");
        return false;
    }

    uint8_t buf[2];
    buf[0] = static_cast<uint8_t>(reg);
    buf[1] = value;

    ssize_t ret = write(m_i2cFd, buf, 2);
    if (ret != 2) {
        LOG_ERROR(MODULE_NAME, QString("i2cWriteReg8: write failed, reg=0x%1, value=0x%2, ret=%3, errno=%4")
                  .arg(reg, 2, 16, QChar('0'))
                  .arg(value, 2, 16, QChar('0'))
                  .arg(ret)
                  .arg(errno));
        return false;
    }

    return true;
#else
    Q_UNUSED(reg);
    Q_UNUSED(value);
    return false;
#endif
}

} // namespace Charger
