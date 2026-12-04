# xbox-controllers-on-switch

Firmware for a Raspberry Pi Pico W that lets you play on a Nintendo Switch
with Xbox Wireless controllers. The controllers connect to the Pico W over
Bluetooth, and the Pico W plugs into the Switch over USB as a wired
controller. One Pico W handles up to 4 controllers.

![Two Xbox controllers connect to a Pico W over Bluetooth, and the Pico W connects to the Switch dock over USB](docs/overview.svg)

This project is a fork of
[PicoSwitch-WirelessGamepadAdapter](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter)
by Juan Muñoz.

## Compatibility

| Item | Status |
| --- | --- |
| Nintendo Switch (original model) | Tested, two players |
| Nintendo Switch 2 | Not supported |
| Xbox Wireless Controller, Bluetooth Classic (firmware 4.8) | Tested |
| Other Bluetooth gamepads | Not tested. See the [Bluepad32 list](https://bluepad32.readthedocs.io/en/latest/supported_gamepads/) |

The original Xbox One controller (model 1537) has no Bluetooth and cannot
be used.

## What you need

- A Raspberry Pi Pico W. A Pico without wireless cannot run this firmware.
- A USB cable that carries data.
- A free USB-A port on the Switch dock, or a USB-C to USB-A adapter to play
  in handheld mode.

## Install

1. Build the firmware. See [Build](#build).
2. Hold the BOOTSEL button on the Pico W and connect it to your computer.
3. Release the button. A drive named `RPI-RP2` appears.
4. Copy `build/PicoSwitchWGA.uf2` to the `RPI-RP2` drive. The Pico W
   restarts with the new firmware.

## Play

1. Connect the Pico W to the Switch.
2. Press the pair button on top of the first Xbox controller until the Xbox
   logo flashes quickly. The logo stays on when the controller is connected.
3. Wait until the first controller works, then pair the second one. If you
   turn on both controllers at the same time, the Pico W can reject the
   second one.
4. On the Switch, open **Controllers** > **Change Grip/Order** to check
   that each controller has its own player number.

The Pico W LED is on while at least one controller is connected.

Controllers reconnect when you turn them on again. If one does not, press
its pair button.

The Pico W searches for new controllers only while no controller is
connected, because searching slows down the connected ones. If a new
controller does not pair, turn off the other controllers first.

### Button layout

Buttons follow their position on the controller, not their letter:

| Xbox | Switch |
| --- | --- |
| A (bottom) | B |
| B (right) | A |
| X (left) | Y |
| Y (top) | X |
| LB / RB | L / R |
| LT / RT | ZL / ZR |
| Left / right stick press | Left / right stick press |
| View / Menu | − / + |
| Xbox button | Home |
| Share (Series controllers) | Capture |

## Build

The build needs:

- [Arm GNU Toolchain](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads)
  `arm-none-eabi`, tested with 14.2.
- CMake 3.13 or later, and Ninja.
- [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.2.0, with its
  submodules. Pico SDK 2.1.1 fails to build its `pioasm` tool with recent
  host compilers.

Fetch the Bluepad32 submodule:

```sh
git submodule update --init --recursive
```

Build:

```sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_BOARD=pico_w
ninja -C build
```

The firmware is `build/PicoSwitchWGA.uf2`.

### Debug logs

A debug build adds a USB serial port that prints the Bluetooth and USB
logs:

```sh
cmake -S . -B build-log -G Ninja -DPICO_BOARD=pico_w -DUSB_LOG=ON
ninja -C build-log
```

Connect the Pico W running this build to a computer and read the port. On
Linux:

```sh
cat /dev/ttyACM0
```

Every 5 seconds the log prints, for each controller, the number of
Bluetooth reports received and the longest gap between two reports. It
also prints the delay from Bluetooth reception until the host reads the
report, and whether the Pico W is searching for new controllers.

Use the debug build on a computer only. It has not been tested on the
Switch.

## How it works

The RP2040 on the Pico W has two cores. Core 1 runs
[Bluepad32](https://github.com/ricardoquesada/bluepad32), which receives
the controllers over Bluetooth and maps their buttons. Core 0 runs
[TinyUSB](https://github.com/hathach/tinyusb), which presents 4 HID
interfaces to the Switch, one per player.

![Inside the firmware: the radio feeds core 1, core 1 writes each controller into its own player slot, core 0 sends each player its own report over USB](docs/firmware.svg)

## Latency

The firmware keeps the delay it adds as small as possible:

- It sends a report to the Switch only when the controller state changes,
  so a new input never waits behind an older report.
- It does not search for new controllers while one is connected, because
  the search takes radio time from the connected controllers.
- Its stick dead zone only filters noise at rest. Games apply their own.

Measured on a PC with the debug build and two controllers:

| Step | Time |
| --- | --- |
| Xbox controller to Pico W, between two reports | 7.6 ms (about 132 reports per second) |
| Pico W, from Bluetooth reception to USB read by the host | 0.7 ms on average, 1.2 ms at most in most 5 s windows |

The report rate is the limit of the Xbox controller over Bluetooth.
Requesting a faster Bluetooth poll did not raise it. The end-to-end delay
on the Switch, from button to screen, has not been measured yet.

## Known issues

- While no controller is connected, the Pico W tries to connect to
  nearby Bluetooth mice and keyboards.
- The Pico W forgets its pairings each time it restarts.

## Credits

- [Juan Muñoz](https://github.com/juan518munoz), author of
  PicoSwitch-WirelessGamepadAdapter.
- [Bluepad32](https://github.com/ricardoquesada/bluepad32) by Ricardo
  Quesada, for Bluetooth controller support.
- [TinyUSB](https://github.com/hathach/tinyusb) by Ha Thach, for the USB
  device stack.
- [splork](https://github.com/aveao/splork) and
  [retro-pico-switch](https://github.com/DavidPagels/retro-pico-switch), for
  the Switch HID descriptors.

## License

[Apache License 2.0](LICENSE).
