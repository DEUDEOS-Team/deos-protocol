#ifndef DEOS_ICD_H
#define DEOS_ICD_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * DEOS Protocol Version (v2.0 = 0x20)
 */
#define DEOS_PROTOCOL_VERSION 0x20

/*
 * DEOS Timing & Limits Configuration
 */
/* CAN-FD Physical Layer */
#define DEOS_CANFD_NOMINAL_BITRATE    500000  /* 500 kbps for Arbitration */
#define DEOS_CANFD_DATA_BITRATE       2000000 /* 2 Mbps for Data Phase */

/* Network Management */
#define DEOS_HEARTBEAT_PERIOD_MS      1000    /* Nominal heartbeat interval when subscribed */
#define DEOS_PING_TIMEOUT_MS          100     /* Max wait time for PING response */

/* Common Header Layout (CAN-FD Data Phase) */
#define DEOS_COMMON_HEADER_SIZE 4
#define DEOS_VERSION_OFFSET     0
#define DEOS_SEQUENCE_OFFSET    1
#define DEOS_COMMAND_OFFSET     2
#define DEOS_LENGTH_OFFSET      3
#define DEOS_PAYLOAD_OFFSET     4

/*
 * 29-bit CAN Extended Identifier
 * Bits 28..26 : Priority       (3 bit)
 * Bits 25..22 : Message Class  (4 bit)
 * Bits 21..16 : Service ID     (6 bit)
 * Bits 15..8  : Destination    (8 bit)
 * Bits 7..0   : Source         (8 bit)
 */
#define DEOS_CAN_PRIORITY_SHIFT      26
#define DEOS_CAN_MESSAGE_CLASS_SHIFT 22
#define DEOS_CAN_SERVICE_SHIFT       16
#define DEOS_CAN_DESTINATION_SHIFT   8
#define DEOS_CAN_SOURCE_SHIFT        0

#define DEOS_CAN_PRIORITY_MASK       0x07
#define DEOS_CAN_MESSAGE_CLASS_MASK  0x0F
#define DEOS_CAN_SERVICE_MASK        0x3F
#define DEOS_CAN_DESTINATION_MASK    0xFF
#define DEOS_CAN_SOURCE_MASK         0xFF

/*
 * Priority Registry (0 = highest CAN arbitration & queue priority)
 */
typedef enum {
    DEOS_PRIO_EMERGENCY        = 0,
    DEOS_PRIO_CRITICAL_CONTROL = 1,
    DEOS_PRIO_CONTROL          = 2,
    DEOS_PRIO_STATUS           = 3,
    DEOS_PRIO_SERVICE          = 4, /* Calibration, Parameters, Subscriptions */
    DEOS_PRIO_NETWORK          = 5, /* Heartbeat, Ping, Node Info */
    DEOS_PRIO_LOW              = 6,
    DEOS_PRIO_BACKGROUND       = 7
} deos_priority_t;

/*
 * Node Registry (Compacted v2.0 Address Blocks)
 *   0x00       : Invalid
 *   0x01..0x0F : Central VCU & External Peers
 *   0x10..0x1F : Actuator & Sensor Nodes
 *   0x20..0x2F : Power / BMS Nodes
 *   0xF0..0xFD : Diagnostic / Service Tools
 *   0xFE..0xFF : Broadcast Addresses
 */
typedef enum {
    DEOS_NODE_INVALID          = 0x00,

    /* Central & External */
    DEOS_NODE_MAIN_STM32       = 0x01,
    DEOS_NODE_GROUND_CONTROL   = 0x02,
    DEOS_NODE_ROS_BRIDGE       = 0x03,

    /* Actuators & Sensors */
    DEOS_NODE_TRACTION         = 0x10,
    DEOS_NODE_STEERING         = 0x11,
    DEOS_NODE_BRAKE            = 0x12,
    DEOS_NODE_IMU              = 0x13,

    /* Power / BMS */
    DEOS_NODE_BMS_MAIN         = 0x20,
    DEOS_NODE_BMS_AUX          = 0x21,
    DEOS_NODE_BMS_GATEWAY      = 0x22,

    /* Diagnostic & Broadcast */
    DEOS_NODE_DIAG_TOOL        = 0xF0,
    DEOS_NODE_CAN_BROADCAST    = 0xFE,
    DEOS_NODE_GLOBAL_BROADCAST = 0xFF
} deos_node_id_t;

/*
 * Message Class Registry (v2.0 — 6 Zero-Exception Classes, CAN-Priority Ordered)
 *
 * SETPOINT : High-rate (20-50 Hz) continuous drive/target stream — NEVER responds
 * COMMAND  : Discrete state/action/write command — ALWAYS responds on unicast, silent on broadcast
 * EVENT    : Asynchronous event/fault push — NEVER responds
 * STATUS   : Periodic or on-change telemetry stream (raw payload, no result_code) — NEVER responds
 * REQUEST  : Read/query request — ALWAYS responds on unicast, ignored on broadcast
 * RESPONSE : Reply to REQUEST or unicast COMMAND (byte 0 = deos_result_t) — NEVER responds
 */
typedef enum {
    DEOS_CLASS_SETPOINT = 0x0,
    DEOS_CLASS_COMMAND  = 0x1,
    DEOS_CLASS_EVENT    = 0x2,
    DEOS_CLASS_STATUS   = 0x3,
    DEOS_CLASS_REQUEST  = 0x4,
    DEOS_CLASS_RESPONSE = 0x5
} deos_message_class_t;

/*
 * Service Registry (v2.0 — Two-Tier Gap-Free Catalog)
 *   0x00..0x03 : Platform / Horizontal Infrastructure Services
 *   0x04..0x0A : Vehicle Domain Services
 */
typedef enum {
    /* Platform Services */
    DEOS_SERVICE_SYSTEM      = 0x00,
    DEOS_SERVICE_DIAGNOSTIC  = 0x01,
    DEOS_SERVICE_CALIBRATION = 0x02,
    DEOS_SERVICE_PARAMETERS  = 0x03,

    /* Vehicle Domain Services */
    DEOS_SERVICE_MOTION      = 0x04,
    DEOS_SERVICE_TRACTION    = 0x05,
    DEOS_SERVICE_STEERING    = 0x06,
    DEOS_SERVICE_BRAKE       = 0x07,
    DEOS_SERVICE_BMS         = 0x08,
    DEOS_SERVICE_IMU         = 0x09,
    DEOS_SERVICE_LIGHTING    = 0x0A,

    /* Bootloader / OTA Firmware Update Service */
    DEOS_SERVICE_OTA         = 0x0B
} deos_service_id_t;

/*
 * SYSTEM Commands (Service 0x00 — Pattern A)
 */
typedef enum {
    DEOS_CMD_SYSTEM_STATE       = 0x01, /* REQUEST (0B) -> RESPONSE [res, state]; COMMAND [state] -> RESPONSE */
    DEOS_CMD_SYSTEM_MODE        = 0x02, /* REQUEST (0B) -> RESPONSE [res, mode];  COMMAND [mode]  -> RESPONSE */
    DEOS_CMD_SYSTEM_NODE_INFO   = 0x03, /* REQUEST (0B) -> RESPONSE (20B deos_node_info_payload) */
    DEOS_CMD_SYSTEM_HEARTBEAT   = 0x04, /* STATUS (1B current_state) */
    DEOS_CMD_SYSTEM_PING        = 0x05, /* REQUEST (4B ping_id) -> RESPONSE [res, 4B ping_id] */
    DEOS_CMD_SYSTEM_SUBSCRIBE   = 0x06, /* REQUEST (6B) -> RESPONSE (5B) */
    DEOS_CMD_SYSTEM_UNSUBSCRIBE = 0x07  /* REQUEST (2B) -> RESPONSE (1B) */
} deos_system_command_t;

/*
 * DIAGNOSTIC Commands (Service 0x01 — Pattern A; Unified DTC Command)
 */
typedef enum {
    DEOS_CMD_DIAG_DTC        = 0x01, /* REQUEST (0B) -> RESPONSE stream (11B: [res, 10B] + 0x0000 EOF, 50ms); EVENT (10B) unsolicited push on state/severity change */
    DEOS_CMD_DIAG_CLEAR_DTCS = 0x02, /* COMMAND (0B all or 2B u16 dtc_id LE) -> RESPONSE (1B res) */
    DEOS_CMD_DIAG_NET_STATS  = 0x03  /* REQUEST (0B/0xFF or 1B trp) -> RESPONSE (1B + 30B) */
} deos_diagnostic_command_t;

/*
 * CALIBRATION Commands (Service 0x02)
 */
typedef enum {
    DEOS_CMD_CAL_STATUS       = 0x01, /* REQUEST/STATUS (8B deos_calibration_status_payload) */
    DEOS_CMD_CAL_START        = 0x02, /* COMMAND (8B deos_calibration_start_payload) -> RESPONSE */
    DEOS_CMD_CAL_ABORT        = 0x03, /* COMMAND (0B) -> RESPONSE */
    DEOS_CMD_CAL_SAVE_RESULT  = 0x04, /* COMMAND (1B routine_id) -> RESPONSE */
    DEOS_CMD_CAL_CLEAR_RESULT = 0x05  /* COMMAND (1B routine_id) -> RESPONSE */
} deos_calibration_command_t;

/*
 * CALIBRATION Routine Registry (Service/Domain-scoped)
 *   0x00        : System-wide orchestrator (ALL_AUTO)
 *   0x10 - 0x1F : Traction routines
 *   0x20 - 0x2F : Steering routines
 *   0x30 - 0x3F : Brake routines
 *   0x40 - 0x4F : IMU routines
 */
typedef enum {
    DEOS_CAL_ROUTINE_ALL_AUTO               = 0x00,

    /* Traction (0x10 - 0x1F) */
    DEOS_CAL_ROUTINE_TRACTION_THROTTLE_ZERO = 0x10,
    DEOS_CAL_ROUTINE_TRACTION_WHEEL_CIRCUM  = 0x11,

    /* Steering (0x20 - 0x2F) */
    DEOS_CAL_ROUTINE_STEERING_ZERO_CENTER   = 0x20,
    DEOS_CAL_ROUTINE_STEERING_ENDSTOPS      = 0x21,

    /* Brake (0x30 - 0x3F) */
    DEOS_CAL_ROUTINE_BRAKE_TARE             = 0x30,
    DEOS_CAL_ROUTINE_BRAKE_KISS_POINT       = 0x31,
    DEOS_CAL_ROUTINE_BRAKE_FULL             = 0x32,

    /* IMU (0x40 - 0x4F) */
    DEOS_CAL_ROUTINE_IMU_STATIC_BIAS        = 0x40,
    DEOS_CAL_ROUTINE_IMU_MAG_HARD_IRON      = 0x41
} deos_cal_routine_id_t;

/*
 * CALIBRATION State Registry
 */
typedef enum {
    DEOS_CAL_STATE_IDLE              = 0x00,
    DEOS_CAL_STATE_IN_PROGRESS       = 0x01,
    DEOS_CAL_STATE_WAITING_OPERATOR  = 0x02,
    DEOS_CAL_STATE_COMPLETED_UNSAVED = 0x03,
    DEOS_CAL_STATE_SAVED             = 0x04,
    DEOS_CAL_STATE_ABORTED           = 0x05,
    DEOS_CAL_STATE_FAILED            = 0x06
} deos_cal_state_t;

/*
 * PARAMETERS Commands (Service 0x03 — Dedicated Remote Settings Service)
 */
typedef enum {
    DEOS_CMD_PARAM_READ             = 0x01, /* REQUEST (2B param_id) -> RESPONSE [res, param_id, val...] */
    DEOS_CMD_PARAM_WRITE            = 0x02, /* COMMAND (2+NB param_id, val) -> RESPONSE [res] (RAM) */
    DEOS_CMD_PARAM_SAVE             = 0x03, /* COMMAND (0B) -> RESPONSE [res] (RAM -> NVS) */
    DEOS_CMD_PARAM_RESTORE_DEFAULTS = 0x04  /* COMMAND (0B) -> RESPONSE [res] (Erase NVS + defaults) */
} deos_parameter_command_t;

/*
 * TRACTION Parameters (Node-scoped uint16_t IDs for DEOS_SERVICE_PARAMETERS)
 */
typedef enum {
    DEOS_PARAM_TRACTION_PID_KP          = 0x0001,
    DEOS_PARAM_TRACTION_PID_KI          = 0x0002,
    DEOS_PARAM_TRACTION_PID_KD          = 0x0003,
    DEOS_PARAM_TRACTION_MAX_CURRENT     = 0x0010,
    DEOS_PARAM_TRACTION_MAX_SPEED       = 0x0011,
    DEOS_PARAM_TRACTION_ACCEL_LIMIT     = 0x0012,
    DEOS_PARAM_TRACTION_CMD_TIMEOUT_MS  = 0x0013,
    DEOS_PARAM_TRACTION_POLE_PAIRS      = 0x0014,
    DEOS_PARAM_TRACTION_GEAR_RATIO      = 0x0015,
    DEOS_PARAM_TRACTION_WHEEL_CIRCUM_MM = 0x0020,
    DEOS_PARAM_TRACTION_REGEN_CUTOFF_SPD = 0x0022
} deos_traction_parameter_t;

/*
 * STEERING Parameters (Node-scoped uint16_t IDs for DEOS_SERVICE_PARAMETERS)
 */
typedef enum {
    DEOS_PARAM_STEERING_PID_KP           = 0x0001,
    DEOS_PARAM_STEERING_PID_KI           = 0x0002,
    DEOS_PARAM_STEERING_PID_KD           = 0x0003,
    DEOS_PARAM_STEERING_PID_I_MAX        = 0x0004,
    DEOS_PARAM_STEERING_FEEDFORWARD_K    = 0x0005,
    DEOS_PARAM_STEERING_DEADBAND         = 0x0006,
    DEOS_PARAM_STEERING_ZERO_OFFSET      = 0x0010,
    DEOS_PARAM_STEERING_MIN_ANGLE        = 0x0011,
    DEOS_PARAM_STEERING_MAX_ANGLE        = 0x0012,
    DEOS_PARAM_STEERING_CURRENT_LIMIT    = 0x0013,
    DEOS_PARAM_STEERING_MAX_ANGULAR_VEL  = 0x0014,
    DEOS_PARAM_STEERING_MAX_ANGULAR_ACC  = 0x0015,
    DEOS_PARAM_STEERING_SOFT_STOP_MARGIN = 0x0016,
    DEOS_PARAM_STEERING_MAX_TRACK_ERR    = 0x0017,
    DEOS_PARAM_STEERING_TRACK_TIMEOUT_MS = 0x0018,
    DEOS_PARAM_STEERING_ENCODER_CPR      = 0x0020, /* uint32_t */
    DEOS_PARAM_STEERING_GEARBOX_RATIO    = 0x0021, /* float32 */
    DEOS_PARAM_STEERING_RATIO_WEIGHT     = 0x0022  /* float32 */
} deos_steering_parameter_t;

/*
 * BRAKE Parameters (Node-scoped uint16_t IDs for DEOS_SERVICE_PARAMETERS)
 */
typedef enum {
    DEOS_PARAM_BRAKE_PID_KP            = 0x0001,
    DEOS_PARAM_BRAKE_PID_KI            = 0x0002,
    DEOS_PARAM_BRAKE_PID_KD            = 0x0003,
    DEOS_PARAM_BRAKE_MIN_POSITION      = 0x0010,
    DEOS_PARAM_BRAKE_MAX_POSITION      = 0x0011,
    DEOS_PARAM_BRAKE_CURRENT_LIMIT     = 0x0012,
    DEOS_PARAM_BRAKE_SLEW_RATE_LIMIT   = 0x0013,
    DEOS_PARAM_BRAKE_CMD_TIMEOUT_MS    = 0x0014,
    DEOS_PARAM_BRAKE_KISS_POINT_OFFSET = 0x0015,
    DEOS_PARAM_BRAKE_MAX_FORCE_LIMIT   = 0x0016
} deos_brake_parameter_t;

/*
 * MOTION Commands (Service 0x04 — DEOS_CLASS_SETPOINT, fire-and-forget)
 */
typedef enum {
    DEOS_CMD_MOTION_CMD_VEL        = 0x01, /* 4B: linear_x (0.001 m/s) + angular_z (0.001 rad/s) */
    DEOS_CMD_MOTION_LINEAR_VEL     = 0x02, /* 4B: linear_x (0.001 m/s) + target_accel (0.01 m/s^2) */
    DEOS_CMD_MOTION_ANGULAR_VEL    = 0x03, /* 2B: angular_z (0.001 rad/s) */
    DEOS_CMD_MOTION_STEERING_ANGLE = 0x04, /* 4B: target_angle (0.01 deg) + max_rate (0.01 deg/s) */
    DEOS_CMD_MOTION_BRAKE          = 0x05  /* 4B: target_brake_demand (0.01 %) + target_decel (0.01 m/s^2) */
} deos_motion_command_t;

/*
 * TRACTION Commands & Status Flags (Service 0x05)
 */
typedef enum {
    DEOS_CMD_TRACTION_STATUS           = 0x01, /* REQUEST/STATUS (10B) */
    DEOS_CMD_TRACTION_SET_TORQUE_LIMIT = 0x02  /* COMMAND (2B) -> RESPONSE */
} deos_traction_command_t;

#define DEOS_TRACTION_FLAG_WHEEL_SLIP     (1U << 0)
#define DEOS_TRACTION_FLAG_REGEN_ACTIVE   (1U << 1)
#define DEOS_TRACTION_FLAG_TORQUE_LIMITED (1U << 2)

/*
 * STEERING Commands & Status Flags (Service 0x06)
 */
typedef enum {
    DEOS_CMD_STEERING_STATUS = 0x01 /* REQUEST/STATUS (9B) */
} deos_steering_command_t;

#define DEOS_STEERING_FLAG_TRACKING    (1U << 0)
#define DEOS_STEERING_FLAG_HOMED       (1U << 1)
#define DEOS_STEERING_FLAG_HALL_ACTIVE (1U << 2)
#define DEOS_STEERING_FLAG_CONFIGURED  (1U << 3)

/*
 * BRAKE Commands & Status Flags (Service 0x07)
 */
typedef enum {
    DEOS_CMD_BRAKE_STATUS   = 0x01, /* REQUEST/STATUS (9B) */
    DEOS_CMD_BRAKE_SET_PARK = 0x02  /* COMMAND (1B) -> RESPONSE */
} deos_brake_command_t;

#define DEOS_BRAKE_FLAG_ACTIVE       (1U << 0)
#define DEOS_BRAKE_FLAG_PARK_ENGAGED (1U << 1)

/*
 * BMS Commands (Service 0x08 — Pattern A, Batched)
 */
typedef enum {
    DEOS_CMD_BMS_STATUS        = 0x01, /* REQUEST/STATUS (16B) */
    DEOS_CMD_BMS_CELL_VOLTAGES = 0x02, /* REQUEST/STATUS (batched: start_idx, count, uint16 mV[]) */
    DEOS_CMD_BMS_TEMPERATURES  = 0x03, /* REQUEST/STATUS (batched: start_idx, count, int16 0.1C[]) */
    DEOS_CMD_BMS_BALANCING     = 0x04  /* REQUEST/STATUS (5B: cell_count, uint32 mask) */
} deos_bms_command_t;

/*
 * IMU Commands (Service 0x09 — Pattern A, Independent Axis Queries)
 */
typedef enum {
    DEOS_CMD_IMU_ALL_DATA = 0x01, /* REQUEST/STATUS (18B: accel + gyro + mag) */
    DEOS_CMD_IMU_ACCEL    = 0x02, /* REQUEST/STATUS (6B: ax, ay, az @ 0.01 m/s^2) */
    DEOS_CMD_IMU_GYRO     = 0x03, /* REQUEST/STATUS (6B: gx, gy, gz @ 0.01 deg/s) */
    DEOS_CMD_IMU_MAG      = 0x04  /* REQUEST/STATUS (6B: mx, my, mz @ 0.1 uT) */
} deos_imu_command_t;

/*
 * LIGHTING Commands & IDs (Service 0x0A)
 */
typedef enum {
    DEOS_CMD_LIGHTING_STATUS    = 0x01, /* REQUEST/STATUS (6B) */
    DEOS_CMD_LIGHTING_SET_LIGHT = 0x02  /* COMMAND (2B: light_id, state) -> RESPONSE [res, 6B status] */
} deos_lighting_command_t;

typedef enum {
    DEOS_LIGHT_HEADLIGHT  = 0x01, /* On Farlar */
    DEOS_LIGHT_BRAKE      = 0x02, /* Fren Lambasi */
    DEOS_LIGHT_TURN_LEFT  = 0x03, /* Sol Sinyal */
    DEOS_LIGHT_TURN_RIGHT = 0x04, /* Sag Sinyal */
    DEOS_LIGHT_HAZARD     = 0x05, /* Dortlu Flasor */
    DEOS_LIGHT_ALL        = 0xFF  /* Tum Isiklar */
} deos_light_id_t;

typedef enum {
    DEOS_LIGHT_STATE_OFF      = 0x00, /* Kapali */
    DEOS_LIGHT_STATE_ON       = 0x01, /* Acik (Surekli yanan) */
    DEOS_LIGHT_STATE_BLINKING = 0x02, /* Yanip sonuyor (Flasor) */
    DEOS_LIGHT_STATE_FAULT    = 0x03  /* Ariza (Acik/kisa devre) */
} deos_light_state_t;

/*
 * OTA / Bootloader Commands, States & Flags (Service 0x0B — Pattern A, Unicast-only)
 */
#define DEOS_OTA_MAX_CHUNK_DATA 52U /* 6B hdr + 52B data = 58B <= 60B */

#define DEOS_OTA_STATUS_FLAG_CONFIRMED       (1U << 0) /* Running slot0 image confirmed in MCUboot */
#define DEOS_OTA_STATUS_FLAG_UPGRADE_PENDING (1U << 1) /* slot1 verified & marked for swap on reboot */
#define DEOS_OTA_STATUS_FLAG_ENABLED         (1U << 2) /* CONFIG_DEOS_OTA enabled on target node */

#define DEOS_OTA_BEGIN_FLAG_PERMANENT        (1U << 0) /* 0=TEST (auto-rollback), 1=PERMANENT */

typedef enum {
    DEOS_CMD_OTA_STATUS  = 0x01, /* REQUEST (0B) -> RESPONSE [res, 16B]; STATUS (16B) */
    DEOS_CMD_OTA_BEGIN   = 0x02, /* COMMAND (12B) -> RESPONSE [res, 11B] */
    DEOS_CMD_OTA_DATA    = 0x03, /* COMMAND (6+NB, 1<=N<=52) -> RESPONSE [res, 4B] */
    DEOS_CMD_OTA_FINISH  = 0x04, /* COMMAND (32B SHA-256) -> RESPONSE [res, 4B] */
    DEOS_CMD_OTA_REBOOT  = 0x05, /* COMMAND (2B delay_ms) -> RESPONSE [res] */
    DEOS_CMD_OTA_CONFIRM = 0x06, /* COMMAND (0B) -> RESPONSE [res, 1B confirmed] */
    DEOS_CMD_OTA_ABORT   = 0x07  /* COMMAND (0B) -> RESPONSE [res] */
} deos_ota_command_t;

typedef enum {
    DEOS_OTA_STATE_IDLE            = 0x00,
    DEOS_OTA_STATE_ERASING         = 0x01,
    DEOS_OTA_STATE_RECEIVING       = 0x02,
    DEOS_OTA_STATE_VERIFYING       = 0x03,
    DEOS_OTA_STATE_READY_TO_REBOOT = 0x04,
    DEOS_OTA_STATE_ERROR           = 0x05
} deos_ota_state_t;

typedef enum {
    DEOS_OTA_ERR_NONE            = 0x00,
    DEOS_OTA_ERR_BAD_STATE       = 0x01,
    DEOS_OTA_ERR_BAD_TARGET      = 0x02,
    DEOS_OTA_ERR_TOO_LARGE       = 0x03,
    DEOS_OTA_ERR_CRC_MISMATCH    = 0x04,
    DEOS_OTA_ERR_OFFSET_MISMATCH = 0x05,
    DEOS_OTA_ERR_FLASH_ERROR     = 0x06,
    DEOS_OTA_ERR_HASH_MISMATCH   = 0x07,
    DEOS_OTA_ERR_BAD_HEADER      = 0x08,
    DEOS_OTA_ERR_GUARD_REJECTED  = 0x09,
    DEOS_OTA_ERR_ABORTED         = 0x0A
} deos_ota_err_t;

/*
 * State Registry
 */
typedef enum {
    DEOS_STATE_INIT        = 0x00,
    DEOS_STATE_STANDBY     = 0x01,
    DEOS_STATE_READY       = 0x02,
    DEOS_STATE_ACTIVE      = 0x03,
    DEOS_STATE_CALIBRATING = 0x04,
    DEOS_STATE_SAFE        = 0x05,
    DEOS_STATE_FAULT       = 0x06,
    DEOS_STATE_UNKNOWN     = 0xFF
} deos_state_t;

/*
 * Mode Registry (Compacted v2.0 — MANUAL is boot default 0x00)
 */
typedef enum {
    DEOS_MODE_MANUAL     = 0x00,
    DEOS_MODE_AUTONOMOUS = 0x01,
    DEOS_MODE_SERVICE    = 0x02,
    DEOS_MODE_TEST       = 0x03,
    DEOS_MODE_UNKNOWN    = 0xFF
} deos_mode_t;

/*
 * Response Result Code Registry
 */
typedef enum {
    DEOS_RESULT_SUCCESS           = 0x00,
    DEOS_RESULT_UNSUPPORTED       = 0x01,
    DEOS_RESULT_INVALID_PARAMETER = 0x02,
    DEOS_RESULT_OUT_OF_RANGE      = 0x03,
    DEOS_RESULT_NOT_ALLOWED       = 0x04,
    DEOS_RESULT_BUSY              = 0x05,
    DEOS_RESULT_NOT_READY         = 0x06,
    DEOS_RESULT_INTERNAL_ERROR    = 0x07
} deos_result_t;

/*
 * Global DTC (Diagnostic Trouble Code) ID Registry (Single Source of Truth, Wire-level ICD)
 *
 * Domain-partitioned 16-bit global DTC space (zero collisions across nodes):
 *   0x0000          : End-of-list sentinel
 *   0x0001 - 0x00FF : Core & Transport (System, Sub, Router, Protocol, CAN, LoRa, Eth, Dispatch)
 *   0x0100 - 0x01FF : Traction
 *   0x0200 - 0x02FF : Steering
 *   0x0300 - 0x03FF : Brake
 *   0x0400 - 0x04FF : BMS
 *   0x0500 - 0x05FF : BMS Gateway
 *   0x0600 - 0x06FF : Sensors (IMU, etc.)
 *   0x0700 - 0x07FF : Lighting
 *   0x0800 - 0x08FF : Calibration
 *   0xF000 - 0xFFFE : Experimental / Debug
 */
typedef enum {
    DEOS_DTC_ID_END_OF_LIST             = 0x0000, /* DTC listesi sonu (EOF sentinel) */

    /* --- Sistem & Donanim Hatalari (0x0001 - 0x000F) --- */
    DEOS_DTC_INTERNAL_SOFTWARE_ERROR    = 0x0001, /* Dahili yazilim veya assertion hatasi */
    DEOS_DTC_WATCHDOG_RESET             = 0x0002, /* MCU donanim watchdog (IWDG) reseti ile acildi */
    DEOS_DTC_INVALID_CONFIGURATION      = 0x0003, /* Eksik/gecersiz baslangic veya mekanik konfigurasyon */
    DEOS_DTC_COMMUNICATION_TIMEOUT      = 0x0004, /* Genel iletisim zaman asimi */
    DEOS_DTC_LOCAL_STORAGE_ERROR        = 0x0005, /* NVS/Flash okuma-yazma hatasi */
    DEOS_DTC_ESTOP_TRIGGERED            = 0x0006, /* Fiziksel acil durdurma (E-STOP) basildi */
    DEOS_DTC_MEMORY_ALLOCATION_FAILED   = 0x0007, /* Bellek/havuz tahsis hatasi */
    DEOS_DTC_WATCHDOG_INIT_FAILED       = 0x0008, /* Donanim watchdog (IWDG) baslatilamadi */
    DEOS_DTC_ESTOP_HARDWARE_FAULT       = 0x0009, /* E-STOP GPIO okuma/donanim hatasi (fail-safe) */
    DEOS_DTC_AUTONOMY_TIMEOUT           = 0x000A, /* AUTONOMOUS/ACTIVE modda ROS_BRIDGE canlilik zaman asimi (CRITICAL) */
    DEOS_DTC_STATE_TRANSITION_REJECTED  = 0x000B, /* SET_STATE gecisi kural veya kapi tarafindan reddedildi */

    /* --- Telemetri & Abonelik Hatalari (0x0010 - 0x001F) --- */
    DEOS_DTC_SUB_TABLE_FULL             = 0x0010, /* Abonelik tablosunda bos slot kalmadi */
    DEOS_DTC_SUB_BROADCAST_REJECTED     = 0x0011, /* Broadcast hedefine abonelik istegi reddedildi */
    DEOS_DTC_SUB_MALFORMED_PAYLOAD      = 0x0012, /* SUBSCRIBE/UNSUBSCRIBE payload uzunlugu veya icerigi bozuk */
    DEOS_DTC_SUB_HANDLER_NOT_FOUND      = 0x0013, /* Abone olunmak istenen servis/komut handler'i yok */
    DEOS_DTC_SUB_DISPATCH_FAILED        = 0x0014, /* Periyodik abonelik callback'i hata dondu */

    /* --- Yonlendirici (Router) Hatalari (0x0020 - 0x002F) --- */
    DEOS_DTC_ROUTER_NO_POLICY           = 0x0020, /* Router rota politikasi (lookup_fn) atanmamis */
    DEOS_DTC_ROUTER_UNMAPPED_ROUTE      = 0x0021, /* Hedef dugum rota tablosunda tanimli degil (DROP) */
    DEOS_DTC_ROUTER_TRP_UNAVAILABLE     = 0x0022, /* Hedef tasima hatti baslatilmamis veya kayitli degil */
    DEOS_DTC_ROUTER_LOOPBACK_DETECTED   = 0x0023, /* Split Horizon: paket geldigi hatta geri gonderilmek istendi */
    DEOS_DTC_ROUTER_QUEUE_FULL          = 0x0024, /* Router dahili kuyrugu doldu */
    DEOS_DTC_ROUTER_SOURCE_SPOOFING     = 0x0025, /* Kaynak dugum ID'si geldigi fiziksel hatla uyusmuyor (taklit engeli) */
    DEOS_DTC_ROUTER_ACCESS_DENIED       = 0x0026, /* Kaynak dugum rolu bu yonetim komutu icin yetkisiz (ACL) */
    DEOS_DTC_ROUTER_EMERGENCY_TX_FAILED = 0x0027, /* DEOS_PRIO_EMERGENCY acil yayini hedef hatta iletilemedi */

    /* --- Protokol & Cerceve Hatalari (0x0030 - 0x003F) --- */
    DEOS_DTC_PROTOCOL_VERSION_MISMATCH  = 0x0030, /* Desteklenmeyen DEOS protokol surumu */
    DEOS_DTC_FRAME_HEADER_TOO_SHORT     = 0x0031, /* Evrensel baslik 9 byte'tan kisa */
    DEOS_DTC_PAYLOAD_TOO_LARGE          = 0x0032, /* Payload DEOS_MAX_PAYLOAD_LEN (60 B) sinirini asiyor */
    DEOS_DTC_FRAME_CRC_MISMATCH         = 0x0033, /* Cerceve CRC-16 dogrulama hatasi */
    DEOS_DTC_FRAME_DECODE_FAILED        = 0x0034, /* Cerceve decode edilemedi / bozuk paket */

    /* --- CAN / CAN-FD Tasiyici Hatalari (0x0040 - 0x005F) --- */
    DEOS_DTC_CAN_DEV_NOT_READY          = 0x0040, /* FDCAN donanim aygiti hazir degil */
    DEOS_DTC_CAN_MODE_NOT_SUPPORTED     = 0x0041, /* CAN-FD modu donanimca desteklenmiyor */
    DEOS_DTC_CAN_FILTER_INSTALL_FAILED  = 0x0042, /* Donanimsal CAN RX filtresi kurulamadi */
    DEOS_DTC_CAN_RX_QUEUE_FULL          = 0x0043, /* CAN RX kuyrugu tasti (paket kaybi) */
    DEOS_DTC_CAN_TX_QUEUE_FULL          = 0x0044, /* CAN normal TX kuyrugu doldu (paket dusuruldu) */
    DEOS_DTC_CAN_TX_SEND_FAILED         = 0x0045, /* Zephyr can_send basarisiz veya timeout (hatta ACK yok) */
    DEOS_DTC_CAN_FRAME_DECODE_ERR       = 0x0046, /* Gelen CAN-FD frame DEOS mesajina cevrilemedi */
    DEOS_DTC_CAN_BUS_OFF                = 0x0047, /* CAN denetleyici Bus-Off durumuna dustu */
    DEOS_DTC_CAN_EMERG_TX_QUEUE_FULL    = 0x0048, /* CAN acil (DEOS_PRIO_EMERGENCY) TX kuyrugu doydu */

    /* --- UART / LoRa Tasiyici Hatalari (0x0060 - 0x007F) --- */
    DEOS_DTC_LORA_DEV_NOT_READY         = 0x0060, /* LoRa UART aygiti hazir degil */
    DEOS_DTC_LORA_TX_QUEUE_FULL         = 0x0061, /* LoRa TX kuyrugu doldu */
    DEOS_DTC_LORA_RX_BUFFER_OVERFLOW    = 0x0062, /* LoRa RX ring buffer tasti */
    DEOS_DTC_LORA_CRC_MISMATCH          = 0x0063, /* LoRa havadan gelen paketin CRC'si hatali */
    DEOS_DTC_LORA_FRAME_MALFORMED       = 0x0064, /* LoRa paket basligi veya uzunlugu bozuk */
    DEOS_DTC_LORA_ACK_TIMEOUT           = 0x0065, /* LoRa ACK beklenen pakete yanit gelmedi */
    DEOS_DTC_LORA_UART_HW_ERR           = 0x0066, /* LoRa UART donanim hatasi (overrun/framing/parity/noise) */
    DEOS_DTC_LORA_AUX_NOT_READY         = 0x0067, /* LoRa modul AUX pini hazir degil veya tanimsiz */

    /* --- Ethernet / Network Tasiyici Hatalari (0x0080 - 0x009F) --- */
    DEOS_DTC_ETH_LINK_DOWN              = 0x0080, /* Ethernet kablosu takili degil veya link yok */
    DEOS_DTC_ETH_SOCKET_CREATE_FAILED   = 0x0081, /* UDP/TCP soketi olusturulamadi */
    DEOS_DTC_ETH_SOCKET_BIND_FAILED     = 0x0082, /* Soket yerel porta bind veya peer'a connect edilemedi */
    DEOS_DTC_ETH_TX_QUEUE_FULL          = 0x0083, /* Ethernet TX kuyrugu doldu */
    DEOS_DTC_ETH_TX_SEND_FAILED         = 0x0084, /* Soket send/sendto hatasi veya zaman asimi */
    DEOS_DTC_ETH_CLIENT_DISCONNECTED    = 0x0085, /* Bagli istemci baglantisi koptu */
    DEOS_DTC_ETH_FRAME_DECODE_ERR       = 0x0086, /* Ethernet UDP datagram uzunlugu/cercevesi bozuk */
    DEOS_DTC_ETH_RX_RECV_FAILED         = 0x0087, /* Ethernet UDP soket recv hatasi */

    /* --- Dagitici (Dispatcher) Hatalari (0x00A0 - 0x00AF) --- */
    DEOS_DTC_DISPATCH_TABLE_FULL        = 0x00A0, /* Handler kayit tablosunda yer kalmadi */
    DEOS_DTC_DISPATCH_DUPLICATE_HANDLER = 0x00A1, /* Ayni komut icin mukerrer handler kaydi */
    DEOS_DTC_DISPATCH_HANDLER_NOT_FOUND = 0x00A2, /* Gelen komut icin kayitli handler yok */

    /* --- Gozetleyici, Mod & Arming Hatalari (0x00B0 - 0x00BF) --- */
    DEOS_DTC_ECU_TIMEOUT_TRACTION       = 0x00B0, /* Main Node: TRACTION (0x10) heartbeat watchdog dustu */
    DEOS_DTC_ECU_TIMEOUT_STEERING       = 0x00B1, /* Main Node: STEERING (0x11) heartbeat watchdog dustu */
    DEOS_DTC_ECU_TIMEOUT_BRAKE          = 0x00B2, /* Main Node: BRAKE (0x12) heartbeat watchdog dustu */
    DEOS_DTC_ECU_TIMEOUT_BMS_MAIN       = 0x00B3, /* Main Node: BMS_MAIN (0x20) heartbeat watchdog dustu */
    DEOS_DTC_ECU_TIMEOUT_BMS_AUX        = 0x00B4, /* Main Node: BMS_AUX (0x21) heartbeat watchdog dustu */
    DEOS_DTC_AUTONOMY_LINK_ABSENT       = 0x00B5, /* MANUAL/pasif modda ROS_BRIDGE baglantisi yok (non-critical) */
    DEOS_DTC_AUTONOMY_CMD_IN_MANUAL     = 0x00B6, /* MANUAL modda ROS_BRIDGE'den kontrol komutu geldi (uyari) */
    DEOS_DTC_ARMING_BLOCKED_ECU_NOT_READY = 0x00B7, /* STANDBY -> READY eksik/hazir olmayan kritik ECU yuzunden reddedildi */
    DEOS_DTC_REMOTE_ECU_FAULT_ESCALATION = 0x00B8, /* Uzak bir ECU FAULT bildirdigi icin sistem FAULT'a cekildi */
    DEOS_DTC_REMOTE_ESTOP_ESCALATION    = 0x00B9, /* Uzak E-STOP sahibi ECU SAFE bildirdigi icin sistem SAFE'e cekildi */
    DEOS_DTC_ECU_SUBSCRIBE_REJECTED     = 0x00BA, /* Kritik ECU HEARTBEAT abonelik istegini reddetti */
    DEOS_DTC_MODE_CHANGE_REJECTED       = 0x00BB, /* MODE degisim istegi gecersiz durum, yetki veya parametre nedeniyle reddedildi */

    /* --- Traction Hatalari (0x0100 - 0x01FF) --- */
    DEOS_DTC_TRACTION_CMD_TIMEOUT       = 0x0100, /* ACTIVE modda tahrik hiz/tork komutu zaman asimi */
    DEOS_DTC_TRACTION_INVERTER_FAULT    = 0x0101, /* Motor surucu / inverter donanim arizasi */
    DEOS_DTC_TRACTION_OVERCURRENT       = 0x0102, /* Tahrik motoru asiri akim sinirini asti */
    DEOS_DTC_TRACTION_MOTOR_OVERTEMP    = 0x0103, /* Tahrik motoru asiri sicaklik */
    DEOS_DTC_TRACTION_INVERTER_OVERTEMP = 0x0104, /* Inverter / surucu asiri sicaklik */
    DEOS_DTC_TRACTION_SPEED_SENSOR_FAULT = 0x0105, /* Tekerlek/motor hiz sensoru arizasi */
    DEOS_DTC_TRACTION_GEAR_MISMATCH     = 0x0106, /* Rezerve / vites uyumsuzlugu */

    /* --- Steering Hatalari (0x0200 - 0x02FF) --- */
    DEOS_DTC_STEERING_ENCODER_NOT_READY = 0x0200, /* Direksiyon enkoderi (QDEC) baslatilamadi veya hazir degil */
    DEOS_DTC_STEERING_HALL_NOT_READY    = 0x0201, /* Hall merkez-sifir sensoru baslatilamadi veya hazir degil */
    DEOS_DTC_STEERING_CPR_MISMATCH      = 0x0202, /* Yapilandirilan ENCODER_CPR ile donanim CPR uyusmuyor */
    DEOS_DTC_STEERING_CMD_TIMEOUT       = 0x0203, /* ACTIVE/READY modda direksiyon komutu zaman asimi */
    DEOS_DTC_STEERING_MOTOR_NOT_READY   = 0x0204, /* Direksiyon motor surucusu baslatilamadi veya hazir degil */
    DEOS_DTC_STEERING_OVERCURRENT       = 0x0205, /* Direksiyon motoru asiri akim sinirini asti */

    /* --- Brake Hatalari (0x0300 - 0x03FF) --- */
    DEOS_DTC_BRAKE_CMD_TIMEOUT          = 0x0300, /* ACTIVE modda fren komutu zaman asimi */
    DEOS_DTC_BRAKE_PRESSURE_SENSOR_FAULT = 0x0301, /* Hidrolik fren basinc sensoru kopuk/arizali */
    DEOS_DTC_BRAKE_ACTUATOR_STALL       = 0x0302, /* Fren aktuatoru sikisti veya hedef basinca ulasamadi */
    DEOS_DTC_BRAKE_OVERCURRENT          = 0x0303, /* Fren aktuatoru asiri akim sinirini asti */
    DEOS_DTC_BRAKE_ENDSTOP_FAULT        = 0x0304, /* Fren mekanik limit/endstop sensoru arizali */
    DEOS_DTC_BRAKE_LOW_PRESSURE         = 0x0305, /* Fren hatti basinci guvenli esigin altinda */

    /* --- BMS Hatalari (0x0400 - 0x04FF) --- */
    DEOS_DTC_BMS_PACK_OVERVOLTAGE       = 0x0400, /* Batarya paketi asiri voltaj */
    DEOS_DTC_BMS_PACK_UNDERVOLTAGE      = 0x0401, /* Batarya paketi dusuk voltaj */
    DEOS_DTC_BMS_CHARGE_OVERCURRENT     = 0x0402, /* Sarj asiri akim */
    DEOS_DTC_BMS_DISCHARGE_OVERCURRENT  = 0x0403, /* Desarj asiri akim */
    DEOS_DTC_BMS_OVERTEMPERATURE        = 0x0404, /* Batarya asiri sicaklik */
    DEOS_DTC_BMS_UNDERTEMPERATURE       = 0x0405, /* Batarya dusuk sicaklik */
    DEOS_DTC_BMS_CELL_IMBALANCE         = 0x0406, /* Hucreler arasi voltaj dengesizligi */
    DEOS_DTC_BMS_INTERNAL_ERROR         = 0x0407, /* Daly BMS dahili donanim/yazilim arizasi */
    DEOS_DTC_BMS_INVALID_MEASUREMENT    = 0x0408, /* Fiziksel sinir disi veya gecersiz BMS olcumu */

    /* --- BMS Gateway Hatalari (0x0500 - 0x05FF) --- */
    DEOS_DTC_GW_MAIN_COMM_LOST          = 0x0500, /* Ana Daly BMS (0x01) Classic CAN iletisimi kesildi */
    DEOS_DTC_GW_AUX_COMM_LOST           = 0x0501, /* Yardimci Daly BMS (0x02) Classic CAN iletisimi kesildi */
    DEOS_DTC_GW_CAN_BUS_OFF             = 0x0502, /* Daly Classic CAN (fdcan2) hatti Bus-Off */
    DEOS_DTC_GW_FD_BUS_OFF              = 0x0503, /* DEOS CAN-FD (fdcan1) hatti Bus-Off */
    DEOS_DTC_GW_INVALID_FRAME           = 0x0504, /* Gecersiz Daly BMS cercevesi */
    DEOS_DTC_GW_PROTOCOL_ERROR          = 0x0505, /* BMS gateway protokol veya parse hatasi */

    /* --- Sensor / IMU Hatalari (0x0600 - 0x06FF) --- */
    DEOS_DTC_IMU_I2C_BUS_ERROR          = 0x0600, /* IMU I2C aygiti hazir degil veya SCL/SDA kilitli (timeout) */
    DEOS_DTC_IMU_ACCEL_NOT_FOUND        = 0x0601, /* ADXL345 (0x53) NACK veya yanlis DEVID */
    DEOS_DTC_IMU_GYRO_NOT_FOUND         = 0x0602, /* ITG3205 (0x68) NACK veya yanlis WHO_AM_I */
    DEOS_DTC_IMU_MAG_NOT_FOUND          = 0x0603, /* Manyetometre (HMC5883L/QMC5883L) bulunamadi (6-DOF devam) */
    DEOS_DTC_IMU_READ_FAILED            = 0x0604, /* Calisma zamaninda IMU veri okuma veya kurtarma basarisiz */

    /* --- Aydinlatma (Lighting) Hatalari (0x0700 - 0x07FF) --- */
    DEOS_DTC_LIGHTING_GPIO_INIT_FAILED  = 0x0700, /* Aydinlatma cikis GPIO/LED donanimi baslatilamadi */
    DEOS_DTC_LIGHTING_OPEN_LOAD         = 0x0701, /* Far/sinyal acik devre (kopuk lamba/kablo) */
    DEOS_DTC_LIGHTING_SHORT_CIRCUIT     = 0x0702, /* Far/sinyal kisa devre veya asiri akim */

    /* --- Kalibrasyon (Calibration) Hatalari (0x0800 - 0x08FF) --- */
    DEOS_DTC_CAL_PRECONDITION_FAILED    = 0x0800, /* Kalibrasyon on kosullari saglanmadi (orn. arac hareketli) */
    DEOS_DTC_CAL_TIMEOUT                = 0x0801, /* Kalibrasyon rutini zaman asimina ugradi */
    DEOS_DTC_CAL_SENSOR_NOISE           = 0x0802, /* Kalibrasyon sirasinda asiri sensor gurultusu/titresim */
    DEOS_DTC_CAL_ENDSTOP_NOT_FOUND      = 0x0803, /* Kalibrasyonda mekanik son nokta (endstop) bulunamadi */
    DEOS_DTC_CAL_OVERCURRENT            = 0x0804, /* Kalibrasyon sirasinda asiri akim */
    DEOS_DTC_CAL_STORAGE_ERROR          = 0x0805, /* Kalibrasyon sonucu NVS'ye yazilamadi */
    DEOS_DTC_CAL_DATA_CORRUPT           = 0x0806, /* Kayitli kalibrasyon verisi CRC/butunluk hatali */
    DEOS_DTC_CAL_UNCALIBRATED           = 0x0807, /* Dugum henuz kalibre edilmemis */

    /* --- OTA / Bootloader Hatalari (0x0900 - 0x09FF) --- */
    DEOS_DTC_OTA_SESSION_REJECTED       = 0x0900, /* OTA on kosullari saglanmadi (durum/mod/hedef/boyut) */
    DEOS_DTC_OTA_CHUNK_CRC_ERR          = 0x0901, /* OTA veri parcasi CRC-16 hatasi */
    DEOS_DTC_OTA_FLASH_WRITE_ERR        = 0x0902, /* slot1 flash silme/yazma hatasi */
    DEOS_DTC_OTA_INTEGRITY_FAILED       = 0x0903, /* SHA-256 veya MCUboot baslik butunluk hatasi */
    DEOS_DTC_OTA_BAD_OFFSET             = 0x0904, /* OTA veri parcasi ofset sirasi hatasi */
    DEOS_DTC_OTA_ROLLBACK_DETECTED      = 0x0905  /* Onaylanamayan firmware sonrasi onceki surume donuldu */
} deos_dtc_id_t;

/*
 * DTC Severity Registry
 */
typedef enum {
    DEOS_DTC_SEVERITY_INFO     = 0x01,
    DEOS_DTC_SEVERITY_WARNING  = 0x02,
    DEOS_DTC_SEVERITY_ERROR    = 0x03,
    DEOS_DTC_SEVERITY_CRITICAL = 0x04
} deos_dtc_severity_t;

/*
 * DTC State Registry
 */
typedef enum {
    DEOS_DTC_STATE_INACTIVE = 0x00,
    DEOS_DTC_STATE_ACTIVE   = 0x01,
    DEOS_DTC_STATE_LATCHED  = 0x02
} deos_dtc_state_t;

#ifdef __cplusplus
}
#endif

#endif /* DEOS_ICD_H */
