# Screens in JSON files

On TFT displays, a screen can be defined in a JSON file, without building the firmware. This is the reference of format 1. There are examples in [screens/examples](screens/examples), with the four built-in screens in the three sizes, and a JSON schema in [screen-v1.schema.json](screens/screen-v1.schema.json).

## Using a file

A file replaces one of the built-in screens, depending on its name:

| File | Replaces |
|---|---|
| `/screens/main.json` | Main |
| `/screens/climate.json` | Climate |
| `/screens/particles.json` | Particles |
| `/screens/summary.json` | Summary |

To install it, open **Preferences → Open Screens** in the web page of the device, drop the file there and choose the screen that it replaces. The device checks the file first, and if something is wrong it says what and in which item, and keeps the screen that it had. The same page downloads the installed files and deletes them, to go back to the built-in screens. There is also an [API](api-reference.md#screens-in-json-files-tft-boards-built-with-support_screen_files).

The rest works as with the built-in screens: buttons, normal screen and carousel. A screen is skipped when the sensor of the built-in one is missing.

### Backup

**Updating the filesystem erases the installed screens**, both from the web page of the device and with the web installer. Before doing it, press **Backup** in Preferences: the file includes the screens. Afterwards, **Restore** asks whether to install them, and the device checks them again. The rest of the preferences are only stored when you press **Save**.

To include screens in your own builds, save them in `data/screens/` with the names of the table, and upload the filesystem image.

### When it is used

If the file is missing or not valid, the built-in screen is shown, and the serial port says what is wrong, for example `Wrong: color in item 3`. In low power mode the built-in screens are always used.

The file is read when the display changes to its screen, and only one is in memory at a time.

A file always shows the measurements written in it. The main and secondary values of the preferences, and the options to hide the temperature and humidity, are only for the built-in screens.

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
| `description` | no | For people: the firmware does not read it |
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
| `value` | The value of a measurement | `source`, `font`, `align`, `color`, `label`, `units`, `icon` |
| `units` | Only its units: `ppm`, `°C` or `°F` (as chosen in the preferences), `%`, `ug/m3` | `source`, `font`, `align`, `color` |
| `text` | A fixed text | `text`, `font`, `align`, `color` |
| `line` | A line from `x`, `y` to `x2`, `y2` | `x2`, `y2`, `color` |
| `rect` | A rectangle. `x`, `y` is its top left corner | `width`, `height`, `radius` (of the corners), `fill` (`true` or `false`), `color` |
| `icons` | Status icons (BLE, WiFi, MQTT...), 120 x 22 pixels | |
| `battery` | Battery or USB icon, 34 x 20 pixels | |
| `batteryVoltage` | Battery voltage, if it is shown in the preferences | |

- **`source`**: `co2`, `temperature`, `humidity`, `pm1`, `pm25`, `pm4` or `pm10`. Compulsory for `value` and `units`. Any item with a `source` that the device does not have is not drawn, and the others stay in their place: use it also in the texts and rectangles that only make sense with that value.
- **`text`**: 1 to 32 characters (`°` counts as two). The display only has the ones of ASCII and `°`: no accents, `ñ`, `µ` or `³`. All the texts and labels of a screen can take up to 256 bytes, with one more byte for each one.
- **`label`, `units`, `icon`**: a `value` is only the number, or `--` without a reading. They add a text before it (`"label": "PM "`), its units after it (`"units": true`) and its icon at the beginning (`"icon": true`, only for temperature and humidity). Everything moves together when the number gets longer. Only with the small font: next to a big value, use other items.
- **`align`**: `x` is the left end (`left`, by default), the center (`center`) or the right end (`right`) of the text. `y` is always the top, also with the big font.
- **`color`**: `black`, `white`, `lightgrey`, `darkgrey`, `red`, `orange`, `yellow`, `green`, `cyan`, `skyblue`, `blue`, `magenta`, `#RRGGBB`, or `auto`: the color that the firmware gives to that measurement with its thresholds (white for `pm1`, `pm4` and `pm10`, that have none, and for all of them while there is no reading). `auto` is the default for `value` and `units`, and white for the others. A `text`, `line` or `rect` can also be `auto` if it has a `source`: for example, a rectangle that turns red with the CO₂.
- **`radius`**: 0 by default, up to half of the shortest side.

For example, `{ "type": "value", "source": "temperature", "x": 1, "y": 110, "icon": true, "units": true }` draws the thermometer and `22.5°C`.

### Fonts

| `font` | Characters | Height |
|---|---|---|
| `small` (default) | ASCII and `°` | 21 |
| `big` | Digits, `.` and `-` | 73 on 240x135, 101 on the others. Each digit is 49 or 65 wide |
| `mini` | Only `m` and `p`, for `ppm` | 16 |

With other characters the file is not valid. So `big` is for a `value` without `label`, `units` or `icon`, and `mini` for the `units` of the CO₂.

### Texts on rectangles

A text is drawn with its background. It is the one of the last filled rectangle before it in the list that contains its `x`, `y`, or the one of the screen. So write the rectangle first and then the texts on it.

Do not put lines, rectangles or icons in the place of a value: when it changes, only its own place, and the texts after it in the list that touch it, are drawn again. Leave space for the longest value.
