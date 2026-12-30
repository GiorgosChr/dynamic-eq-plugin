# Dynamic EQ: manual

12-band equaliser whose bands move with the signal. See [parameters.md](parameters.md) for all ranges and defaults.

![Dynamic EQ](screenshot.png)

## Working with bands

| Gesture on the graph | Effect |
|---|---|
| Double-click the background | Add a band |
| Double-click a node | Reset its gain |
| Drag a node | Frequency and gain; Shift keeps the gain, Alt keeps the frequency, Cmd/Ctrl moves finely |
| Scroll wheel | Q |
| Right-click a node | Type, reset gain, remove |
| Right-click the background | Add band, display range, input and output spectrum on or off |
| Delete or Backspace | Remove the selected band |

Each band has two gains:

- **Gain** is static, as in any equaliser.
- **Range** is how far the band may move from there when its frequency region gets louder than the **Threshold**. Negative ranges cut (de-harsh, de-boom), positive ranges boost (bring out attack).

**Ratio** sets how quickly the band approaches the full range as the level rises. The detector listens to the band's own region: a bell hears its own bandwidth, a shelf hears everything on its side of the corner.

Low cut and high cut are static.

## External sidechain

With **External sidechain** on, the detectors listen to the key input while the gain acts on the main signal. The *Duck mids under vocal (key)* preset pulls 2.4 kHz out of guitars whenever the vocal on the key input sings.

## Tips

- Set the threshold with the loudest passage playing until the moving curve reaches about half the range.
- For palm-mute boom use a bell at 100 to 150 Hz, range -6 to -9 dB, attack below 5 ms.

## The window

| Control | Effect |
|---|---|
| Preset menu, `<` `>` | Factory presets, your own presets, save, show the preset folder |
| Undo, Redo | Parameter changes |
| A / B, Copy | Two complete settings to compare; Copy sends the current one to the other slot |
| Bypass | Click-free, with the delay kept, so the timing never jumps |
| Knobs | Drag, or type into the value; double-click resets |
| Level meters | Left input, right output, with peak hold; click to reset |
| Bottom right corner | Resizes the window; the size is saved with the project |

Hover over a control for an explanation.
