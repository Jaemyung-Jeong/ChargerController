#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <QString>
#include <QDateTime>

namespace Charger {

// ============================================================================
// CAN Interface Definitions
// ============================================================================
enum class CanInterface {
    CAN0_POWER_MODULE = 0,  // MXR100020 Power Module
    CAN1_SECC = 1           // DS_GQSE8821K Vehicle Communication
};

// ============================================================================
// Power Module (MXR100020) Definitions - Maxwell Protocol V1.50
// ============================================================================
namespace PowerModule {
    // CAN Configuration
    constexpr uint32_t CAN_BAUDRATE = 125000;  // 125 Kbps
    constexpr uint16_t PROTNO = 0x060;         // Protocol number
    constexpr uint8_t CONTROLLER_ADDR = 0xF0;  // Controller address
    constexpr uint8_t BROADCAST_ADDR = 0xFF;   // Broadcast address

    // Function codes
    constexpr uint8_t FUNC_SET_PARAM = 0x03;   // Set module parameters
    constexpr uint8_t FUNC_READ_DATA = 0x10;   // Read module data

    // Response types
    constexpr uint8_t RESP_FLOAT = 0x41;       // Floating point response
    constexpr uint8_t RESP_INT = 0x42;         // Integer response
    constexpr uint8_t RESP_OK = 0xF0;          // Normal response
    constexpr uint8_t RESP_FAIL = 0xF2;        // Failed response

    // Register addresses (Table 1)
    enum class Register : uint16_t {
        // Read registers
        GET_VOLTAGE = 0x0001,
        GET_CURRENT = 0x0002,
        GET_CURRENT_LIMIT = 0x0003,
        GET_DC_BOARD_TEMP = 0x0004,
        GET_INPUT_VOLTAGE = 0x0005,
        GET_PFC0_VOLTAGE = 0x0008,
        GET_PFC1_VOLTAGE = 0x000A,
        GET_AMBIENT_TEMP = 0x000B,
        GET_AC_PHASE_A = 0x000C,
        GET_AC_PHASE_B = 0x000D,
        GET_AC_PHASE_C = 0x000E,
        GET_PFC_BOARD_TEMP = 0x0010,
        GET_RATED_POWER = 0x0011,
        GET_RATED_CURRENT = 0x0012,

        // Set registers
        SET_ALTITUDE = 0x0017,
        SET_CURRENT_VALUE = 0x001B,
        SET_GROUP_NUMBER = 0x001E,
        SET_ADDR_MODE = 0x001F,
        SET_OUTPUT_POWER = 0x0020,
        SET_OUTPUT_VOLTAGE = 0x0021,
        SET_CURRENT_LIMIT = 0x0022,
        SET_VOLTAGE_UPPER = 0x0023,
        SET_ON_OFF = 0x0030,
        SET_OV_RESET = 0x0031,
        SET_OV_PROTECTION = 0x003E,

        // Status registers
        GET_ALARM_STATUS = 0x0040,
        GET_GROUP_ADDR = 0x0043,
        SET_SHORT_RESET = 0x0044,
        SET_INPUT_MODE = 0x0046,
        GET_INPUT_POWER = 0x0048,
        GET_ALTITUDE = 0x004A,
        GET_INPUT_MODE = 0x004B,
        GET_SERIAL_LOW = 0x0054,
        GET_SERIAL_HIGH = 0x0055,
        GET_DCDC_VERSION = 0x0056,
        GET_PFC_VERSION = 0x0057
    };

    // Module alarm status bits (Table 2)
    constexpr uint32_t ALARM_MODULE_FAULT = (1 << 0);
    constexpr uint32_t ALARM_MODULE_PROTECTION = (1 << 1);
    constexpr uint32_t ALARM_SCI_FAILURE = (1 << 3);
    constexpr uint32_t ALARM_INPUT_MODE_ERROR = (1 << 4);
    constexpr uint32_t ALARM_MODE_MISMATCH = (1 << 5);
    constexpr uint32_t ALARM_DCDC_OV = (1 << 7);
    constexpr uint32_t ALARM_PFC_ABNORMAL = (1 << 8);
    constexpr uint32_t ALARM_AC_OV = (1 << 9);
    constexpr uint32_t ALARM_AC_UV = (1 << 14);
    constexpr uint32_t ALARM_CAN_FAILURE = (1 << 16);
    constexpr uint32_t ALARM_CURRENT_IMBALANCE = (1 << 17);
    constexpr uint32_t ALARM_DCDC_OFF = (1 << 22);
    constexpr uint32_t ALARM_POWER_LIMIT = (1 << 23);
    constexpr uint32_t ALARM_TEMP_DERATING = (1 << 24);
    constexpr uint32_t ALARM_AC_POWER_LIMIT = (1 << 25);
    constexpr uint32_t ALARM_FAN_FAIL = (1 << 27);
    constexpr uint32_t ALARM_DCDC_SHORT = (1 << 28);
    constexpr uint32_t ALARM_OVER_TEMP = (1 << 30);
    constexpr uint32_t ALARM_DCDC_OUTPUT_OV = (1u << 31);

    // Module specifications
    constexpr float RATED_POWER = 20000.0f;      // 20kW
    constexpr float RATED_CURRENT = 20.0f;       // 20A (rated)
    constexpr float MAX_CURRENT = 67.0f;         // 67A (max)
    constexpr float MIN_VOLTAGE = 200.0f;        // 200V
    constexpr float MAX_VOLTAGE = 1000.0f;       // 1000V
}

// ============================================================================
// SECC (DS_GQSE8821K) Definitions - CCS/CHAdeMO Protocol
// ============================================================================
namespace SECC {
    // CAN Configuration
    constexpr uint32_t CAN_BAUDRATE = 500000;  // 500 Kbps

    // Protocol types
    enum class Protocol : uint8_t {
        CCS = 1,
        CHAdeMO = 2
    };

    // CCS CAN Message IDs (Controller -> SECC)
    namespace CCS_TX {
        constexpr uint32_t GC_ChargerRequest = 0x11000001;
        constexpr uint32_t GC_EVSEParam1 = 0x11000002;
        constexpr uint32_t GC_EVSEParam2 = 0x11000003;
        constexpr uint32_t GC_EVSEParam3 = 0x11000004;
        constexpr uint32_t GC_EVSEDateTime = 0x11000008;
        constexpr uint32_t GC_EVSEID1 = 0x11000009;
        constexpr uint32_t GC_EVSEID2 = 0x1100000A;
        constexpr uint32_t GC_EVSEID3 = 0x1100000B;
        constexpr uint32_t GC_EVSEID4 = 0x1100000C;
    }

    // CCS CAN Message IDs (SECC -> Controller)
    namespace CCS_RX {
        constexpr uint32_t GQ_Status = 0x11010001;
        constexpr uint32_t GQ_EVStatus = 0x11010002;
        constexpr uint32_t GQ_EVParam1 = 0x11010003;
        constexpr uint32_t GQ_EVParam2 = 0x11010004;
        constexpr uint32_t GQ_EVParam3 = 0x11010005;
        constexpr uint32_t GQ_EVCCID = 0x11010008;
    }

    // CHAdeMO CAN Message IDs (Controller -> SECC)
    namespace CHAdeMO_TX {
        constexpr uint32_t GC_ChargerRequest = 0x10100001;
        constexpr uint32_t GC_EVSEParam1 = 0x10100002;
        constexpr uint32_t GC_EVSEParam2 = 0x10100003;
        constexpr uint32_t GC_EVSEParam3 = 0x10100004;
        constexpr uint32_t GC_EVSEParam4 = 0x10100005;
        constexpr uint32_t GC_EVSEParam5 = 0x10100006;
    }

    // CHAdeMO CAN Message IDs (SECC -> Controller)
    namespace CHAdeMO_RX {
        constexpr uint32_t GQ_Status = 0x10110001;
        constexpr uint32_t GQ_EVStatus = 0x10110002;
        constexpr uint32_t GQ_EVParam1 = 0x10110003;
        constexpr uint32_t GQ_EVParam2 = 0x10110004;
        constexpr uint32_t Discharge_parm1 = 0x10110005;
        constexpr uint32_t Discharge_parm2 = 0x10110006;
        constexpr uint32_t Discharge_parm3 = 0x10110007;
    }

    // EVSE Status codes
    enum class EVSEStatusCode : uint8_t {
        NotReady = 0,
        Ready = 1,
        Shutdown = 2,
        UtilityInterruptEvent = 3,
        IsolationMonitoringActive = 4,
        EmergencyShutdown = 5,
        Malfunction = 6,
        BatteryIncompatibility = 12,
        ChargingSystemMalfunction = 13
    };

    // Charging Message IDs
    enum class ChargingMessageID : uint8_t {
        SupportedAppProtocol = 1,
        SessionSetup = 2,
        ServiceDiscovery = 3,
        PaymentServiceSelection = 4,
        Authorization = 5,
        ChargeParameterDiscovery = 6,
        CableCheck = 7,
        PreCharge = 8,
        PowerDeliveryStart = 9,
        CurrentDemand = 10,
        PowerDeliveryStop = 11,
        WeldingDetection = 12,
        SessionStop = 13
    };

    // Isolation status
    enum class IsolationStatus : uint8_t {
        Invalid = 0,
        Valid = 1,
        Warning = 2,
        Fault = 3
    };

    // CP status
    enum class CPStatus : uint8_t {
        State_A_12V = 0,
        State_B_9V = 1,
        State_C_6V = 2,
        Unknown_F = 3
    };

    // PD status
    enum class PDStatus : uint8_t {
        Unplug = 0,
        S3Close = 1,
        S3Open = 2
    };
}

// ============================================================================
// Charger State Machine
// ============================================================================
enum class ChargerState {
    Idle,
    WaitingForVehicle,
    Initializing,
    CableCheck,
    PreCharge,
    Charging,
    StoppingCharge,
    WeldingDetection,
    SessionStop,
    Error,
    ManualMode  // 수동 제어 모드
};

enum class ChargerError {
    None = 0,
    CommunicationError,
    CommunicationLost,
    PowerModuleFault,
    IsolationFault,
    OverVoltage,
    UnderVoltage,
    OverCurrent,
    OverTemperature,
    EmergencyStop,
    VehicleError,
    EVDisconnected,
    CableCheckTimeout,
    PrechargeTimeout,
    ContactorWelding
};

// ============================================================================
// Data Structures
// ============================================================================
struct PowerModuleStatus {
    float outputVoltage = 0.0f;
    float outputCurrent = 0.0f;
    float currentLimit = 0.0f;
    float dcBoardTemp = 0.0f;
    float ambientTemp = 0.0f;
    float inputVoltageA = 0.0f;
    float inputVoltageB = 0.0f;
    float inputVoltageC = 0.0f;
    uint32_t alarmStatus = 0;
    uint8_t moduleAddress = 0;
    uint8_t groupNumber = 0;
    bool isOnline = false;
    bool isRunning = false;
};

struct EVParameters {
    float targetVoltage = 0.0f;
    float targetCurrent = 0.0f;
    float maxVoltage = 0.0f;
    float maxCurrent = 0.0f;
    float maxPower = 0.0f;
    float energyCapacity = 0.0f;
    float energyRequest = 0.0f;
    uint8_t soc = 0;
    uint8_t fullSOC = 0;
    uint8_t bulkSOC = 0;
    uint16_t remainingTime = 0;
    bool evReady = false;
    bool chargingComplete = false;
};

struct EVSEParameters {
    float maxVoltage = PowerModule::MAX_VOLTAGE;
    float minVoltage = PowerModule::MIN_VOLTAGE;
    float maxCurrent = PowerModule::MAX_CURRENT;
    float minCurrent = 0.0f;
    float maxPower = PowerModule::RATED_POWER;
    float presentVoltage = 0.0f;
    float presentCurrent = 0.0f;
    SECC::EVSEStatusCode statusCode = SECC::EVSEStatusCode::NotReady;
    SECC::IsolationStatus isolationStatus = SECC::IsolationStatus::Invalid;
    bool currentLimitAchieved = false;
    bool voltageLimitAchieved = false;
    bool powerLimitAchieved = false;
};

struct ChargingSession {
    ChargerState state = ChargerState::Idle;
    SECC::Protocol protocol = SECC::Protocol::CCS;
    SECC::ChargingMessageID currentMessageId = SECC::ChargingMessageID::SupportedAppProtocol;

    // Timing
    QDateTime startTime;
    QDateTime endTime;

    // Present values
    float presentVoltage = 0.0f;
    float presentCurrent = 0.0f;
    float presentPower = 0.0f;

    // EV parameters
    float evMaxVoltage = 0.0f;
    float evMaxCurrent = 0.0f;
    float soc = 0.0f;

    // Energy
    float energyDelivered = 0.0f;

    // Error
    ChargerError lastError = ChargerError::None;
};

} // namespace Charger

#endif // TYPES_H
