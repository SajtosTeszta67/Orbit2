# Orbit Client

A Geode mod menu for Geometry Dash 2.2091 (Windows) with Noclip, Speedhack, Show Hitboxes and Hitboxes on Death. Press **Tab** in-game to open or close it.

## Get the .geode file (no setup needed)

1. Create a new repository on GitHub and upload everything in this folder (including the hidden `.github` folder).
2. Open the **Actions** tab. A build starts automatically on every push (or press **Run workflow**).
3. When it finishes, open the run and download **Build Output**. Inside is `yourname.orbit-client.geode`.
4. In Geometry Dash, open Geode's mod list, choose **Install from file**, and pick the `.geode` file. Restart the game.

The build makes a Windows `.geode` file.

## Before you publish

- In `mod.json`, change `yourname` in the `id` and `YourName` in `developer` to your own name. The id may only contain lowercase letters, numbers, `.`, `-` and `_`.
- Replace `logo.png` if you want a different icon.

## Build on your own computer (optional)

```
geode sdk install
geode sdk install-binaries
geode build
```

You need the Geode CLI, CMake and a C++ compiler (Visual Studio with C++ tools on Windows). See https://docs.geode-sdk.org.

## Project layout

| File | What it does |
| --- | --- |
| `src/main.cpp` | Tab keybind and the menu buttons on the main menu and pause menu |
| `src/ClientMenu.cpp` | The menu window and its toggles |
| `src/Style.hpp` | Colors and drawing helpers. Change `ACCENT` to recolor the menu |
| `src/Hacks.cpp` | Noclip, Speedhack, hitboxes, Safe Mode, cheat indicator |
| `src/Config.cpp` | Saves your toggles between game launches |

## Adding a new toggle

1. Add a `bool` to `src/Config.hpp`, and load and save it in `src/Config.cpp`.
2. Add a row in `ClientMenu::init()` with `this->addToggle(window, y, "Name", &config.yourBool);` and raise that window's row count by one.
3. Use `Config::get().yourBool` in a hook in `src/Hacks.cpp`.
