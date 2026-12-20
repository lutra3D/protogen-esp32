# Fan configuration

Configure fans in [`src/config.hpp`](../src/config.hpp). Define up to four fans consecutively, starting with `Fan1`. Each defined fan is registered automatically. Set `FanN_Name` and choose a driver.

| Driver | Required connection setting |
|---|---|
| `ESP32_PWM` | `FanN_Pin` selects the output GPIO. |
| `I2C_PWM` | `FanN_Address` selects the EMC2302's 7-bit I²C address. |

This example uses one EMC2302 for a Noctua four-wire PWM fan (Fan1) and a two-wire fan with a low-side MOSFET (Fan3). Fan2 uses ESP32 PWM. Check the chip address and free GPIOs against your board before use.

```cpp
#define Fan1 I2C_PWM
#define Fan1_Name "Front"
#define Fan1_Address 0x2F
#define Fan1_DriveMode I2C_PUSH_PULL

#define Fan2 ESP32_PWM
#define Fan2_Name "Side"
#define Fan2_Pin 16

#define Fan3 I2C_PWM
#define Fan3_Name "Rear"
#define Fan3_Address 0x2F
#define Fan3_Frequency 500
#define Fan3_DriveMode I2C_PUSH_PULL
// #define Fan3_MinDuty 140 // Example only. Use a minimum measured for your fan.
```

The EMC2302-2-AIZL-TR has a fixed 7-bit I²C address of `0x2F`. The EMC2302-1 variant uses `0x2E`. Configure the 7-bit address used by Arduino Wire. The first fan at each address uses EMC2302 output 1 and the second uses output 2.

## EMC2302 drive modes

Set `FanN_DriveMode` for each `I2C_PWM` fan according to its wiring. The two outputs can use different modes.

| Fan and wiring | `FanN_DriveMode` | PWM connection |
|---|---|---|
| Noctua four-wire PWM fan | `I2C_PUSH_PULL` | Connect the EMC2302 output to the fan’s dedicated PWM input (pin 4). Connect the fan to its rated supply and share ground with the controller. |
| Two-wire fan with a low-side N-channel MOSFET and gate pull-down | `I2C_PUSH_PULL` | Connect the EMC2302 output to the MOSFET gate. The chip drives the gate high and low, and the MOSFET switches the fan’s ground return. Choose a MOSFET rated for the available gate voltage and use a power-switching frequency supported by the fan. |
| Fan with a dedicated PWM input that specifies open-drain control | `I2C_OPEN_DRAIN` (firmware default) | Connect the EMC2302 output to the fan’s PWM input. The output pulls the signal low, and the fan’s internal pull-up or a compatible external pull-up provides the high level. |

Noctua recommends a CMOS-type driver for its four-wire PWM input. Its target frequency is 25 kHz and its specified range is 21–28 kHz, so the EMC2302’s default 26 kHz is suitable. [Noctua PWM specifications white paper](https://raw.githubusercontent.com/ejovrh/FanController/0bfbbe63fdf9d206d04ce68cdd52013c8bda30cd/Noctua_PWM_specifications_white_paper.pdf)

The firmware uses non-inverted direct PWM in both modes. On the MOSFET circuit, duty `0` holds the gate low and duty `255` holds it high. With the EMC2302 powered at 3.3 V, measure the gate relative to board ground to check for levels near 0 V and 3.3 V at those two settings.

Power the EMC2302 from 3.3 V, pull SDA and SCL up to 3.3 V, and share ground with the fan circuit. The PWM output carries the control signal. The fan gets power from its rated supply. [Microchip EMC230x datasheet, sections 3–6](https://raw.githubusercontent.com/moffa90/python-emc2305/HEAD/docs/hardware/EMC2301-2-3-5-Data-Sheet-DS20006532A.pdf)

## PWM frequency

EMC2302 fans default to 26 kHz and ESP32 fans default to 25 kHz. Set `FanN_Frequency` in Hz to override the default for either driver. In the example, `Fan3_Frequency` sets Fan3 to a nominal 500 Hz by dividing its 26 kHz base by 52. When migrating an older configuration, remove the `FAN_LIST` definition and move any frequency it supplied into `FanN_Frequency`. EMC2302 overrides must equal a supported nominal base (26000, 19531, 4882 or 2441 Hz) divided by an integer from 1 to 255. Unsupported requests fail compilation. ESP32 fans share an LEDC timer in pairs when their frequencies match. The compiler checks configured fans for valid names, output pins, addresses and channel limits. Check GPIO conflicts with other peripherals separately.

## Minimum duty

Set `FanN_MinDuty` to the fan's measured minimum running duty in raw PWM units (0–255). It defaults to `0`. Percentage controls use that minimum for 0% and raw duty `255` for 100%. For example, with `Fan1_MinDuty 140`, 50% selects raw duty `198`. A minimum of `255` holds the fan at full duty and reports 100%. The web UI lists every configured fan, with a separate percentage slider and Save button for each. The status display and speed buttons use this scale for Fan1.

## HTTP and saved settings

HTTP indices start at zero. Use `/fan/0/` for the first fan. Each indexed request returns JSON, including errors under the `error` field.

| Request | Behavior |
|---|---|
| `GET /fans` | Returns the configured fan `count` and a `fans` array in configuration order. Each entry has `index`, `name`, `duty`, `percent`, and `minDuty`. |
| `GET /fan/0/` | Returns `name`, `duty`, `percent`, and `minDuty`. The percentage reflects the actual raw duty after rounding to a PWM step. |
| `PUT /fan/0/` with form field `percent=50` | Sets 50% of the usable range and returns the updated state. The field accepts whole percentages from 0 to 100. |
| `PUT /fan/0/` with form field `duty=198` | Sets the raw duty and returns the updated state. A value below the configured minimum or above 255 returns HTTP 400. |

`settings.json` stores a `fans` array with one raw `dutyCycle` per fan in configuration order. Missing or invalid entries, including a saved duty below a newly configured minimum, use raw duty `100` raised to the minimum if needed. Older `fan` settings migrate to `fans` on the next save. Reordering fans also reassigns saved values.
