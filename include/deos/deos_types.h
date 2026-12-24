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
 * Reusable container for DEOS protocol messages independent of CAN transport.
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
 * Message Handler Type
 */
typedef int (*deos_message_handler_t)(const deos_message_t *message, void *user_data);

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
 * SYSTEM Command Payloads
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
    uint8_t  target_service;
    uint8_t  target_command;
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
 * GET_NODE_INFO Response Payload (DOC-ICD-NET-001 Section 3 - 20 Bytes Little-Endian)
 */
struct deos_node_info_payload {
    uint8_t  result_code;        /* 0x00: SUCCESS (deos_result_t) */
    uint8_t  node_id;            /* Logical Node ID (deos_node_id_t) */
    uint8_t  hw_type;            /* Hardware type (deos_hw_type_t) */
    uint8_t  proto_version;      /* Protocol wire version (0x12 = v1.2) */
    uint8_t  fw_version_major;   /* Firmware Version - Major */
    uint8_t  fw_version_minor;   /* Firmware Version - Minor */
    uint8_t  fw_version_patch;   /* Firmware Version - Patch */
    uint8_t  reserved;           /* 0x00 alignment padding */
    uint32_t git_hash;           /* 4-byte Git commit prefix */
    uint32_t supported_services; /* Bitmask: (1 << DEOS_SERVICE_SYSTEM) | ... */
    uint32_t uptime_s;           /* Uptime in seconds */
} __attribute__((packed));

/*
 * MOTION Command Payloads (Service 0x09)
 */
struct deos_motion_cmd_vel_payload {
    int16_t linear_x;  /* 0.001 m/s  (mm/s),   signed: + forward, - reverse (-32.768..+32.767 m/s)  */
    int16_t angular_z; /* 0.001 rad/s (mrad/s), signed: REP-103 + Left, - Right (-32.768..+32.767 rad/s) */
} __attribute__((packed));

struct deos_motion_linear_vel_payload {
    int16_t linear_x;     /* 0.001 m/s (mm/s), signed: + forward, - reverse */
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
 * TRACTION Command Payloads (Service 0x01)
 */
struct deos_traction_torque_limit_payload {
    uint16_t torque_limit; /* 0.01 % (0..10000) */
} __attribute__((packed));

/*
 * STEERING Command Payloads (Service 0x02)
 */
struct deos_steering_mode_payload {
    uint8_t mode;
} __attribute__((packed));

/*
 * BRAKE Command Payloads (Service 0x03)
 */
struct deos_brake_mode_payload {
    uint8_t mode;
} __attribute__((packed));

struct deos_brake_park_payload {
    uint8_t target_park_brake;
} __attribute__((packed));

struct deos_brake_prefill_payload {
    uint8_t prefill_cmd;
} __attribute__((packed));

/*
 * BMS Command Payloads
 */
struct deos_bms_status_payload {
    uint16_t pack_voltage;             /* 0.01 V */
    int16_t  pack_current;             /* 0.1 A */
    uint16_t state_of_charge;          /* 0.01 % */
    int16_t  bms_temperature;          /* 0.1 degC */
    uint16_t minimum_cell_voltage;     /* 0.001 V */
    uint16_t maximum_cell_voltage;     /* 0.001 V */
    uint16_t nominal_pack_voltage;     /* 0.01 V */
    uint8_t  cell_count;
    uint8_t  temperature_sensor_count;
} __attribute__((packed));

struct deos_bms_cell_voltage_payload {
    uint8_t  cell_index;
    uint16_t cell_voltage; /* 0.001 V */
} __attribute__((packed));

struct deos_bms_temperature_payload {
    uint8_t sensor_index;
    int16_t temperature; /* 0.1 degC */
} __attribute__((packed));

struct deos_bms_balancing_payload {
    uint8_t cell_index;
    uint8_t balancing_state;
} __attribute__((packed));

/*
 * DIAGNOSTIC Command Payloads
 */
struct deos_diagnostic_fault_payload {
    uint16_t fault_id;
    uint8_t  severity;
    uint8_t  state;
    uint16_t occurrence_count;
    uint32_t last_occurrence_time; /* ms */
} __attribute__((packed));

/*
 * PARAMETER Command Payloads
 */
struct deos_parameter_payload {
    uint16_t parameter_id;
#if defined(__cplusplus) && (defined(__GNUC__) || defined(__clang__))
    __extension__ uint8_t value[]; /* Variable length, implicitly defined by DEOS message length - 2 */
#elif !defined(__cplusplus)
    uint8_t value[]; /* Variable length, implicitly defined by DEOS message length - 2 */
#endif
} __attribute__((packed));

/*
 * CALIBRATION Command Payloads (Service 0x05)
 */
#define DEOS_CAL_FLAG_AUTO_SAVE 0x01
#define DEOS_CAL_FLAG_DRY_RUN   0x02

struct deos_calibration_start_payload {
    uint8_t  routine_id;   /* deos_cal_routine_id_t */
    uint8_t  flags;        /* DEOS_CAL_FLAG_* bitmask */
    uint16_t timeout_s;    /* 0 = node default timeout */
    int32_t  arg0;         /* Optional routine-specific argument (e.g. distance in mm) */
} __attribute__((packed));

struct deos_calibration_status_payload {
    uint8_t  cal_state;      /* deos_cal_state_t */
    uint8_t  active_routine; /* deos_cal_routine_id_t */
    uint8_t  progress_pct;   /* 0..100 */
    uint8_t  step_id;        /* Routine-specific sub-step index */
    uint16_t last_fault_id;  /* 0x0800+ fault ID on failure, else 0x0000 */
    uint16_t valid_mask;     /* Bitmask of routines with valid persisted data */
} __attribute__((packed));

struct deos_calibration_save_payload {
    uint8_t  routine_id;   /* 0x00 = last completed routine */
} __attribute__((packed));

/*
 * TRACTION Status Payload
 */
struct deos_traction_status_payload {
    int16_t  current_speed;     /* 0.001 m/s (mm/s), signed: + forward, - reverse */
    uint16_t motor_current;     /* 0.1 A */
    int16_t  inverter_temp;     /* 0.1 degC */
    int16_t  motor_temp;        /* 0.1 degC */
    uint8_t  reserved;          /* 0x00 (formerly current_gear - reserved) */
    uint8_t  wheel_slip_state;
} __attribute__((packed));

/*
 * STEERING Status Payload
 */
struct deos_steering_status_payload {
    int16_t  current_angle;     /* 0.01 deg */
    uint16_t motor_current;     /* 0.1 A */
    int16_t  motor_temp;        /* 0.1 degC */
    int16_t  chassis_yaw_rate;  /* 0.01 deg/s */
    uint8_t  is_tracking_target;
} __attribute__((packed));

/*
 * BRAKE Status Payload
 */
struct deos_brake_status_payload {
    uint16_t current_position;           /* 0.01 mm */
    uint16_t actuator_force;             /* 1 N */
    uint16_t motor_current;              /* 0.1 A */
    int16_t  chassis_longitudinal_accel; /* 0.01 m/s^2 */
    uint8_t  brake_system_active;
    uint8_t  park_brake_state;
} __attribute__((packed));

/*
 * SENSORS Status Payload
 */
struct deos_sensor_imu_payload {
    int16_t accel_x;    /* 0.01 m/s^2 */
    int16_t accel_y;
    int16_t accel_z;
    int16_t gyro_x;     /* 0.01 deg/s */
    int16_t gyro_y;
    int16_t gyro_z;
    int16_t mag_x;      /* 1 uT or mG (Depends on sensor scaling, typical uT) */
    int16_t mag_y;
    int16_t mag_z;
} __attribute__((packed));

/*
 * DIAGNOSTIC Network Statistics Response Payload (30 Bytes Little-Endian)
 * Returned in DEOS_CLASS_RESPONSE for DEOS_CMD_DIAG_GET_NET_STATS (0x04).
 *
 * Request payload:
 *   - 1 byte transport_id (0..DEOS_TRANSPORT_COUNT-1): single RESPONSE for that transport.
 *   - 0 bytes or 1 byte 0xFF (DEOS_TRANSPORT_UNKNOWN): paced list of all physical
 *     transports terminated by a sentinel RESPONSE with transport_id = 0xFF.
 */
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
 * LIGHTING Status Payload
 */
struct deos_lighting_status_payload {
    uint8_t headlight_state;   /* deos_light_state_t (0: OFF, 1: ON, 2: BLINKING, 3: FAULT) */
    uint8_t brake_light_state; /* deos_light_state_t */
    uint8_t turn_left_state;   /* deos_light_state_t */
    uint8_t turn_right_state;  /* deos_light_state_t */
    uint8_t hazard_state;      /* deos_light_state_t */
    uint8_t fault_flags;       /* Bitmask: b0=Headlight, b1=Brake, b2=TurnL, b3=TurnR */
} __attribute__((packed));

#ifdef __cplusplus
}
#endif

#endif /* DEOS_TYPES_H */
