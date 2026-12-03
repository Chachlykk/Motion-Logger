# Motion Logger

Вбудований реєстратор руху на базі плати **BeagleY-AI** (TI AM67A, Cortex-A53).
Пристрій опитує датчики (акселерометр, гіроскоп, магнітометр, барометр, GPS),
фільтрує дані про рух і записує їх у CSV-лог для подальшого аналізу.

Образ збирається з external-дерева **Buildroot 2026.08** (musl, aarch64).

> Опис архітектури та вимог: [Design Document](docs/design.md)

## Можливості

- Збір даних з ADXL345, MPU6050, BMP180, HMC5843 та GPS NEO-6M
- Спільні мітки часу (`CLOCK_MONOTONIC`) для всіх датчиків
- Фільтр руху перед записом
- Лог у CSV, коректне завершення за `SIGTERM`
- Автозапуск і перезапуск застосунку (BusyBox init, `respawn`)
- Опційний Wi-Fi (TI CC33xx) і SSH (Dropbear) для обслуговування

## Апаратна частина

| Компонент | Інтерфейс |
| --- | --- |
| ADXL345 | SPI0 |
| MPU6050 (HW-290) | I2C0 |
| NEO-6M | UART1 |
| Wi-Fi CC33xx (опційно) | SDHCI2 |
| Консоль | UART0 |

### Підключення

| Датчик | Сигнал | GPIO |
| --- | --- | --- |
| GY-87 | SDA | GPIO2 |
| GY-87 | SCL | GPIO3 |
| GY-87 | INT (MPU6050) | GPIO4 |
| ADXL345 | MISO | GPIO10 |
| ADXL345 | MOSI | GPIO9 |
| ADXL345 | SCLK | GPIO11 |
| ADXL345 | CS | GPIO8 |
| ADXL345 | INT1 | GPIO16 |
| NEO-6M | RX | GPIO14 |
| NEO-6M | TX | GPIO15 |

Схема: [MotionLogger.SchDoc](docs/MotionLogger.SchDoc)

## Структура репозиторію

```
motion-logger/
├── board/
│   ├── linux.fragment       # конфігурація ядра
├── package/
│   ├── motion-logger/       # прикладний застосунок
│   └── wifi/                # пакет для роботи по ssh
├── patches/
│   └── linux/               # патчі ядра (CC33xx, ADXL345)
```

## Збірка

Потрібно: Linux або WSL (Ubuntu), залежності Buildroot, Buildroot-2026.08

```sh
git clone https://github.com/Chachlykk/Motion-Logger.git motion-logger
git clone https://gitlab.com/buildroot.org/buildroot.git -b 2026.08
cd buildroot
make BR2_EXTERNAL=../motion-logger beagley_ai_defconfig
make
```

Готовий образ: `output/images/sdcard.img`

### Конфігурації збірки

| Параметр | Значення |
| --- | --- |
| `BR2_PACKAGE_MOTION_LOGGER` | додає застосунок до образу |
| `BR2_PACKAGE_WIFI=y` | Wi-Fi (CC33xx), оверлей `wifi.dtbo`, Dropbear, `S40wifi` |

### Секрети (Wi-Fi, пароль root)

Логін/пароль Wi-Fi і пароль root задаються лише в локальному файлі **поза git**.
Якщо файлу немає, збірка проходить без них.

```
motion-logger/board/system.conf
```

Формат файлу:

```
WIFI_SSID="ssid"
WIFI_PSK="psk"
ROOT_PASSWORD="password"
```

## Запуск і використання

1. Вставте SD-карту, підключіть UART-консоль і подайте живлення.
2. Застосунок стартує автоматично (`inittab`, `::respawn:`, `/usr/bin/motion_run.sh`).
3. Лог-файли: /var/log/motion-logger/*.csv
4. З Wi-Fi: `ssh root@<IP-адреса>`

## Формат даних

CSV: один рядок на вимірювання.

| Колонка | Опис |
| --- | --- |
| `timestamp` | мітка часу (`CLOCK_MONOTONIC`) |
| `sensor` | ідентифікатор датчика |
| `data` | значення каналів |

## Налагодження

- Основний канал: UART-консоль. За наявності Wi-Fi: SSH.
