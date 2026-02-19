#include "DigitalInputController.h"
#include "common/Logger.h"
#include <QFile>
#include <QTextStream>
#include <QDir>

namespace Charger {

static const QString MODULE_NAME = "DigitalInput";

// GPIO pin mapping from liben.h (Raspberry Pi CM4 BCM pins)
static const int DEFAULT_INPUT_GPIO_PINS[7] = {
    17,  // EMERGENCY (i_EMERGENCY)
    25,  // RY_MC_STATE (i_RY_MC_STATE) - MC Relay feedback
    16,  // RY_OUT_STATE (i_RY_OUT_STATE) - Output Relay feedback
    6,   // USER_BUT2 (i_USER_BUT2)
    23,  // USER_BUT1 (i_USER_BUT1)
    26,  // RESVD0 (i_RESVD0)
    27   // RESVD1 (i_RESVD1)
};

DigitalInputController::DigitalInputController(QObject* parent)
    : QObject(parent) {

    // Initialize input info
    m_inputs[0] = {"EMERGENCY", DEFAULT_INPUT_GPIO_PINS[0], false, false};
    m_inputs[1] = {"RY_MC_STATE", DEFAULT_INPUT_GPIO_PINS[1], false, false};
    m_inputs[2] = {"RY_OUT_STATE", DEFAULT_INPUT_GPIO_PINS[2], false, false};
    m_inputs[3] = {"USER_BUT2", DEFAULT_INPUT_GPIO_PINS[3], false, false};
    m_inputs[4] = {"USER_BUT1", DEFAULT_INPUT_GPIO_PINS[4], false, false};
    m_inputs[5] = {"RESVD0", DEFAULT_INPUT_GPIO_PINS[5], false, false};
    m_inputs[6] = {"RESVD1", DEFAULT_INPUT_GPIO_PINS[6], false, false};

    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &DigitalInputController::onPollTimer);

    LOG_INFO(MODULE_NAME, "DigitalInputController created");
}

DigitalInputController::~DigitalInputController() {
    stop();

    if (m_initialized && !m_simulationMode) {
        for (int i = 0; i < static_cast<int>(DigitalInputIndex::INPUT_COUNT); i++) {
            unexportGpio(m_inputs[i].gpioPin);
        }
    }
}

bool DigitalInputController::initialize() {
    LOG_INFO(MODULE_NAME, "Initializing digital input controller...");

    // Check if GPIO is available
    QDir gpioDir(GPIO_PATH);
    if (!gpioDir.exists()) {
        LOG_WARNING(MODULE_NAME, "GPIO sysfs not available, running in simulation mode");
        m_simulationMode = true;
        m_initialized = true;
        return true;
    }

    // Export and configure all GPIO pins as inputs
    for (int i = 0; i < static_cast<int>(DigitalInputIndex::INPUT_COUNT); i++) {
        int pin = m_inputs[i].gpioPin;

        if (!exportGpio(pin)) {
            LOG_WARNING(MODULE_NAME, QString("Failed to export GPIO %1, may already be exported").arg(pin));
        }

        if (!setGpioDirection(pin, false)) {  // false = input
            LOG_ERROR(MODULE_NAME, QString("Failed to set GPIO %1 as input").arg(pin));
            m_simulationMode = true;
            break;
        }

        // Enable pull-up resistor (input reads HIGH when open, LOW when shorted to GND)
        setGpioPullUp(pin);

        m_inputs[i].state = false;
        m_inputs[i].lastState = false;
    }

    if (m_simulationMode) {
        LOG_WARNING(MODULE_NAME, "Running in simulation mode (no actual GPIO input)");
    } else {
        LOG_INFO(MODULE_NAME, "GPIO input initialization complete");
    }

    m_initialized = true;
    return true;
}

void DigitalInputController::start() {
    if (!m_initialized) {
        LOG_ERROR(MODULE_NAME, "Cannot start - not initialized");
        return;
    }

    LOG_INFO(MODULE_NAME, QString("Starting input polling every %1ms").arg(POLL_INTERVAL_MS));
    m_pollTimer->start(POLL_INTERVAL_MS);
}

void DigitalInputController::stop() {
    m_pollTimer->stop();
    LOG_INFO(MODULE_NAME, "Input polling stopped");
}

bool DigitalInputController::getInputState(int inputIndex) const {
    if (inputIndex < 0 || inputIndex >= static_cast<int>(DigitalInputIndex::INPUT_COUNT)) {
        return false;
    }
    return m_inputs[inputIndex].state;
}

bool DigitalInputController::getInputState(DigitalInputIndex input) const {
    return getInputState(static_cast<int>(input));
}

QString DigitalInputController::getInputName(int inputIndex) const {
    if (inputIndex < 0 || inputIndex >= static_cast<int>(DigitalInputIndex::INPUT_COUNT)) {
        return "Unknown";
    }
    return m_inputs[inputIndex].name;
}

bool DigitalInputController::isEmergencyActive() const {
    return getInputState(DigitalInputIndex::EMERGENCY);
}

bool DigitalInputController::isMCRelayOn() const {
    return getInputState(DigitalInputIndex::RY_MC_STATE);
}

bool DigitalInputController::isOutputRelayOn() const {
    return getInputState(DigitalInputIndex::RY_OUT_STATE);
}

void DigitalInputController::onPollTimer() {
    for (int i = 0; i < static_cast<int>(DigitalInputIndex::INPUT_COUNT); i++) {
        bool currentState = false;

        if (m_simulationMode) {
            // In simulation mode, state doesn't change unless externally set
            currentState = m_inputs[i].state;
        } else {
            bool gpioValue = true;  // Default HIGH (inactive)
            if (readGpio(m_inputs[i].gpioPin, gpioValue)) {
                // Active LOW: GPIO LOW (false) means input is active (shorted to GND)
                currentState = !gpioValue;
            }
        }

        // Check for state change
        if (currentState != m_inputs[i].lastState) {
            m_inputs[i].state = currentState;
            m_inputs[i].lastState = currentState;

            LOG_INFO(MODULE_NAME, QString("Input %1 (%2) -> %3")
                     .arg(i).arg(m_inputs[i].name).arg(currentState ? "ACTIVE" : "INACTIVE"));

            emit inputStateChanged(i, currentState);

            // Special handling for emergency input
            if (i == static_cast<int>(DigitalInputIndex::EMERGENCY)) {
                if (currentState) {
                    LOG_WARNING(MODULE_NAME, "!!! EMERGENCY INPUT ACTIVATED !!!");
                    emit emergencyInputActivated();
                } else {
                    LOG_INFO(MODULE_NAME, "Emergency input deactivated");
                    emit emergencyInputDeactivated();
                }
            }

            // Special handling for MC relay state feedback
            if (i == static_cast<int>(DigitalInputIndex::RY_MC_STATE)) {
                LOG_INFO(MODULE_NAME, QString("MC Relay feedback: %1").arg(currentState ? "ON" : "OFF"));
                emit mcRelayStateChanged(currentState);
            }

            // Special handling for output relay state feedback
            if (i == static_cast<int>(DigitalInputIndex::RY_OUT_STATE)) {
                LOG_INFO(MODULE_NAME, QString("Output Relay feedback: %1").arg(currentState ? "ON" : "OFF"));
                emit outputRelayStateChanged(currentState);
            }
        }
    }
}

// GPIO sysfs operations
bool DigitalInputController::exportGpio(int pin) {
    QFile exportFile(QString("%1/export").arg(GPIO_PATH));
    if (!exportFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&exportFile);
    stream << pin;
    exportFile.close();
    return true;
}

bool DigitalInputController::unexportGpio(int pin) {
    QFile unexportFile(QString("%1/unexport").arg(GPIO_PATH));
    if (!unexportFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&unexportFile);
    stream << pin;
    unexportFile.close();
    return true;
}

bool DigitalInputController::setGpioDirection(int pin, bool output) {
    QFile directionFile(QString("%1/gpio%2/direction").arg(GPIO_PATH).arg(pin));
    if (!directionFile.open(QIODevice::WriteOnly)) {
        return false;
    }
    QTextStream stream(&directionFile);
    stream << (output ? "out" : "in");
    directionFile.close();
    return true;
}

bool DigitalInputController::setGpioPullUp(int pin) {
    // Note: Setting pull-up/pull-down via sysfs is not directly supported
    // On Raspberry Pi, you need to use /boot/config.txt or device tree overlays
    // Or use the gpio command: gpio -g mode <pin> up
    // For now, we assume hardware has pull-ups or external pull-ups are used
    Q_UNUSED(pin);
    return true;
}

bool DigitalInputController::readGpio(int pin, bool& value) {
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
