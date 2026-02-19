#include "PowerMeterController.h"
#include "common/Logger.h"
#include <QDateTime>

namespace Charger {

static const QString MODULE_NAME = "PowerMeter";

PowerMeterController::PowerMeterController(QObject* parent)
    : QObject(parent) {

    m_serialPort = new QSerialPort(this);
    connect(m_serialPort, &QSerialPort::readyRead, this, &PowerMeterController::onReadyRead);
    connect(m_serialPort, &QSerialPort::errorOccurred, this, &PowerMeterController::onSerialError);

    m_pollTimer = new QTimer(this);
    connect(m_pollTimer, &QTimer::timeout, this, &PowerMeterController::onPollTimer);

    LOG_INFO(MODULE_NAME, "PowerMeterController created");
}

PowerMeterController::~PowerMeterController() {
    stop();
    if (m_serialPort->isOpen()) {
        m_serialPort->close();
    }
}

bool PowerMeterController::initialize(const QString& portName, int baudRate, uint8_t slaveAddress) {
    LOG_INFO(MODULE_NAME, QString("Initializing: port=%1, baud=%2, addr=%3")
             .arg(portName).arg(baudRate).arg(slaveAddress));

    m_slaveAddress = slaveAddress;

    m_serialPort->setPortName(portName);
    m_serialPort->setBaudRate(baudRate);
    m_serialPort->setDataBits(QSerialPort::Data8);
    m_serialPort->setParity(QSerialPort::NoParity);
    m_serialPort->setStopBits(QSerialPort::OneStop);
    m_serialPort->setFlowControl(QSerialPort::NoFlowControl);

    if (!m_serialPort->open(QIODevice::ReadWrite)) {
        LOG_ERROR(MODULE_NAME, QString("Failed to open serial port: %1").arg(m_serialPort->errorString()));
        emit errorOccurred(QString("Failed to open %1: %2").arg(portName).arg(m_serialPort->errorString()));
        return false;
    }

    LOG_INFO(MODULE_NAME, "Serial port opened successfully");
    return true;
}

void PowerMeterController::start() {
    if (!m_serialPort->isOpen()) {
        LOG_ERROR(MODULE_NAME, "Cannot start - serial port not open");
        return;
    }

    LOG_INFO(MODULE_NAME, QString("Starting polling every %1ms").arg(m_pollingInterval));
    m_pollTimer->start(m_pollingInterval);

    // Initial read
    requestRead();
}

void PowerMeterController::stop() {
    m_pollTimer->stop();
    LOG_INFO(MODULE_NAME, "Polling stopped");
}

void PowerMeterController::requestRead() {
    if (!m_serialPort->isOpen() || m_waitingResponse) {
        return;
    }

    // Read all registers from 0x0000, count depends on meter model
    // DJSF1352-RN: Read 20 registers (voltage, current, power, energy for both channels + total)
    QByteArray request = buildReadRequest(0x0000, 20);

    m_receiveBuffer.clear();
    m_expectedResponseLength = 5 + 20 * 2;  // addr(1) + func(1) + byteCount(1) + data(40) + crc(2)
    m_waitingResponse = true;

    m_serialPort->write(request);

    LOG_DEBUG(MODULE_NAME, QString("Sent read request: %1").arg(QString(request.toHex(' '))));
}

void PowerMeterController::onPollTimer() {
    if (m_waitingResponse) {
        m_retryCount++;
        if (m_retryCount >= MAX_RETRIES) {
            LOG_WARNING(MODULE_NAME, "Response timeout, meter may be disconnected");
            m_waitingResponse = false;
            m_retryCount = 0;

            if (m_connected) {
                m_connected = false;
                m_data.isValid = false;
                emit connectionChanged(false);
            }
        }
        return;
    }

    requestRead();
}

void PowerMeterController::onReadyRead() {
    m_receiveBuffer.append(m_serialPort->readAll());

    // Check if we have complete response
    if (m_receiveBuffer.size() >= m_expectedResponseLength) {
        m_waitingResponse = false;
        m_retryCount = 0;

        if (parseResponse(m_receiveBuffer)) {
            m_data.isValid = true;
            m_data.lastUpdateTime = QDateTime::currentMSecsSinceEpoch();

            if (!m_connected) {
                m_connected = true;
                emit connectionChanged(true);
                LOG_INFO(MODULE_NAME, "Power meter connected");
            }

            emit dataUpdated(m_data);

            LOG_DEBUG(MODULE_NAME, QString("Data: V=%.1fV, I=%.2fA, P=%.1fW, E=%.2fkWh")
                     .arg(m_data.voltage1).arg(m_data.current1)
                     .arg(m_data.power1).arg(m_data.energyFwd1));
        } else {
            LOG_WARNING(MODULE_NAME, "Failed to parse response");
        }

        m_receiveBuffer.clear();
    }
}

void PowerMeterController::onSerialError(QSerialPort::SerialPortError error) {
    if (error == QSerialPort::NoError) return;

    LOG_ERROR(MODULE_NAME, QString("Serial error: %1").arg(m_serialPort->errorString()));
    emit errorOccurred(m_serialPort->errorString());

    if (m_connected) {
        m_connected = false;
        m_data.isValid = false;
        emit connectionChanged(false);
    }
}

QByteArray PowerMeterController::buildReadRequest(uint16_t startAddr, uint16_t count) {
    QByteArray request;
    request.append(static_cast<char>(m_slaveAddress));  // Slave address
    request.append(static_cast<char>(0x03));            // Function code: Read Holding Registers
    request.append(static_cast<char>(startAddr >> 8));  // Start address high
    request.append(static_cast<char>(startAddr & 0xFF)); // Start address low
    request.append(static_cast<char>(count >> 8));      // Register count high
    request.append(static_cast<char>(count & 0xFF));    // Register count low

    // Calculate and append CRC
    uint16_t crc = calculateCRC(request);
    request.append(static_cast<char>(crc & 0xFF));      // CRC low
    request.append(static_cast<char>(crc >> 8));        // CRC high

    return request;
}

bool PowerMeterController::parseResponse(const QByteArray& response) {
    if (response.size() < 5) {
        LOG_WARNING(MODULE_NAME, "Response too short");
        return false;
    }

    // Check slave address
    if (static_cast<uint8_t>(response[0]) != m_slaveAddress) {
        LOG_WARNING(MODULE_NAME, "Wrong slave address in response");
        return false;
    }

    // Check function code
    uint8_t funcCode = static_cast<uint8_t>(response[1]);
    if (funcCode == 0x83) {  // Error response
        LOG_WARNING(MODULE_NAME, QString("Modbus error: 0x%1").arg(static_cast<uint8_t>(response[2]), 2, 16, QChar('0')));
        return false;
    }

    if (funcCode != 0x03) {
        LOG_WARNING(MODULE_NAME, "Unexpected function code");
        return false;
    }

    // Get byte count
    uint8_t byteCount = static_cast<uint8_t>(response[2]);
    if (response.size() < 3 + byteCount + 2) {
        LOG_WARNING(MODULE_NAME, "Incomplete response");
        return false;
    }

    // Verify CRC
    QByteArray dataWithoutCRC = response.left(3 + byteCount);
    uint16_t calculatedCRC = calculateCRC(dataWithoutCRC);
    uint16_t receivedCRC = static_cast<uint8_t>(response[3 + byteCount]) |
                          (static_cast<uint8_t>(response[4 + byteCount]) << 8);

    if (calculatedCRC != receivedCRC) {
        LOG_WARNING(MODULE_NAME, "CRC mismatch");
        return false;
    }

    // Parse data (starting from byte 3)
    // Register layout depends on meter configuration
    // Assuming standard DJSF1352-RN register map:
    // Each value is 2 registers (4 bytes) for 32-bit float or int

    QByteArray data = response.mid(3, byteCount);

    if (byteCount >= 40) {  // 20 registers * 2 bytes
        // Channel 1
        m_data.voltage1 = readFloat32(data, 0);        // 0x0000-0x0001
        m_data.current1 = readFloat32(data, 4);        // 0x0002-0x0003
        m_data.power1 = readFloat32(data, 8);          // 0x0004-0x0005
        m_data.energyFwd1 = readFloat32(data, 12);     // 0x0006-0x0007
        m_data.energyRev1 = readFloat32(data, 16);     // 0x0008-0x0009

        // Channel 2
        m_data.voltage2 = readFloat32(data, 20);       // 0x000A-0x000B
        m_data.current2 = readFloat32(data, 24);       // 0x000C-0x000D
        m_data.power2 = readFloat32(data, 28);         // 0x000E-0x000F
        m_data.energyFwd2 = readFloat32(data, 32);     // 0x0010-0x0011
        m_data.energyRev2 = readFloat32(data, 36);     // 0x0012-0x0013
    } else if (byteCount >= 20) {  // Single channel or fewer registers
        // Channel 1 only
        m_data.voltage1 = readFloat32(data, 0);
        m_data.current1 = readFloat32(data, 4);
        m_data.power1 = readFloat32(data, 8);
        m_data.energyFwd1 = readFloat32(data, 12);
        m_data.energyRev1 = readFloat32(data, 16);
    }

    // Total energy (if available)
    if (byteCount >= 48) {
        m_data.totalEnergyFwd = readFloat32(data, 40); // 0x0014-0x0015
        m_data.totalEnergyRev = readFloat32(data, 44); // 0x0016-0x0017
    } else {
        m_data.totalEnergyFwd = m_data.energyFwd1 + m_data.energyFwd2;
        m_data.totalEnergyRev = m_data.energyRev1 + m_data.energyRev2;
    }

    return true;
}

uint16_t PowerMeterController::calculateCRC(const QByteArray& data) {
    uint16_t crc = 0xFFFF;

    for (int i = 0; i < data.size(); i++) {
        crc ^= static_cast<uint8_t>(data[i]);
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }

    return crc;
}

float PowerMeterController::readFloat32(const QByteArray& data, int offset) {
    if (offset + 4 > data.size()) {
        return 0.0f;
    }

    // Modbus uses big-endian for registers, but float might be stored differently
    // Common formats: ABCD (big-endian), CDAB (mid-big-endian), DCBA (little-endian), BADC (mid-little-endian)
    // DJSF1352-RN typically uses CDAB format (register swap)

    uint32_t raw;
    // CDAB format (register swap / mid-big-endian)
    raw = (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 2])) << 24) |
          (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 3])) << 16) |
          (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 0])) << 8) |
          (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 1])));

    float value;
    memcpy(&value, &raw, sizeof(float));
    return value;
}

uint32_t PowerMeterController::readUInt32(const QByteArray& data, int offset) {
    if (offset + 4 > data.size()) {
        return 0;
    }

    // CDAB format
    return (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 2])) << 24) |
           (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 3])) << 16) |
           (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 0])) << 8) |
           (static_cast<uint32_t>(static_cast<uint8_t>(data[offset + 1])));
}

int32_t PowerMeterController::readInt32(const QByteArray& data, int offset) {
    return static_cast<int32_t>(readUInt32(data, offset));
}

} // namespace Charger
