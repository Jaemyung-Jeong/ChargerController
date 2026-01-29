#ifndef CANFRAME_H
#define CANFRAME_H

#include <cstdint>
#include <cstring>
#include <QString>
#include <QByteArray>

namespace Charger {

class CanFrame {
public:
    CanFrame();
    CanFrame(uint32_t id, bool extended = false);
    CanFrame(uint32_t id, const uint8_t* data, uint8_t len, bool extended = false);

    // Frame ID
    void setId(uint32_t id) { m_id = id; }
    uint32_t id() const { return m_id; }

    // Extended frame flag
    void setExtended(bool extended) { m_extended = extended; }
    bool isExtended() const { return m_extended; }

    // Data
    void setData(const uint8_t* data, uint8_t len);
    void setData(const QByteArray& data);
    const uint8_t* data() const { return m_data; }
    uint8_t dataLength() const { return m_dataLen; }

    // Individual byte access
    void setByte(int index, uint8_t value);
    uint8_t byte(int index) const;

    // Multi-byte access (Big Endian)
    void setUInt16BE(int offset, uint16_t value);
    uint16_t getUInt16BE(int offset) const;

    void setUInt32BE(int offset, uint32_t value);
    uint32_t getUInt32BE(int offset) const;

    // Float conversion (IEEE 754)
    void setFloatBE(int offset, float value);
    float getFloatBE(int offset) const;

    // Power Module specific frame ID builder
    static uint32_t buildPowerModuleId(uint16_t protno, bool ptp,
                                        uint8_t dstAddr, uint8_t srcAddr, uint8_t group);

    // Parse Power Module frame ID
    void parsePowerModuleId(uint16_t& protno, bool& ptp,
                            uint8_t& dstAddr, uint8_t& srcAddr, uint8_t& group) const;

    // Utility
    QString toString() const;
    void clear();

private:
    uint32_t m_id = 0;
    uint8_t m_data[8] = {0};
    uint8_t m_dataLen = 0;
    bool m_extended = false;
};

} // namespace Charger

#endif // CANFRAME_H
