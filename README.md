# ZMK Corne Keyboard Module

A ZMK module for the Corne keyboard (crkbd) with custom LPM009M360A color display support.

## Features

- **Corne Keyboard Shield**: 6-column split keyboard support
- **nice_view_color Display Shield**: Custom color display using JDI LPM009M360A (72x144 RGB)
- **Custom Display Driver**: Pre-compiled static library for LPM009M360A with software VCOM support
- **Custom Status Widgets**: Battery, output, layer, and peripheral status widgets

## Supported Boards

| Board | SoC | Status |
|-------|-----|--------|
| nice!nano | nRF52840 | ✅ Supported |
| nrfmicro | nRF52840 | ✅ Supported |

## Directory Structure

```
prospector-zmk-module/
├── boards/shields/
│   ├── corne/                    # Keyboard shield definition
│   │   ├── corne.dtsi            # Hardware definition
│   │   ├── corne_left.overlay    # Left half overlay
│   │   ├── corne_right.overlay   # Right half overlay
│   │   ├── corne.keymap          # Default keymap
│   │   └── ...
│   │
│   └── nice_view_color/          # Display shield
│       ├── nice_view_color.overlay
│       ├── boards/
│       │   ├── nice_nano_nrf52840_zmk.overlay
│       │   └── nrfmicro_nrf52840_zmk.overlay
│       ├── widgets/              # Custom widgets
│       └── ...
│
├── drivers/display/              # LPM009M360A display driver (static library)
│   ├── liblpm009m360a.a          # Pre-compiled library
│   ├── lpm009m360a.h             # Header file
│   └── ...
├── dts/bindings/display/         # Devicetree bindings
├── config/west.yml               # West manifest
├── build.yaml                    # GitHub Actions build matrix
└── zephyr/module.yml             # Module definition
```

## Building

### GitHub Actions

This module uses the official ZMK build-user-config workflow. Push to your repository and GitHub Actions will automatically build the firmware.

### Build Matrix

The following configurations are built automatically:

**nice!nano/nrf52840:**
- `corne_left` / `corne_right` (keyboard only)
- `corne_left nice_view_color` / `corne_right nice_view_color` (with display)

**nrfmicro/nrf52840:**
- `corne_left` / `corne_right` (keyboard only)
- `corne_left nice_view_color` / `corne_right nice_view_color` (with display)

### Local Build

```bash
# Initialize west workspace
west init -l config
west update

# Build for nice!nano with display
west build -d build/left -b nice_nano/nrf52840 -- \
    -DSHIELD=corne_left \
    -DSHIELD=nice_view_color \
    -DCONFIG_ZMK_DISPLAY=y

# Build for nrfmicro with display
west build -d build/left -b nrfmicro/nrf52840 -- \
    -DSHIELD=corne_left \
    -DSHIELD=nice_view_color \
    -DCONFIG_ZMK_DISPLAY=y

# Build with ZMK Studio support
west build -d build/left -b nice_nano/nrf52840 -S studio-rpc-usb-uart -- \
    -DSHIELD=corne_left \
    -DCONFIG_ZMK_STUDIO=y
```

## Display Configuration

### nice_view_color Shield

The `nice_view_color` shield uses the JDI LPM009M360A color memory LCD with the following features:

- **Resolution**: 72x144 pixels
- **Color Depth**: 16-bit RGB565
- **Interface**: SPI
- **VCOM**: Software-controlled via background thread
- **Driver**: Pre-compiled static library for optimized performance

### Pin Configuration

The display requires an SPI bus and uses the I2C OLED header pins:

| Signal | Pro Micro Pin | GPIO (nice!nano) |
|--------|---------------|------------------|
| SCK    | D2            | P0.17            |
| MOSI   | D3            | P0.20            |
| CS     | D1            | P0.6             |

> **Note**: The nice_view_color adapter uses the I2C OLED header (SDA/SCL) for SPI signals, with D1 (TX) as the CS pin. This follows the nice!view adapter design pattern.

## Keymap

The default keymap includes 4 layers:

1. **QWERTY**: Default typing layer
2. **NUMBER**: Numbers and navigation
3. **SYMBOL**: Symbols and special characters
4. **Fn**: Function keys and system commands

## Customization

### Disable Custom Widget

To use the built-in ZMK widget instead of the custom one, add to your `.conf` file:

```
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN=y
```

### Display Settings

Key configuration options in your `.conf` file:

```
CONFIG_ZMK_DISPLAY=y
CONFIG_LPM009M360A_USE_VCOM_THREAD=y
CONFIG_LPM009M360A_VCOM_INTERVAL_MS=1000
```

## Hardware

- [Corne Keyboard](https://github.com/foostan/crkbd) by foostan
- [JDI LPM009M360A Display](https://www.j-display.com/product/lpm.html)

## Credits

- Corne keyboard design by [foostan](https://github.com/foostan)
- ZMK firmware by [zmkfirmware](https://github.com/zmkfirmware)
- Display driver based on ZMK contributors' work
- **nice_view_color design inspired by [nice!view](https://nicekeyboards.com/nice-view/) by Nice Keyboards**

## Support This Project

If you find this project useful and would like to support its development, consider making a donation via PayPal:

[![PayPal Donate](https://img.shields.io/badge/Donate-PayPal-blue.svg)](https://paypal.me/delexu)

Your support is greatly appreciated!

## License

This project is provided for personal, non-commercial use only.

**You may:**
- Use this software for personal projects
- Modify the code for your own use
- Share the code with others for non-commercial purposes

**You may NOT:**
- Use this software for commercial purposes
- Sell products based on this software without explicit permission
- Remove or modify this license notice

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.