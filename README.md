# Enduro-v2

Кастомная **цифровая приборка** для эндуро: сигналы штатной **Janxin M178A-005-1P** → круглый TFT **GC9B72 360×360** на **Pro Micro RP2040**.

```text
  датчики байка (жгут M178)
           │
     PC817 (оптроны) + GPIO
           │
   Pro Micro RP2040 (16 MB)
           │
      GC9B72 360×360
     (дуга RPM, км/ч, N/1–6, HB)
```

## Сейчас умеет (прошивка 3.0.0)

- дуга оборотов (RPM) с зонами warn/red;
- скорость, передача **N / 1…6**, дальний (HB);
- авто: без жгута → DEMO, на байке → датчики;
- live UI по USB Serial / Web Serial.

## Из чего состоит

| Часть | Роль |
|-------|------|
| **Pro Micro RP2040** USB-C, **16 MB** flash | мозг (логика 3.3 V) |
| **GC9B72** 2.1" **360×360** | круглый TFT |
| **PC817** | развязка RPM / SPEED / HB от +12 V |
| **Жгут M178** | передачи N/1–6 на GP2…GP8 |
| **`tools/ui-constructor.html`** | конструктор экрана (Chrome + Web Serial) |

Питание пока от **USB**. Распиновка: **[docs/HARDWARE.md](docs/HARDWARE.md)**.  
Фото железа: [`docs/photos/hw-migration/`](docs/photos/hw-migration/).

## Быстрый старт

[PlatformIO](https://platformio.org/) + плата в BOOT (UF2) или уже с CDC.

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
| GC9B72 | CS / DC | **GP12 / GP13** |
| GC9B72 | SCK (SCL) / MOSI (SDA) | **GP14 / GP15** |
| GC9B72 | RST / BL | **GP16 / GP18** |
| GC9B72 | VCC | **3V3** |

+12 V на GPIO не подавать. RPM/SPEED/HB — только через PC817. Для передач нужна **общая GND**.

## USB Serial

Монитор **115200** или конструктор: https://enduro-ui-constructor.vercel.app  

Локально: `cd tools && npm install && npm run dev` → http://localhost:5173.

Команды: `HELP`, `AUTO`, `DEMO`, `LIVE`, `SET`, `UI …`.

## Структура

```text
enduro-v2/
├── platformio.ini
├── src/                 # прошивка 3.0.0
├── tools/               # UI-конструктор
└── docs/                # железо, фото, схемы
```

## Статус

| Тема | Состояние |
|------|-----------|
| Rider UI 360×360 | порт на GC9B72 |
| DEMO / LIVE / Serial UI | да |
| Калибровка RPM | нужна на байке |
| Питание от борта | ещё нет |
| Flash платы | **16 MB** (проверено по шелку) |
