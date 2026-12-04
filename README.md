# ESP32 Marauder WebCom — ESP32-WROOM-32D

Приватна копія на основі [ESP32Marauder](https://github.com/justcallmekoko/ESP32Marauder), вихідний коміт `d693a13f6ebb4b1e9b9c1b90303364154fa55885`. Профіль `GENERIC_ESP32` призначений для плати ESP32-WROOM-32D з **4 MB flash**, без екрана й SD-карти. Після запуску керування йде через браузер; фізичний COM порт прошивка не ініціалізує. USB потрібен завантажувачу для прошивки.

## Швидке встановлення готової прошивки

1. Встановіть `arduino-cli` (на macOS: `brew install arduino-cli`). Для Windows/Linux скористайтеся [офіційною інструкцією](https://arduino.github.io/arduino-cli/latest/installation/).
2. Завантажте цей приватний репозиторій через **Code → Download ZIP** на GitHub або `gh repo clone deltaaa00/ESP32Marauder-WebCom`. Відкрийте термінал у корені завантаженої теки, де є `WebCom-build/`.
3. На macOS/Linux встановіть ядро ESP32 3.3.4 у тимчасовий каталог:

   ```sh
   export ARDUINO_DIRECTORIES_DATA=/tmp/esp32-webcom-arduino/data
   export ARDUINO_DIRECTORIES_DOWNLOADS=/tmp/esp32-webcom-arduino/downloads
   export ARDUINO_DIRECTORIES_USER=/tmp/esp32-webcom-arduino/user
   mkdir -p "$ARDUINO_DIRECTORIES_DATA" "$ARDUINO_DIRECTORIES_DOWNLOADS" "$ARDUINO_DIRECTORIES_USER"
   arduino-cli core update-index --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   arduino-cli core install esp32:esp32@3.3.4 --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```

4. Під'єднайте плату USB-кабелем з передачею даних. Знайдіть порт командою `arduino-cli board list`. На перевіреній платі це був `/dev/cu.usbserial-0001`; після перепідключення назва може змінитися.
5. Переконайтеся, що flash-пам'ять має **4 MB**. Готовий образ зібраний саме для цього обсягу.
6. Замініть порт у команді та прошийте плату:

   ```sh
   arduino-cli upload \
     --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
     --port /dev/cu.usbserial-0001 \
     --input-dir WebCom-build \
     esp32_marauder
   ```

Успішний запис завершується повідомленнями `Hash of data verified` і `Hard resetting via RTS pin`. Якщо підключення не вдалося, перевірте кабель і порт; на деяких платах потрібно тримати **BOOT** під час початку підключення. На Windows виконайте відповідні команди в PowerShell, вибравши тимчасові каталоги на ваш вибір, і підставте порт на зразок `COM3`. Можна встановити ядро в стандартний каталог Arduino CLI; тоді змінні `ARDUINO_DIRECTORIES_*` не потрібні.

## Перший запуск

1. Після прошивки дочекайтеся перезапуску ESP32.
2. Підключіть телефон до Wi-Fi **Marauder-WebCom**, пароль **marauder32**. Повідомлення «Без інтернету» очікуване: мережа використовується для локального керування.
3. Відкрийте **http://192.168.4.1:8080/**. Якщо браузер переходить на мобільний інтернет, тимчасово вимкніть мобільні дані й відкрийте адресу знову.
4. Введіть `help`, потім `protocolinfo --machine test1`. Очікуваний результат — список команд і рядок `@MARAUDER` зі статусом `success`.

Для пошуку точок доступу введіть `webscan`, потім `list -a`. `webscan` використовує звичайне сканування Wi-Fi ESP32 і заповнює той самий список точок доступу; воно розраховане на WebCom. Команда `sniffbeacon` лишається режимом захоплення beacon-кадрів. Для неї потрібно ввімкнути перебір каналів командою `settings -s ChanHop enable`, оскільки початкове налаштування має `ChanHop` вимкненим.

У формі є поле **Seconds** (1–120, типово 10). Якщо команда з браузера запускає тривалу радіодію, WebCom зупиняє її після заданого часу. Wi-Fi режими можуть тимчасово вимкнути точку доступу: дочекайтеся кінця таймера, знову підключіться до **Marauder-WebCom** і відкрийте сторінку. Для `sniffbeacon` після повернення зв'язку введіть `list -a`. Якщо мережа не повертається, перезапустіть ESP32 живленням.

## Світлодіод активності

Індикатор активності використовує **GPIO23**: GPIO23 → резистор 550 Ω → анод LED (+), катод LED (−) → GND. Резистор має бути послідовно й може бути з будь-якого боку LED. LED блимає тричі під час запуску й світиться під час тривалого радіорежиму.

Кнопка повтору підключається між **GPIO22** та **GND**. Прошивка вмикає внутрішню підтяжку, тому зовнішній резистор не потрібен. Коротке натискання повторює останню команду, якщо зараз немає активного режиму. Якщо команда запускає тривалу дію, застосовується час у полі **Seconds**. Під'єднуйте кнопку лише при відключеному живленні.

## Як відновити пізніше

Завантажте приватний репозиторій з GitHub і повторіть розділ **Швидке встановлення готової прошивки**. Для прошивки готового образу не потрібні бібліотеки Marauder або компіляція. Збережіть доступ до GitHub-акаунта: приватний репозиторій бачите лише ви та користувачі, яким відкриєте доступ.

## Збірка зі зміненого коду

Вихідний код — у `esp32_marauder/`. Зміни WebCom зосереджені в `WebCom.cpp`, `WebCom.h`, `CommandLine.cpp`, `WiFiScan.cpp`, `configs.h` і `esp32_marauder.ino`. Для збірки встановіть ядро ESP32 3.3.4, як вище, і бібліотеки в `ARDUINO_DIRECTORIES_USER/libraries`:

- ArduinoJson 6.18.2, LinkedList 1.3.3, NimBLE-Arduino 2.3.8, MicroNMEA 2.0.6, EspSoftwareSerial 8.1.0 — через `arduino-cli lib install 'Назва@версія'`.
- [ESP32Ping 1.6](https://github.com/marian-craciunescu/ESP32Ping), [AsyncTCP 3.4.8](https://github.com/ESP32Async/AsyncTCP), [ESPAsyncWebServer 3.8.1](https://github.com/ESP32Async/ESPAsyncWebServer) — відповідні теги GitHub, кожен у власній теці всередині `libraries`.

Команда компіляції з кореня репозиторію:

```sh
arduino-cli compile \
  --fqbn esp32:esp32:esp32:PartitionScheme=min_spiffs \
  --build-property compiler.c.elf.extra_flags=-Wl,-zmuldefs \
  --build-path /tmp/esp32-webcom-arduino/build \
  esp32_marauder
```

Для оновлення файлів прошивки скопіюйте з каталогу збірки `esp32_marauder.ino.bin`, `esp32_marauder.ino.bootloader.bin`, `esp32_marauder.ino.partitions.bin`, `esp32_marauder.ino.merged.bin` у `WebCom-build/`.

## Примітки

- Пароль точки доступу заданий у двох викликах `WiFi.softAP` у `esp32_marauder/WebCom.cpp`. Для зміни потрібна нова збірка; WPA-пароль має містити щонайменше 8 символів. Кожен підключений до цієї точки доступу може надсилати команди.
- Буфер браузерного виводу містить останні 8192 байтів в оперативній пам'яті. Двійкові протоколи COM порту через WebCom не підтримуються.
- Таймер зупиняє режими, що працюють у циклі Marauder; негайні команди виконуються одразу. Перевіряйте радіорежими лише на своїх пристроях і мережах.
