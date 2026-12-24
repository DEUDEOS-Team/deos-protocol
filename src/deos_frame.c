#include <deos/deos_frame.h>
#include <string.h>
#include <errno.h>

int deos_frame_encode(const deos_message_t *msg, uint8_t *buf, size_t buf_max)
{
    if (!msg || !buf) {
        return -EINVAL;
    }
    if (msg->payload_len > DEOS_MAX_PAYLOAD_LEN) {
        return -EMSGSIZE;
    }
    if ((size_t)(DEOS_UNIVERSAL_HEADER_SIZE + msg->payload_len) > buf_max) {
        return -ENOSPC;
    }

    buf[DEOS_UF_DEST_OFFSET]    = (uint8_t)msg->destination;
    buf[DEOS_UF_SRC_OFFSET]     = (uint8_t)msg->source;
    buf[DEOS_UF_PRIO_OFFSET]    = (uint8_t)msg->priority;
    buf[DEOS_UF_VER_OFFSET]     = (msg->version != 0) ? msg->version : DEOS_PROTOCOL_VERSION;
    buf[DEOS_UF_CLASS_OFFSET]   = (uint8_t)msg->message_class;
    buf[DEOS_UF_SERVICE_OFFSET] = (uint8_t)msg->service;
    buf[DEOS_UF_CMD_OFFSET]     = (uint8_t)msg->command;
    buf[DEOS_UF_SEQ_OFFSET]     = (uint8_t)msg->sequence;
    buf[DEOS_UF_LEN_OFFSET]     = (uint8_t)msg->payload_len;

    if (msg->payload_len > 0 && msg->payload_len <= DEOS_MAX_PAYLOAD_LEN) {
        memcpy(&buf[DEOS_UF_PAYLOAD_OFFSET], msg->payload, msg->payload_len);
    }

    return DEOS_UNIVERSAL_HEADER_SIZE + msg->payload_len;
}

int deos_frame_decode(const uint8_t *buf, size_t frame_len, deos_message_t *msg)
{
    if (!buf || !msg) {
        return -EINVAL;
    }
    if (frame_len < DEOS_UNIVERSAL_HEADER_SIZE) {
        return -EINVAL;
    }

    if (buf[DEOS_UF_VER_OFFSET] != DEOS_PROTOCOL_VERSION) {
        return -EPROTONOSUPPORT;
    }

    uint8_t payload_len = buf[DEOS_UF_LEN_OFFSET];
    if (payload_len > DEOS_MAX_PAYLOAD_LEN) {
        return -EMSGSIZE;
    }
    if ((size_t)(DEOS_UNIVERSAL_HEADER_SIZE + payload_len) != frame_len) {
        return -EBADMSG;
    }

    memset(msg, 0, sizeof(*msg));
    msg->destination   = (deos_node_id_t)buf[DEOS_UF_DEST_OFFSET];
    msg->source        = (deos_node_id_t)buf[DEOS_UF_SRC_OFFSET];
    msg->priority      = (deos_priority_t)buf[DEOS_UF_PRIO_OFFSET];
    msg->version       = buf[DEOS_UF_VER_OFFSET];
    msg->message_class = (deos_message_class_t)buf[DEOS_UF_CLASS_OFFSET];
    msg->service       = (deos_service_id_t)buf[DEOS_UF_SERVICE_OFFSET];
    msg->command       = buf[DEOS_UF_CMD_OFFSET];
    msg->sequence      = buf[DEOS_UF_SEQ_OFFSET];
    msg->payload_len   = payload_len;

    if (payload_len > 0) {
        memcpy(msg->payload, &buf[DEOS_UF_PAYLOAD_OFFSET], payload_len);
    }

    return 0;
}

const char *deos_node_name(uint8_t node_id)
{
    switch (node_id) {
        case DEOS_NODE_INVALID:          return "INVALID";
        case DEOS_NODE_MAIN_STM32:       return "MAIN_STM32";
        case DEOS_NODE_GROUND_CONTROL:   return "GROUND_CONTROL";
        case DEOS_NODE_ROS_BRIDGE:       return "ROS_BRIDGE";
        case DEOS_NODE_TRACTION:         return "TRACTION";
        case DEOS_NODE_STEERING:         return "STEERING";
        case DEOS_NODE_BRAKE:            return "BRAKE";
        case DEOS_NODE_IMU:              return "IMU";
        case DEOS_NODE_BMS_MAIN:         return "BMS_MAIN";
        case DEOS_NODE_BMS_AUX:          return "BMS_AUX";
        case DEOS_NODE_BMS_GATEWAY:      return "BMS_GATEWAY";
        case DEOS_NODE_DIAG_TOOL:        return "DIAG_TOOL";
        case DEOS_NODE_CAN_BROADCAST:    return "CAN_BROADCAST";
        case DEOS_NODE_GLOBAL_BROADCAST: return "GLOBAL_BROADCAST";
        default:                         return "UNKNOWN_NODE";
    }
}

const char *deos_transport_name(deos_transport_t transport)
{
    switch (transport) {
        case DEOS_TRANSPORT_LOCAL:          return "LOCAL";
        case DEOS_TRANSPORT_CAN_FD:         return "CAN_FD";
        case DEOS_TRANSPORT_ETH_ROS_BRIDGE: return "ETH_ROS_BRIDGE";
        case DEOS_TRANSPORT_UART_LORA:      return "UART_LORA";
        case DEOS_TRANSPORT_USB_CDC:        return "USB_CDC";
        case DEOS_TRANSPORT_BROADCAST_ALL:  return "BROADCAST_ALL";
        default:                            return "UNKNOWN_TRP";
    }
}

const char *deos_service_name(uint8_t service)
{
    switch (service) {
        case DEOS_SERVICE_SYSTEM:      return "SYSTEM";
        case DEOS_SERVICE_DIAGNOSTIC:  return "DIAGNOSTIC";
        case DEOS_SERVICE_CALIBRATION: return "CALIBRATION";
        case DEOS_SERVICE_PARAMETERS:  return "PARAMETERS";
        case DEOS_SERVICE_MOTION:      return "MOTION";
        case DEOS_SERVICE_TRACTION:    return "TRACTION";
        case DEOS_SERVICE_STEERING:    return "STEERING";
        case DEOS_SERVICE_BRAKE:       return "BRAKE";
        case DEOS_SERVICE_BMS:         return "BMS";
        case DEOS_SERVICE_IMU:         return "IMU";
        case DEOS_SERVICE_LIGHTING:    return "LIGHTING";
        case DEOS_SERVICE_OTA:         return "OTA";
        default:                       return "UNKNOWN_SVC";
    }
}

const char *deos_class_name(uint8_t msg_class)
{
    switch (msg_class) {
        case DEOS_CLASS_SETPOINT: return "SETPOINT";
        case DEOS_CLASS_COMMAND:  return "COMMAND";
        case DEOS_CLASS_EVENT:    return "EVENT";
        case DEOS_CLASS_STATUS:   return "STATUS";
        case DEOS_CLASS_REQUEST:  return "REQUEST";
        case DEOS_CLASS_RESPONSE: return "RESPONSE";
        default:                  return "UNKNOWN_CLS";
    }
}

const char *deos_command_name(uint8_t service, uint8_t cmd)
{
    switch (service) {
        case DEOS_SERVICE_SYSTEM:
            switch (cmd) {
                case DEOS_CMD_SYSTEM_STATE:       return "STATE";
                case DEOS_CMD_SYSTEM_MODE:        return "MODE";
                case DEOS_CMD_SYSTEM_NODE_INFO:   return "NODE_INFO";
                case DEOS_CMD_SYSTEM_HEARTBEAT:   return "HEARTBEAT";
                case DEOS_CMD_SYSTEM_PING:        return "PING";
                case DEOS_CMD_SYSTEM_SUBSCRIBE:   return "SUBSCRIBE";
                case DEOS_CMD_SYSTEM_UNSUBSCRIBE: return "UNSUBSCRIBE";
                default: break;
            }
            break;
        case DEOS_SERVICE_DIAGNOSTIC:
            switch (cmd) {
                case DEOS_CMD_DIAG_DTC:        return "DTC";
                case DEOS_CMD_DIAG_CLEAR_DTCS: return "CLEAR_DTCS";
                case DEOS_CMD_DIAG_NET_STATS:  return "NET_STATS";
                default: break;
            }
            break;
        case DEOS_SERVICE_CALIBRATION:
            switch (cmd) {
                case DEOS_CMD_CAL_STATUS:       return "STATUS";
                case DEOS_CMD_CAL_START:        return "START";
                case DEOS_CMD_CAL_ABORT:        return "ABORT";
                case DEOS_CMD_CAL_SAVE_RESULT:  return "SAVE_RESULT";
                case DEOS_CMD_CAL_CLEAR_RESULT: return "CLEAR_RESULT";
                default: break;
            }
            break;
        case DEOS_SERVICE_PARAMETERS:
            switch (cmd) {
                case DEOS_CMD_PARAM_READ:             return "READ";
                case DEOS_CMD_PARAM_WRITE:            return "WRITE";
                case DEOS_CMD_PARAM_SAVE:             return "SAVE";
                case DEOS_CMD_PARAM_RESTORE_DEFAULTS: return "RESTORE_DEFAULTS";
                default: break;
            }
            break;
        case DEOS_SERVICE_MOTION:
            switch (cmd) {
                case DEOS_CMD_MOTION_CMD_VEL:        return "CMD_VEL";
                case DEOS_CMD_MOTION_LINEAR_VEL:     return "LINEAR_VEL";
                case DEOS_CMD_MOTION_ANGULAR_VEL:    return "ANGULAR_VEL";
                case DEOS_CMD_MOTION_STEERING_ANGLE: return "STEERING_ANGLE";
                case DEOS_CMD_MOTION_BRAKE:          return "BRAKE";
                default: break;
            }
            break;
        case DEOS_SERVICE_TRACTION:
            switch (cmd) {
                case DEOS_CMD_TRACTION_STATUS:           return "STATUS";
                case DEOS_CMD_TRACTION_SET_TORQUE_LIMIT: return "SET_TORQUE_LIMIT";
                default: break;
            }
            break;
        case DEOS_SERVICE_STEERING:
            switch (cmd) {
                case DEOS_CMD_STEERING_STATUS: return "STATUS";
                default: break;
            }
            break;
        case DEOS_SERVICE_BRAKE:
            switch (cmd) {
                case DEOS_CMD_BRAKE_STATUS:   return "STATUS";
                case DEOS_CMD_BRAKE_SET_PARK: return "SET_PARK";
                default: break;
            }
            break;
        case DEOS_SERVICE_BMS:
            switch (cmd) {
                case DEOS_CMD_BMS_STATUS:        return "STATUS";
                case DEOS_CMD_BMS_CELL_VOLTAGES: return "CELL_VOLTAGES";
                case DEOS_CMD_BMS_TEMPERATURES:  return "TEMPERATURES";
                case DEOS_CMD_BMS_BALANCING:     return "BALANCING";
                default: break;
            }
            break;
        case DEOS_SERVICE_IMU:
            switch (cmd) {
                case DEOS_CMD_IMU_ALL_DATA: return "ALL_DATA";
                case DEOS_CMD_IMU_ACCEL:    return "ACCEL";
                case DEOS_CMD_IMU_GYRO:     return "GYRO";
                case DEOS_CMD_IMU_MAG:      return "MAG";
                default: break;
            }
            break;
        case DEOS_SERVICE_LIGHTING:
            switch (cmd) {
                case DEOS_CMD_LIGHTING_STATUS:    return "STATUS";
                case DEOS_CMD_LIGHTING_SET_LIGHT: return "SET_LIGHT";
                default: break;
            }
            break;
        case DEOS_SERVICE_OTA:
            switch (cmd) {
                case DEOS_CMD_OTA_STATUS:  return "STATUS";
                case DEOS_CMD_OTA_BEGIN:   return "BEGIN";
                case DEOS_CMD_OTA_DATA:    return "DATA";
                case DEOS_CMD_OTA_FINISH:  return "FINISH";
                case DEOS_CMD_OTA_REBOOT:  return "REBOOT";
                case DEOS_CMD_OTA_CONFIRM: return "CONFIRM";
                case DEOS_CMD_OTA_ABORT:   return "ABORT";
                default: break;
            }
            break;
        default:
            break;
    }
    return "UNKNOWN_CMD";
}

const char *deos_dtc_name(uint16_t dtc_id)
{
    switch (dtc_id) {
        case DEOS_DTC_ID_END_OF_LIST:             return "END_OF_LIST";
        /* System */
        case DEOS_DTC_INTERNAL_SOFTWARE_ERROR:    return "INTERNAL_SOFTWARE_ERROR";
        case DEOS_DTC_WATCHDOG_RESET:             return "WATCHDOG_RESET";
        case DEOS_DTC_INVALID_CONFIGURATION:      return "INVALID_CONFIGURATION";
        case DEOS_DTC_COMMUNICATION_TIMEOUT:      return "COMMUNICATION_TIMEOUT";
        case DEOS_DTC_LOCAL_STORAGE_ERROR:        return "LOCAL_STORAGE_ERROR";
        case DEOS_DTC_ESTOP_TRIGGERED:            return "ESTOP_TRIGGERED";
        case DEOS_DTC_MEMORY_ALLOCATION_FAILED:   return "MEMORY_ALLOCATION_FAILED";
        case DEOS_DTC_WATCHDOG_INIT_FAILED:       return "WATCHDOG_INIT_FAILED";
        case DEOS_DTC_ESTOP_HARDWARE_FAULT:       return "ESTOP_HARDWARE_FAULT";
        case DEOS_DTC_AUTONOMY_TIMEOUT:           return "AUTONOMY_TIMEOUT";
        case DEOS_DTC_STATE_TRANSITION_REJECTED:  return "STATE_TRANSITION_REJECTED";
        /* Subscriptions */
        case DEOS_DTC_SUB_TABLE_FULL:             return "SUB_TABLE_FULL";
        case DEOS_DTC_SUB_BROADCAST_REJECTED:     return "SUB_BROADCAST_REJECTED";
        case DEOS_DTC_SUB_MALFORMED_PAYLOAD:      return "SUB_MALFORMED_PAYLOAD";
        case DEOS_DTC_SUB_HANDLER_NOT_FOUND:      return "SUB_HANDLER_NOT_FOUND";
        case DEOS_DTC_SUB_DISPATCH_FAILED:        return "SUB_DISPATCH_FAILED";
        /* Router */
        case DEOS_DTC_ROUTER_NO_POLICY:           return "ROUTER_NO_POLICY";
        case DEOS_DTC_ROUTER_UNMAPPED_ROUTE:      return "ROUTER_UNMAPPED_ROUTE";
        case DEOS_DTC_ROUTER_TRP_UNAVAILABLE:     return "ROUTER_TRP_UNAVAILABLE";
        case DEOS_DTC_ROUTER_LOOPBACK_DETECTED:   return "ROUTER_LOOPBACK_DETECTED";
        case DEOS_DTC_ROUTER_QUEUE_FULL:          return "ROUTER_QUEUE_FULL";
        case DEOS_DTC_ROUTER_SOURCE_SPOOFING:     return "ROUTER_SOURCE_SPOOFING";
        case DEOS_DTC_ROUTER_ACCESS_DENIED:       return "ROUTER_ACCESS_DENIED";
        case DEOS_DTC_ROUTER_EMERGENCY_TX_FAILED: return "ROUTER_EMERGENCY_TX_FAILED";
        /* Protocol */
        case DEOS_DTC_PROTOCOL_VERSION_MISMATCH:  return "PROTOCOL_VERSION_MISMATCH";
        case DEOS_DTC_FRAME_HEADER_TOO_SHORT:     return "FRAME_HEADER_TOO_SHORT";
        case DEOS_DTC_PAYLOAD_TOO_LARGE:          return "PAYLOAD_TOO_LARGE";
        case DEOS_DTC_FRAME_CRC_MISMATCH:         return "FRAME_CRC_MISMATCH";
        case DEOS_DTC_FRAME_DECODE_FAILED:        return "FRAME_DECODE_FAILED";
        /* CAN */
        case DEOS_DTC_CAN_DEV_NOT_READY:          return "CAN_DEV_NOT_READY";
        case DEOS_DTC_CAN_MODE_NOT_SUPPORTED:     return "CAN_MODE_NOT_SUPPORTED";
        case DEOS_DTC_CAN_FILTER_INSTALL_FAILED:  return "CAN_FILTER_INSTALL_FAILED";
        case DEOS_DTC_CAN_RX_QUEUE_FULL:          return "CAN_RX_QUEUE_FULL";
        case DEOS_DTC_CAN_TX_QUEUE_FULL:          return "CAN_TX_QUEUE_FULL";
        case DEOS_DTC_CAN_TX_SEND_FAILED:         return "CAN_TX_SEND_FAILED";
        case DEOS_DTC_CAN_FRAME_DECODE_ERR:       return "CAN_FRAME_DECODE_ERR";
        case DEOS_DTC_CAN_BUS_OFF:                return "CAN_BUS_OFF";
        case DEOS_DTC_CAN_EMERG_TX_QUEUE_FULL:    return "CAN_EMERG_TX_QUEUE_FULL";
        /* LoRa */
        case DEOS_DTC_LORA_DEV_NOT_READY:         return "LORA_DEV_NOT_READY";
        case DEOS_DTC_LORA_TX_QUEUE_FULL:         return "LORA_TX_QUEUE_FULL";
        case DEOS_DTC_LORA_RX_BUFFER_OVERFLOW:    return "LORA_RX_BUFFER_OVERFLOW";
        case DEOS_DTC_LORA_CRC_MISMATCH:          return "LORA_CRC_MISMATCH";
        case DEOS_DTC_LORA_FRAME_MALFORMED:       return "LORA_FRAME_MALFORMED";
        case DEOS_DTC_LORA_ACK_TIMEOUT:           return "LORA_ACK_TIMEOUT";
        case DEOS_DTC_LORA_UART_HW_ERR:           return "LORA_UART_HW_ERR";
        case DEOS_DTC_LORA_AUX_NOT_READY:         return "LORA_AUX_NOT_READY";
        /* Ethernet */
        case DEOS_DTC_ETH_LINK_DOWN:              return "ETH_LINK_DOWN";
        case DEOS_DTC_ETH_SOCKET_CREATE_FAILED:   return "ETH_SOCKET_CREATE_FAILED";
        case DEOS_DTC_ETH_SOCKET_BIND_FAILED:     return "ETH_SOCKET_BIND_FAILED";
        case DEOS_DTC_ETH_TX_QUEUE_FULL:          return "ETH_TX_QUEUE_FULL";
        case DEOS_DTC_ETH_TX_SEND_FAILED:         return "ETH_TX_SEND_FAILED";
        case DEOS_DTC_ETH_CLIENT_DISCONNECTED:    return "ETH_CLIENT_DISCONNECTED";
        case DEOS_DTC_ETH_FRAME_DECODE_ERR:       return "ETH_FRAME_DECODE_ERR";
        case DEOS_DTC_ETH_RX_RECV_FAILED:         return "ETH_RX_RECV_FAILED";
        /* Dispatcher */
        case DEOS_DTC_DISPATCH_TABLE_FULL:          return "DISPATCH_TABLE_FULL";
        case DEOS_DTC_DISPATCH_DUPLICATE_HANDLER:   return "DISPATCH_DUPLICATE_HANDLER";
        case DEOS_DTC_DISPATCH_HANDLER_NOT_FOUND:   return "DISPATCH_HANDLER_NOT_FOUND";
        /* Supervisor / Mode / Arming */
        case DEOS_DTC_ECU_TIMEOUT_TRACTION:         return "ECU_TIMEOUT_TRACTION";
        case DEOS_DTC_ECU_TIMEOUT_STEERING:         return "ECU_TIMEOUT_STEERING";
        case DEOS_DTC_ECU_TIMEOUT_BRAKE:            return "ECU_TIMEOUT_BRAKE";
        case DEOS_DTC_ECU_TIMEOUT_BMS_MAIN:         return "ECU_TIMEOUT_BMS_MAIN";
        case DEOS_DTC_ECU_TIMEOUT_BMS_AUX:          return "ECU_TIMEOUT_BMS_AUX";
        case DEOS_DTC_AUTONOMY_LINK_ABSENT:         return "AUTONOMY_LINK_ABSENT";
        case DEOS_DTC_AUTONOMY_CMD_IN_MANUAL:       return "AUTONOMY_CMD_IN_MANUAL";
        case DEOS_DTC_ARMING_BLOCKED_ECU_NOT_READY: return "ARMING_BLOCKED_ECU_NOT_READY";
        case DEOS_DTC_REMOTE_ECU_FAULT_ESCALATION:  return "REMOTE_ECU_FAULT_ESCALATION";
        case DEOS_DTC_REMOTE_ESTOP_ESCALATION:      return "REMOTE_ESTOP_ESCALATION";
        case DEOS_DTC_ECU_SUBSCRIBE_REJECTED:       return "ECU_SUBSCRIBE_REJECTED";
        case DEOS_DTC_MODE_CHANGE_REJECTED:         return "MODE_CHANGE_REJECTED";
        /* Traction */
        case DEOS_DTC_TRACTION_CMD_TIMEOUT:         return "TRACTION_CMD_TIMEOUT";
        case DEOS_DTC_TRACTION_INVERTER_FAULT:      return "TRACTION_INVERTER_FAULT";
        case DEOS_DTC_TRACTION_OVERCURRENT:         return "TRACTION_OVERCURRENT";
        case DEOS_DTC_TRACTION_MOTOR_OVERTEMP:      return "TRACTION_MOTOR_OVERTEMP";
        case DEOS_DTC_TRACTION_INVERTER_OVERTEMP:   return "TRACTION_INVERTER_OVERTEMP";
        case DEOS_DTC_TRACTION_SPEED_SENSOR_FAULT:  return "TRACTION_SPEED_SENSOR_FAULT";
        case DEOS_DTC_TRACTION_GEAR_MISMATCH:       return "TRACTION_GEAR_MISMATCH";
        /* Steering */
        case DEOS_DTC_STEERING_ENCODER_NOT_READY:   return "STEERING_ENCODER_NOT_READY";
        case DEOS_DTC_STEERING_HALL_NOT_READY:      return "STEERING_HALL_NOT_READY";
        case DEOS_DTC_STEERING_CPR_MISMATCH:        return "STEERING_CPR_MISMATCH";
        case DEOS_DTC_STEERING_CMD_TIMEOUT:         return "STEERING_CMD_TIMEOUT";
        case DEOS_DTC_STEERING_MOTOR_NOT_READY:     return "STEERING_MOTOR_NOT_READY";
        case DEOS_DTC_STEERING_OVERCURRENT:         return "STEERING_OVERCURRENT";
        /* Brake */
        case DEOS_DTC_BRAKE_CMD_TIMEOUT:            return "BRAKE_CMD_TIMEOUT";
        case DEOS_DTC_BRAKE_PRESSURE_SENSOR_FAULT:  return "BRAKE_PRESSURE_SENSOR_FAULT";
        case DEOS_DTC_BRAKE_ACTUATOR_STALL:         return "BRAKE_ACTUATOR_STALL";
        case DEOS_DTC_BRAKE_OVERCURRENT:            return "BRAKE_OVERCURRENT";
        case DEOS_DTC_BRAKE_ENDSTOP_FAULT:          return "BRAKE_ENDSTOP_FAULT";
        case DEOS_DTC_BRAKE_LOW_PRESSURE:           return "BRAKE_LOW_PRESSURE";
        /* BMS */
        case DEOS_DTC_BMS_PACK_OVERVOLTAGE:         return "BMS_PACK_OVERVOLTAGE";
        case DEOS_DTC_BMS_PACK_UNDERVOLTAGE:        return "BMS_PACK_UNDERVOLTAGE";
        case DEOS_DTC_BMS_CHARGE_OVERCURRENT:       return "BMS_CHARGE_OVERCURRENT";
        case DEOS_DTC_BMS_DISCHARGE_OVERCURRENT:    return "BMS_DISCHARGE_OVERCURRENT";
        case DEOS_DTC_BMS_OVERTEMPERATURE:          return "BMS_OVERTEMPERATURE";
        case DEOS_DTC_BMS_UNDERTEMPERATURE:         return "BMS_UNDERTEMPERATURE";
        case DEOS_DTC_BMS_CELL_IMBALANCE:           return "BMS_CELL_IMBALANCE";
        case DEOS_DTC_BMS_INTERNAL_ERROR:           return "BMS_INTERNAL_ERROR";
        case DEOS_DTC_BMS_INVALID_MEASUREMENT:      return "BMS_INVALID_MEASUREMENT";
        /* BMS Gateway */
        case DEOS_DTC_GW_MAIN_COMM_LOST:            return "GW_MAIN_COMM_LOST";
        case DEOS_DTC_GW_AUX_COMM_LOST:             return "GW_AUX_COMM_LOST";
        case DEOS_DTC_GW_CAN_BUS_OFF:               return "GW_CAN_BUS_OFF";
        case DEOS_DTC_GW_FD_BUS_OFF:                return "GW_FD_BUS_OFF";
        case DEOS_DTC_GW_INVALID_FRAME:             return "GW_INVALID_FRAME";
        case DEOS_DTC_GW_PROTOCOL_ERROR:            return "GW_PROTOCOL_ERROR";
        /* Sensors / IMU */
        case DEOS_DTC_IMU_I2C_BUS_ERROR:            return "IMU_I2C_BUS_ERROR";
        case DEOS_DTC_IMU_ACCEL_NOT_FOUND:          return "IMU_ACCEL_NOT_FOUND";
        case DEOS_DTC_IMU_GYRO_NOT_FOUND:           return "IMU_GYRO_NOT_FOUND";
        case DEOS_DTC_IMU_MAG_NOT_FOUND:            return "IMU_MAG_NOT_FOUND";
        case DEOS_DTC_IMU_READ_FAILED:              return "IMU_READ_FAILED";
        /* Lighting */
        case DEOS_DTC_LIGHTING_GPIO_INIT_FAILED:    return "LIGHTING_GPIO_INIT_FAILED";
        case DEOS_DTC_LIGHTING_OPEN_LOAD:           return "LIGHTING_OPEN_LOAD";
        case DEOS_DTC_LIGHTING_SHORT_CIRCUIT:       return "LIGHTING_SHORT_CIRCUIT";
        /* Calibration */
        case DEOS_DTC_CAL_PRECONDITION_FAILED:    return "CAL_PRECONDITION_FAILED";
        case DEOS_DTC_CAL_TIMEOUT:                return "CAL_TIMEOUT";
        case DEOS_DTC_CAL_SENSOR_NOISE:           return "CAL_SENSOR_NOISE";
        case DEOS_DTC_CAL_ENDSTOP_NOT_FOUND:      return "CAL_ENDSTOP_NOT_FOUND";
        case DEOS_DTC_CAL_OVERCURRENT:            return "CAL_OVERCURRENT";
        case DEOS_DTC_CAL_STORAGE_ERROR:          return "CAL_STORAGE_ERROR";
        case DEOS_DTC_CAL_DATA_CORRUPT:           return "CAL_DATA_CORRUPT";
        case DEOS_DTC_CAL_UNCALIBRATED:           return "CAL_UNCALIBRATED";
        /* OTA / Bootloader */
        case DEOS_DTC_OTA_SESSION_REJECTED:       return "OTA_SESSION_REJECTED";
        case DEOS_DTC_OTA_CHUNK_CRC_ERR:          return "OTA_CHUNK_CRC_ERR";
        case DEOS_DTC_OTA_FLASH_WRITE_ERR:        return "OTA_FLASH_WRITE_ERR";
        case DEOS_DTC_OTA_INTEGRITY_FAILED:       return "OTA_INTEGRITY_FAILED";
        case DEOS_DTC_OTA_BAD_OFFSET:             return "OTA_BAD_OFFSET";
        case DEOS_DTC_OTA_ROLLBACK_DETECTED:      return "OTA_ROLLBACK_DETECTED";
        default:                                    return "UNKNOWN_DTC";
    }
}

const char *deos_dtc_severity_name(deos_dtc_severity_t severity)
{
    switch (severity) {
        case DEOS_DTC_SEVERITY_INFO:     return "INFO";
        case DEOS_DTC_SEVERITY_WARNING:  return "WARNING";
        case DEOS_DTC_SEVERITY_ERROR:    return "ERROR";
        case DEOS_DTC_SEVERITY_CRITICAL: return "CRITICAL";
        default:                         return "UNKNOWN_SEV";
    }
}

const char *deos_dtc_state_name(deos_dtc_state_t state)
{
    switch (state) {
        case DEOS_DTC_STATE_INACTIVE: return "INACTIVE";
        case DEOS_DTC_STATE_ACTIVE:   return "ACTIVE";
        case DEOS_DTC_STATE_LATCHED:  return "LATCHED";
        default:                      return "UNKNOWN_STATE";
    }
}

const char *deos_cal_routine_name(uint8_t routine_id)
{
    switch (routine_id) {
        case DEOS_CAL_ROUTINE_ALL_AUTO:               return "ALL_AUTO";
        case DEOS_CAL_ROUTINE_TRACTION_THROTTLE_ZERO: return "TRACTION_THROTTLE_ZERO";
        case DEOS_CAL_ROUTINE_TRACTION_WHEEL_CIRCUM:  return "TRACTION_WHEEL_CIRCUM";
        case DEOS_CAL_ROUTINE_STEERING_ZERO_CENTER:   return "STEERING_ZERO_CENTER";
        case DEOS_CAL_ROUTINE_STEERING_ENDSTOPS:      return "STEERING_ENDSTOPS";
        case DEOS_CAL_ROUTINE_BRAKE_TARE:             return "BRAKE_TARE";
        case DEOS_CAL_ROUTINE_BRAKE_KISS_POINT:       return "BRAKE_KISS_POINT";
        case DEOS_CAL_ROUTINE_BRAKE_FULL:             return "BRAKE_FULL";
        case DEOS_CAL_ROUTINE_IMU_STATIC_BIAS:        return "IMU_STATIC_BIAS";
        case DEOS_CAL_ROUTINE_IMU_MAG_HARD_IRON:      return "IMU_MAG_HARD_IRON";
        default:                                      return "UNKNOWN_CAL_ROUTINE";
    }
}

const char *deos_cal_state_name(uint8_t cal_state)
{
    switch (cal_state) {
        case DEOS_CAL_STATE_IDLE:              return "IDLE";
        case DEOS_CAL_STATE_IN_PROGRESS:       return "IN_PROGRESS";
        case DEOS_CAL_STATE_WAITING_OPERATOR:  return "WAITING_OPERATOR";
        case DEOS_CAL_STATE_COMPLETED_UNSAVED: return "COMPLETED_UNSAVED";
        case DEOS_CAL_STATE_SAVED:             return "SAVED";
        case DEOS_CAL_STATE_ABORTED:           return "ABORTED";
        case DEOS_CAL_STATE_FAILED:            return "FAILED";
        default:                               return "UNKNOWN_CAL_STATE";
    }
}
