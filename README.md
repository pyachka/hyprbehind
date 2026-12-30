<p align="center">
  <img src="assets/hero.webp" width="100%" alt="HyprBehind. The wallpaper slides apart and shows a dancing ASCII character next to the name">
</p>

<p align="center">
  <a href="https://hypr.land"><img src="https://img.shields.io/badge/Hyprland-0.57.2-2ac3de?style=flat-square&labelColor=101010" alt="Hyprland 0.57.2"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-23-7aa2f7?style=flat-square&labelColor=101010" alt="C++23">
  <a href="LICENSE.md"><img src="https://img.shields.io/badge/license-MIT-b4b9f5?style=flat-square&labelColor=101010" alt="MIT license"></a>
</p>

<p align="center">
  A <a href="https://hypr.land">Hyprland</a> plugin that hides windows behind your wallpaper.<br>
  Press a shortcut and the wallpaper slides apart. Press it again and it closes.<br>
  The program keeps running in between.<br>
  Works with hyprpaper, mpvpaper, awww, swaybg and other wallpaper programs.
</p>

<p align="center">
  <a href="#in-action"><b>In action</b></a> ·
  <a href="#positions"><b>Positions</b></a> ·
  <a href="#installation"><b>Installation</b></a> ·
  <a href="#configuration"><b>Configuration</b></a>
</p>

## In action

<table>
<tr>
<td width="50%" align="center" valign="top">
<b>Center</b><br>
<sub>Splits down the middle, here with a video behind</sub><br><br>
<a href="assets/center.mp4"><img src="assets/center.webp" alt="The wallpaper splits down the middle to reveal a terminal over a video"></a>
</td>
<td width="50%" align="center" valign="top">
<b>Any program</b><br>
<sub>Browsers, editors, players, anything that opens a window</sub><br><br>
<a href="assets/apps.mp4"><img src="assets/apps.webp" alt="Firefox over a night sky video opens from the right, Neovim opens from the left"></a>
</td>
</tr>
<tr>
<td width="50%" align="center" valign="top">
<b>Corners</b><br>
<sub>Open several at once and close them in any order</sub><br><br>
<a href="assets/corners.mp4"><img src="assets/corners.webp" alt="Four windows open diagonally, one at a time, then close in reverse order"></a>
</td>
<td width="50%" align="center" valign="top">
<b>Over your windows</b><br>
<sub>Open windows move aside too, and you can keep using them</sub><br><br>
<a href="assets/windows.mp4"><img src="assets/windows.webp" alt="Center, left and corner openings push two tiled windows"></a>
</td>
</tr>
<tr>
<td width="50%" align="center" valign="top">
<b>Left and right</b><br>
<sub>Full-height panels</sub><br><br>
<a href="assets/horizontal.mp4"><img src="assets/horizontal.webp" alt="Full-height terminals open from the left and right"></a>
</td>
<td width="50%" align="center" valign="top">
<b>Top and bottom</b><br>
<sub>Full-width panels</sub><br><br>
<a href="assets/vertical.mp4"><img src="assets/vertical.webp" alt="Full-width terminals open from the top and bottom"></a>
</td>
</tr>
</table>

## Positions

Every program gets one of nine places. The wallpaper always moves away from it.

<table>
<tr>
<td width="33%" align="center"><img src="assets/positions/top-left.webp" alt="A window opens at top-left"><br><code>top-left</code></td>
<td width="33%" align="center"><img src="assets/positions/top.webp" alt="A window opens at top"><br><code>top</code></td>
<td width="33%" align="center"><img src="assets/positions/top-right.webp" alt="A window opens at top-right"><br><code>top-right</code></td>
</tr>
<tr>
<td width="33%" align="center"><img src="assets/positions/left.webp" alt="A window opens at left"><br><code>left</code></td>
<td width="33%" align="center"><img src="assets/positions/center.webp" alt="A window opens at center"><br><code>center</code></td>
<td width="33%" align="center"><img src="assets/positions/right.webp" alt="A window opens at right"><br><code>right</code></td>
</tr>
<tr>
<td width="33%" align="center"><img src="assets/positions/bottom-left.webp" alt="A window opens at bottom-left"><br><code>bottom-left</code></td>
<td width="33%" align="center"><img src="assets/positions/bottom.webp" alt="A window opens at bottom"><br><code>bottom</code></td>
<td width="33%" align="center"><img src="assets/positions/bottom-right.webp" alt="A window opens at bottom-right"><br><code>bottom-right</code></td>
</tr>
</table>

## Installation

You need **Hyprland 0.57.2** with a Lua config and the libmpv development package. Any distribution that ships this version will do.

### hyprpm

```sh
hyprpm add https://github.com/pyachka/hyprbehind
hyprpm enable hyprbehind
```

Load the plugins at startup by adding this to `~/.config/hypr/hyprland.lua`.

```lua
hl.on("hyprland.start", function()
    hl.exec_cmd("hyprpm reload")
end)
```

### Manual

```sh
git clone https://github.com/pyachka/hyprbehind
cd hyprbehind
make -j$(nproc)
```

Then load the library in `hyprland.lua`. The path must be absolute.

```lua
hl.plugin.load("/path/to/hyprbehind/out/hyprbehind.so")
```

Run `make -B` again after every Hyprland update.

### Nix

The flake provides `packages.<system>.hyprbehind`. Set `inputs.hyprbehind.inputs.hyprland.follows = "hyprland"` so that it matches your Hyprland, and load `lib/hyprbehind.so` from the package.

## Configuration

Add this to `hyprland.lua`, put your own programs in the list and run `hyprctl reload`.

```lua
if hl.plugin.behind then
    hl.plugin.behind.setup({
        programs = {
            {
                class = "org.pulseaudio.pavucontrol",
                key = "SUPER + ALT + V",
                command = "pavucontrol",
                position = "right",
                width = 0.35,
            },
            {
                class = "my-terminal",
                key = "SUPER + ALT + Return",
                command = "foot --app-id=my-terminal",
                position = "center",
                picture = "~/Videos/loop.mp4",
            },
        },
    })
end
```

### Programs

| Option | What it does |
| --- | --- |
| `class` | Class of the window, shown by `hyprctl clients`. Required |
| `key` | Shortcut, or a list of shortcuts |
| `command` | Command that opens the window |
| `position` | `center`, `left`, `right`, `top`, `bottom`, `top-left`, `top-right`, `bottom-left` or `bottom-right` |
| `width`, `height` | Size as a part of the screen, from 0 to 1 |
| `picture` | Image, GIF or silent video behind the window |
| `opacity` | How much the picture is darkened, from 0 to 1 |
| `blur` | Blur of the picture |
| `shadow` | Shadow at the edges of the opening |
| `diagonal` | `false` makes a corner open straight instead of diagonally |

Every window of the listed class becomes floating. If you also use the program normally, start this one with a class of its own, like the terminal above. The picture is only visible through a transparent window.

### Settings

These go next to `programs` and apply to all of them.

| Option | Default | What it does |
| --- | --- | --- |
| `speed` | `2.5` | Animation speed |
| `width` | `0.3` | Width of programs without their own |
| `picture` | none | Picture for programs without their own |
| `opacity` | `0.7` | Darkening of the picture |
| `blur` | `0` | Blur of the picture |
| `shadow` | `1` | Shadow at the edges |
| `drag` | off | Open windows by dragging from a screen edge, for example `"SUPER + ALT + mouse:272"` |

## License

[MIT](LICENSE.md)

---

```text
                       _     _
 _ __  _   _  __ _  ___| |__ | | ____ _
| '_ \| | | |/ _` |/ __| '_ \| |/ / _` |
| |_) | |_| | (_| | (__| | | |   < (_| |
| .__/ \__, |\__,_|\___|_| |_|_|\_\__,_|
|_|    |___/
```
