#include "CanFrame.h"
#include <cstring>

namespace Charger {

CanFrame::CanFrame() : m_id(0), m_dataLen(0), m_extended(false) {
    std::memset(m_data, 0, sizeof(m_data));
}

CanFrame::CanFrame(uint32_t id, bool extended)
    : m_id(id), m_dataLen(0), m_extended(extended) {
    std::memset(m_data, 0, sizeof(m_data));
}

CanFrame::CanFrame(uint32_t id, const uint8_t* data, uint8_t len, bool extended)
    : m_id(id), m_extended(extended) {
    setData(data, len);
}

void CanFrame::setData(const uint8_t* data, uint8_t len) {
    m_dataLen = (len > 8) ? 8 : len;
    std::memcpy(m_data, data, m_dataLen);
    // Clear remaining bytes
    if (m_dataLen < 8) {
        std::memset(m_data + m_dataLen, 0, 8 - m_dataLen);
    }
}

void CanFrame::setData(const QByteArray& data) {
    m_dataLen = (data.size() > 8) ? 8 : data.size();
    std::memcpy(m_data, data.constData(), m_dataLen);
    if (m_dataLen < 8) {
        std::memset(m_data + m_dataLen, 0, 8 - m_dataLen);
    }
}

void CanFrame::setByte(int index, uint8_t value) {
    if (index >= 0 && index < 8) {
        m_data[index] = value;
        if (index >= m_dataLen) {
            m_dataLen = index + 1;
        }
    }
}

uint8_t CanFrame::byte(int index) const {
    if (index >= 0 && index < 8) {
        return m_data[index];
    }
    return 0;
}

void CanFrame::setUInt16BE(int offset, uint16_t value) {
    if (offset >= 0 && offset + 1 < 8) {
        m_data[offset] = (value >> 8) & 0xFF;
        m_data[offset + 1] = value & 0xFF;
        if (offset + 2 > m_dataLen) {
            m_dataLen = offset + 2;
        }
    }
}

uint16_t CanFrame::getUInt16BE(int offset) const {
    if (offset >= 0 && offset + 1 < 8) {
        return (static_cast<uint16_t>(m_data[offset]) << 8) |
               static_cast<uint16_t>(m_data[offset + 1]);
    }
    return 0;
}

void CanFrame::setUInt32BE(int offset, uint32_t value) {
    if (offset >= 0 && offset + 3 < 8) {
        m_data[offset] = (value >> 24) & 0xFF;
        m_data[offset + 1] = (value >> 16) & 0xFF;
        m_data[offset + 2] = (value >> 8) & 0xFF;
        m_data[offset + 3] = value & 0xFF;
        if (offset + 4 > m_dataLen) {
            m_dataLen = offset + 4;
        }
    }
}

uint32_t CanFrame::getUInt32BE(int offset) const {
    if (offset >= 0 && offset + 3 < 8) {
        return (static_cast<uint32_t>(m_data[offset]) << 24) |
               (static_cast<uint32_t>(m_data[offset + 1]) << 16) |
               (static_cast<uint32_t>(m_data[offset + 2]) << 8) |
               static_cast<uint32_t>(m_data[offset + 3]);
    }
    return 0;
}

void CanFrame::setFloatBE(int offset, float value) {
    if (offset >= 0 && offset + 3 < 8) {
        uint32_t intVal;
        std::memcpy(&intVal, &value, sizeof(float));
        setUInt32BE(offset, intVal);
    }
}

float CanFrame::getFloatBE(int offset) const {
    if (offset >= 0 && offset + 3 < 8) {
        uint32_t intVal = getUInt32BE(offset);
        float result;
        std::memcpy(&result, &intVal, sizeof(float));
        return result;
    }
    return 0.0f;
}

uint32_t CanFrame::buildPowerModuleId(uint16_t protno, bool ptp,
                                       uint8_t dstAddr, uint8_t srcAddr, uint8_t group) {
    // 29-bit frame identifier format:
    // Bit 28-20: PROTNO (9 bits)
    // Bit 19: PTP (1 bit)
    // Bit 18-11: DSTADDR (8 bits)
    // Bit 10-3: SRCADDR (8 bits)
    // Bit 2-0: Group (3 bits)

    uint32_t id = 0;
    id |= (static_cast<uint32_t>(protno & 0x1FF) << 20);
    id |= (static_cast<uint32_t>(ptp ? 1 : 0) << 19);
    id |= (static_cast<uint32_t>(dstAddr) << 11);
    id |= (static_cast<uint32_t>(srcAddr) << 3);
    id |= (static_cast<uint32_t>(group & 0x07));

    return id;
}

void CanFrame::parsePowerModuleId(uint16_t& protno, bool& ptp,
                                   uint8_t& dstAddr, uint8_t& srcAddr, uint8_t& group) const {
    protno = (m_id >> 20) & 0x1FF;
    ptp = ((m_id >> 19) & 0x01) != 0;
    dstAddr = (m_id >> 11) & 0xFF;
    srcAddr = (m_id >> 3) & 0xFF;
    group = m_id & 0x07;
}

QString CanFrame::toString() const {
    QString dataStr;
    for (int i = 0; i < m_dataLen; ++i) {
        dataStr += QString("%1 ").arg(m_data[i], 2, 16, QChar('0')).toUpper();
    }

    return QString("ID: 0x%1 [%2] Data(%3): %4")
            .arg(m_id, m_extended ? 8 : 3, 16, QChar('0')).toUpper()
            .arg(m_extended ? "EXT" : "STD")
            .arg(m_dataLen)
            .arg(dataStr.trimmed());
}

void CanFrame::clear() {
    m_id = 0;
    m_dataLen = 0;
    m_extended = false;
    std::memset(m_data, 0, sizeof(m_data));
}

} // namespace Charger
