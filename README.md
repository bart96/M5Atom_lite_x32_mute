# ESP32 Behringer X32 OSC mute / unmute

This project uses the Behringer X32 OSC protocol to mute / unmute a specified channel on master or a bus
the device subscribes to the channel to display mute / unmute status changes
if no button is pressed for some time (idle), the esp32 goes into deep sleep mode and is woken up again by pressing the button
(the deep sleep mode can also be achieved by pressing the button for more than 2 seconds)

the code is aligned to run on an esp32 "M5Stack Atom Light" which has a single button, a rgb LED and wifi https://shop.m5stack.com/products/atom-lite-esp32-development-kit

> see also "UNOFFICIAL X32/M32 OSC REMOTE PROTOCOL" by Patrick-Gilles Maillot https://sites.google.com/site/patrickmaillot/ for detailed information of Behringers X32 / Midas M32 OSC protocol

## Setup

Required Arduino libraries:

- [M5Atom](https://github.com/m5stack/M5Atom)
- [OSC](https://github.com/CNMAT/OSC) (CNMAT)

Edit `config.h` before flashing:

- `WLAN_SSID` / `WLAN_PASSWORD` — your WiFi credentials (do not commit real credentials)
- `X32_IP` / `X32_PORT` — IP address and port of the X32 / M32 console (default OSC port is 10023)
- `OSC_CHANNEL` — the channel / bus to mute, e.g. `/ch/01/mix/on` (channel 01 on main) or `/ch/01/mix/03/on` (channel 01 on bus 03)
- `IDLE_SECONDS` — idle time before the device goes into deep sleep
- `BUTTON_GO_TO_SLEEP_SECONDS` — hold the button this long to force deep sleep
- `WIFI_TIMEOUT_SECONDS` — if WiFi cannot connect within this time, the device goes back to deep sleep to save battery

## LED status

- pink (blinking) — connecting to WiFi
- red — channel is muted
- green — channel is unmuted
- white (blinking) — going into deep sleep