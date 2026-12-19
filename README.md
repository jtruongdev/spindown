# Spindown

A tabletop game counter built on the Waveshare ESP32-S3-Knob-Touch-LCD-1.8. Put it in the middle of the table, and use the knob to change the numbers.

It has four games:

- **Magic: The Gathering** for 1, 2 or 4 players, with life, commander damage, poison, a life history, and counters for mana, tokens and Scute Swarm.
- **Yu-Gi-Oh!:** Life Points for two players, with an LP history.
- **Riftbound:** a 1v1 points counter.
- **Digimon Card Game:** a memory gauge.

## How it works

### Home

The dial starts on the home page. Choose **Magic**, **Yu-Gi-Oh!**, **Riftbound** or **Digimon**. For Magic, choose **1 player**, **2 players** or **4 players** next (**Back** returns to the home page). The home page also shows the battery.

In a game, tap the small circle in the centre of the screen to open that game's menu. Every menu has:

- **New game:** starts that game over.
- **Home:** back to the home page. Each game keeps its numbers while you're away, so you can go back to it.

Tap the centre **×** to close the menu.

The menu also shows the battery as an icon and a percentage:

- **3 bars:** high (above 60%)
- **2 bars:** medium (26–60%)
- **1 bar, in red:** low (25% or below)
- **Green, with a lightning bolt after the percentage:** charging

Charging is detected two ways, because the board's documentation doesn't show a charging signal the ESP32-S3 can read:

- Plugged into a computer's USB (with the ESP32-S3 side connected), it always shows as charging.
- On a wall charger, it's worked out from the battery voltage: the jump when you plug in, or a steady rise. It can take 10 seconds to appear after you plug in or unplug, or up to 2 minutes if the battery is nearly full.

The percentage while charging is an estimate: the charger raises the voltage the dial reads, and the dial subtracts its best guess of that rise.

### Selecting a player

In Magic, Yu-Gi-Oh! and Riftbound, **tap a player** to select them (their area turns grey), then **turn the knob** to change their number. Tap them again to deselect them. With nobody selected, the knob does nothing (except in 1-player Magic, where it changes your life).

A player is deselected **5 seconds** after the last tap or knob click, so a stray turn of the knob later can't change anything.

While you turn the knob, a small number next to the total shows the change so far, such as **-3**. It disappears 2 seconds after the knob stops.

Players across the table see their numbers upside down from your side, so they read correctly for them.

### Magic: 4 players

Commander, 40 life each. The screen is split into quarters, one per player: **yellow** (top left), **teal** (top right), **purple** (bottom right) and **pink** (bottom left). The top two quarters are upside down.

- **Commander damage:** long-press a quarter (about half a second) to see that player's commander damage. Their own quarter keeps showing their life; each other quarter shows the damage they've taken from that player, in that player's colour. Tap an opponent's quarter and turn the knob to change it. Commander damage is also life loss, so their life changes by the same amount. Tap the centre **×** to go back.
- Back on the life totals, each player's quarter shows the commander damage they've taken, in the attacker's colour and next to the attacker: by the dividing line for the players beside and above or below, and in the inner corner for the player opposite.
- **Poison:** in the menu, tap **Poison**. Each quarter shows its poison count in green; select a quarter and turn the knob. Tap the centre **×** to go back. On the life totals, a player with poison has a green drop and count under their life.
- A player is out at **0 life**, **10 poison**, or **21 commander damage** from any one player: their number and ring turn dark grey. If the count comes back (for example, you undo a mistake), they return to normal.

Menu: **Mana**, **Tokens**, **Poison**, **Scute**, **New game**, **Home**.

### Magic: 2 players

A standard 1v1 game, 20 life each, with no commander damage. Player 1 (**purple**) has the bottom half and player 2 (**yellow**) the top half, upside down.

- **Poison:** as in 4 players. A player with poison has a green drop and count beside their life.
- A player is out at **0 life** or **10 poison**.
- **History:** in the menu, tap **History** to see every life change in order, newest at the top. Player 1's changes are in the left column and player 2's in the right, each in their colour: the change (such as **-3**) next to the centre, and the life it left them on beside it. One continuous turn of the knob is one entry, and a turn that ends where it started isn't recorded. Turn the knob to scroll. The history keeps the last 60 changes and clears on **New game**.

Menu: **Mana**, **Tokens**, **Poison**, **Scute**, **New game**, **Home**, **History**.

### Magic: 1 player

Your own life in Commander, 40 to start. The knob changes your life straight away: there's nothing to select.

Under your life are four tiles for commander damage, one per commander, laid out like the four seats in the 4-player game: **yellow** and **teal** on top, **pink** and **purple** below. Purple is you, since your own commander can damage you too. Tap a tile and turn the knob to change it; commander damage also takes the same life off you. Tap the tile again or anywhere else, or wait 5 seconds, to go back to changing your life.

**Poison** appears only once you have some. To add it, tap **Poison** in the menu: a green poison tile appears to the right of the commander tiles, already selected, so turning the knob adds poison. It stays while you have any poison, and you can tap it to change it again. If you open it and add none, it disappears again when it's deselected.

You're out at **0 life**, **10 poison** or **21 commander damage** from one commander: your number and ring turn dark grey.

Menu: **Mana**, **Tokens**, **History** (your life changes, newest first), **Scute**, **New game**, **Home**, **Poison**.

### Magic counters

Opened from a Magic game's menu. Tap the centre **×** to go back to the game, or **hold** it to reset that counter to 0. The counters keep their values while you're away, and **New game** in any Magic game resets them.

- **Mana:** six wedges for white, blue, black, red, green and colourless mana, with white at the top. Tap a wedge to select it and turn the knob to change it.
- **Tokens:** three wedges for **tapped**, **summoning sick** and **untapped** tokens. Tap a wedge and turn the knob. At the start of your turn, tap **New turn** to move every tapped and summoning-sick token to untapped.
- **Scute Swarm:** one count. Turn the knob to add or remove one, and tap **Double** to double it (up to 999,999).

### Yu-Gi-Oh!

Life Points for a two-player duel, 8000 each. Player 1 (**blue**) has the bottom half and player 2 (**red**) the top half, upside down.

- Tap a half to select it, then turn the knob: each click changes that player's LP by **100**.
- For big amounts, tap the **Step** button that appears on the selected half: it switches to **1000** per click (and turns the player's colour), and tapping it again switches back. For example, 2500 damage is 2 clicks at 1000, then 5 clicks at 100. The step goes back to 100 each time you select a player.
- A player on 0 LP has lost: their number and ring turn dark grey.
- **History:** in the menu, tap **History** to see every LP change in order, newest at the top, as in 2-player Magic: player 1 on the left and player 2 on the right, in their colours.

Menu: **History**, **New game**, **Home**.

### Riftbound

A points counter for a 1v1 game of Riftbound.

- The screen is split in two, one half per player. The top half is upside down for the player across the table.
- Tap a half to select it, then turn the knob to change that player's points (0 to 20).
- Each player's half of the ring has 8 segments, one per point needed to win. They fill from that player's left as they score.
- A player wins at **8 points** if they're ahead of their opponent: their number and ring turn gold. If both players are on 8 or more and tied, neither has won yet.

Menu: **New game**, **Home**.

### Digimon

A memory gauge for the Digimon Card Game, from [memory_gauge](https://github.com/jtruongdev/memory_gauge).

- Memory runs from **10** on Player 1's side, through **0**, to **10** on Player 2's side. Each knob click moves memory by one: counter-clockwise toward Player 1, clockwise toward Player 2.
- The ring shows whose side memory is on: **blue** for Player 1, **red** for Player 2, and half blue, half red at 0.
- Below the centre button, the gauge shows whose turn it is and that player's turn number, such as **PLAYER 2 / TURN 3**:
  - The turn passes when memory moves onto the other player's side.
  - The turn number counts each player's own turns, so both players have a turn 1, a turn 2 and so on.
  - At the start of a game, it shows **TURN 1** with no player, because the gauge doesn't know who's going first. The first time memory moves onto a player's side, the gauge treats the first player's turn as over: that player is shown with **TURN 1**.
  - One continuous turn of the knob counts as one action. If you overshoot onto the other player's side and turn back before the change indicator disappears, the turn isn't passed.
- While you turn the knob, a small number beside the memory shows the total change so far: **+N** on the right, **-N** on the left. It disappears 2 seconds after the knob stops.

Menu: **New game**, **Home**.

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
| The screen stays black or freezes after you add screens or features | The graphics library may have run out of memory: the serial output shows `Out of memory`. Raise `LV_MEM_SIZE` in `include/lv_conf.h`. |

## Configuration

| Setting | Location |
|---|---|
| Knob direction (`KNOB_DIRECTION`) | `src/main.cpp` |
| Starting life, life limit, lethal commander damage and poison, player colours | `src/mtg.h` |
| 4-player seats (`SEATS`) and commander damage positions | `src/mtg4.cpp` |
| 1-player commander colours (`COMMANDER_COLORS`) | `src/mtg1.cpp` |
| Deselect delay (`SELECT_TIMEOUT_MS`) | `src/ui_common.h` |
| Life history length (`HISTORY_MAX`) | `src/history.h` |
| Mana and token wedge colours and names (`MANA`, `TOKENS`) | `src/tools_ui.cpp` |
| Digimon memory limit (`MEMORY_LIMIT`) | `src/memory_gauge.h` |
| Riftbound victory score and point limit (`RIFT_VICTORY`, `RIFT_MAX`) | `src/riftbound.h` |
| Riftbound player colours (`SIDES`) | `src/riftbound.cpp` |
| Yu-Gi-Oh! starting LP and steps (`YGO_START_LP`, `YGO_SMALL_STEP`, `YGO_BIG_STEP`) | `src/ygo.h` |
| Yu-Gi-Oh! player colours (`SIDES`) | `src/ygo.cpp` |
| Change indicator hide delay (`DELTA_HIDE_MS`) | `src/ui_common.h` |
| Battery level thresholds (`render_battery`) | `src/app.cpp` |
| Charging detection thresholds | `src/battery.cpp` |
| Graphics memory (`LV_MEM_SIZE`): 144 KB; the screens use up to about 105 KB, with a life history open | `include/lv_conf.h` |

## Project layout

```
src/
  main.cpp          setup and main loop
  app.*             home and Magic pages, game menus, centre button, battery display
  mtg.h             Magic rules, limits and player colours
  mtg1.*            Magic, 1 player
  mtg2.*            Magic, 2 players
  mtg4.*            Magic, 4 players
  history.*         life history and its screen
  tools_ui.*        mana, token and Scute Swarm counters
  ygo.*             Yu-Gi-Oh! Life Points
  riftbound.*       Riftbound 1v1 points counter
  memory_gauge.*    Digimon Card Game memory gauge
  ui_common.h       shared colours, timings and widget helpers
  game_fonts.*      digit fonts and their upside-down copies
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
python tools/scale_font.py src/fonts/font_memory_150.c 0.28 font_life_42 src/fonts/font_life_42.c
python tools/scale_font.py src/fonts/font_memory_150.c 0.2 font_life_30 src/fonts/font_life_30.c
python tools/make_drop_font.py src/fonts/font_drop_20.c
```

## Credits

- **Display driver:** `src/lcd/esp_lcd_sh8601.*` is from Espressif (Apache-2.0). The panel init sequence is from Waveshare's demo code.
- **Digits font:** generated from [Montserrat](https://github.com/JulietaUla/Montserrat) Bold (SIL Open Font License 1.1).
- **Graphics library:** [LVGL](https://lvgl.io/) 8.4.

This is a fan-made tool. It is not affiliated with or endorsed by Wizards of the Coast, Konami, Bandai or Riot Games.
