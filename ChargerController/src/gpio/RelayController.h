#ifndef RELAYCONTROLLER_H
#define RELAYCONTROLLER_H

#include <QObject>
#include <QMap>
#include <QString>
#include <array>

namespace Charger {

// MCP23017 GPIO Expander pin definitions (from liben.h)
// These are NOT Raspberry Pi GPIO pins, but MCP23017 pins controlled via I2C
enum class RelayIndex : int {
    OUTPUT_12V = 0,     // GPIO_12V_OUT
    LED_R = 1,          // GPIO_LED_R
    LED_G = 2,          // GPIO_LED_G
    LED_B = 3,          // GPIO_LED_B
    LED = 4,            // GPIO_LED
    MC = 5,             // GPIO_RY_MC - Main Contactor
    OUTPUT_RELAY = 6,   // GPIO_RY_OUT - 출력릴레이
    RESET_RELAY = 7,    // GPIO_RY_RESET
    RESERVE0 = 8,       // GPIO_RSV_0
    RESERVE1 = 9,       // GPIO_RSV_1
    RESERVE2 = 10,      // GPIO_RSV_2
    RELAY_COUNT = 11
};

struct RelayInfo {
    QString name;
    int mcpPin;         // MCP23017 pin number (0-15)
    bool state;
    bool autoControl;   // If true, controlled automatically by system
};

class RelayController : public QObject {
    Q_OBJECT

public:
    explicit RelayController(QObject* parent = nullptr);
    ~RelayController();

    // Initialize I2C and MCP23017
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

    // MCP23017 I2C operations
    bool mcpWritePin(int pin, bool value);
    bool mcpReadPin(int pin, bool& value);
    bool mcpSetDirection(int pin, bool output);
    int i2cReadReg8(int reg);
    bool i2cWriteReg8(int reg, uint8_t value);

    std::array<RelayInfo, 11> m_relays;
    bool m_initialized = false;
    bool m_outputRelayAutoControl = true;
    bool m_simulationMode = false;

    int m_i2cFd = -1;
    uint8_t m_olatA = 0x00;  // Output latch for Port A (pins 0-7)
    uint8_t m_olatB = 0x00;  // Output latch for Port B (pins 8-15)

    // MCP23017 I2C configuration
    static constexpr const char* I2C_DEV = "/dev/i2c-1";
    static constexpr int MCP23017_ADDR = 0x27;  // I2C address (confirmed by i2cdetect)

    // MCP23017 registers
    static constexpr int MCP23017_IODIRA = 0x00;
    static constexpr int MCP23017_IODIRB = 0x01;
    static constexpr int MCP23017_GPIOA = 0x12;
    static constexpr int MCP23017_GPIOB = 0x13;
    static constexpr int MCP23017_OLATA = 0x14;
    static constexpr int MCP23017_OLATB = 0x15;
};

} // namespace Charger

#endif // RELAYCONTROLLER_H
