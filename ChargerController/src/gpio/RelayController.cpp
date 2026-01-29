#include "RelayController.h"
#include "common/Logger.h"
#include <QFile>
#include <QTextStream>
#include <QDir>

namespace Charger {

static const QString MODULE_NAME = "RelayController";

// Default GPIO pin mapping for CCB ES1 board on Raspberry Pi
// These pins should be adjusted based on actual hardware wiring
static const int DEFAULT_GPIO_PINS[11] = {
    5,   // RESERVE3
    6,   // RESERVE2
    13,  // RESERVE1
    19,  // OUTPUT (12V)
    26,  // RESERVE0
    12,  // LED-B
    16,  // LED-G
    20,  // LED-R
    21,  // 리셋릴레이
    24,  // 출력릴레이 (OUTPUT_RELAY)
    25   // MC (Main Contactor)
};

RelayController::RelayController(QObject* parent)
    : QObject(parent) {

    // Initialize relay info
    m_relays[0] = {"RESERVE3", DEFAULT_GPIO_PINS[0], false, false};
    m_relays[1] = {"RESERVE2", DEFAULT_GPIO_PINS[1], false, false};
    m_relays[2] = {"RESERVE1", DEFAULT_GPIO_PINS[2], false, false};
    m_relays[3] = {"OUTPUT_12V", DEFAULT_GPIO_PINS[3], false, false};
    m_relays[4] = {"RESERVE0", DEFAULT_GPIO_PINS[4], false, false};
    m_relays[5] = {"LED-B", DEFAULT_GPIO_PINS[5], false, false};
    m_relays[6] = {"LED-G", DEFAULT_GPIO_PINS[6], false, false};
    m_relays[7] = {"LED-R", DEFAULT_GPIO_PINS[7], false, false};
    m_relays[8] = {"RESET_RELAY", DEFAULT_GPIO_PINS[8], false, false};
    m_relays[9] = {"OUTPUT_RELAY", DEFAULT_GPIO_PINS[9], false, true};  // Auto control
    m_relays[10] = {"MC", DEFAULT_GPIO_PINS[10], false, false};

    LOG_INFO(MODULE_NAME, "RelayController created");
}

RelayController::~RelayController() {
    // Turn off all relays and unexport GPIOs
    if (m_initialized && !m_simulationMode) {
        allOff();
        for (int i = 0; i < static_cast<int>(RelayIndex::RELAY_COUNT); i++) {
            unexportGpio(m_relays[i].gpioPin);
        }
    }
}

bool RelayController::initialize() {
    LOG_INFO(MODULE_NAME, "Initializing relay controller...");

    // Check if GPIO is available
    QDir gpioDir(GPIO_PATH);
    if (!gpioDir.exists()) {
        LOG_WARNING(MODULE_NAME, "GPIO sysfs not available, running in simulation mode");
        m_simulationMode = true;
        m_initialized = true;
        return true;
    }

    // Export and configure all GPIO pins
    for (int i = 0; i < static_cast<int>(RelayIndex::RELAY_COUNT); i++) {
        int pin = m_relays[i].gpioPin;

        if (!exportGpio(pin)) {
            LOG_WARNING(MODULE_NAME, QString("Failed to export GPIO %1, may already be exported").arg(pin));
        }

        if (!setGpioDirection(pin, true)) {
            LOG_ERROR(MODULE_NAME, QString("Failed to set GPIO %1 direction").arg(pin));
            m_simulationMode = true;
            break;
        }

        // Initialize to OFF state
        writeGpio(pin, false);
        m_relays[i].state = false;
    }

    if (m_simulationMode) {
        LOG_WARNING(MODULE_NAME, "Running in simulation mode (no actual GPIO control)");
    } else {
        LOG_INFO(MODULE_NAME, "GPIO initialization complete");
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

    if (writeGpio(relay.gpioPin, on)) {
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

// GPIO sysfs operations
bool RelayController::exportGpio(int pin) {
    QFile exportFile(QString("%1/export").arg(GPIO_PATH));
    if (!exportFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&exportFile);
    stream << pin;
    exportFile.close();
    return true;
}

bool RelayController::unexportGpio(int pin) {
    QFile unexportFile(QString("%1/unexport").arg(GPIO_PATH));
    if (!unexportFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&unexportFile);
    stream << pin;
    unexportFile.close();
    return true;
}

bool RelayController::setGpioDirection(int pin, bool output) {
    QFile directionFile(QString("%1/gpio%2/direction").arg(GPIO_PATH).arg(pin));
    if (!directionFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&directionFile);
    stream << (output ? "out" : "in");
    directionFile.close();
    return true;
}

bool RelayController::writeGpio(int pin, bool value) {
    QFile valueFile(QString("%1/gpio%2/value").arg(GPIO_PATH).arg(pin));
    if (!valueFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&valueFile);
    stream << (value ? "1" : "0");
    valueFile.close();
    return true;
}

bool RelayController::readGpio(int pin, bool& value) {
    QFile valueFile(QString("%1/gpio%2/value").arg(GPIO_PATH).arg(pin));
    if (!valueFile.open(QIODevice::ReadOnly)) {
        return false;
    }
    QTextStream stream(&valueFile);
    int val;
    stream >> val;
    value = (val != 0);
    valueFile.close();
    return true;
}

} // namespace Charger
