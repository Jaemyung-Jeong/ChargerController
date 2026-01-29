#ifndef RELAYCONTROLLER_H
#define RELAYCONTROLLER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <array>

namespace Charger {

// Relay index definitions (based on CCB ES1 board)
enum class RelayIndex : int {
    RESERVE3 = 0,
    RESERVE2 = 1,
    RESERVE1 = 2,
    OUTPUT_12V = 3,
    RESERVE0 = 4,
    LED_B = 5,
    LED_G = 6,
    LED_R = 7,
    RESET_RELAY = 8,
    OUTPUT_RELAY = 9,  // 출력릴레이 - auto control during charging
    MC = 10,           // Main Contactor
    RELAY_COUNT = 11
};

struct RelayInfo {
    QString name;
    int gpioPin;
    bool state;
    bool autoControl;  // If true, controlled automatically by system
};

class RelayController : public QObject {
    Q_OBJECT

public:
    explicit RelayController(QObject* parent = nullptr);
    ~RelayController();

    // Initialize GPIO
    bool initialize();

    // Manual relay control
    bool setRelayState(int relayIndex, bool on);
    bool setRelayState(RelayIndex relay, bool on);
    bool getRelayState(int relayIndex) const;
    bool getRelayState(RelayIndex relay) const;

    // Get relay info
    QString getRelayName(int relayIndex) const;
    int getRelayCount() const { return static_cast<int>(RelayIndex::RELAY_COUNT); }

    // Auto control for output relay
    void setOutputRelayAutoControl(bool enable);
    bool isOutputRelayAutoControl() const { return m_outputRelayAutoControl; }

    // Called by ChargerStateMachine
    void onChargingStateChanged(bool charging);
    void onManualOutputChanged(bool outputOn);

    // All relays off
    void allOff();

signals:
    void relayStateChanged(int relayIndex, bool state);
    void errorOccurred(const QString& error);

private:
    bool setRelayStateInternal(int relayIndex, bool on);
    bool exportGpio(int pin);
    bool unexportGpio(int pin);
    bool setGpioDirection(int pin, bool output);
    bool writeGpio(int pin, bool value);
    bool readGpio(int pin, bool& value);

    std::array<RelayInfo, 11> m_relays;
    bool m_initialized = false;
    bool m_outputRelayAutoControl = true;  // Default: auto control enabled
    bool m_simulationMode = false;  // For testing without GPIO hardware

    // GPIO base path
    static constexpr const char* GPIO_PATH = "/sys/class/gpio";
};

} // namespace Charger

#endif // RELAYCONTROLLER_H
