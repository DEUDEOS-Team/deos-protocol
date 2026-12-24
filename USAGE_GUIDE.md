# DEOS Protocol Kullanım Rehberi (v2.0 / `0x20`)

Bu rehber, **`deos-protocol`** kütüphanesini **Python**, **C/C++ (ROS 2 / Masaüstü)** ve **Gömülü (STM32 / `deos-core`)** projelerinde doğru biçimde kullanmak için hazırlanmıştır.

---

## 1. `deos-protocol` Ne Yapar?

`deos-protocol`, DEOS ekosisteminin **işletim sisteminden bağımsız, `malloc` kullanmayan, saf ANSI C99** protokol katmanıdır:

1. **Tek Doğruluk Kaynağı (SSOT) Sözlük & Tipler** (`include/deos/deos_icd.h`, `include/deos/deos_types.h`)
   - Protokol sürümü (`DEOS_PROTOCOL_VERSION = 0x20`), 6 mesaj sınıfı, 8 öncelik, sıkıştırılmış Node ID'ler, 11 boşluksuz servis, Desen A komutlar, global 16-bit DTC kayıt defteri (`deos_dtc_id_t`) ve tüm `__attribute__((packed))` payload struct'ları.
2. **Evrensel Çerçeve (Universal Frame)** (`include/deos/deos_frame.h`, `src/deos_frame.c`)
   - 9 baytlık sabit başlık + $N$ bayt (0–60) payload kodlama (`deos_frame_encode`) ve sıkı doğrulamalı çözme (`deos_frame_decode`).
   - İnsan okunur string çözücüler: `deos_node_name`, `deos_service_name`, `deos_class_name`, `deos_command_name`, `deos_dtc_name`, `deos_dtc_severity_name`, `deos_dtc_state_name`.
3. **Little-Endian Codec** (`include/deos/deos_codec.h`, `src/deos_codec.c`)
   - Mimariden bağımsız 16/32-bit okuma/yazma (`deos_put_u16_le`, `deos_get_i16_le`, `deos_put_u32_le`, `deos_get_i32_le` vb.).
4. **Opsiyonel Mesaj Handler Registry** (`include/deos/deos_registry.h`, `src/deos_registry.c`)
   - Gelen mesajları `(local_node, message_class, service, command)` anahtarına göre yönlendiren sabit boyutlu tablo.

---

## 2. 9-Baytlık Evrensel Çerçeve (Universal Frame)

```text
Byte 0: Destination Node (uint8_t)
Byte 1: Source Node      (uint8_t)
Byte 2: Priority         (uint8_t)
Byte 3: Version          (uint8_t, zorunlu: 0x20 = v2.0)
Byte 4: Message Class    (uint8_t, 0..5)
Byte 5: Service ID       (uint8_t, 0x00..0x0A)
Byte 6: Command ID       (uint8_t)
Byte 7: Sequence         (uint8_t, 0..255)
Byte 8: Payload Length   (uint8_t, N = 0..60)
Byte 9..9+N-1: Payload   (uint8_t[N], Little-Endian)
```

---

## 3. Global DTC Yönetimi (`DEOS_SERVICE_DIAGNOSTIC = 0x01`)

| Cmd ID | Sembol | Gelen Sınıf | Payload & Yanıt |
|---|---|---|---|
| `0x01` | `DEOS_CMD_DIAG_DTC` | `REQUEST` (0 B) | **11 B `RESPONSE` akışı** (50 ms aralıklı): `[u8 result_code, 10 B deos_dtc_record_payload]`, son paket `dtc_id = 0x0000` (`END_OF_LIST`). Meşgulken 1 B `[0x05]` (`DEOS_RESULT_BUSY`). |
| `0x01` | `DEOS_CMD_DIAG_DTC` | — (`EVENT`) | **10 B ham `EVENT`**: `[10 B deos_dtc_record_payload]` (`result_code` yok, `END_OF_LIST` yok). Yeni kayıt, durum değişimi (`INACTIVE↔ACTIVE↔LATCHED`) veya severity yükselmesinde otomatik itilir. |
| `0x02` | `DEOS_CMD_DIAG_CLEAR_DTCS` | `COMMAND` (0 B veya 2 B) | `0 B`: tüm DTC'leri siler; `2 B u16 dtc_id LE`: tekil DTC siler. Unicast `RESPONSE`: 1 B `[result_code]`. |
| `0x03` | `DEOS_CMD_DIAG_NET_STATS` | `REQUEST` (0–1 B) | `RESPONSE`: `[result_code, 30 B net stats]` |

### Python Örneği
```python
import sys
sys.path.insert(0, "/yol/deos-protocol/python")
import deos

def on_dtc_msg(msg: deos.DeosMessage) -> None:
    if msg.service != deos.SERVICE_DIAGNOSTIC or msg.command != deos.CMD_DIAG_DTC:
        return

    if msg.message_class == deos.CLASS_RESPONSE:
        if len(msg.payload) < 1:
            return
        res = msg.payload[0]
        if res != deos.RESULT_SUCCESS or len(msg.payload) < 11:
            print(f"[{msg.source_name}] DTC RESPONSE err={res}")
            return
        rec = msg.payload[1:11]
    elif msg.message_class == deos.CLASS_EVENT and len(msg.payload) >= 10:
        rec = msg.payload[0:10]
    else:
        return

    dtc_id   = deos.get_u16_le(rec[0:2])
    severity = rec[2]
    state    = rec[3]
    count    = deos.get_u16_le(rec[4:6])
    last_ms  = deos.get_u32_le(rec[6:10])

    if dtc_id == deos.DTC_ID_END_OF_LIST:
        print(f"[{msg.source_name}] DTC listesi tamamlandı.")
        return

    print(
        f"[{msg.source_name}] {deos.dtc_name(dtc_id)} (0x{dtc_id:04X}) | "
        f"Sev={deos.dtc_severity_name(severity)} | State={deos.dtc_state_name(state)} | "
        f"Adet={count} | Son={last_ms} ms"
    )
```

---

## 4. Kütüphane Testlerini Çalıştırma

```bash
cmake -S . -B /tmp/build_proto_dtc -DDEOS_PROTOCOL_BUILD_TESTS=ON
cmake --build /tmp/build_proto_dtc
ctest --test-dir /tmp/build_proto_dtc --output-on-failure
```
