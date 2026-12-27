# Screens in JSON files

On TFT displays, a screen can be defined in a JSON file, without building the firmware. This is the reference of format 1. There are examples in [screens/examples](screens/examples) and a JSON schema in [screen-v1.schema.json](screens/screen-v1.schema.json).

> **Work in progress** ([#335](https://github.com/melkati/CO2-Gadget/issues/335)). The firmware reads the files, but there is no page to install them yet: for now they must be in the filesystem image. Updating the filesystem image erases them.

## Using a file

A file replaces one of the built-in screens, depending on its name:

| File | Replaces |
|---|---|
| `/screens/main.json` | Main |
| `/screens/climate.json` | Climate |
| `/screens/particles.json` | Particles |
| `/screens/summary.json` | Summary |

To install it, save it in `data/screens/`, then build and upload the filesystem image (`pio run -e <environment> -t uploadfs --upload-port <port>`). The rest works as with the built-in screens: buttons, normal screen and carousel. A screen is skipped when the sensor of the built-in one is missing.

If the file is missing or not valid, the built-in screen is shown, and the serial port says what is wrong, for example `Wrong: color in item 3`. In low power mode the built-in screens are always used.

The file is read when the display changes to its screen, and only one is in memory at a time.

## Format

```json
{
  "format": 1,
  "id": "my-screen",
  "name": "My screen",
  "author": "Your name",
  "license": "CC-BY-4.0",
  "display": "tft",
  "size": [240, 135],
  "background": "black",
  "items": [
    { "type": "text", "text": "Air", "x": 120, "y": 2, "align": "center" },
    { "type": "value", "source": "co2", "x": 206, "y": 30, "font": "big", "align": "right" },
    { "type": "units", "source": "co2", "x": 207, "y": 86, "font": "mini" }
  ]
}
```

| Property | Required | Value |
|---|---|---|
| `format` | yes | `1` |
| `id` | yes | 1 to 16 lowercase letters (`a` to `z`), digits and hyphens |
| `name` | yes | Up to 32 bytes |
| `author`, `license` | no | Up to 64 bytes each. Needed to share the screen |
| `display` | yes | `"tft"` |
| `size` | yes | Width and height, the ones of the display: `[240, 135]`, `[320, 170]` or `[320, 240]` |
| `background` | no | Color, black by default |
| `items` | yes | 1 to 32 items, drawn in order |

The file can have up to 4096 bytes. Properties that the firmware does not know are ignored, but a type of item or a source that it does not know makes the file not valid.

### Items

All of them have `type`, `x` and `y`. The origin is the top left corner.

| `type` | Draws | Properties |
|---|---|---|
| `value` | The value of a measurement, without units. `--` without a reading | `source`, `font`, `align`, `color` |
| `units` | Its units: `ppm`, `°C` or `°F` (as chosen in the preferences), `%`, `ug/m3` | `source`, `font`, `align`, `color` |
| `text` | A fixed text | `text`, `font`, `align`, `color` |
| `line` | A line from `x`, `y` to `x2`, `y2` | `x2`, `y2`, `color` |
| `rect` | A rectangle. `x`, `y` is its top left corner | `w`, `h`, `fill` (`true` or `false`), `color` |
| `icons` | Status icons (BLE, WiFi, MQTT...), 120 x 22 pixels | |
| `battery` | Battery or USB icon, 34 x 20 pixels | |
| `voltage` | Battery voltage, if it is shown in the preferences | |

- **`source`**: `co2`, `temperature`, `humidity` or `pm25`. Compulsory for `value` and `units`.
- **`text`**: 1 to 32 characters (`°` counts as two). The display only has the ones of ASCII and `°`: no accents, `ñ`, `µ` or `³`. All the texts of a screen can take up to 255 bytes, with one more byte for each text.
- **`align`**: `x` is the left end (`left`, by default), the center (`center`) or the right end (`right`) of the text. `y` is always the top.
- **`color`**: `black`, `white`, `gray`, `red`, `orange`, `yellow`, `green`, `cyan`, `blue`, `#RRGGBB`, or `auto`: the color that the firmware gives to that measurement with its thresholds. `auto` is the default for `value` and `units`, and white for the others. A `text`, `line` or `rect` can also be `auto` if it has a `source`: for example, a rectangle that turns red with the CO₂.

### Fonts

| `font` | Characters | Height |
|---|---|---|
| `small` (default) | ASCII and `°` | 21 |
| `big` | Digits, point and `--` | 73 on 240x135, 101 on the others. Each digit is 49 or 65 wide |
| `mini` | Only `m` and `p`, for `ppm` | 16 |

A text with other characters is drawn with the small font.

### Texts on rectangles

A text is drawn with its background. It is the one of the last filled rectangle before it in the list that contains its `x`, `y`, or the one of the screen. So write the rectangle first and then the texts on it.

Do not put other things in the place of a value: when it changes, only its own place is drawn again, up to the longest value it had.
