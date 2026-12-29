# Screens in JSON files

On TFT, e-ink and OLED displays, a screen can be defined in a JSON file, without building the firmware. This is the reference of format 1. There are examples in [screens/examples](screens/examples), for TFT displays with the five built-in screens in the three sizes, for [e-ink displays](#e-ink-displays) in their four sizes and for [OLED displays](#oled-displays), and a JSON schema in [screen-v1.schema.json](screens/screen-v1.schema.json).

## Using a file

Open **Preferences → Open Screens** in the web page of the device, drop the file there and press **Install**. The device checks it first, and if something is wrong it says what and in which item, and stores nothing. The screen is added to the list with its own `name`, after the others. There can be up to 8 installed screens, besides the five built-in ones. A file with the `id` of an installed screen is proposed as its new version.

### From the gallery

The [screen gallery](https://co2gadget-screens.emariete.com/) has screens ready to use. Open it with the link in the same page: it shows the ones for your display. Press its **Install** button and write the address of the device, only the first time. The page of the device opens with that screen chosen, and nothing is stored until you press **Install** there too.

The browser gets the file, not the device, so it needs an Internet connection. Without it, download the file from the gallery and install it as any other.

The button opens `http://<device>/screens.html#install=<id>`. The link only has the `id` of the screen: the files always come from the address in `GALLERY_URL`, in `webserver/screens.js`. The gallery does not send the address of the device anywhere.

### With the editor

The [screen editor](https://co2gadget-screens.emariete.com/editor.html) makes a screen in the browser, without writing the JSON: it starts empty, with a copy of a screen of the gallery or with your file. It shows the screen as the device draws it, also with long values or without a sensor, and makes the same checks as the device. Download the file and install it as explained [above](#using-a-file).

### Order and settings

The same page has the list of all the screens. There you choose:

- **The order**, for the buttons and the carousel.
- **Show**: without it, the screen is neither in the carousel nor with the buttons.
- **Seconds** of each screen in the carousel. With 0, it is only shown with the buttons.
- **Normal screen**: the one that stays on the display, and the time to go back to it.
- **Carousel**: change the screen from time to time, and stay on one with the CO₂ while it is above the red threshold.

An installed screen is always shown, also when the device does not have one of its sensors: the values without a sensor are not drawn. The built-in climate and particles screens are skipped without their sensor, and the page says so.

The installed screens can be downloaded and deleted. The built-in ones are always there: if you do not want them, hide them. There is also an [API](api-reference.md#screens-of-the-display).

### Backup

**Updating the filesystem erases the installed screens**, both from the web page of the device and with the web installer. Before doing it, press **Backup** in Preferences: the file includes the screens, their order and their settings. Afterwards, **Restore** asks whether to install them, and the device checks them again. The rest of the preferences are only stored when you press **Save**.

To include screens in your own builds, save them in `data/screens/` as `1.json` to `8.json`, and upload the filesystem image.

### When it is used

The device checks the files when it starts. One that is not valid is skipped, and the serial port says what is wrong, for example `Wrong: color in item 3`.

The file is read when the display changes to its screen, and only one is in memory at a time.

A file always shows the measurements written in it. The main and secondary values of the preferences, and the options to hide the temperature and humidity, are only for the built-in screens.

### Low power mode

The installed screens are also used in low power mode. The device keeps them in a memory that survives the sleep, so it does not read the files on each wake:

- They share 2 KB, and each one usually takes from 100 to 350 bytes. If they do not all fit, the normal screen goes first, then the others in the order of the list, and the hidden ones at the end. The serial port says which ones are left out.
- The particle sensors do not work in this mode, so their values are not drawn.
- The [charts and statistics](#charts-and-statistics) of the CO₂ use one average every 15 minutes, which also survives the sleep. The history of the time before entering this mode is added to it.
- If that memory is damaged, the device uses the built-in screens until it has read the files again, before its next sleep.

## E-ink displays

The format is the same, with `"display": "eink"` and these differences:

- **Size**: `[250, 122]` (2.13″: DEPG0213BN, GDEM0213B74), `[212, 104]` (2.13″: GDEW0213M21), `[296, 128]` (2.9″: GDEM029T94, WeAct 2.9″) or `[200, 200]` (1.54″: GDEH0154D67).
- **Colors**: only `black`, `white` and `auto`. The background is white by default. `auto` is the opposite of what is below, and the default for all the items, also without a `source`.
- **High values**: there is no red, so a `value`, `units` or `text` with `auto` is drawn inverted, on a filled box, while its `source` is high: CO₂ from the red threshold (`co2RedRange`), PM2.5 above 37 µg/m³. A `line` or `rect` with `auto` and a `source` is only drawn meanwhile: use it for a warning of your own. With `black` or `white`, nothing changes. A `value` with `stat` is inverted when its own number is high, and a `chart` never is.
- **Fonts**: `small` and `mini` have ASCII and `°`. The rest of the rules of `big` are the same.

| Size | `small`, height | `mini`, height | `big`, height | `big`, width of a digit |
|---|---|---|---|---|
| 296x128 | 18 | 12 | 69 | 54 |
| 250x122 | 18 | 12 | 66 | 52 |
| 212x104, 200x200 | 18 | 12 | 55 | 43 |

The box of a high value takes a few more pixels on each side: leave space around it. The strokes of one pixel can look pale on some panels.

An e-ink display is slow, blinks when it is drawn completely and wears out with each change. So the carousel is off by default, each screen has 300 seconds, and the least is 180. The change of the carousel draws the whole display. In low power mode, the screen changes when the device wakes up and draws, if its time is over.

These boards have no buttons to change the screen: choose the normal one, or the carousel, in the web page or in the menu. The main screen is the usual one of the device, and does not invert the CO₂. The [gallery](#from-the-gallery) and the [editor](#with-the-editor) are for TFT displays for now.

## OLED displays

As on [e-ink displays](#e-ink-displays), there is only one color, with `"display": "oled"`, `"size": [128, 64]` and these differences:

- **Colors**: the background is black by default, and what is drawn is lit (`white`). High values are also drawn inverted.
- **Fonts**: `small` is 11 pixels high and 6 wide per character, and `mini` 7 and 5, both with ASCII and `°`. The digits of `big` are 42 high and 32 wide, so 4 of them take the whole width.
- **Status icons**: the three items of icons keep their size of the other displays, too big for most of the screens. The built-in ones do not have them.
- **Carousel**: 10 seconds for each screen by default, and at least 1.

A warning of your own: a filled `rect` with `source` and without `color` is only drawn while the value is high. A `text` on it with the color of the background is only seen then. The example [room-co2-oled-128x64.json](screens/examples/room-co2-oled-128x64.json) uses it to say "Open the window".

An OLED display loses brightness where it is lit for a long time, and the image that is always there can remain marked. The carousel spreads this wear. **Time To Off**, in the menu, also helps: it puts the display in power-save mode until a button press, the menu or a new notice wakes it. Avoid filled rectangles that are always on.

## Asking an AI assistant for a screen

This text is for TFT displays.


Copy this text into any assistant, change the first lines and paste the answer into a file with the extension `.json`. Then install it as explained [above](#using-a-file): the device checks it, and if something is wrong, tell the assistant the message of the page.

The assistant does not see the display. If something overlaps or is not in its place, tell it what you see.

```text
Create a screen for a CO2 Gadget, an air quality monitor with a small color display.

What I want: [describe it: which values, which one is the biggest, texts, colors, style]
Display size: [240x135, 320x170 or 320x240]
Name of the screen: [name]
Author: [your name]

Answer only with one JSON file, without comments. Follow these rules strictly. The device rejects
the file if a value is wrong.

FILE
- Properties: "format": 1, "id" (1 to 16 lowercase letters, digits or hyphens), "name" (up to 32
  characters), "author", "license" ("CC-BY-4.0" unless I say another one), "display": "tft",
  "size": [width, height], "background" (a color) and "items" (1 to 32, drawn in order).
- 4096 bytes at most.

ITEMS
All have "type", "x" and "y", whole numbers in pixels. The origin is the top left corner, and
everything must fit in the display.
- "value": the number of a measurement. Needs "source". Optional: "font", "align", "color". With the
  small font also "label" (text before the number), "units": true (units after it) and "icon": true
  (only temperature and humidity).
  With "source" "co2" or "pm25", also "stat": instead of the current value, the "min", "max" or
  "average" of the last hours, or "period": how many hours the chart covers now (with "units": true,
  "24 h"). And "hours" (1 to 24, 24 by default), the longest period.
- "chart": chart of the last hours of a measurement. x, y is its top left corner. Needs "source" ("co2"
  or "pm25"), "width" and "height". Optional: "hours" (1 to 24, 24 by default), "fill" (true: filled
  down to the bottom, false: only the line) and "color" ("auto" by default: green, orange or red in
  each part). It has no texts: put values with "stat" next to it, never on it.
- "units": only the units. Needs "source". Optional: "font", "align", "color".
- "text": a fixed text. Needs "text". Optional: "font", "align", "color", "source".
- "line": from x, y to "x2", "y2". Optional: "color", "source".
- "rect": x, y is its top left corner. Needs "width" and "height". Optional: "radius" (up to half of
  the shortest side), "fill" (true or false), "color", "source".
- "icons": status icons, 120x22 pixels. "battery": 34x20 pixels. "batteryVoltage": small text.
  These three only have x and y.

PROPERTIES
- "source": "co2" (ppm), "temperature" (°C or °F), "humidity" (%), "pm1", "pm25", "pm4" or "pm10"
  (ug/m3). An item whose source the device does not have is not drawn.
- "align": "left" (default), "center" or "right": which point of the text is x. y is always its top.
- "color": black, white, lightgrey, darkgrey, red, orange, yellow, green, cyan, skyblue, blue,
  magenta, "#RRGGBB", or "auto": the color of the level of its source (green, orange or red for the
  CO2). "auto" needs a "source", and is the default for "value", "units" and "chart". The others are white.
- Texts and labels: 1 to 32 characters, only ASCII and °. No accents, ñ, µ or ³. 250 bytes in all.

FONTS
- "small" (default): 21 pixels high, and about 12 wide per character. "10000ppm" is 101 wide,
  "22.5°C" 61 and "100%" 51. An icon adds 18.
- "big": only for a "value" without label, units or icon. On 240x135 it is 73 high and 49 wide per
  digit. On the other sizes, 101 high and 65 wide.
- "mini": 16 high. Only for the "units" of "co2".

LAYOUT
- Leave space for the longest value: the CO2 can have 4 digits in the big font, and 5 in the small one.
  With the big font, align the value to the right and put its units after it.
- A text takes its background from the last filled "rect" before it in the list that contains its x, y.
  Put the rectangle first, and then the texts on it.
- Nothing may overlap a value, except the filled rectangle under it.

EXAMPLE, for 240x135
{
  "format": 1, "id": "room", "name": "Living room", "author": "CO2 Gadget", "license": "CC-BY-4.0",
  "display": "tft", "size": [240, 135], "background": "#101830",
  "items": [
    { "type": "text", "text": "Living room", "x": 120, "y": 3, "align": "center", "color": "cyan" },
    { "type": "line", "x": 0, "y": 26, "x2": 239, "y2": 26, "color": "darkgrey" },
    { "type": "value", "source": "co2", "x": 200, "y": 30, "font": "big", "align": "right" },
    { "type": "units", "source": "co2", "x": 203, "y": 86, "font": "mini" },
    { "type": "rect", "source": "temperature", "x": 4, "y": 108, "width": 112, "height": 26, "radius": 5, "fill": true, "color": "#204060" },
    { "type": "value", "source": "temperature", "x": 60, "y": 111, "align": "center", "icon": true, "units": true, "color": "white" },
    { "type": "value", "source": "humidity", "x": 180, "y": 111, "align": "center", "icon": true, "units": true }
  ]
}
```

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
| `display` | yes | `"tft"`, `"eink"` for [e-ink displays](#e-ink-displays) or `"oled"` for [OLED displays](#oled-displays) |
| `size` | yes | Width and height, the ones of the display: `[240, 135]`, `[320, 170]` or `[320, 240]` on TFT displays |
| `background` | no | Color, black by default |
| `items` | yes | 1 to 32 items, drawn in order |

The file can have up to 4096 bytes. Properties that the firmware does not know are ignored, but a type of item or a source that it does not know makes the file not valid.

### Items

All of them have `type`, `x` and `y`. The origin is the top left corner.

| `type` | Draws | Properties |
|---|---|---|
| `value` | The value of a measurement, or a statistic of its last hours | `source`, `font`, `align`, `color`, `label`, `units`, `icon`, `stat`, `hours` |
| `chart` | The last hours of a measurement. `x`, `y` is its top left corner | `source`, `width`, `height`, `hours`, `fill` (`true` or `false`), `color` |
| `units` | Only its units: `ppm`, `°C` or `°F` (as chosen in the preferences), `%`, `ug/m3` | `source`, `font`, `align`, `color` |
| `text` | A fixed text | `text`, `font`, `align`, `color` |
| `line` | A line from `x`, `y` to `x2`, `y2` | `x2`, `y2`, `color` |
| `rect` | A rectangle. `x`, `y` is its top left corner | `width`, `height`, `radius` (of the corners), `fill` (`true` or `false`), `color` |
| `icons` | Status icons (BLE, WiFi, MQTT...), 120 x 22 pixels | |
| `battery` | Battery or USB icon, 34 x 20 pixels | |
| `batteryVoltage` | Battery voltage, if it is shown in the preferences | |

- **`source`**: `co2`, `temperature`, `humidity`, `pm1`, `pm25`, `pm4` or `pm10`. Compulsory for `value`, `units` and `chart`. Any item with a `source` that the device does not have is not drawn, and the others stay in their place: use it also in the texts and rectangles that only make sense with that value.
- **`text`**: 1 to 32 characters (`°` counts as two). The display only has the ones of ASCII and `°`: no accents, `ñ`, `µ` or `³`. All the texts and labels of a screen can take up to 256 bytes, with one more byte for each one.
- **`label`, `units`, `icon`**: a `value` is only the number, or `--` without a reading. They add a text before it (`"label": "PM "`), its units after it (`"units": true`) and its icon at the beginning (`"icon": true`, only for temperature and humidity). Everything moves together when the number gets longer. Only with the small font: next to a big value, use other items.
- **`align`**: `x` is the left end (`left`, by default), the center (`center`) or the right end (`right`) of the text. `y` is always the top, also with the big font.
- **`color`**: `black`, `white`, `lightgrey`, `darkgrey`, `red`, `orange`, `yellow`, `green`, `cyan`, `skyblue`, `blue`, `magenta`, `#RRGGBB`, or `auto`: the color that the firmware gives to that measurement with its thresholds (white for `pm1`, `pm4` and `pm10`, that have none, and for all of them while there is no reading). `auto` is the default for `value`, `units` and `chart`, and white for the others. A `text`, `line` or `rect` can also be `auto` if it has a `source`: for example, a rectangle that turns red with the CO₂.
- **`radius`**: 0 by default, up to half of the shortest side.

For example, `{ "type": "value", "source": "temperature", "x": 1, "y": 110, "icon": true, "units": true }` draws the thermometer and `22.5°C`.

### Charts and statistics

The device keeps the averages of each minute of the last 24 hours of the CO₂ and, with a particle sensor, of the PM2.5: the same history as the charts of the web page. A `chart` draws it, and a `value` with `stat` gives a number of it. They only work with `co2` and `pm25`, and the history starts again when the device restarts.

```json
{ "type": "chart", "source": "co2", "x": 0, "y": 26, "width": 240, "height": 84, "hours": 24, "fill": true },
{ "type": "value", "source": "co2", "stat": "max", "label": "Max ", "x": 238, "y": 114, "align": "right" }
```

- **`hours`**: the longest period, from 1 to 24 (24 by default). After a start there is little history, so the chart begins with 1 hour and doubles its period as it fills. Use the same `hours` in a chart and in its statistics.
- **`stat`**: `min`, `max` or `average` of that period, or `period`: the hours that it covers now (`24 h` with `"units": true`). `--` without data. With the color `auto`, the one of that number.
- **`fill`**: `true` fills the chart down to the bottom. If not, it is a line of 2 pixels.
- **`color`**: with `auto`, each part has the color of its value: green, orange or red.

The newest value is on the right. Each column of pixels has the highest value of its minutes, so the short peaks are always seen, and the time without readings is left empty. The dotted lines are the orange and red thresholds. On [e-ink](#e-ink-displays) and [OLED](#oled-displays) displays the chart has one color. If nothing else changes, e-ink displays draw it again every 5 minutes at most. The bottom is 400 ppm or 0 µg/m³, and the top changes with the highest value: 1200, 1600, 2000, 3000, 5000 or 10000 ppm, and 25, 50, 100, 250, 500 or 1000 µg/m³.

### Fonts

On TFT displays:

| `font` | Characters | Height |
|---|---|---|
| `small` (default) | ASCII and `°` | 21 |
| `big` | Digits, `.` and `-` | 73 on 240x135, 101 on the others. Each digit is 49 or 65 wide |
| `mini` | Only `m` and `p`, for `ppm` | 16 |

With other characters the file is not valid. So `big` is for a `value` without `label`, `units` or `icon`, and `mini` for the `units` of the CO₂.

### Texts on rectangles

A text is drawn with its background. It is the one of the last filled rectangle before it in the list that contains its `x`, `y`, or the one of the screen. So write the rectangle first and then the texts on it.

Do not put lines, rectangles or icons in the place of a value: when it changes, only its own place, and the texts after it in the list that touch it, are drawn again. Leave space for the longest value.
