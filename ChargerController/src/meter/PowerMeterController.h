#ifndef POWERMETERCONTROLLER_H
#define POWERMETERCONTROLLER_H

#include <QObject>
#include <QTimer>
#include <QSerialPort>
#include <QByteArray>

namespace Charger {

// DJSF1352-RN Modbus Register Addresses
namespace PowerMeterReg {
    // Input Registers (Function Code 0x04) - Read Only
    constexpr uint16_t VOLTAGE_1 = 0x0000;        // Channel 1 Voltage (0.1V)
    constexpr uint16_t CURRENT_1 = 0x0002;        // Channel 1 Current (0.01A)
    constexpr uint16_t POWER_1 = 0x0004;          // Channel 1 Power (0.1W)
    constexpr uint16_t ENERGY_FWD_1 = 0x0006;     // Channel 1 Forward Energy (0.01kWh)
    constexpr uint16_t ENERGY_REV_1 = 0x0008;     // Channel 1 Reverse Energy (0.01kWh)

    constexpr uint16_t VOLTAGE_2 = 0x000A;        // Channel 2 Voltage (0.1V)
    constexpr uint16_t CURRENT_2 = 0x000C;        // Channel 2 Current (0.01A)
    constexpr uint16_t POWER_2 = 0x000E;          // Channel 2 Power (0.1W)
    constexpr uint16_t ENERGY_FWD_2 = 0x0010;     // Channel 2 Forward Energy (0.01kWh)
    constexpr uint16_t ENERGY_REV_2 = 0x0012;     // Channel 2 Reverse Energy (0.01kWh)

    constexpr uint16_t TOTAL_ENERGY_FWD = 0x0014; // Total Forward Energy (0.01kWh)
    constexpr uint16_t TOTAL_ENERGY_REV = 0x0016; // Total Reverse Energy (0.01kWh)
}

struct PowerMeterData {
    // Channel 1
    float voltage1 = 0.0f;      // V
    float current1 = 0.0f;      // A
    float power1 = 0.0f;        // W
    float energyFwd1 = 0.0f;    // kWh (forward)
    float energyRev1 = 0.0f;    // kWh (reverse)

    // Channel 2 (if available)
    float voltage2 = 0.0f;
    float current2 = 0.0f;
    float power2 = 0.0f;
    float energyFwd2 = 0.0f;
    float energyRev2 = 0.0f;

    // Total
    float totalEnergyFwd = 0.0f;
    float totalEnergyRev = 0.0f;

    bool isValid = false;
    qint64 lastUpdateTime = 0;
};

class PowerMeterController : public QObject {
    Q_OBJECT

public:
    explicit PowerMeterController(QObject* parent = nullptr);
    ~PowerMeterController();

    // Initialize serial port
    bool initialize(const QString& portName = "/dev/ttyUSB0",
                   int baudRate = 9600,
                   uint8_t slaveAddress = 1);

    // Start/Stop polling
    void start();
    void stop();

    // Get current data
    PowerMeterData getData() const { return m_data; }
    bool isConnected() const { return m_connected; }

    // Configuration
    void setSlaveAddress(uint8_t address) { m_slaveAddress = address; }
    void setPollingInterval(int ms) { m_pollingInterval = ms; }

    // Manual read
    void requestRead();

signals:
    void dataUpdated(const PowerMeterData& data);
    void connectionChanged(bool connected);
    void errorOccurred(const QString& error);

private slots:
    void onPollTimer();
    void onReadyRead();
    void onSerialError(QSerialPort::SerialPortError error);

private:
    // Modbus RTU functions
    QByteArray buildReadRequest(uint16_t startAddr, uint16_t count);
    bool parseResponse(const QByteArray& response);
    uint16_t calculateCRC(const QByteArray& data);

    // Helper functions
    float readFloat32(const QByteArray& data, int offset);
    uint32_t readUInt32(const QByteArray& data, int offset);
    int32_t readInt32(const QByteArray& data, int offset);

    QSerialPort* m_serialPort = nullptr;
    QTimer* m_pollTimer = nullptr;

    PowerMeterData m_data;
    uint8_t m_slaveAddress = 1;
    int m_pollingInterval = 1000;  // 1 second default
    bool m_connected = false;
    bool m_waitingResponse = false;

    QByteArray m_receiveBuffer;
    int m_expectedResponseLength = 0;
    int m_retryCount = 0;
    static constexpr int MAX_RETRIES = 3;
    static constexpr int RESPONSE_TIMEOUT_MS = 500;
};

} // namespace Charger

#endif // POWERMETERCONTROLLER_H
