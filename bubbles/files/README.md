# Bubbles — a desk aquarium that tells the time

A tiny OLED goldfish that lives on my desk. It knows the real time, reads the
real room temperature, and beeps on the hour. The whole thing runs on an ESP32
inside a 3D-printed fish tank.

![Bubbles swimming](media/bubbles.gif)

## What it does

- **Tells the time.** On boot the ESP32 joins WiFi, asks an NTP server for the
  exact time, then keeps counting on its own. The network can go down overnight
  and the clock stays right; it re-syncs on its own when WiFi comes back.
- **Reads the room.** A DS18B20 sensor pokes out the back of the tank and
  measures real air temperature, shown in °F next to the clock.
- **The fish reacts.** Below 68 °F Bubbles slows down and shivers. Above 84 °F
  he speeds up. In between he just swims.
- **Chimes on the hour.** Two short beeps from a passive buzzer at the top of
  every hour, and a three-note jingle at power-on. Temperature never makes a
  sound — an earlier version beeped on crossing the cold threshold and chirped
  all evening as the room hovered right at 68 °F.

## Hardware

| Part | Notes |
|---|---|
| ESP32 dev module | WROOM-32 devkit |
| 1.3" OLED, SH1106 | 7-pin SPI |
| DS18B20 module (Keyes) | 4.7 kΩ pull-up already on the board |
| Passive buzzer module (Keyes) | transistor-driven |
| Female-to-female jumpers, 20 cm | 13 needed; no breadboard |

### Wiring

| From | To | Why |
|---|---|---|
| OLED `GND` | `GND` | |
| OLED `VCC` | `3V3` | |
| OLED `CLK` | `IO18` | hardware SPI clock |
| OLED `MOSI` | `IO23` | hardware SPI data |
| OLED `RES` | `IO22` | |
| OLED `DC` | `IO21` | |
| OLED `CS` | `IO5` | |
| DS18B20 `VCC` | `IO27` | GPIO driven HIGH as a 3.3 V rail |
| DS18B20 `S` | `IO14` | 1-Wire data |
| DS18B20 `GND` | `IO25` | GPIO driven LOW as a ground |
| Buzzer `VCC` | `5V` | too thirsty for a GPIO |
| Buzzer `GND` | `GND` | needs a real ground |
| Buzzer `S` | `IO33` | |

The board has one `3V3` pin and only a couple of `GND` pins, and I had no
breadboard — so the DS18B20 gets its power and ground from two spare GPIO pins
held HIGH and LOW in software. That works because it draws about 1.5 mA. The
buzzer draws far more, so it gets the real `5V` and `GND` rails; its on-board
transistor keeps 5 V away from the ESP32's pin.

## Firmware

[`firmware/bubbles_clock/bubbles_clock.ino`](firmware/bubbles_clock/bubbles_clock.ino) — Arduino IDE, board
"ESP32 Dev Module".

Libraries: `Adafruit_GFX`, `Adafruit_SH110X`, `OneWire`, `DallasTemperature`.

Fill in your WiFi at the top of the sketch. You can list more than one network —
it tries each in turn, so a home router and a phone hotspot can both be there.
ESP32 only sees 2.4 GHz networks.

The temperature read is asynchronous: the DS18B20 takes about 94 ms to convert
at 9-bit resolution, which would stutter the animation, so the sketch kicks off
a conversion and collects it a few frames later.

## The tank

<p>
  <img src="media/tank-assembled.png" width="24%" alt="Assembled">
  <img src="media/tank-front-shell.png" width="24%" alt="Front shell, inside">
  <img src="media/tank-back-shell.png" width="24%" alt="Back shell">
  <img src="media/tank-from-above.png" width="24%" alt="From above">
</p>

Two printed halves, 72 × 58 × 89 mm, joined by four corner pins — no screws.
Open top, like a real tank, so the wiring drops in from above, plus a separate
lid that sits on the rim and keeps the dust out.

Sizing it is the part that's easy to get wrong. The first version was
58 × 42 × 66 mm and the bundle of 20 cm jumpers simply would not fit. If you
leave the jumpers uncut, allow at least 120 cm³ of free interior for the boards
and the coil together, and 25 mm of clear depth behind the screen. This tank
gives roughly double that.

- [`hardware/tank_front.stl`](hardware/tank_front.stl) — window and screen pocket
- [`hardware/tank_back.stl`](hardware/tank_back.stl) — USB slot and sensor port
- [`hardware/tank_lid.stl`](hardware/tank_lid.stl) — lid; print it flat, lip facing up,
  no supports
- [`hardware/generate_case.py`](hardware/generate_case.py) — the parametric
  script both come from; edit the dimensions at the top and re-run

Print at 0.2 mm layers, 15 % infill, supports on (the feet and the top rim
overhang).

## License

MIT

Live write-up: <https://vuhanhan.com/bubbles/>
