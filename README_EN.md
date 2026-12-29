# Giroflex VSL (Vehicle Siren Lights)

[Versão em português](README.md)

Customizable emergency lights and sirens for GTA San Andreas vehicles, with an in-game editor.

<img width="800" height="534" alt="f5229d91-1636-4d1f-b811-d6b7c120d11a" src="https://github.com/user-attachments/assets/2899006a-0026-4ad6-a95c-e6f79cfb51ab" />

## Credits

- @Danilo1301 (original author)
- @SAPMMODS (updated v3 version)

Menu names below are the ones shown with the language set to English (**Options > Language**).

## Required mods

| Item | Why |
|---|---|
| GTA SA **1.0 US** | Supported game version |
| ASI Loader | Loads the `.asi` |
| Modloader | Loads the mod folder |
| Open Limit Adjuster **or** Fastman92 Limit Adjuster | The original game draws very few coronas |

Optional:

| Item | Why |
|---|---|
| [`bass.dll`](https://www.un4seen.com) | The mod's sirens, horns and radio |
| CLEO | Only if you use SilentPatch (see [Troubleshooting](#troubleshooting)) |

## How to install

1. Download the `.zip` from [Releases](https://github.com/Danilo1301/giroflex-vsl-pc/releases).
2. Copy the `GiroflexVSL` folder into the game's `modloader` folder.
3. For sound, put `bass.dll` in the GTA SA folder, next to `gta_sa.exe` (next to `GiroflexVSL.asi` also works). SA-MP players usually have it already.
4. Start the game, get into a police vehicle and press **Ctrl + L**.

The package includes settings and models for vehicle 596 and bike 523, plus patterns and sirens.

## How to use

| Key | Action |
|---|---|
| Ctrl + L | Open/close the menu (Esc also closes) |
| Ctrl + K | On-screen controller |
| Ctrl + J | Turn the lights on/off |
| Ctrl + H | Change the siren tone |
| Ctrl + Z | Light group panel (default) |
| + / - | Next / previous pattern |
| Ctrl + R | Reload files |

In the menu:

- Hold the **right mouse button** outside the windows to rotate the camera.
- Drag a marker to move the point on the vehicle (**Shift** changes the height).
- **Ctrl + click** a slider to type the value.
- The menu saves when you close it. There is also a **Save** button.

Siren, horn and pattern 1/2 keys are unassigned by default: set them in **Options > Controller**.

## Features

### Building a vehicle's lights
1. In the **Vehicle** tab, click **+ Add group** (or **Duplicate** an existing one).
2. In **Group > Settings**, choose the number of lights, position, spacing, curve and colors.
3. Pick the patterns and, if you like, their order and duration.

### Creating patterns
Use the [giroflex-pattern-editor](https://danilo1301.github.io/giroflex-pattern-editor/) website and put the pattern `.json` in `data/patterns`. Then press **Ctrl + R** in game.

### Groups and points
- **Visible direction:** Both, Front, Back or Sides.
- **Follow dummy:** the light moves and turns with a model part (e.g. handlebars).
- **Free positions:** each point stays where you put it.
- **Position group:** left, middle and right.
- In the **Points** tab, each point can have its own color, direction and visibility.

### Effects
- **Corona and flare:** size, texture and brightness.
- **White dot:** the white core of the light.
- **Ground shadow:** plain, textured or spinning.
- **Light and reflection:** simple dynamic light or realistic reflection, and lighting the vehicle itself.

### 3D LEDs
Model parts named `lightbar-led-1`, `lightbar-led-2`... or `led-1`, `led-2`... light up with the group. The prefix, starting number and colors can be changed.

### Rotators
Choose a point and the model part that spins. Continuous or back-and-forth mode, with speed, axis and light direction.

### Sirens and sounds
- Each subfolder of `data/audios/vehicles` is a sound set: `siren1`, `siren2`..., `horn`, `horn2` (`.wav`, `.mp3` or `.ogg`).
- The subfolder's `vehicles.ini` lists the vehicle IDs that use it. The default set is chosen in `data/audios/vehicles/config.ini`.
- Police radio: put the files in `data/audios/radio`.
- In the **Sound** tab: volumes, distance, echo and first-person reduction.
- With the siren on, the game's horn key plays the vehicle horn.

### On-screen controller
Button panel or handheld remote: siren, horns, tones, **traffic stop**, **convoy** (syncs patterns), emergency and AUX buttons.

### Other options
In **Options**: language, menu color and size, mobile-style menu, NPCs with lights on and giving way, removal of the original lights and performance settings.

## Files

Everything lives in `modloader/GiroflexVSL/data`:

| Path | Contents |
|---|---|
| `settings.ini` | Options and keys |
| `vehicles/` | Vehicles: `<id>.json` |
| `patterns/` | Flash patterns |
| `localization/` | Menu texts (`pt-br.json`, `en.json`) |
| `textures/` | Coronas and shadows |
| `backup/` | Copies made before overwriting |

**Third-party packs:** they can sit in any `modloader` folder. A vehicle folder needs a `.vsl-vehicle-config` file; a pattern folder needs `.vsl-patterns-config`.

## Troubleshooting

- **Tilted or rotated lights:** caused by SilentPatch. Install CLEO: the `Disable_SilentPatch_Corona_Rotation.cs` script already comes in the mod's `CLEO` folder.
- **No sound:** check that `bass.dll` is in the GTA SA folder.
- **Not all lights are showing:** install a limit adjuster.
