# Giroflex VSL (Vehicle Siren Lights)

[Versão em português](README.md)

Customizable emergency lights for GTA San Andreas vehicles, with an in-game menu.

## Features

- **Lights per vehicle:** light groups, coronas, white dot, flare, 3D LEDs, ground shadows, dynamic lights and reflection
- **Flash patterns:** many included, multicolor, switched automatically or manually
- **Rotators:** model parts that spin or swing back and forth
- **In-game editor:** adjust everything with the mouse and drag the points right on the vehicle
- **Sirens and sounds:** sirens, horns, tones, police radio and echo, using your own audio files
- **On-screen controller:** button panel or handheld radio
- **Also:** traffic stop mode, NPCs giving way, performance options, menu in Portuguese or English (with an optional mobile-style layout)

## How to install

You need:

- GTA SA **1.0 US**
- An ASI Loader
- Modloader
- Open Limit Adjuster or Fastman92 Limit Adjuster

Steps:

1. Download the .zip from [Releases](https://github.com/Danilo1301/giroflex-vsl-pc/releases)
2. Copy the `GiroflexVSL` folder into your `modloader` folder

If you had the old version, back it up and remove it from `modloader` first. Vehicle settings from the old version may not work with this one.

**Audio (optional):** no sounds are included. Put `bass.dll` ([un4seen.com](https://www.un4seen.com)) next to `GiroflexVSL.asi` and your files in `data/audios`.

## How to use

| Key | Action |
|---|---|
| Ctrl + L | Open the menu (inside a vehicle) |
| Ctrl + K | On-screen controller |
| Ctrl + J | Turn the lights on/off |
| Ctrl + H | Change the siren tone |
| Ctrl + Z | Light group panel (default) |
| Ctrl + R | Reload files |

With the siren on, the game horn key (H) plays the vehicle horn.

Siren, horn and pattern keys are unassigned by default: set them in **Options > Controller**.

In the menu:

- **Vehicle:** turn the lights and siren on and pick the light groups
- **Group:** adjust the lights, points and rotators
- **Sound** and **Options:** audio, general settings, controller and patterns

Hold the right mouse button outside the windows to rotate the camera. Drag the markers to move the points (Shift changes the height). The menu saves automatically when you close it.

## Troubleshooting

- **Tilted or rotated lights:** caused by SilentPatch. Use the `Disable_SilentPatch_Corona_Rotation.cs` script (requires CLEO).
- **Other errors:** send the `vehicle-siren-lights.log` file, found next to the `.asi`.
