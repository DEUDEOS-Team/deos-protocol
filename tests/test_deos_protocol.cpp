#include <cassert>
#include <cerrno>
#include <cstring>
#include <iostream>
#include <vector>

#include <deos/deos_codec.h>
#include <deos/deos_frame.h>
#include <deos/deos_icd.h>
#include <deos/deos_registry.h>
#include <deos/deos_types.h>

static_assert(DEOS_PROTOCOL_VERSION == 0x20, "DEOS v2.0 wire version must be 0x20");
static_assert(sizeof(struct deos_parameter_payload) == 2, "deos_parameter_payload header must be 2 B");
static_assert(sizeof(struct deos_subscribe_req_payload) == 6, "deos_subscribe_req_payload must be 6 B");
static_assert(sizeof(struct deos_subscribe_resp_payload) == 5, "deos_subscribe_resp_payload must be 5 B");
static_assert(sizeof(struct deos_dtc_record_payload) == 10, "deos_dtc_record_payload must be 10 B");
static_assert(sizeof(struct deos_calibration_start_payload) == 8, "deos_calibration_start_payload must be 8 B");
static_assert(sizeof(struct deos_calibration_status_payload) == 8, "deos_calibration_status_payload must be 8 B");
static_assert(sizeof(struct deos_calibration_save_payload) == 1, "deos_calibration_save_payload must be 1 B");
static_assert(sizeof(struct deos_node_info_payload) == 20, "deos_node_info_payload must be 20 B");
static_assert(sizeof(struct deos_motion_cmd_vel_payload) == 4, "deos_motion_cmd_vel_payload must be 4 B");
static_assert(sizeof(struct deos_motion_linear_vel_payload) == 4, "deos_motion_linear_vel_payload must be 4 B");
static_assert(sizeof(struct deos_motion_angular_vel_payload) == 2, "deos_motion_angular_vel_payload must be 2 B");
static_assert(sizeof(struct deos_motion_steering_angle_payload) == 4, "deos_motion_steering_angle_payload must be 4 B");
static_assert(sizeof(struct deos_motion_brake_payload) == 4, "deos_motion_brake_payload must be 4 B");
static_assert(sizeof(struct deos_traction_status_payload) == 10, "deos_traction_status_payload must be 10 B");
static_assert(sizeof(struct deos_steering_status_payload) == 9, "deos_steering_status_payload must be 9 B");
static_assert(sizeof(struct deos_brake_status_payload) == 9, "deos_brake_status_payload must be 9 B");
static_assert(sizeof(struct deos_bms_status_payload) == 16, "deos_bms_status_payload must be 16 B");
static_assert(sizeof(struct deos_bms_cell_voltages_batch_hdr) == 2, "deos_bms_cell_voltages_batch_hdr must be 2 B");
static_assert(sizeof(struct deos_bms_temperatures_batch_hdr) == 2, "deos_bms_temperatures_batch_hdr must be 2 B");
static_assert(sizeof(struct deos_bms_balancing_payload) == 5, "deos_bms_balancing_payload must be 5 B");
static_assert(sizeof(struct deos_imu_all_payload) == 18, "deos_imu_all_payload must be 18 B");
static_assert(sizeof(struct deos_imu_vec3_payload) == 6, "deos_imu_vec3_payload must be 6 B");
static_assert(sizeof(struct deos_lighting_status_payload) == 6, "deos_lighting_status_payload must be 6 B");
static_assert(sizeof(struct deos_lighting_set_payload) == 2, "deos_lighting_set_payload must be 2 B");
static_assert(sizeof(struct deos_ota_status_payload) == 16, "deos_ota_status_payload must be 16 B");
static_assert(sizeof(struct deos_ota_begin_payload) == 12, "deos_ota_begin_payload must be 12 B");
static_assert(sizeof(struct deos_ota_begin_resp_payload) == 11, "deos_ota_begin_resp_payload must be 11 B");
static_assert(sizeof(struct deos_ota_data_hdr) == 6, "deos_ota_data_hdr must be 6 B");
static_assert(sizeof(struct deos_ota_data_resp_payload) == 4, "deos_ota_data_resp_payload must be 4 B");
static_assert(sizeof(struct deos_ota_finish_payload) == 32, "deos_ota_finish_payload must be 32 B");
static_assert(sizeof(struct deos_ota_reboot_payload) == 2, "deos_ota_reboot_payload must be 2 B");
static_assert(sizeof(struct deos_ota_data_hdr) + DEOS_OTA_MAX_CHUNK_DATA <= DEOS_MAX_PAYLOAD_LEN,
              "OTA_DATA packet must fit inside DEOS_MAX_PAYLOAD_LEN");

struct DispatchLog {
    std::vector<const char*> calls;
};

static int exact_handler(const deos_message_t*, void* user_data) {
    static_cast<DispatchLog*>(user_data)->calls.push_back("exact");
    return 0;
}

static int wildcard_handler(const deos_message_t*, void* user_data) {
    static_cast<DispatchLog*>(user_data)->calls.push_back("wildcard");
    return 0;
}

static deos_result_t dummy_telemetry_provider(const deos_message_t*, uint8_t* out_buf,
                                              uint8_t* out_len, void*) {
    out_buf[0] = 0x5A;
    *out_len = 1;
    return DEOS_RESULT_SUCCESS;
}

static deos_result_t dummy_command_handler(const deos_message_t*, uint8_t*,
                                           uint8_t* out_resp_len, void*) {
    *out_resp_len = 0;
    return DEOS_RESULT_SUCCESS;
}

static void test_codec() {
    uint8_t buf[8]{};
    deos_put_u16_le(buf, 0x1234);
    assert(buf[0] == 0x34 && buf[1] == 0x12);
    assert(deos_get_u16_le(buf) == 0x1234);

    deos_put_i16_le(buf, -1500);
    assert(deos_get_i16_le(buf) == -1500);

    deos_put_u32_le(buf, 0xAABBCCDDu);
    assert(deos_get_u32_le(buf) == 0xAABBCCDDu);

    deos_put_i32_le(buf, -123456);
    assert(deos_get_i32_le(buf) == -123456);
}

static void test_registry_sizeof_and_typed_entries() {
    assert(deos_registry_sizeof() == sizeof(deos_registry_t));

    deos_registry_t reg{};
    assert(deos_registry_init(&reg) == 0);

    assert(deos_registry_register_telemetry_for_node(
               &reg, DEOS_NODE_IMU, DEOS_SERVICE_IMU, DEOS_CMD_IMU_ACCEL,
               dummy_telemetry_provider, nullptr) == 0);
    assert(deos_registry_register_command_for_node(
               &reg, DEOS_NODE_MAIN_STM32, DEOS_SERVICE_LIGHTING, DEOS_CMD_LIGHTING_SET_LIGHT,
               dummy_command_handler, nullptr) == 0);

    const deos_registry_entry_t* t_entry =
        deos_registry_find_entry(&reg, DEOS_NODE_IMU, DEOS_CLASS_REQUEST,
                                 DEOS_SERVICE_IMU, DEOS_CMD_IMU_ACCEL);
    assert(t_entry != nullptr && t_entry->kind == DEOS_HANDLER_TELEMETRY);
    assert(t_entry->fn.telemetry == dummy_telemetry_provider);

    const deos_registry_entry_t* c_entry =
        deos_registry_find_entry(&reg, DEOS_NODE_MAIN_STM32, DEOS_CLASS_COMMAND,
                                 DEOS_SERVICE_LIGHTING, DEOS_CMD_LIGHTING_SET_LIGHT);
    assert(c_entry != nullptr && c_entry->kind == DEOS_HANDLER_COMMAND);
    assert(c_entry->fn.command == dummy_command_handler);

    // Duplicate on same (node, class, service, cmd) must be rejected
    assert(deos_registry_register_telemetry_for_node(
               &reg, DEOS_NODE_IMU, DEOS_SERVICE_IMU, DEOS_CMD_IMU_ACCEL,
               dummy_telemetry_provider, nullptr) == -EEXIST);
}

static void test_frame_encode_decode() {
    deos_message_t tx{};
    tx.destination = DEOS_NODE_IMU;
    tx.source = DEOS_NODE_ROS_BRIDGE;
    tx.priority = DEOS_PRIO_SERVICE;
    tx.version = DEOS_PROTOCOL_VERSION;
    tx.message_class = DEOS_CLASS_REQUEST;
    tx.service = DEOS_SERVICE_IMU;
    tx.command = DEOS_CMD_IMU_ALL_DATA;
    tx.sequence = 7;
    tx.payload_len = 0;

    uint8_t buf[32]{};
    int len = deos_frame_encode(&tx, buf, sizeof(buf));
    assert(len == DEOS_UNIVERSAL_HEADER_SIZE);

    deos_message_t rx{};
    assert(deos_frame_decode(buf, static_cast<size_t>(len), &rx) == 0);
    assert(rx.version == 0x20);
    assert(std::strcmp(deos_node_name(DEOS_NODE_MAIN_STM32), "MAIN_STM32") == 0);
    assert(std::strcmp(deos_node_name(DEOS_NODE_ROS_BRIDGE), "ROS_BRIDGE") == 0);
    assert(std::strcmp(deos_node_name(DEOS_NODE_BMS_GATEWAY), "BMS_GATEWAY") == 0);
    assert(std::strcmp(deos_class_name(DEOS_CLASS_SETPOINT), "SETPOINT") == 0);
    assert(std::strcmp(deos_service_name(DEOS_SERVICE_PARAMETERS), "PARAMETERS") == 0);
    assert(std::strcmp(deos_service_name(DEOS_SERVICE_IMU), "IMU") == 0);
    assert(std::strcmp(deos_service_name(DEOS_SERVICE_OTA), "OTA") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_BEGIN), "BEGIN") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_DATA), "DATA") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_FINISH), "FINISH") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_REBOOT), "REBOOT") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_CONFIRM), "CONFIRM") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_OTA, DEOS_CMD_OTA_ABORT), "ABORT") == 0);
    assert(std::strcmp(deos_dtc_name(DEOS_DTC_OTA_INTEGRITY_FAILED), "OTA_INTEGRITY_FAILED") == 0);
    assert(std::strcmp(deos_dtc_name(DEOS_DTC_OTA_ROLLBACK_DETECTED), "OTA_ROLLBACK_DETECTED") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_IMU, DEOS_CMD_IMU_ALL_DATA), "ALL_DATA") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_IMU, DEOS_CMD_IMU_ACCEL), "ACCEL") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_PARAMETERS, DEOS_CMD_PARAM_READ), "READ") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_PARAMETERS, DEOS_CMD_PARAM_WRITE), "WRITE") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_DIAGNOSTIC, DEOS_CMD_DIAG_DTC), "DTC") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_DIAGNOSTIC, DEOS_CMD_DIAG_CLEAR_DTCS), "CLEAR_DTCS") == 0);
    assert(std::strcmp(deos_command_name(DEOS_SERVICE_LIGHTING, DEOS_CMD_LIGHTING_SET_LIGHT), "SET_LIGHT") == 0);
    assert(std::strcmp(deos_dtc_name(DEOS_DTC_CAN_BUS_OFF), "CAN_BUS_OFF") == 0);
    assert(std::strcmp(deos_cal_routine_name(DEOS_CAL_ROUTINE_IMU_STATIC_BIAS), "IMU_STATIC_BIAS") == 0);
    assert(std::strcmp(deos_cal_state_name(DEOS_CAL_STATE_IN_PROGRESS), "IN_PROGRESS") == 0);
    assert(std::strcmp(deos_dtc_severity_name(DEOS_DTC_SEVERITY_INFO), "INFO") == 0);
    assert(std::strcmp(deos_dtc_severity_name(DEOS_DTC_SEVERITY_CRITICAL), "CRITICAL") == 0);
    assert(std::strcmp(deos_dtc_state_name(DEOS_DTC_STATE_INACTIVE), "INACTIVE") == 0);
    assert(std::strcmp(deos_dtc_state_name(DEOS_DTC_STATE_ACTIVE), "ACTIVE") == 0);
    assert(std::strcmp(deos_dtc_state_name(DEOS_DTC_STATE_LATCHED), "LATCHED") == 0);

    // Trailing byte rejected
    buf[len] = 0xAA;
    assert(deos_frame_decode(buf, static_cast<size_t>(len + 1), &rx) == -EBADMSG);

    // Truncated payload rejected
    buf[DEOS_UF_LEN_OFFSET] = 2;
    assert(deos_frame_decode(buf, static_cast<size_t>(len + 1), &rx) == -EBADMSG);

    // Oversized payload rejected
    buf[DEOS_UF_LEN_OFFSET] = DEOS_MAX_PAYLOAD_LEN + 1;
    assert(deos_frame_decode(buf, static_cast<size_t>(len), &rx) == -EMSGSIZE);

    // Legacy v1.2 (0x12) version rejected
    buf[DEOS_UF_LEN_OFFSET] = 0;
    buf[DEOS_UF_VER_OFFSET] = 0x12;
    assert(deos_frame_decode(buf, static_cast<size_t>(len), &rx) == -EPROTONOSUPPORT);
}

static void test_registry_dispatch_and_find() {
    deos_message_t unicast{};
    unicast.destination = DEOS_NODE_TRACTION;
    unicast.message_class = DEOS_CLASS_SETPOINT;
    unicast.service = DEOS_SERVICE_MOTION;
    unicast.command = DEOS_CMD_MOTION_CMD_VEL;

    deos_message_t other_unicast = unicast;
    other_unicast.destination = DEOS_NODE_STEERING;

    deos_message_t broadcast = unicast;
    broadcast.destination = DEOS_NODE_GLOBAL_BROADCAST;

    // Invalid node rejected
    {
        deos_registry_t reg{};
        assert(deos_registry_init(&reg) == 0);
        DispatchLog log{};
        assert(deos_registry_register_for_node(&reg, DEOS_NODE_INVALID, DEOS_CLASS_SETPOINT,
                                               DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                               exact_handler, &log) == -EINVAL);
    }

    // Order A: wildcard before exact
    {
        deos_registry_t reg{};
        assert(deos_registry_init(&reg) == 0);
        DispatchLog log{};
        assert(deos_registry_register_for_node(&reg, DEOS_NODE_GLOBAL_BROADCAST, DEOS_CLASS_SETPOINT,
                                               DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                               wildcard_handler, &log) == 0);
        assert(deos_registry_register_for_node(&reg, DEOS_NODE_TRACTION, DEOS_CLASS_SETPOINT,
                                               DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                               exact_handler, &log) == 0);

        void* ud = nullptr;
        assert(deos_registry_find(&reg, DEOS_NODE_TRACTION, DEOS_CLASS_SETPOINT,
                                  DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                  &ud) == exact_handler);
        assert(deos_registry_find(&reg, DEOS_NODE_STEERING, DEOS_CLASS_SETPOINT,
                                  DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                  &ud) == wildcard_handler);

        assert(deos_registry_dispatch(&reg, &unicast) == 1);
        assert(log.calls.size() == 1 && std::strcmp(log.calls[0], "exact") == 0);

        log.calls.clear();
        assert(deos_registry_dispatch(&reg, &other_unicast) == 1);
        assert(log.calls.size() == 1 && std::strcmp(log.calls[0], "wildcard") == 0);

        log.calls.clear();
        assert(deos_registry_dispatch(&reg, &broadcast) == 2);
        assert(log.calls.size() == 2);
    }

    // Order B: exact before wildcard
    {
        deos_registry_t reg{};
        assert(deos_registry_init(&reg) == 0);
        DispatchLog log{};
        assert(deos_registry_register_for_node(&reg, DEOS_NODE_TRACTION, DEOS_CLASS_SETPOINT,
                                               DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                               exact_handler, &log) == 0);
        assert(deos_registry_register_for_node(&reg, DEOS_NODE_GLOBAL_BROADCAST, DEOS_CLASS_SETPOINT,
                                               DEOS_SERVICE_MOTION, DEOS_CMD_MOTION_CMD_VEL,
                                               wildcard_handler, &log) == 0);

        assert(deos_registry_dispatch(&reg, &unicast) == 1);
        assert(log.calls.size() == 1 && std::strcmp(log.calls[0], "exact") == 0);

        log.calls.clear();
        assert(deos_registry_dispatch(&reg, &other_unicast) == 1);
        assert(log.calls.size() == 1 && std::strcmp(log.calls[0], "wildcard") == 0);

        log.calls.clear();
        assert(deos_registry_dispatch(&reg, &broadcast) == 2);
        assert(log.calls.size() == 2);
    }
}

int main() {
    test_codec();
    test_registry_sizeof_and_typed_entries();
    test_frame_encode_decode();
    test_registry_dispatch_and_find();
    std::cout << "ALL deos_protocol v2.0 C++17 tests passed.\n";
    return 0;
}
