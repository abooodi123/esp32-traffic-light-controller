# ESP32-S3 Traffic Light Controller

A traffic light for two roads and a pedestrian crossing. Pedestrians who are waiting cross as soon as the current green light ends, and a knob sets how the green time is shared between the roads.

**Built with:** C++ (Arduino), ESP32-S3, PlatformIO

![The two road lights changing on the breadboard](docs/demo.gif)

*Played at 4x speed. Recorded with an earlier version of the code. [Watch the full demo](docs/demo.mp4) (no sound).*

## How it works

The controller is a state machine with six states:

```mermaid
stateDiagram-v2
    [*] --> PED_GREEN
    PED_GREEN --> PED_BLINK: crossing clear, or 25 s
    PED_BLINK --> A_GREEN: 5 s, came from road B
    PED_BLINK --> B_GREEN: 5 s, came from road A
    A_GREEN --> A_ORANGE: set time
    A_ORANGE --> B_GREEN: 3 s, nobody waiting
    A_ORANGE --> PED_GREEN: 3 s, pedestrian waiting
    B_GREEN --> B_ORANGE: 40 s minus road A's time
    B_ORANGE --> A_GREEN: 3 s, nobody waiting
    B_ORANGE --> PED_GREEN: 3 s, pedestrian waiting
```

- **Fair turns.** The controller remembers which road was green before the pedestrians crossed, and the other road goes next.
- **Adjustable timing.** Road A gets 10 to 30 seconds and road B gets the rest of 40 seconds.
- **No blocking delays.** Pedestrian inputs use interrupts, and all timing compares `millis()` values, so the loop never stops to wait.
- **Sound for pedestrians.** A steady tone means walk, and an alternating tone means the time is running out.

## Wiring

| Part | ESP32-S3 pin |
|---|---|
| Road A LED (red, green, blue) | 42, 41, 40 |
| Road B LED (red, green, blue) | 39, 35, 37 |
| Pedestrian signal | On-board RGB LED |
| Potentiometer | 1 |
| Pedestrian arrived | 21 |
| Crossing clear | 20 |
| Buzzer | 47 |

The road LEDs are common-cathode RGB LEDs with series resistors. The two pedestrian inputs react to a rising edge; the prototype uses push buttons with pull-down resistors.

## Build and flash

With [PlatformIO](https://platformio.org):

```sh
pio run --target upload
```

The code is in [`src/main.cpp`](src/main.cpp).
