# RICE MATE: Arduino UART sender + ESP32 web display

The ESP32 now receives the supplied Uno master's text messages through
**Serial1 at 9600 baud, 8 data bits, no parity, 1 stop bit**. The existing offline
web UI, live credits/grams/progress, rice cards, connection indicators, and
captive portal are retained. All sensor and bill handling stays on the Uno.

## Serial ports and existing wiring

The ESP32 receiver is configured in `WebUIConfig.h` and starts with the equivalent
of the exact pin configuration requested:

```cpp
Serial1.begin(9600, SERIAL_8N1, 16, 17); // RX = 16, TX = 17
```

| Connection | Wiring |
| --- | --- |
| Uno software UART TX | Pin 11 → shifter HV1 → LV1 → ESP32 GPIO 16 / RX |
| ESP32 UART TX | GPIO 17 is configured; unused by this receive-only protocol |
| Uno software UART RX | Pin 10 remains unwired, as in the supplied master |
| Shifter HV | Uno 5 V |
| Shifter LV | ESP32 3.3 V |
| Ground | Uno, ESP32, and shifter share GND |

The existing level shifter adapts the Uno's 5 V TX to the ESP32's 3.3 V RX.
The current master sends one way, so there are no acknowledgments or commands
sent from ESP32 TX. The ESP32 receiver no longer uses Wire, an I2C address,
or SDA/SCL pins. USB Serial is separate: the ESP32 Serial Monitor uses
**115200 baud**, while the supplied Uno Serial Monitor uses **9600 baud**.

## Supplied master and message format

Use the UART master sketch supplied in the conversation. It uses
`SoftwareSerial link(10, 11)` at 9600 baud, preserves HX711 pins 7/6 and bill
input pin 2, loads the existing EEPROM calibration, supports Serial `t` / `T`
for tare, and sends updated readings on bill/weight changes. It also resends
its current values **every second**, even if they have not changed. The ESP32
changes do not modify that master sketch or its hardware operations.

Each transmission is a line such as:

```text
W:125.3,C:20,R:1
```

| Field | Meaning |
| --- | --- |
| `W` | Decimal weight in grams |
| `C` | Unsigned accumulated credits in **whole pesos** |
| `R` | `1` = scale calibrated/ready, `0` = not ready |

Fields must appear in the shown order with uppercase labels, commas, and no
extra spaces or trailing fields. The sender's `println()` adds `\r\n`; the
receiver also accepts lines ending in `\n`. Credits convert to integer centavos
internally (`C:20` → 2000). Weight rounds to the nearest signed whole gram
(`W:125.3` → 125 g, `W:125.6` → 126 g). Targets and current weight remain
separate integer gram values. The parser accepts decimal weights without using
floating-point arithmetic and rejects incomplete fields, NaN/infinity notation,
invalid readiness flags, negative/fractional credits, and integer overflow.
Accepted weights are currently -500,000 through +500,000 grams, configured in
`SensorData.h`; monetary values must fit in uint32 centavos after conversion.

## Non-blocking UART reception

`UARTModule.cpp` polls `Serial1.available()` and reads available bytes into a
fixed **64-byte buffer**. Fragments remain buffered between loop iterations.
Only a complete newline-terminated line can update the display model. There
are no callbacks, critical sections, `readStringUntil()` calls, dynamic line
strings, or waits for the rest of a message.

Lines exceeding 63 buffered bytes and lines containing unexpected control bytes
are discarded until the next newline. A partial line idle for **500 ms** is
rejected and cleared. This prevents truncated data from joining a later message.
Processing is bounded per pass so noisy input still leaves time for DNS/HTTP.
Multiple complete messages can be consumed in one pass; the latest valid values
are shown. Empty lines do not refresh the connection status.

`WebUI::tick()` applies valid readings and prints rounded weight/whole-peso
credits to USB Serial. Errors are reported as `UART communication error: ...`.
Web handlers also consume pending serial data before checking rice-selection
locks. `UARTModule.h`, `UARTModule.cpp`, and `SensorData.h` replace the old
I2C receiver and packed binary packet implementation.

Configuration in `WebUIConfig.h`:

```cpp
#define UART_RX_PIN 16
#define UART_TX_PIN 17
#define UART_BAUD_RATE 9600
#define UART_COMMUNICATION_TIMEOUT_MS 3000UL
#define UART_LINE_TIMEOUT_MS 500UL
#define UART_SERIAL_DEBUG 1
```

## Connection status and authoritative readings

- **Arduino Connected:** a valid complete line has been processed within 3 seconds.
- **Communication Error:** malformed/oversized/timed-out input or UART startup failure.
- **Arduino Disconnected:** no recent valid line is available. An input error ages
  into Disconnected if traffic stops; a new valid line restores the connection.

The one-second master heartbeat maintains the connection even when values stay
constant. Invalid lines and timeouts retain the last valid money and weight
values, mark them stale, and lock selection. A valid `R:0` line can update
credits, while retaining any previous weight and displaying a scale-not-ready
warning. Unknown readings show **—** until applicable real data arrives.

The supplied `R` field reports loaded calibration, not active tare, the age of
the last HX711 measurement, motor state, or dispensing status. Heartbeats repeat
last readings, so Arduino Connected confirms transport activity rather than
fresh HX711 sampling. The text protocol has no checksum or sequence number;
syntax/range validation cannot detect every plausible corrupted or repeated value.

## Customer web UI

The page polls `/api/state` every **200 ms** without overlapping requests.
Credits display in pesos. Equivalent target weight is calculated from integer
centavos and selected rice price, floored to whole grams. Targets below 1000 g
show grams; targets at/above 1000 g show kilograms. Current Grams always stays
in grams. Progress uses one decimal place and is capped at 100%; below-target
values cannot round up to a completed 100%. PHP 100 with Sakura gives a 2000 g
target; 135 g gives **6.8%**. Completion reads **Target weight reached**.

Rice selection is permitted only with a healthy link, ready scale, and zero
current weight. The master sends no start/stop field, so this is a conservative
display lock. New authoritative credits always update the target. Only the
Arduino controls its credits/scale; the ESP32 never resets those values on
completion or loss of communication. The supplied Uno code accumulates credits
until restarted and has no motor, physical dispense-button, transaction-debit,
or selection/target-receive implementation. Those operations are not added here.

| HTTP endpoint | Behavior |
| --- | --- |
| `GET /api/state` | Read-only sensor values, target, progress, and link status |
| `POST /api/select`, form `rice=0`, `1`, or `2` | Sakura / Ganador / Ivory, when permitted |

Responses are noncached JSON. Invalid selection fields return 400; locked
selection returns 409. Unknown API methods/routes return 404. There are no web
endpoints for changing actual credits/weight or starting/resetting dispensing.
A lost browser-to-ESP32 connection separately marks readings stale and locks controls.

## Upload and Wi-Fi

Compile/upload `UCMN_CPE_RICEMATE.ino` for the confirmed **ESP32 DevKit /
ESP32-WROOM-32**. The build is verified with Arduino-ESP32 **3.3.7**. Use your
supplied UART master on the Uno. This change does not upload either device.

Connect to **RICE-MATE**, password **ricemate123**. Open the Wi-Fi sign-in prompt
if offered, or visit **http://192.168.4.1/**. The captive portal and all assets
remain local: no internet, CDN, external fonts, filesystem upload, or extra
Arduino libraries are needed. Forget/rejoin Wi-Fi after an update to renew DNS.
The operating system controls automatic popup behavior; the local network has
no internet access, and HTTPS websites are not intercepted.

## Validation and bench procedure

Host tests use the actual parser, UART receive path, state model, and web handlers
with test-only serial/network doubles. They cover partial lines, CRLF, malformed
input, overlong lines, bounded processing, rounding, timeout recovery, heartbeat
reception, removed sensor-write endpoints, selection locks, and the offline UI.

```powershell
New-Item -ItemType Directory -Path .build -Force | Out-Null
g++ -std=c++11 -Wall -Wextra -Werror tests/sensor_data_test.cpp -o .build/sensor_data_test.exe
& .\.build\sensor_data_test.exe
g++ -std=c++11 -Wall -Wextra -Werror tests/state_test.cpp -o .build/state_test.exe
& .\.build\state_test.exe
g++ -std=c++11 -Wall -Wextra -Werror -Itests/stubs tests/portal_test.cpp -o .build/portal_test.exe
& .\.build\portal_test.exe
node tests/ui_test.js
arduino-cli compile --fqbn esp32:esp32:esp32 .
```

After uploading, check the actual devices:

1. Verify Uno TX 11 reaches ESP32 RX 16 through the level shifter, with both
   shifter supply rails and common ground connected.
2. Use the supplied UART master and confirm its EEPROM calibration loads. Use
   your existing calibration procedure if needed; send `t` to tare an empty scale.
3. Open ESP32 Serial Monitor at 115200 baud. Look for **ESP32 UART receiver ready**,
   changing readings, and `Arduino UART status: connected`.
4. Join the Wi-Fi, select Sakura with an empty/tared scale, insert a real PHP 100
   bill, and compare target/current readings against the master Serial Monitor.
5. Verify 500/1000/1500/2000 g gives 25/50/75/100%. A heartbeat with unchanged
   values should keep the Arduino Connected indicator active.
6. Disconnect the UART source. After the configured timeout, verify retained
   readings, stale warning, and locked selection. Reconnect and verify recovery.

Builds and host tests do not verify actual UART voltages, level-shifter behavior,
calibration, bill denomination settings, or phone captive-portal behavior.
