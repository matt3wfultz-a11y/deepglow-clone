# DeepGlowClone — Native After Effects Plugin (.aex)

C++ source for a real After Effects effect plugin (compiles to `DeepGlowClone.aex`
on Windows / `DeepGlowClone.plugin` on macOS), built against Adobe's After
Effects Effects SDK. This is what shows up in **Effects & Presets > Stylize**
and gets dragged onto a layer like any built-in effect — not a script panel.

## What it does

Same algorithm as the ScriptUI version in `../src/DeepGlowClone.jsx`:
1. Isolate pixels above a brightness **Threshold**.
2. Blur the isolated highlights at several increasing radii ("octaves",
   count set by **Passes**) using a 3-iteration box blur (approximates Gaussian).
3. Add the blurred octaves back over the source, scaled by **Intensity**
   and optionally tinted by **Glow Color**.
4. **Composite** dropdown: "Original + Glow" or "Glow Only".

Render path here is the classic 8-bpc ARGB path for clarity/readability.
16-bpc/32-bpc support needs porting `Render()` to a Smart PreRender +
SmartRender pair (see `AEFX_ChannelDepthTpl.h` and Adobe's "Convolve"
sample for the pattern) — not done here.

## You need (not included — Adobe doesn't allow redistributing these)

1. **Adobe After Effects SDK** — download from
   https://developer.adobe.com/after-effects/
   It contains the headers this code includes: `AE_Effect.h`,
   `AE_EffectCB.h`, `AE_Macros.h`, `Param_Utils.h`,
   `AE_EffectCBSuites.h`, `String_Utils.h`, `AE_GeneralPlug.h`,
   `AEFX_ChannelDepthTpl.h`, `AEGP_SuiteHandler.h`/`.cpp`.
2. **Windows:** Visual Studio (2019+) with the SDK's `.sln`/`.vcxproj` setup.
   **macOS:** Xcode with the SDK's `.xcodeproj` setup.

## Build steps

1. Download/unzip the AE SDK. Inside it, find `Examples/` — that's where
   Adobe's sample plugins (Skeleton, Convolve, etc.) live, each with a
   ready-made Visual Studio/Xcode project you can copy as a template.
2. Copy this `DeepGlowClone/` folder into `Examples/`.
3. Duplicate one of the sample plugin's `.vcxproj` (Windows) or
   `.xcodeproj` (macOS) and rename it `DeepGlowClone`. Replace its
   source file references with:
   - `DeepGlowClone.cpp`
   - `DeepGlowClone.h`
   - `DeepGlowClone_Strings.h`
   - `DeepGlowClone_PiPL.r`
   Keep the include paths pointing at the SDK's `Headers/` and `Util/`
   folders (where `AEGP_SuiteHandler.cpp` lives — you'll need to add
   that .cpp to the project too, it implements the suite handler class
   used in `DeepGlowClone.cpp`).
4. Build the `.r` resource first (Windows uses the SDK's `PiPLtool`/rc
   step baked into the sample project's build events; macOS compiles
   `.r` via Rez, also wired up in the sample project already).
5. Build the project. Output is `DeepGlowClone.aex` (Win) or
   `DeepGlowClone.plugin` (Mac, inside a bundle).

## Install

Copy the built binary into your AE Plug-ins folder, then restart AE:
- **Windows:** `C:\Program Files\Adobe\Adobe After Effects <version>\Support Files\Plug-ins\`
- **macOS:** `/Applications/Adobe After Effects <version>/Plug-ins/`

It will appear under **Effect > Stylize > DeepGlowClone**.

## Known limitations of this skeleton

- 8-bpc only (no 16/32-bpc smart-render path yet).
- Box blur, not a true Gaussian — visually close but not bit-identical to
  Deep Glow's kernel.
- No GPU/Mercury Playback Engine acceleration.

These are reasonable follow-ups once you've got it compiling and want to
push fidelity/performance further.
