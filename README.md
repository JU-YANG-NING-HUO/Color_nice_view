# ZMK Corne Keyboard Module

A ZMK module for the Corne keyboard (crkbd) with integrated LPM009M360A color display support.

## Features

- **Corne Keyboard Shield**: 6-column split keyboard (42 keys)
- **Integrated Color Display**: JDI LPM009M360A (72x144 RGB) directly in corne shield
- **Open Source Display Driver**: Full source code for LPM009M360A with software VCOM support
- **Custom Status Widgets**: Battery, output, layer, peripheral status, and animated art
- **ZMK Studio Support**: Ready for ZMK Studio configuration
- **Split Keyboard**: Full Bluetooth split support
- **Battery Reporting**: Voltage divider battery monitoring
- **Low Power**: Sleep mode with configurable timeouts

## Requirements

- **ZMK Version**: main branch (Zephyr 4.1)
- **Zephyr**: 4.1.0

## Supported Boards

| Board        | SoC      | Board ID                | Status       |
| ------------ | -------- | ----------------------- | ------------ |
| nice!nano v2 | nRF52840 | `nice_nano//zmk`        | ✅ Supported |
| nrfmicro 1.3 | nRF52840 | `nrfmicro/nrf52840/zmk` | ✅ Supported |

## ⚠️ Important: Pin Configuration Differences

The display pin configuration differs between boards. You may need to adjust the CS pin in `corne.dtsi`:

### nice!nano v2

```
cs-gpios = <&gpio0 6 (GPIO_ACTIVE_HIGH | GPIO_PULL_DOWN)>;
```

- CS pin: P0.6 (D1 on Pro Micro)

### nrfmicro 1.3

For nrfmicro, you may need to change the CS pin depending on your wiring:

```
cs-gpios = <&gpio0 6 (GPIO_ACTIVE_HIGH | GPIO_PULL_DOWN)>;
```

- CS pin: P0.6 (D1 on Pro Micro)

### How to Modify

Edit `boards/shields/corne/corne.dtsi` and find the `&spi0` node:

```dts
&spi0 {
    compatible = "nordic,nrf-spim";
    status = "okay";
    pinctrl-0 = <&spi0_default>;
    pinctrl-1 = <&spi0_sleep>;
    pinctrl-names = "default", "sleep";
    cs-gpios = <&gpio0 6 (GPIO_ACTIVE_HIGH | GPIO_PULL_DOWN)>;  // Change this for your board

    lcd0: lcd@0 {
        compatible = "jdi,lpm009m360a";
        ...
    };
};
```

### Pin Reference Table

| Signal | nice!nano | nrfmicro | Pro Micro Pin |
| ------ | --------- | -------- | ------------- |
| SCK    | P0.20     | P0.17    | D2            |
| MOSI   | P0.17     | P0.15    | D3            |
| CS     | P0.6      | P0.6     | D1            |

> **Note**: CS pin may vary based on your PCB design. Check your schematic.

## Directory Structure

```
prospector-zmk-module/
├── boards/shields/
│   └── corne/                      # Keyboard shield with integrated display
│       ├── corne.dtsi              # Hardware definition (includes display)
│       ├── corne_left.overlay      # Left half overlay
│       ├── corne_right.overlay     # Right half overlay
│       ├── corne_left.conf         # Left half config
│       ├── corne_right.conf        # Right half config
│       ├── corne.keymap            # Default keymap (4 layers)
│       ├── corne.zmk.yml           # Shield metadata
│       ├── CMakeLists.txt          # Build configuration
│       ├── Kconfig.shield          # Shield Kconfig
│       ├── Kconfig.defconfig       # Default Kconfig settings
│       ├── custom_status_screen.c  # Custom status screen
│       └── widgets/                # Custom display widgets
│           ├── status.c/h          # Status widget
│           ├── peripheral_status.c/h
│           ├── bolt.c              # Animated bolt
│           ├── art.c               # Art animations
│           ├── bt_icons.c          # Bluetooth icons
│           └── util.c/h            # Utility functions
│
├── drivers/display/                # LPM009M360A display driver
│   ├── lpm009m360a.c               # Driver source code (open source)
│   ├── lpm009m360a.h               # Driver header
│   ├── syscall_list.h              # System calls
│   ├── Kconfig                     # Driver Kconfig
│   ├── Kconfig.lpm009m360a         # LPM009M360A specific Kconfig
│   └── CMakeLists.txt              # Driver build config
│
├── dts/bindings/display/           # Devicetree bindings
│   └── jdi,lpm009m360a.yaml
│
├── config/west.yml                 # West manifest
├── build.yaml                      # GitHub Actions build matrix
├── zephyr/module.yml               # Module definition
├── CMakeLists.txt                  # Root CMake
├── Kconfig                         # Root Kconfig
└── README.md                       # This file
```

## Building

### GitHub Actions

This module uses the official ZMK build-user-config workflow. Push to your repository and GitHub Actions will automatically build the firmware.

### Build Matrix

The following configurations are built automatically:

**nice!nano v2 (`nice_nano//zmk`):**

- `corne_left` / `corne_right` / `settings_reset`

**nrfmicro 1.3 (`nrfmicro/nrf52840/zmk`):**

- `corne_left` / `corne_right` / `settings_reset`

### Local Build

```bash
# Initialize west workspace
west init -l config
west update

# Build for nice!nano v2
west build -d build/left -b nice_nano//zmk -- \
    -DSHIELD=corne_left

west build -d build/right -b nice_nano//zmk -- \
    -DSHIELD=corne_right

# Build for nrfmicro 1.3
west build -d build/left -b nrfmicro/nrf52840/zmk -- \
    -DSHIELD=corne_left

# Build with ZMK Studio support
west build -d build/left -b nice_nano//zmk -S studio-rpc-usb-uart -- \
    -DSHIELD=corne_left \
    -DCONFIG_ZMK_STUDIO=y
```

## Board Naming Convention (Zephyr 4.1)

With Zephyr 4.1, ZMK uses a new board naming format with the `zmk` variant:

| Old Name (v0.3) | New Name (Zephyr 4.1)       |
| --------------- | --------------------------- |
| `nice_nano_v2`  | `nice_nano//zmk`            |
| `nice_nano`     | `nice_nano@1//zmk`          |
| `nrfmicro_13`   | `nrfmicro/nrf52840/zmk`     |
| `nrfmicro_11`   | `nrfmicro@1.1/nrf52840/zmk` |

## Display Configuration

### Integrated LPM009M360A Display

The display is directly integrated into the corne shield with the following features:

- **Resolution**: 72x144 pixels
- **Color Depth**: 8-bit RGB111
- **Interface**: SPI
- **VCOM**: Software-controlled via background thread
- **Driver**: Open source with full source code for transparency and customization

### SPI Pin Configuration

The display uses the I2C OLED header pins for SPI:

| Signal | GPIO  | Pro Micro Pin | Function            |
| ------ | ----- | ------------- | ------------------- |
| SCK    | P0.17 | D2            | SPI Clock           |
| MOSI   | P0.15 | D3            | SPI MOSI            |
| MISO   | P0.25 | -             | SPI MISO (not used) |
| CS     | P0.06 | D16           | Chip Select         |

> **Note**: The display uses the I2C OLED header (SDA/SCL) for SPI signals.

## Keymap

The default keymap includes 4 layers:

### Layer 0: QWERTY

```
|  TAB |  Q  |  W  |  E  |  R  |  T  |   |  Y  |  U  |  I  |  O  |  P  | BKSP |
| CTRL |  A  |  S  |  D  |  F  |  G  |   |  H  |  J  |  K  |  L  |  ;  |  '   |
| SHFT |  Z  |  X  |  C  |  V  |  B  |   |  N  |  M  |  ,  |  .  |  /  | ESC  |
                    | GUI | LWR | SPC |   | ENT | RSE | ALT |
```

### Layer 1: NUMBER (Lower)

- Number keys (1-0)
- Navigation (arrows, Home, End, PgUp, PgDn)
- Bluetooth profile selection (BT1-BT5, BT_CLR)

### Layer 2: SYMBOL (Raise)

- Symbols (!@#$%^&\*())
- Brackets and quotes ([], {}, etc.)
- Output selection (USB/BLE)

### Layer 3: Fn

- Function keys (F1-F12)
- System reset and bootloader
- Print Screen, Scroll Lock, Pause

## Configuration

### Key Configuration Options

The following options are configured in `corne_left.conf` and `corne_right.conf`:

```
# Display
CONFIG_ZMK_DISPLAY=y
CONFIG_ZMK_SLEEP=y
CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n

# Split Keyboard
CONFIG_ZMK_SPLIT=y
CONFIG_ZMK_SPLIT_BLE=y

# ZMK Studio
CONFIG_ZMK_STUDIO=y

# Battery
CONFIG_ZMK_BATTERY_REPORTING=y

# Debounce
CONFIG_ZMK_KSCAN_DEBOUNCE_PRESS_MS=10
CONFIG_ZMK_KSCAN_DEBOUNCE_RELEASE_MS=10

# Power Management
CONFIG_ZMK_IDLE_TIMEOUT=180000
CONFIG_ZMK_IDLE_SLEEP_TIMEOUT=1800000
```

### Disable Custom Widget

To use the built-in ZMK widget instead of the custom one, add to your `.conf` file:

```
CONFIG_ZMK_DISPLAY_STATUS_SCREEN_BUILT_IN=y
```

## Customizing Display Images

The status screen displays custom images (like the mountain artwork). You can replace these with your own images.

### Step-by-Step Guide

#### 1. Prepare Your Image

- Download or create an image you want to display
- The LPM009M360A display resolution is **72x144 pixels**
- For best results, use images that match these dimensions or smaller

#### 2. Resize the Image

Using Adobe Photoshop (or any image editor):

1. Open your image in Photoshop
2. Go to **Image → Image Size**
3. Set width to **72 pixels** and height to **144 pixels** (or your desired size)
4. Ensure resolution is set to **72 PPI**
5. Export as **PNG** or **BMP** format

#### 3. Convert to C Array

1. Visit [LVGL Image Converter](https://lvgl.io/tools/imageconverter)
2. Configure the settings:
   - **Color format**: RGB565 (16-bit)
   - **Output format**: C array
3. Upload your resized image
4. Click **Convert** and download the generated `.c` file

#### 4. Update the Code

1. Open `boards/shields/corne_color/widgets/art.c`
2. Find the image array you want to replace (e.g., `mountain_map[]`)
3. Replace the hex values with the new array from the converter
4. Update the image descriptor at the end of the array:

```c
const lv_img_dsc_t mountain = {
    .header.w = 72,        // Your image width
    .header.h = 144,       // Your image height
    .header.cf = LV_COLOR_FORMAT_RGB565,
    .data_size = 72 * 144 * 2,  // width * height * 2 bytes
    .data = mountain_map,
};
```

#### 5. Build the Firmware

After making changes:

```bash
# Local build
west build -d build/left -b nice_nano//zmk -- \
    -DSHIELD=corne_color_left

# Or push to GitHub and let Actions build automatically
git add .
git commit -m "Update display image"
git push
```

### Image Tips

- **Color depth**: The display uses RGB565 (16-bit color). Colors may appear slightly different from your original image.
- **File size**: Large images consume RAM. Keep images small for best performance.
- **Multiple images**: You can define multiple image arrays in `art.c` and switch between them programmatically.

## Hardware

- [Corne Keyboard](https://github.com/foostan/crkbd) by foostan
- [JDI LPM009M360A Display](https://www.j-display.com/product/lpm.html)

## Why Open Source?

This project was initially released with a pre-compiled static library for the display driver. However, I discovered that the closed-source approach resulted in suboptimal display performance. After testing, I found that compiling from source provides significantly better performance and smoother animations.

By open-sourcing the driver:

- Users get the best possible display performance
- The community can review, learn from, and improve the code
- Issues can be diagnosed and fixed more easily
- It aligns with the open-source spirit of ZMK and Zephyr

## Credits

- Corne keyboard design by [foostan](https://github.com/foostan)
- ZMK firmware by [zmkfirmware](https://github.com/zmkfirmware)
- Display driver based on ZMK contributors' work
- Custom widgets inspired by [nice!view](https://nicekeyboards.com/nice-view/) by Nice Keyboards

## Support This Project

If you find this project useful and would like to support its development, consider making a donation via PayPal:

[![PayPal Donate](https://img.shields.io/badge/Donate-PayPal-blue.svg)](https://paypal.me/delexu)

Your support is greatly appreciated!

## License

This project is licensed under the MIT License with additional commercial use restrictions.

**You may:**

- Use this software for personal projects
- Modify the code for your own use
- Share the code with others for non-commercial purposes

**You may NOT:**

- Use this software for commercial purposes
- Sell products based on this software without explicit permission
- Remove or modify the license notices

See the [LICENSE](LICENSE) file for details. The LPM009M360A display driver contains additional copyright notices that also prohibit commercial use.
