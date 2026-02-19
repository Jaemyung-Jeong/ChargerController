#ifndef DIGITALINPUTCONTROLLER_H
#define DIGITALINPUTCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <array>
#include <QString>

namespace Charger {

// Digital Input index definitions (based on liben.h)
// These are Raspberry Pi CM4 GPIO pins (BCM numbering)
enum class DigitalInputIndex : int {
    EMERGENCY = 0,        // GPIO 17 - i_EMERGENCY (비상정지)
    RY_MC_STATE = 1,      // GPIO 25 - i_RY_MC_STATE (MC 릴레이 상태 피드백)
    RY_OUT_STATE = 2,     // GPIO 16 - i_RY_OUT_STATE (출력 릴레이 상태 피드백)
    USER_BUT2 = 3,        // GPIO 6  - i_USER_BUT2
    USER_BUT1 = 4,        // GPIO 23 - i_USER_BUT1
    RESVD0 = 5,           // GPIO 26 - i_RESVD0
    RESVD1 = 6,           // GPIO 27 - i_RESVD1
    INPUT_COUNT = 7
};

struct DigitalInputInfo {
    QString name;
    int gpioPin;        // Raspberry Pi BCM GPIO pin number
    bool state;         // true = active (shorted to GND), false = inactive
    bool lastState;
};

class DigitalInputController : public QObject {
    Q_OBJECT

public:
    explicit DigitalInputController(QObject* parent = nullptr);
    ~DigitalInputController();

    // Initialize GPIO
    bool initialize();

    // Start/Stop polling
    void start();
    void stop();

    // Get input state
    bool getInputState(int inputIndex) const;
    bool getInputState(DigitalInputIndex input) const;
    QString getInputName(int inputIndex) const;
    int getInputCount() const { return static_cast<int>(DigitalInputIndex::INPUT_COUNT); }

    // Check specific inputs
    bool isEmergencyActive() const;
    bool isMCRelayOn() const;
    bool isOutputRelayOn() const;

signals:
    void inputStateChanged(int inputIndex, bool active);
    void emergencyInputActivated();
    void emergencyInputDeactivated();
    void mcRelayStateChanged(bool on);
    void outputRelayStateChanged(bool on);

private slots:
    void onPollTimer();

private:
    bool exportGpio(int pin);
    bool unexportGpio(int pin);
    bool setGpioDirection(int pin, bool output);
    bool setGpioPullUp(int pin);
    bool readGpio(int pin, bool& value);

    std::array<DigitalInputInfo, 7> m_inputs;
    QTimer* m_pollTimer = nullptr;
    bool m_initialized = false;
    bool m_simulationMode = false;

    static constexpr int POLL_INTERVAL_MS = 50;  // 50ms polling
    static constexpr const char* GPIO_PATH = "/sys/class/gpio";
};

} // namespace Charger

#endif // DIGITALINPUTCONTROLLER_H
