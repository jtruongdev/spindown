# Spindown

A four-player life counter for Magic: The Gathering Commander, built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. Put it in the middle of the table: each player has a quarter of the round screen, and the knob changes the numbers.

It also has counters for mana, tokens and Scute Swarm, and, under **Other**, a memory gauge for the Digimon Card Game and a 1v1 points counter for Riftbound.

## How it works

### Life

- The screen is split into four quarters, one per player, each starting at **40**. A thin ring around the edge gives each player a colour: **yellow** (top left), **teal** (top right), **purple** (bottom right) and **pink** (bottom left).
- The top two numbers are upside down, so they read correctly for the players sitting across the table.
- **Tap a quarter** to select it (it turns grey), then **turn the knob** to change that player's life. Tap it again to deselect it. With nothing selected, the knob does nothing.
- While you turn the knob, a small number next to the total shows the change so far, such as **-3**. It disappears 2 seconds after the knob stops.
- Life runs from 0 to 999. Totals of 100 or more use smaller digits so they fit.

### Commander damage

- **Long-press a quarter** (about half a second) to see that player's commander damage. Their own quarter keeps showing their life. Each other quarter shows the commander damage they've taken from that player, in that player's colour. All numbers face the player whose view it is.
- Tap an opponent's quarter and turn the knob to change the damage. Commander damage is also life loss, so their life changes by the same amount.
- Long-press another quarter to switch to that player's view. Tap the centre circle (now showing **×**) to go back.

### Poison

- Open the menu (tap the centre circle) and tap **Poison**. Each quarter shows its player's poison count in green. Tap a quarter and turn the knob to change it, then tap the centre **×** to go back.
- In the normal view, a player with poison gets a small green drop and count under their life total.

### Losing

A player is out at **0 life**, **10 poison**, or **21 commander damage** from any one player. Their number and ring turn dark grey. If the count comes back (for example, you undo a mistake), they return to normal.

### Menu

Tap the small circle in the centre of the screen to open the menu:

- **Battery:** the charge level as an icon and a percentage, or **Charging** while plugged in.
  - **3 bars:** high (above 60%)
  - **2 bars:** medium (26–60%)
  - **1 bar, in red:** low (25% or below)
  - **Green, with a lightning bolt:** charging
- **Mana**, **Tokens** and **Scute**: open the counters below.
- **Poison:** opens the poison view.
- **Other:** tools for games other than Magic. Tap the centre **<** to go back to the menu.
  - **Digimon:** a memory gauge. See [Digimon](#digimon).
  - **Riftbound:** a 1v1 points counter. See [Riftbound](#riftbound).
  - **New game:** sets the Digimon and Riftbound counters back to the start. If you came to this page from one of those games, it takes you back to it.
- **New game:** sets everyone back to 40 and clears all commander damage, poison and counters. It doesn't change the Digimon or Riftbound counters.

Tap the centre **×** to close the menu.

The charging indicator is a best guess from the battery voltage, because the board's documentation doesn't show a charging signal the ESP32-S3 can read. It can take a few seconds to appear or disappear after you plug in or unplug. It may disappear when the battery is nearly full, and it stays on if the board has no battery connected.

### Counters

Each counter has its own screen. Tap the centre **×** to go back to the life totals, or **hold** it to reset that counter to 0. Counters keep their values when you leave them.

- **Mana:** six wedges for white, blue, black, red, green and colourless mana, with white at the top. Tap a wedge to select it and turn the knob to change it.
- **Tokens:** three wedges for **tapped**, **summoning sick** and **untapped** tokens. Tap a wedge and turn the knob. At the start of your turn, tap **New turn** to move every tapped and summoning-sick token to untapped.
- **Scute Swarm:** one count. Turn the knob to add or remove one, and tap **Double** to double it (up to 999,999).

### Digimon

A memory gauge for the Digimon Card Game, from [memory_gauge](https://github.com/jtruongdev/memory_gauge). Open it from **Menu → Other → Digimon**. Tap the centre **<** to go back to the Other page, or **hold** it to start a new game.

- Memory runs from **10** on Player 1's side, through **0**, to **10** on Player 2's side. Each knob click moves memory by one: counter-clockwise toward Player 1, clockwise toward Player 2.
- The ring shows whose side memory is on: **blue** for Player 1, **red** for Player 2, and half blue, half red at 0.
- Below the centre button, the gauge shows whose turn it is and that player's turn number, such as **PLAYER 2 / TURN 3**:
  - The turn passes when memory moves onto the other player's side.
  - The turn number counts each player's own turns, so both players have a turn 1, a turn 2 and so on.
  - At the start of a game, it shows **TURN 1** with no player, because the gauge doesn't know who's going first. The first time memory moves onto a player's side, the gauge treats the first player's turn as over: that player is shown with **TURN 1**.
  - One continuous turn of the knob counts as one action. If you overshoot onto the other player's side and turn back before the change indicator disappears, the turn isn't passed.
- While you turn the knob, a small number beside the memory shows the total change so far: **+N** on the right, **-N** on the left. It disappears 2 seconds after the knob stops.

### Riftbound

A points counter for a 1v1 game of Riftbound. Open it from **Menu → Other → Riftbound**. Tap the centre **<** to go back to the Other page, or **hold** it to set both players back to 0.

- The screen is split in two, one half per player. The top half is upside down for the player across the table.
- Tap a half to select it, then turn the knob to change that player's points (0 to 20).
- Each player's half of the ring has 8 segments, one per point needed to win. They fill from that player's left as they score.
- A player wins at **8 points** if they're ahead of their opponent: their number and ring turn gold. If both players are on 8 or more and tied, neither has won yet.

## Hardware

- [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8)
- Optional: a 3.7 V Li-ion battery

The board has two chips sharing one USB-C port, and the plug's orientation decides which one you're connected to. This project runs on the **ESP32-S3**. When the ESP32-S3 is connected, it appears as a native USB serial device (`303A:1001`). If you see a CH340 port instead, you're on the other chip: unplug the cable, flip the plug 180°, and plug it back in.

## Building and flashing

You build the firmware on your computer and copy it to the board over USB-C. The first time takes about 10 minutes, most of it downloading tools. After that, a flash takes under a minute.

### 1. Install PlatformIO

The easiest way is the VS Code extension:

1. Install [Visual Studio Code](https://code.visualstudio.com/).
2. Open the Extensions view (`Ctrl+Shift+X`, or `Cmd+Shift+X` on macOS), search for **PlatformIO IDE**, and install it.
3. Wait for the extension to finish installing its tools, then restart VS Code when it asks you to.

If you'd rather use the command line, install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html) instead and use the `pio` commands shown below.

### 2. Get the code

Clone the repository:

```sh
git clone https://github.com/jtruongdev/spindown.git
```

Or, on GitHub, click **Code → Download ZIP** and unzip it.

In VS Code, choose **File → Open Folder** and open the `spindown` folder (the one that contains `platformio.ini`). PlatformIO recognises the project and adds its icon (an ant head) to the left sidebar.

### 3. Connect the board

1. Plug the board into your computer with a USB-C cable. Use a cable that carries data: some cables only charge, and the board won't show up with one of those.
2. Check that you're connected to the ESP32-S3, not the board's second chip (see [Hardware](#hardware)). Run:

   ```sh
   pio device list
   ```

   In VS Code, you can run this in the PlatformIO terminal: click the PlatformIO icon, then **Quick Access → Miscellaneous → New Terminal**.

   You're on the right chip if a port with hardware ID `303A:1001` appears:
   - **Windows:** `COM` followed by a number, such as `COM5`. Device Manager lists it under **Ports** as **USB Serial Device**.
   - **macOS:** `/dev/cu.usbmodem…`
   - **Linux:** `/dev/ttyACM…`

   If you see a **CH340** device instead, unplug the cable, turn the USB-C plug 180°, and plug it back in.

### 4. Build and flash

**In VS Code:** click the PlatformIO icon in the left sidebar, then **Project Tasks → knob-s3 → General → Upload**. You can also click the right-arrow (**→**) button in the blue status bar at the bottom of the window.

**On the command line**, from the project folder:

```sh
pio run -t upload
```

PlatformIO picks the port automatically. If more than one device is connected, name the port, for example:

```sh
pio run -t upload --upload-port COM5
```

The first build downloads the ESP32 toolchain and libraries, so it takes several minutes. Later builds take under a minute. The upload is finished when you see:

```
Hash of data verified.
Hard resetting via RTS pin...
========== [SUCCESS] ==========
```

The board restarts on its own. You should see four quarters, each showing **40**.

### 5. Optional: view serial output

To see log messages from the board (useful when something isn't working), open the serial monitor at 115200 baud:

- **VS Code:** **Project Tasks → knob-s3 → General → Monitor**, or the plug icon in the status bar.
- **Command line:** `pio device monitor`

Close the monitor before you flash again: an open monitor keeps the port busy and the upload fails.

### Troubleshooting

| Problem | What to try |
|---|---|
| No port appears | Try a different USB-C cable (it might be charge-only) or a different USB port on your computer. |
| A CH340 port appears instead of `303A:1001` | You're connected to the board's other chip. Turn the USB-C plug 180° and plug it back in. |
| `Could not open port`, `Access is denied` or `port is busy` | Another program is using the port. Close any serial monitor (in VS Code, PlatformIO, the Arduino IDE or another terminal), then try again. |
| `Failed to connect to ESP32-S3` or the upload stalls at `Connecting...` | Put the board into download mode by hand: hold the **BOOT** button, plug in the USB cable, then release **BOOT**. Flash again, then unplug and replug the board to start the new firmware. The [Waveshare wiki](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) shows where the button is. |
| Windows: the upload hangs, or fails with `UnicodeEncodeError: 'charmap' codec` | The upload tool's progress output can't be displayed in your terminal's text encoding. Set `PYTHONUTF8=1` before running the upload: `$env:PYTHONUTF8 = "1"` in PowerShell, or `export PYTHONUTF8=1` in Git Bash. |
| Linux: `Permission denied` on `/dev/ttyACM0` | Add yourself to the `dialout` group (`sudo usermod -aG dialout $USER`), then log out and back in. |
| The build fails while downloading packages | Check your internet connection and run the upload again. PlatformIO picks up where it left off. |

## Configuration

| Setting | Location |
|---|---|
| Knob direction (`KNOB_DIRECTION`) | `src/main.cpp` |
| Starting life, life limit, lethal commander damage and poison | `src/life_ui.h` |
| Player colours and seats (`SEATS`) | `src/life_ui.cpp` |
| Mana and token wedge colours and names (`MANA`, `TOKENS`) | `src/tools_ui.cpp` |
| Digimon memory limit (`MEMORY_LIMIT`) | `src/memory_gauge.h` |
| Riftbound victory score and point limit (`RIFT_VICTORY`, `RIFT_MAX`) | `src/riftbound.h` |
| Riftbound player colours (`SIDES`) | `src/riftbound.cpp` |
| Change indicator hide delay (`DELTA_HIDE_MS`) | `src/life_ui.cpp`, and `src/memory_gauge.cpp` for Digimon |
| Battery level thresholds (`update_battery`) | `src/life_ui.cpp` |
| Charging detection thresholds | `src/battery.cpp` |

## Project layout

```
src/
  main.cpp          setup and main loop
  life_ui.*         life screen, commander and poison views, menu and Other page, game state
  tools_ui.*        mana, token and Scute Swarm counters, and the Other games' screens
  memory_gauge.*    Digimon Card Game memory gauge
  riftbound.*       Riftbound 1v1 points counter
  ui_common.h       shared colours and widget helpers
  flipped_font.*    draws text upside down for the top seats
  knob.*            rotary knob input
  touch.*           CST816 touch input
  battery.*         battery voltage, percentage and charging
  board_pins.h      pin assignments
  lcd/              display driver
  fonts/            digit fonts and the poison drop
tools/
  scale_font.py     makes the smaller digit fonts from the 150px font
  make_drop_font.py draws the poison drop glyph
include/lv_conf.h   LVGL configuration
platformio.ini      build settings
```

To regenerate the fonts:

```sh
python tools/scale_font.py src/fonts/font_memory_150.c 0.5 font_life_75 src/fonts/font_life_75.c
python tools/scale_font.py src/fonts/font_memory_150.c 0.36 font_life_54 src/fonts/font_life_54.c
python tools/make_drop_font.py src/fonts/font_drop_20.c
```

## Credits

- **Display driver:** `src/lcd/esp_lcd_sh8601.*` is from Espressif (Apache-2.0). The panel init sequence is from Waveshare's demo code.
- **Digits font:** generated from [Montserrat](https://github.com/JulietaUla/Montserrat) Bold (SIL Open Font License 1.1).
- **Graphics library:** [LVGL](https://lvgl.io/) 8.4.

This is a fan-made tool. It is not affiliated with or endorsed by Wizards of the Coast, Bandai or Riot Games.
