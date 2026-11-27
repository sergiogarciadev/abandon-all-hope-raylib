# Abandon All Hope

**Trapped in a moonlit log cabin. Surrounded by the woods. Hold out as long as you can—right inside VS Code.**

Take a break from debugging and step into **Abandon All Hope**, a 3D top-down zombie survival shooter running natively in a VS Code tab via WebAssembly and WebGL.

---

## How to Play in VS Code

1. Open the **Command Palette** (`Ctrl+Shift+P` on Windows/Linux, `Cmd+Shift+P` on macOS).
2. Run **`Abandon All Hope: Play Game`**.
3. Click inside the game window (or press **Enter** / **Space**) and survive the night.

> **Tip:** Your game stays alive if you switch back to a code tab—jump right back in whenever you're ready.

---

## Survive the Night

You are a lone survivor holed up in a secluded cabin deep in the forest. Endless waves of the undead emerge from the dark pines, converging on your shelter—bashing down wooden doors and shattering barred windows to get inside.

- **Hold the Cabin or Kite the Yard:** Use doorways, windows, and yard obstacles to funnel the horde. Watch your flanks when doors give way.
- **Draft Upgrades Between Waves:** Survive a wave to heal **+1 HP** and choose 1 of 3 upgrade cards across Firepower, Handling, Survival, and Fortune:
  - *Hollow Points*, *Hair Trigger*, *Piercing*, *Buckshot*
  - *Extended Mag*, *Quick Hands*
  - *Thick Skin*, *Fleet Foot*, *Patch Up*
  - *Scavenger*
- **Scavenge Supply Drops:** Slain zombies can drop **+1 Health**, **2× Damage**, or **Infinite Ammo**—grab them before they fade.
- **Weather the Storm:** As the waves escalate, fog closes in, rain pours down, and lightning cracks across the clearing.

---

## Controls

| Input | Action |
|---|---|
| `W` `A` `S` `D` or Arrow Keys | Move |
| `Mouse Move` | Aim |
| `Left Click` (hold) | Fire |
| `R` | Reload |
| `1` / `2` / `3` or Click | Choose upgrade card |
| `M` | Mute / Unmute audio |
| `Esc` or `P` | Pause / Resume |

---

*Built with C and Raylib, compiled to WebAssembly for VS Code.*

Based on Josh Werner's Codepen (https://codepen.io/editor/joshwerner/pen/01a18d27-5cbe-77c4-9685-9f3836db15e6)
