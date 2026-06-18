# Deep Glow Clone

An ExtendScript ScriptUI panel for Adobe After Effects that reproduces the
"Deep Glow" look — a multi-octave bloom built from highlight isolation,
several increasing-radius blur passes, and additive compositing — using
only stock After Effects effects. No native plugin or C++ compiler needed.

## Install

1. Copy `src/DeepGlowClone.jsx` into your After Effects scripts panel folder:
   - Windows: `C:\Program Files\Adobe\Adobe After Effects <version>\Support Files\Scripts\ScriptUI Panels\`
   - macOS: `/Applications/Adobe After Effects <version>/Scripts/ScriptUI Panels/`
2. Restart After Effects (or relaunch).
3. Open it from `Window > DeepGlowClone.jsx`.

If your AE preferences block running scripts that write files, enable
**Allow Scripts to Write Files and Access Network** in
`Edit/AE > Preferences > Scripting & Expressions`.

## Usage

1. Select one or more layers in the active composition.
2. Adjust the panel controls:
   - **Threshold** — brightness cutoff (0-255) below which pixels are excluded from the glow.
   - **Intensity %** — overall glow strength.
   - **Radius** — base blur radius; each of the glow passes uses an increasing multiple of this radius for a soft, "deep" multi-scale bloom.
   - **Passes** — number of blur octaves (more passes = smoother falloff, slower render).
   - **Tint Glow Color** — optionally color the glow via the swatch button.
   - **Original + Glow / Glow Only** — composite mode; "Glow Only" disables the original layer and shows just the bloom.
3. Click **Apply Deep Glow**. The script duplicates the selected layer(s),
   isolates highlights with Levels, blurs each duplicate with Fast Box Blur
   at a different radius, and stacks them with Add blend mode above the
   original.

## How it works

Real bloom/glow plugins (Deep Glow included) work by:
1. Extracting bright pixels above a threshold.
2. Blurring that extracted pass at multiple scales ("octaves").
3. Adding the blurred octaves back on top of the original image.

This script automates exactly that pipeline with built-in AE effects
(`Levels (Individual Controls)`, `Fast Box Blur`, `Tint`) and layer blend
modes, so it runs anywhere After Effects runs — no SDK, no compiled binary,
and it's fully editable since every step is just a normal effect/property
in the layer's Effect Controls.
