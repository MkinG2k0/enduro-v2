# Enduro-v2

Кастомная **цифровая приборка** для эндуро: сигналы штатной **Janxin M178A-005-1P** → круглый TFT **GC9B72 360×360** на двухъядерном **Pro Micro RP2040 (16 MB)**.

```text
  датчики байка (жгут M178) + 2 кнопки на руль (GP10/GP11)
           │
     PC817 (оптроны) + GPIO
           │
   Pro Micro RP2040 (16 MB: 8 MB FW + 8 MB LittleFS)
   ├─ Core 0: датчики, кнопки, моточасы/ODO, Чёрный ящик, PWM BL, USB Serial
   └─ Core 1: рендер GC9B72 360×360 (60 FPS, сглаженные шрифты, 3 экрана)
```

## Что умеет (прошивка 4.0.0 / конфиг v19)

- **3 экрана с переключением кнопками на руле (`GP10` / `GP11`):**
  - **Главный**: дуга RPM (warn/red/отсечка), дуга скорости, скорость, передача **N / 1…6**, дальний (**HB**), настраиваемый **виджет** (моточасы / Trip A / Trip B / ODO / Max / Время / До ТО) и статусные иконки (ключ ТО, REC, луна);
  - **Трип-компьютер**: моточасы, обратный отсчёт до ТО, ODO, Trip A/B, макс. скорость и RPM, время поездки и средняя скорость;
  - **Диагностика на байке**: живые Гц и счётчики импульсов `GP0`/`GP1`, битовая маска передач `N 1..6`, состояние `HB`/`BTN1`/`BTN2`, режим источника и остаток памяти LittleFS.
- **Моточасы + сервисные напоминания + ODO / Trip A / Trip B**: атомарное сохранение в LittleFS (`/stats.bin` + `/stats.bak` с CRC16).
- **Чёрный ящик (телеметрия в 8 MB LittleFS)**: автозапись поездок (`/logs/rXXXX.bb`, 1–5 Гц, кольцевой буфер с автоочисткой), графики и экспорт CSV в Studio.
- **PWM-подсветка (`GP18`) + День/Ночь**: плавная регулировка яркости, переключение удержанием `BTN1` или автоматически по дальнему свету.
- **Сглаженные шрифты (`Orbitron` / `DejaVu`) + векторные иконки + кастомный бут-логотип** (`/logo.bin`, загрузка прямо из Studio).
- **Умный авто-источник**: `tud_mounted()` (TinyUSB) — питание от борта +12V→LM2596 5V никогда не включает `DEMO` на байке.
- **Enduro Studio (React + PWA оффлайн)**: двусторонний **Pull (`UI DUMP`)** с индикатором отличий от платы, мастер калибровки RPM/GPS, просмотр логов, загрузчик логотипа, экспорт/импорт `.json` файлами.

## Из чего состоит

| Часть | Роль |
|-------|------|
| **Pro Micro RP2040** USB-C, **16 MB** flash | мозг (Core 0: датчики/FS/Serial, Core 1: TFT) |
| **GC9B72** 2.1" **360×360** | круглый TFT (HW SPI1 + PWM подсветка) |
| **PC817** | развязка RPM / SPEED / HB от +12 V |
| **DC-DC LM2596S** | `+12 V → 5.0 V` через диод на пятак **`5V`** платы |
| **Жгут M178** | передачи N/1–6 на GP2…GP8 |
| **2 кнопки на руль** | `GP10` (экран / удержание = День-Ночь), `GP11` (виджет / удержание = сброс Trip/ТО) |
| **`tools/` (Enduro Studio)** | веб-конструктор + PWA (Chrome/Edge + Web Serial) |

Распиновка: **[docs/HARDWARE.md](docs/HARDWARE.md)**, разъём: **[docs/M178-CONNECTOR.md](docs/M178-CONNECTOR.md)**, схема: **[docs/wiring-promicro-rp2040.svg](docs/wiring-promicro-rp2040.svg)**.

## Быстрый старт

```bash
pio run -e promicro_rp2040 -t upload
pio device monitor -b 115200
```

## Краткая распиновка (шёлк = GPIO)

| Устройство | Сигнал | Pin |
|------------|--------|-----|
| PC817 | RPM / SPEED | **GP0 / GP1** |
| Gear 1…6 / N | → GND | **GP2…GP7 / GP8** |
| PC817 | High Beam | **GP9** |
| Кнопки руля | BTN1 (Экран) / BTN2 (Виджет) → GND | **GP10 / GP11** |
| GC9B72 | CS / DC | **GP12 / GP13** |
| GC9B72 | SCK (SCL) / MOSI (SDA) | **GP14 / GP15** |
| GC9B72 | RST / BL (PWM) | **GP16 / GP18** |
| GC9B72 | VCC | **3V3** (выход платы, не 5V!) |
| DC-DC LM2596S | OUT+ (`5.0 V`) / OUT− | **5V** (через диод) / **G** |

+12 V на GPIO не подавать. RPM/SPEED/HB — только через PC817. Выход DC-DC **`5.0 V`** паять **строго на `5V` (не на `3V3`!)**. Для передач и кнопок нужна **общая GND**.

## USB Serial и Enduro Studio

- Онлайн / PWA (устанавливается оффлайн в гараж): https://enduro-ui-constructor.vercel.app
- Локально: `cd tools && npm install && npm run dev` → http://localhost:5173
- Основные команды (115200): `HELP`, `VER`, `ST`, `AUTO`, `DEMO`, `LIVE`, `SET`, `UI DUMP`, `UI SAVE`, `DIAG 1|0`, `STATS`, `TRIP RESET A|B`, `SVC RESET`, `SCREEN 0..2`, `WIDGET 0..6`, `NIGHT 0|1`, `BTN 1|2|1L|2L|BOTH`, `LOG STATUS|LIST|DUMP|START|STOP|CLEAR`, `LOGO INFO|BEGIN|DATA|END|CLEAR`.

## Структура

```text
enduro-v2/
├── platformio.ini       # RP2040 16MB (8MB FW + 8MB LittleFS), FW 4.0.0
├── src/                 # двухъядерная прошивка (Core 0 + Core 1)
├── tools/               # Enduro Studio (React + Vite + PWA + Vitest)
└── docs/                # железо, фото, схемы
```
