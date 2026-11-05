# ZX7D00CE30S-102460

[中文](README_CN.md) | English

ESP32-S31 board with a 1024×600 RGB565 display and GT911 touch controller by default. The configuration was imported from `managed_components/ZX7D00CE30S-102460`; the original directory is retained.

## Build

Activate an ESP-IDF environment that supports ESP32-S31. This project has been build-tested with ESP-IDF 6.1-rc1.

```sh
idf.py -DBOARD=ZX7D00CE30S-102460 set-target esp32s31
idf.py reconfigure build
```

These commands switch the current project configuration. The board defaults initialize the GT911, RGB interface, and resolution settings. These settings remain independently configurable in menuconfig; selecting the board does not force driver selections.

## Default Hardware Configuration

| Item | Configuration |
| --- | --- |
| Display | 1024×600, 40 MHz PCLK, 16-line RGB565 |
| Horizontal timing | Pulse width 20, back porch 108, front porch 108 |
| Vertical timing | Pulse width 3, back porch 20, front porch 12 |
| DMA | 128-byte burst, no bounce buffer |
| Flash / PSRAM | 16 MB flash in QIO mode; PSRAM at 250 MHz with XIP enabled |
| Touch | GT911 at address 0x5d, 400 kHz I2C, SDA 47, SCL 46, INT 48, RST 49 |
| Display control | Power enable GPIO1, reset GPIO42, backlight GPIO6 |

The board preparation function turns off the backlight, enables the LCD analog power supply, and then releases the display reset using the original timing sequence. In RGB565 mode, GPIOs connected to the unused lower color bits are held low. Pins for RS485, CAN, SDMMC, the external UART, and the buzzer are defined in `panellan_bsp_pin.h`; these definitions do not implement application drivers for those peripherals.

The GT911 configuration explicitly sets `.i2c_addr = 0x5d`, allowing the BSP to pass the address configuration to the official driver. During touch controller reset, the driver drives INT low to select this address, releases RST, and finally restores INT as an interrupt input. Using the default address without passing an address configuration skips the driver's address-selection sequence and may cause a mismatch between the controller's actual address and the address used for I2C transactions.

After flashing, check that initialization reads the `TouchPad_ID` and configuration version successfully. If I2C reads still fail, check the reset sequence on GPIO49, address-selection timing on GPIO48, SDA/SCL pull-ups, and hardware connections. A successful build alone does not confirm working communication.

## RGB888 Mode

RGB565 is the default. To use all 24 data lines, configure both of the following in menuconfig:

1. Enable `PanelLan config → Hardware → ZX7D00CE30S: use 24-bit RGB888 bus`.
2. Set the LVGL color depth to 24 bits.

Then run `idf.py reconfigure build`. If RGB888 is enabled while LVGL remains configured for 16-bit color, the board source reports a build error to prevent a mismatch between the driver framebuffer format and LVGL.

RGB565 framebuffers use 2 bytes per pixel, while RGB888 framebuffers use 3 bytes per pixel, increasing memory usage and bandwidth requirements. Color output, refresh stability, and touch behavior must still be verified on the target hardware in both modes. A successful build does not constitute hardware acceptance testing.
