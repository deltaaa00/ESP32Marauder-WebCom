# ESP32 Marauder WebCom — ESP32-WROOM-32D

Based on [ESP32Marauder](https://github.com/justcallmekoko/ESP32Marauder), starting from commit `d693a13f6ebb4b1e9b9c1b90303364154fa55885`. The `GENERIC_ESP32` profile targets an ESP32-WROOM-32D board with **4 MB flash**, without a display or SD card. After startup, control is available through a browser; the firmware does not initialize the physical serial port. USB is used by the bootloader to flash the firmware.

## Quick installation with prebuilt firmware

1. Install `arduino-cli` (on macOS: `brew install arduino-cli`). For Windows/Linux, follow the [official instructions](https://arduino.github.io/arduino-cli/latest/installation/).
2. Download this repository using **Code → Download ZIP** on GitHub, or run `gh repo clone deltaaa00/ESP32Marauder-WebCom`. Open a terminal in the downloaded repository root, which contains `WebCom-build/`.
3. On macOS/Linux, install ESP32 core 3.3.4 in a temporary directory:

   ```sh
   export ARDUINO_DIRECTORIES_DATA=/tmp/esp32-webcom-arduino/data
   export ARDUINO_DIRECTORIES_DOWNLOADS=/tmp/esp32-webcom-arduino/downloads
   export ARDUINO_DIRECTORIES_USER=/tmp/esp32-webcom-arduino/user
   mkdir -p "$ARDUINO_DIRECTORIES_DATA" "$ARDUINO_DIRECTORIES_DOWNLOADS" "$ARDUINO_DIRECTORIES_USER"
   arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   arduino-cli core install esp32:esp32@3.3.4 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. Connect the board with a USB data cable. Find its port using `arduino-cli board list`. The tested board used `/dev/cu.usbserial-0001`; the name may change after reconnecting.
5. Confirm that the board has **4 MB flash**. The prebuilt image targets this capacity.
6. Replace the port in this command and flash the board:

   ```sh
   arduino-cli upload \
     --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
     --port /dev/cu.usbserial-0001 \
     --input-dir WebCom-build \
     esp32_marauder
   ```

A successful upload ends with `Hash of data verified` and `Hard resetting via RTS pin`. If the connection fails, check the cable and port; some boards require holding **BOOT** while connecting. On Windows, run the equivalent commands in PowerShell, choose suitable temporary directories, and use a port such as `COM3`. You can install the core in Arduino CLI's default directory instead; in that case, the `ARDUINO_DIRECTORIES_*` variables are unnecessary.

## First startup

1. After flashing, wait for the ESP32 to restart.
2. Connect your phone to **Marauder-WebCom**, password **marauder32**. A “No internet” message is expected: this network provides local control.
3. Open **http://192.168.4.1:8080/**. If the browser switches to mobile data, temporarily disable mobile data and reopen the address.
4. Enter `help`, then `protocolinfo --machine test1`. Expect a command list and an `@MARAUDER` line with a `success` status.

To discover access points, enter `webscan`, then `list -a`. `webscan` uses standard ESP32 Wi-Fi scanning and populates the same access point list; it is designed for WebCom. The `sniffbeacon` command remains a beacon-frame capture mode. Enable channel hopping for it with `settings -s ChanHop enable`, because `ChanHop` is disabled by default.

The form includes a **Seconds** field (1–120, default 10). When a browser command starts a continuous radio operation, WebCom stops it after the specified time. Wi-Fi modes may temporarily disable the access point: wait for the timer to finish, reconnect to **Marauder-WebCom**, and reopen the page. For `sniffbeacon`, enter `list -a` after reconnecting. If the network does not return, power-cycle the ESP32.

## Activity LED

The activity indicator uses **GPIO23**: GPIO23 → 550 Ω resistor → LED anode (+), LED cathode (−) → GND. The resistor must be in series and can be placed on either side of the LED. The LED flashes three times at startup and stays on during a continuous radio mode.

Connect the repeat button between **GPIO22** and **GND**. The firmware enables the internal pull-up, so no external resistor is required. A short press repeats the last command when no mode is active. If the command starts a continuous operation, the **Seconds** value applies. Connect the button only while power is disconnected.

## Restoring the firmware later

Download the repository from GitHub and repeat **Quick installation with prebuilt firmware**. Flashing a prebuilt image does not require the Marauder libraries or compilation. This repository is publicly accessible, so downloading it does not require a GitHub account.

## Building modified source code

Source code is in `esp32_marauder/`. WebCom changes are concentrated in `WebCom.cpp`, `WebCom.h`, `CommandLine.cpp`, `WiFiScan.cpp`, `configs.h`, and `esp32_marauder.ino`. To build, install ESP32 core 3.3.4 as described above and install these libraries in `ARDUINO_DIRECTORIES_USER/libraries`:

- ArduinoJson 6.18.2, LinkedList 1.3.3, NimBLE-Arduino 2.3.8, MicroNMEA 2.0.6, EspSoftwareSerial 8.1.0 — using `arduino-cli lib install 'Name@version'`.
- [ESP32Ping 1.6](https://github.com/marian-craciunescu/ESP32Ping), [AsyncTCP 3.4.8](https://github.com/ESP32Async/AsyncTCP), [ESPAsyncWebServer 3.8.1](https://github.com/ESP32Async/ESPAsyncWebServer) — use the corresponding GitHub tags, each in its own directory under `libraries`.

Run this command from the repository root:

```sh
arduino-cli compile \
  --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
  --build-property compiler.c.elf.extra_flags=-Wl,-zmuldefs \
  --build-path /tmp/esp32-webcom-arduino/build \
  esp32_marauder
```

To update the firmware files, copy `esp32_marauder.ino.bin`, `esp32_marauder.ino.bootloader.bin`, `esp32_marauder.ino.partitions.bin`, and `esp32_marauder.ino.merged.bin` from the build directory into `WebCom-build/`.

## Notes

- The access point password is set in two `WiFi.softAP` calls in `esp32_marauder/WebCom.cpp`. Changing it requires a new build; a WPA password must contain at least 8 characters. Anyone connected to this access point can send commands.
- The browser output buffer holds the most recent 8192 bytes in RAM. Binary serial-port protocols are not supported through WebCom.
- The timer stops modes that run in the Marauder loop; immediate commands execute immediately. Test radio modes only on devices and networks you own.

## Credits

Based on ESP32 Marauder by [JustCallMeKoko](https://github.com/justcallmekoko) and its contributors. English documentation prepared with Codex (OpenAI) as a co-author.
