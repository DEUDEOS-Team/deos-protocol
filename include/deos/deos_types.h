#ifndef DEOS_TYPES_H
#define DEOS_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <deos/deos_icd.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Maximum theoretical command payload for DEOS
 * (64 bytes CAN-FD payload - 4 bytes common header)
 */
#define DEOS_MAX_PAYLOAD_LEN 60

/*
 * Core DEOS Message Structure
 * Reusable container for DEOS protocol messages independent of physical transport.
 */
typedef struct {
    deos_priority_t priority;
    deos_message_class_t message_class;
    deos_service_id_t service;

    deos_node_id_t destination;
    deos_node_id_t source;

    uint8_t version;
    uint8_t sequence;
    uint8_t command;

    uint8_t payload[DEOS_MAX_PAYLOAD_LEN];
    uint8_t payload_len;
} deos_message_t;

/*
 * Configuration Struct
 */
struct deos_config {
    deos_node_id_t node_id;
    bool router_enabled;
    bool hosted_nodes_enabled;
};

/*
 * Handler Function Pointer Types
 *
 * 1) Raw handler: fire-and-forget (SETPOINT), passive listeners (STATUS/EVENT/RESPONSE),
 *    or asynchronous handlers (e.g. BMS Daly CAN wait).
 * 2) Telemetry provider: compile-time enforced deos_result_t return for REQUEST + SUBSCRIBE.
 *    Core automatically emits RESPONSE [result, buf] on unicast REQUEST, and raw STATUS [buf]
 *    on SUBSCRIBE / ON_CHANGE ticks.
 * 3) Command handler: compile-time enforced deos_result_t return for discrete COMMANDs.
 *    Core automatically emits RESPONSE [result, opt_buf] on unicast and suppresses broadcast.
 */
typedef int (*deos_message_handler_t)(const deos_message_t *message, void *user_data);

typedef deos_result_t (*deos_telemetry_provider_t)(
    const deos_message_t *req,
    uint8_t *out_buf,
    uint8_t *out_len,
    void *user_data);

typedef deos_result_t (*deos_command_handler_t)(
    const deos_message_t *cmd,
    uint8_t *out_resp_buf,
    uint8_t *out_resp_len,
    void *user_data);

typedef enum {
    DEOS_HANDLER_RAW       = 0,
    DEOS_HANDLER_TELEMETRY = 1,
    DEOS_HANDLER_COMMAND   = 2
} deos_handler_kind_t;

/*
 * Transport Type
 */
typedef enum {
    DEOS_TRANSPORT_LOCAL = 0,
    DEOS_TRANSPORT_CAN_FD,
    DEOS_TRANSPORT_ETH_ROS_BRIDGE,
    DEOS_TRANSPORT_UART_LORA,
    DEOS_TRANSPORT_USB_CDC,
    DEOS_TRANSPORT_COUNT,
    DEOS_TRANSPORT_BROADCAST_ALL = 0xFE,
    DEOS_TRANSPORT_UNKNOWN = 0xFF
} deos_transport_t;

/*
 * SYSTEM Payloads (Service 0x00)
 */
struct deos_heartbeat_payload {
    uint8_t current_state; /* deos_state_t */
} __attribute__((packed));

#define DEOS_INTERVAL_ON_CHANGE 0xFFFF

struct deos_subscribe_req_payload {
    uint8_t  target_service;
    uint8_t  target_command;
    uint16_t interval_ms;
    uint16_t lease_ttl_s;
} __attribute__((packed));

struct deos_subscribe_resp_payload {
    uint8_t  result_code;
    uint8_t  target_service;
    uint8_t  target_command;
    uint16_t actual_interval_ms;
} __attribute__((packed));

struct deos_unsubscribe_req_payload {
    uint8_t target_service;
    uint8_t target_command;
} __attribute__((packed));

/*
 * Hardware Platform Type Identifiers
 */
typedef enum {
    DEOS_HW_TYPE_UNKNOWN  = 0x00,
    DEOS_HW_TYPE_STM32H5  = 0x01,
    DEOS_HW_TYPE_STM32F4  = 0x02,
    DEOS_HW_TYPE_LINUX_PC = 0x03,
    DEOS_HW_TYPE_ESP32    = 0x04
} deos_hw_type_t;

/*
 * SYSTEM / NODE_INFO Response Payload (20 Bytes Little-Endian)
 */
struct deos_node_info_payload {
    uint8_t  result_code;        /* 0x00: SUCCESS (deos_result_t) */
    uint8_t  node_id;            /* Logical Node ID (deos_node_id_t) */
    uint8_t  hw_type;            /* Hardware type (deos_hw_type_t) */
    uint8_t  proto_version;      /* Protocol wire version (0x20 = v2.0) */
    uint8_t  fw_version_major;   /* Firmware Version - Major */
    uint8_t  fw_version_minor;   /* Firmware Version - Minor */
    uint8_t  fw_version_patch;   /* Firmware Version - Patch */
    uint8_t  reserved;           /* 0x00 alignment padding */
    uint32_t git_hash;           /* 4-byte Git commit prefix */
    uint32_t supported_services; /* Bitmask: (1U << DEOS_SERVICE_SYSTEM) | ... */
    uint32_t uptime_s;           /* Uptime in seconds */
} __attribute__((packed));

/*
 * DIAGNOSTIC Payloads (Service 0x01)
 */
struct deos_dtc_record_payload {
    uint16_t dtc_id;
    uint8_t  severity;
    uint8_t  state;
    uint16_t occurrence_count;
    uint32_t last_occurrence_ms;
} __attribute__((packed));

struct deos_diag_net_stats_resp_payload {
    uint8_t  result_code;        /* deos_result_t (0x00 = SUCCESS) */
    uint8_t  transport_id;       /* deos_transport_t (0xFF = End-of-List sentinel) */
    uint32_t rx_frames;          /* Successfully received frames */
    uint32_t tx_frames;          /* Successfully transmitted frames */
    uint32_t rx_bytes;           /* Total received bytes */
    uint32_t tx_bytes;           /* Total transmitted bytes */
    uint32_t dropped_no_route;   /* Frames dropped due to unmapped/unavailable route */
    uint32_t dropped_queue_full; /* Frames dropped due to full TX/RX queue */
    uint32_t crc_errors;         /* Frame CRC / decode errors */
} __attribute__((packed));

/*
 * CALIBRATION Payloads (Service 0x02)
 */
#define DEOS_CAL_FLAG_AUTO_SAVE 0x01
#define DEOS_CAL_FLAG_DRY_RUN   0x02

struct deos_calibration_start_payload {
    uint8_t  routine_id; /* deos_cal_routine_id_t */
    uint8_t  flags;      /* DEOS_CAL_FLAG_* bitmask */
    uint16_t timeout_s;  /* 0 = node default timeout */
    int32_t  arg0;       /* Optional routine-specific argument */
} __attribute__((packed));

struct deos_calibration_status_payload {
    uint8_t  cal_state;      /* deos_cal_state_t */
    uint8_t  active_routine; /* deos_cal_routine_id_t */
    uint8_t  progress_pct;   /* 0..100 */
    uint8_t  step_id;        /* Routine-specific sub-step index */
    uint16_t last_dtc_id;    /* 0x0800+ DTC ID on failure, else 0x0000 */
    uint16_t valid_mask;     /* Bitmask of routines with valid persisted data */
} __attribute__((packed));

struct deos_calibration_save_payload {
    uint8_t routine_id; /* 0x00 = last completed routine */
} __attribute__((packed));

/*
 * PARAMETERS Payloads (Service 0x03)
 */
struct deos_parameter_payload {
    uint16_t parameter_id;
#if defined(__cplusplus) && (defined(__GNUC__) || defined(__clang__))
    __extension__ uint8_t value[]; /* Variable length, msg->payload_len - 2 */
#elif !defined(__cplusplus)
    uint8_t value[]; /* Variable length, msg->payload_len - 2 */
#endif
} __attribute__((packed));

/*
 * MOTION Setpoint Payloads (Service 0x04 — DEOS_CLASS_SETPOINT)
 */
struct deos_motion_cmd_vel_payload {
    int16_t linear_x;  /* 0.001 m/s  (mm/s),   signed: + forward, - reverse */
    int16_t angular_z; /* 0.001 rad/s (mrad/s), signed: REP-103 + Left, - Right */
} __attribute__((packed));

struct deos_motion_linear_vel_payload {
    int16_t linear_x;     /* 0.001 m/s (mm/s), signed */
    int16_t target_accel; /* 0.01 m/s^2 */
} __attribute__((packed));

struct deos_motion_angular_vel_payload {
    int16_t angular_z; /* 0.001 rad/s (mrad/s), signed */
} __attribute__((packed));

struct deos_motion_steering_angle_payload {
    int16_t  target_angle;            /* 0.01 deg */
    uint16_t target_angular_velocity; /* 0.01 deg/s */
} __attribute__((packed));

struct deos_motion_brake_payload {
    uint16_t target_brake_demand; /* 0.01 % */
    int16_t  target_deceleration; /* 0.01 m/s^2 */
} __attribute__((packed));

/*
 * TRACTION Payloads (Service 0x05)
 */
struct deos_traction_status_payload {
    int16_t current_speed;    /* 0.001 m/s (mm/s), signed: + forward, - reverse */
    int16_t motor_current;    /* 0.1 A, signed: + drive, - regen */
    int16_t inverter_temp;    /* 0.1 degC */
    int16_t motor_temp;       /* 0.1 degC */
    uint8_t flags;            /* DEOS_TRACTION_FLAG_* */
    uint8_t torque_limit_pct; /* Active torque cap 0..100 % */
} __attribute__((packed));

struct deos_traction_torque_limit_payload {
    uint16_t torque_limit; /* 0.01 % (0..10000) */
} __attribute__((packed));

/*
 * STEERING Payloads (Service 0x06)
 */
struct deos_steering_status_payload {
    int16_t current_angle;    /* 0.01 deg, signed (+ left) */
    int16_t motor_current;    /* 0.1 A, signed */
    int16_t motor_temp;       /* 0.1 degC */
    int16_t chassis_yaw_rate; /* 0.01 deg/s */
    uint8_t flags;            /* DEOS_STEERING_FLAG_* */
} __attribute__((packed));

/*
 * BRAKE Payloads (Service 0x07)
 */
struct deos_brake_status_payload {
    uint16_t current_position;           /* 0.01 mm */
    uint16_t actuator_force;             /* 1 N */
    int16_t  motor_current;              /* 0.1 A, signed */
    int16_t  chassis_longitudinal_accel; /* 0.01 m/s^2 */
    uint8_t  flags;                      /* DEOS_BRAKE_FLAG_* */
} __attribute__((packed));

struct deos_brake_park_payload {
    uint8_t target_park_brake; /* 0: release, 1: engage */
} __attribute__((packed));

/*
 * BMS Payloads (Service 0x08 — Batched Telemetry)
 */
#define DEOS_BMS_MAX_BATCH_ITEMS 28U /* (59B max response body - 2B hdr) / 2B = 28 items/frame */

struct deos_bms_status_payload {
    uint16_t pack_voltage;             /* 0.01 V */
    int16_t  pack_current;             /* 0.1 A */
    uint16_t state_of_charge;          /* 0.01 % */
    int16_t  bms_temperature;          /* 0.1 degC */
    uint16_t minimum_cell_voltage;     /* 0.001 V (mV) */
    uint16_t maximum_cell_voltage;     /* 0.001 V (mV) */
    uint16_t nominal_pack_voltage;     /* 0.01 V */
    uint8_t  cell_count;
    uint8_t  temperature_sensor_count;
} __attribute__((packed));

struct deos_bms_cell_voltages_batch_hdr {
    uint8_t start_index; /* 1-based first cell index (0 = empty) */
    uint8_t count;       /* Number of uint16_t mV values following (0..28) */
} __attribute__((packed));

struct deos_bms_temperatures_batch_hdr {
    uint8_t start_index; /* 1-based first sensor index (0 = empty) */
    uint8_t count;       /* Number of int16_t (0.1 degC) values following (0..28) */
} __attribute__((packed));

struct deos_bms_balancing_payload {
    uint8_t  cell_count;     /* Total cells in pack (e.g. 20 or 7) */
    uint32_t balancing_mask; /* Bit (i) = Cell #(i+1) balancing active (up to 32 cells) */
} __attribute__((packed));

/*
 * IMU Payloads (Service 0x09)
 */
struct deos_imu_all_payload {
    int16_t accel_x; /* 0.01 m/s^2 */
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;  /* 0.01 deg/s */
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t mag_x;   /* 0.1 uT */
    int16_t mag_y;
    int16_t mag_z;
} __attribute__((packed));

struct deos_imu_vec3_payload {
    int16_t x; /* ACCEL: 0.01 m/s^2 | GYRO: 0.01 deg/s | MAG: 0.1 uT */
    int16_t y;
    int16_t z;
} __attribute__((packed));

/*
 * LIGHTING Payloads (Service 0x0A)
 */
struct deos_lighting_status_payload {
    uint8_t headlight_state;   /* deos_light_state_t (0: OFF, 1: ON, 2: BLINKING, 3: FAULT) */
    uint8_t brake_light_state; /* deos_light_state_t */
    uint8_t turn_left_state;   /* deos_light_state_t */
    uint8_t turn_right_state;  /* deos_light_state_t */
    uint8_t hazard_state;      /* deos_light_state_t */
    uint8_t fault_flags;       /* Bitmask: b0=Headlight, b1=Brake, b2=TurnL, b3=TurnR */
} __attribute__((packed));

struct deos_lighting_set_payload {
    uint8_t light_id; /* deos_light_id_t (0x01..0x05, 0xFF) */
    uint8_t state;    /* 0: OFF, 1: ON/ACTIVE */
} __attribute__((packed));

/*
 * OTA / Bootloader Payloads (Service 0x0B — Little-Endian)
 */
struct deos_ota_status_payload {
    uint8_t  ota_state;          /* deos_ota_state_t */
    uint8_t  last_error;         /* deos_ota_err_t */
    uint8_t  flags;              /* DEOS_OTA_STATUS_FLAG_* */
    uint8_t  hw_type;            /* DEOS_HW_TYPE_* */
    uint32_t bytes_written;      /* Bytes written to slot1 in current/last session */
    uint32_t expected_size;      /* Total image size from OTA_BEGIN */
    uint8_t  fw_major;           /* Running slot0 firmware major */
    uint8_t  fw_minor;           /* Running slot0 firmware minor */
    uint8_t  fw_patch;           /* Running slot0 firmware patch */
    uint8_t  active_session_src; /* Session owner node_id (0x00 if none) */
} __attribute__((packed));

struct deos_ota_begin_payload {
    uint32_t image_size;       /* Total signed image size in bytes */
    uint8_t  target_node_id;   /* Must match target primary node_id */
    uint8_t  expected_hw_type; /* Must match target DEOS_HW_TYPE_* */
    uint8_t  fw_major;
    uint8_t  fw_minor;
    uint8_t  fw_patch;
    uint8_t  flags;            /* DEOS_OTA_BEGIN_FLAG_* */
    uint16_t reserved;         /* 0x0000 */
} __attribute__((packed));

struct deos_ota_begin_resp_payload {
    uint16_t max_chunk_size; /* DEOS_OTA_MAX_CHUNK_DATA (52) */
    uint8_t  window_size;    /* 1 (Stop-and-Wait) */
    uint32_t resume_offset;  /* 0 for fresh session */
    uint32_t slot_capacity;  /* Total slot1 partition size in bytes */
} __attribute__((packed));

struct deos_ota_data_hdr {
    uint32_t offset;      /* Byte offset inside firmware image */
    uint16_t chunk_crc16; /* CRC-16/CCITT-FALSE over [offset_le(4B) || data(N B)] */
} __attribute__((packed));

struct deos_ota_data_resp_payload {
    uint32_t next_expected_offset; /* Next contiguous offset expected by target */
} __attribute__((packed));

struct deos_ota_finish_payload {
    uint8_t sha256[32]; /* SHA-256 digest of complete firmware image */
} __attribute__((packed));

struct deos_ota_reboot_payload {
    uint16_t delay_ms; /* Cold reboot delay in ms (0 -> 300 ms, clamped 100..5000) */
} __attribute__((packed));

#ifdef __cplusplus
}
#endif

#endif /* DEOS_TYPES_H */
