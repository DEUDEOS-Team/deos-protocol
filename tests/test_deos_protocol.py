import ctypes
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "python"))
import deos


class TestDeosProtocolPython(unittest.TestCase):
    def test_icd_ssot_constants(self):
        self.assertEqual(deos.DEOS_PROTOCOL_VERSION, 0x20)
        self.assertEqual(deos.DEOS_UNIVERSAL_HEADER_SIZE, 9)
        self.assertEqual(deos.DEOS_MAX_PAYLOAD_LEN, 60)

        # Compacted Node IDs
        self.assertEqual(deos.NODE_MAIN_STM32, 0x01)
        self.assertEqual(deos.NODE_GROUND_CONTROL, 0x02)
        self.assertEqual(deos.NODE_ROS_BRIDGE, 0x03)
        self.assertEqual(deos.NODE_BMS_GATEWAY, 0x22)
        self.assertFalse(hasattr(deos, "NODE_TEXTUAL"))

        # 6 zero-exception Message Classes
        self.assertEqual(deos.CLASS_SETPOINT, 0x0)
        self.assertEqual(deos.CLASS_COMMAND, 0x1)
        self.assertEqual(deos.CLASS_EVENT, 0x2)
        self.assertEqual(deos.CLASS_STATUS, 0x3)
        self.assertEqual(deos.CLASS_REQUEST, 0x4)
        self.assertEqual(deos.CLASS_RESPONSE, 0x5)
        self.assertFalse(hasattr(deos, "CLASS_SAFETY"))
        self.assertFalse(hasattr(deos, "CLASS_CONFIG"))
        self.assertFalse(hasattr(deos, "CLASS_NETWORK"))

        # Compacted 2-tier Service IDs (0x00..0x0A)
        self.assertEqual(deos.SERVICE_SYSTEM, 0x00)
        self.assertEqual(deos.SERVICE_DIAGNOSTIC, 0x01)
        self.assertEqual(deos.SERVICE_CALIBRATION, 0x02)
        self.assertEqual(deos.SERVICE_PARAMETERS, 0x03)
        self.assertEqual(deos.SERVICE_MOTION, 0x04)
        self.assertEqual(deos.SERVICE_TRACTION, 0x05)
        self.assertEqual(deos.SERVICE_STEERING, 0x06)
        self.assertEqual(deos.SERVICE_BRAKE, 0x07)
        self.assertEqual(deos.SERVICE_BMS, 0x08)
        self.assertEqual(deos.SERVICE_IMU, 0x09)
        self.assertEqual(deos.SERVICE_LIGHTING, 0x0A)
        self.assertEqual(deos.SERVICE_OTA, 0x0B)
        self.assertEqual(deos.CMD_OTA_STATUS, 0x01)
        self.assertEqual(deos.CMD_OTA_BEGIN, 0x02)
        self.assertEqual(deos.CMD_OTA_DATA, 0x03)
        self.assertEqual(deos.CMD_OTA_FINISH, 0x04)
        self.assertEqual(deos.CMD_OTA_REBOOT, 0x05)
        self.assertEqual(deos.CMD_OTA_CONFIRM, 0x06)
        self.assertEqual(deos.CMD_OTA_ABORT, 0x07)
        self.assertEqual(deos.OTA_MAX_CHUNK_DATA, 52)
        self.assertEqual(deos.DTC_OTA_SESSION_REJECTED, 0x0900)
        self.assertEqual(deos.DTC_OTA_ROLLBACK_DETECTED, 0x0905)
        self.assertEqual(deos.dtc_name(deos.DTC_OTA_CHUNK_CRC_ERR), "OTA_CHUNK_CRC_ERR")

        # Pattern A commands (zero GET_ prefixes)
        self.assertEqual(deos.CMD_SYSTEM_STATE, 0x01)
        self.assertEqual(deos.CMD_SYSTEM_PING, 0x05)
        self.assertFalse(hasattr(deos, "CMD_SYSTEM_PONG"))
        self.assertEqual(deos.CMD_DIAG_DTC, 0x01)
        self.assertEqual(deos.CMD_DIAG_CLEAR_DTCS, 0x02)
        self.assertEqual(deos.CMD_DIAG_NET_STATS, 0x03)
        self.assertFalse(hasattr(deos, "CMD_DIAG_FAULT_EVENT"))
        self.assertFalse(hasattr(deos, "CMD_DIAG_FAULTS"))
        self.assertEqual(deos.CMD_PARAM_READ, 0x01)
        self.assertEqual(deos.CMD_PARAM_WRITE, 0x02)
        self.assertEqual(deos.CMD_MOTION_CMD_VEL, 0x01)
        self.assertEqual(deos.CMD_MOTION_BRAKE, 0x05)
        self.assertEqual(deos.CMD_IMU_ALL_DATA, 0x01)
        self.assertEqual(deos.CMD_IMU_ACCEL, 0x02)
        self.assertEqual(deos.CMD_LIGHTING_STATUS, 0x01)
        self.assertEqual(deos.CMD_LIGHTING_SET_LIGHT, 0x02)
        self.assertEqual(deos.LIGHT_HAZARD, 0x05)

        # Modes (NORMAL removed, TEST kept)
        self.assertEqual(deos.MODE_MANUAL, 0x00)
        self.assertEqual(deos.MODE_AUTONOMOUS, 0x01)
        self.assertEqual(deos.MODE_SERVICE, 0x02)
        self.assertEqual(deos.MODE_TEST, 0x03)
        self.assertFalse(hasattr(deos, "MODE_NORMAL"))

        # DTC registry (global 16-bit IDs preserved, INFO retained)
        self.assertEqual(deos.DTC_ID_END_OF_LIST, 0x0000)
        self.assertEqual(deos.DTC_CAN_BUS_OFF, 0x0047)
        self.assertEqual(deos.DTC_BMS_PACK_OVERVOLTAGE, 0x0400)
        self.assertEqual(deos.DTC_GW_MAIN_COMM_LOST, 0x0500)
        self.assertEqual(deos.DTC_CAL_UNCALIBRATED, 0x0807)
        self.assertEqual(deos.DTC_SEVERITY_INFO, 0x01)
        self.assertEqual(deos.dtc_name(deos.DTC_CAN_BUS_OFF), "CAN_BUS_OFF")
        self.assertEqual(deos.cal_routine_name(deos.CAL_ROUTINE_STEERING_ENDSTOPS), "STEERING_ENDSTOPS")
        self.assertEqual(deos.cal_state_name(deos.CAL_STATE_SAVED), "SAVED")
        self.assertEqual(deos.dtc_severity_name(deos.DTC_SEVERITY_ERROR), "ERROR")
        self.assertEqual(deos.dtc_state_name(deos.DTC_STATE_LATCHED), "LATCHED")

        self.assertEqual(
            deos.DeosMessage(service=deos.SERVICE_MOTION, command=deos.CMD_MOTION_CMD_VEL).command_name,
            "CMD_VEL",
        )
        self.assertEqual(
            deos.DeosMessage(service=deos.SERVICE_PARAMETERS, command=deos.CMD_PARAM_WRITE).command_name,
            "WRITE",
        )
        self.assertEqual(
            deos.DeosMessage(service=deos.SERVICE_IMU, command=deos.CMD_IMU_GYRO).command_name,
            "GYRO",
        )
        self.assertEqual(
            deos.DeosMessage(service=deos.SERVICE_LIGHTING, command=deos.CMD_LIGHTING_SET_LIGHT).command_name,
            "SET_LIGHT",
        )

    def test_registry_abi_and_dynamic_sizing(self):
        argtypes = deos._lib.deos_registry_register_for_node.argtypes
        self.assertIs(argtypes[1], ctypes.c_int)
        self.assertIs(argtypes[2], ctypes.c_int)
        self.assertIs(argtypes[3], ctypes.c_int)

        with self.assertRaises(TypeError):
            deos.DeosRegistry()
        with self.assertRaises(ValueError):
            deos.DeosRegistry(deos.NODE_INVALID)

        reg_size = deos._lib.deos_registry_sizeof()
        reg = deos.DeosRegistry(deos.NODE_TRACTION)
        self.assertEqual(len(reg._reg_buf), reg_size)

        with self.assertRaises(ValueError):
            reg.register_for_node(deos.NODE_INVALID, deos.CLASS_COMMAND, deos.SERVICE_TRACTION, 0, lambda _m: None)

        registered = 0
        for cmd_id in range(256):
            rc = reg.register(
                deos.CLASS_COMMAND, deos.SERVICE_TRACTION, cmd_id,
                lambda _m: None
            )
            if rc != 0:
                break
            registered += 1
        self.assertGreaterEqual(registered, 32)
        self.assertEqual(len(reg._c_callbacks), registered)

        dup_rc = reg.register(
            deos.CLASS_COMMAND, deos.SERVICE_TRACTION, 0,
            lambda _m: None
        )
        self.assertNotEqual(dup_rc, 0)
        self.assertEqual(len(reg._c_callbacks), registered)

    def test_little_endian_codec_bounds(self):
        self.assertEqual(deos.get_u16_le(deos.put_u16_le(0x1234)), 0x1234)
        self.assertEqual(deos.get_i16_le(deos.put_i16_le(-1500)), -1500)
        self.assertEqual(deos.get_u32_le(deos.put_u32_le(0xAABBCCDD)), 0xAABBCCDD)
        self.assertEqual(deos.get_i32_le(deos.put_i32_le(-123456)), -123456)

        for fn, bad_inputs in [
            (deos.get_u16_le, [b"", b"\x01"]),
            (deos.get_i16_le, [b"", b"\x01"]),
            (deos.get_u32_le, [b"", b"\x01", b"\x01\x02", b"\x01\x02\x03"]),
            (deos.get_i32_le, [b"", b"\x01", b"\x01\x02", b"\x01\x02\x03"]),
        ]:
            for bad in bad_inputs:
                with self.assertRaises(ValueError):
                    fn(bad)

    def test_strict_frame_decode(self):
        msg = deos.DeosMessage(
            destination=deos.NODE_TRACTION,
            source=deos.NODE_GROUND_CONTROL,
            message_class=deos.CLASS_SETPOINT,
            service=deos.SERVICE_MOTION,
            command=deos.CMD_MOTION_CMD_VEL,
            payload=b"\x01\x02\x03\x04",
        )
        wire = msg.encode()
        decoded = deos.DeosMessage.decode(wire)
        self.assertIsNotNone(decoded)
        self.assertEqual(decoded.version, 0x20)
        self.assertEqual(decoded.payload, b"\x01\x02\x03\x04")
        self.assertIsNone(deos.DeosMessage.decode(wire + b"\x00"))

        # Old v1.2 (0x12) must be rejected
        bad_ver = bytearray(wire)
        bad_ver[3] = 0x12
        self.assertIsNone(deos.DeosMessage.decode(bytes(bad_ver)))

    def test_unicast_dispatch_order_independence(self):
        msg = deos.DeosMessage(
            destination=deos.NODE_TRACTION,
            source=deos.NODE_GROUND_CONTROL,
            message_class=deos.CLASS_SETPOINT,
            service=deos.SERVICE_MOTION,
            command=deos.CMD_MOTION_CMD_VEL,
            payload=b"\x01\x02\x03\x04",
        )
        reg = deos.DeosRegistry(deos.NODE_TRACTION)
        calls = []
        self.assertEqual(
            reg.register_for_node(deos.NODE_GLOBAL_BROADCAST, deos.CLASS_SETPOINT, deos.SERVICE_MOTION,
                                  deos.CMD_MOTION_CMD_VEL, lambda _m: calls.append("wildcard")),
            0,
        )
        self.assertEqual(
            reg.register(deos.CLASS_SETPOINT, deos.SERVICE_MOTION,
                         deos.CMD_MOTION_CMD_VEL, lambda _m: calls.append("exact")),
            0,
        )
        self.assertEqual(reg.dispatch(msg), 1)
        self.assertEqual(calls, ["exact"])


if __name__ == "__main__":
    unittest.main()
