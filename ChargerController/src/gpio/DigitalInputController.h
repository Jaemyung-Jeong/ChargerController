#ifndef DIGITALINPUTCONTROLLER_H
#define DIGITALINPUTCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <array>
#include <QString>

namespace Charger {

// Digital Input index definitions (based on CCB ES1 board INPUT section)
enum class DigitalInputIndex : int {
    RESERVE3 = 0,
    RESERVE2 = 1,
    RESERVE1 = 2,
    RESERVE0 = 3,
    EMERGENCY = 4,    // 이멀전시
    INPUT_COUNT = 5
};

struct DigitalInputInfo {
    QString name;
    int gpioPin;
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

    // Check if emergency input is active
    bool isEmergencyActive() const;

signals:
    void inputStateChanged(int inputIndex, bool active);
    void emergencyInputActivated();
    void emergencyInputDeactivated();

private slots:
    void onPollTimer();

private:
    bool exportGpio(int pin);
    bool unexportGpio(int pin);
    bool setGpioDirection(int pin, bool output);
    bool setGpioPullUp(int pin);
    bool readGpio(int pin, bool& value);

    std::array<DigitalInputInfo, 5> m_inputs;
    QTimer* m_pollTimer = nullptr;
    bool m_initialized = false;
    bool m_simulationMode = false;

    static constexpr int POLL_INTERVAL_MS = 50;  // 50ms polling
    static constexpr const char* GPIO_PATH = "/sys/class/gpio";
};

} // namespace Charger

#endif // DIGITALINPUTCONTROLLER_H
