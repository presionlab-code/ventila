<p align="center"><img src="docs/icono.png" alt="Ventila icon: a red fan" width="168"></p>

<h1 align="center">Ventila</h1>

<p align="center">by <b>PresionLAB</b><br>
Fan control for the Mac Pro (Late 2013) on Omarchy,<br>in the spirit of Macs Fan Control.</p>

<p align="center"><a href="https://github.com/presionlab-code/ventila/releases/latest"><b>Latest version</b></a> · <a href="README.es.md">Leer en español</a></p>

<p align="center">
  <img src="docs/screenshots/temperature.png" alt="By temperature" width="31%">
  <img src="docs/screenshots/fixed.png" alt="Fixed speed" width="31%">
  <img src="docs/screenshots/automatic.png" alt="Automatic" width="31%">
</p>

**On this page:** [How it works](#how-it-works) · [Install](#install) · [Settings](#settings) · [Shortcuts](#shortcuts) ·
[Command line](#command-line) · [Bar widget](#bar-widget) · [If something happens](#if-something-happens) · [Build](#build) ·
[Show "FirePro" in About](#show-firepro-in-about)

## How it works

On Linux the Mac's SMC never hears about the GPUs, so the fan stays at its
floor while the machine heats up. Ventila runs a small system service that
reads the temperatures every two seconds and drives the fan in the mode you
pick. The service starts at boot and keeps working with the window closed.

| Mode | What it does |
|---|---|
| Automatic | The SMC decides alone (its own behaviour) |
| Fixed speed | A constant speed between the fan's floor (790 rpm) and its top |
| By temperature | Slow below a start temperature, full speed at the top one, following the CPU, the GPUs, the memory, or the hottest of all |
| Maximum | Full speed all the time |

At 88 °C the fan goes to full speed in every mode, and a missing sensor counts
as hot. At startup it keeps the last mode or starts in automatic, as you choose.
It cannot stop the fan: the SMC never lets it spin below 790 rpm.

## Install

On Omarchy or Arch, with a Mac Pro (Late 2013):

```sh
git clone https://github.com/presionlab-code/ventila && cd ventila && bin/install
```

It builds the package, asks for your password, and starts `ventila.service`.
Then open **Ventila** from the app launcher, or run `ventila`. Changing the mode needs your user in the `wheel`
group, as it is on Omarchy by default.

To update, run `git pull && bin/install` in the same folder. To remove it: `sudo pacman -R ventila`.

> This program controls real cooling hardware. Use it at your own risk and only
> on a Mac Pro (Late 2013).

## Settings

<p align="center">
  <img src="docs/screenshots/temperature.png" alt="By temperature, with its curve" width="48%">
  <img src="docs/screenshots/maximum.png" alt="Maximum" width="48%">
</p>

| Setting | Where |
|---|---|
| Which reading to follow: CPU, GPUs, memory, or the hottest of all | **By temperature** → **Follow** |
| When it starts speeding up and when it reaches full speed | **By temperature** → the two handles above the curve |
| The speed | **Fixed speed** → the slider, or `+` and `-` |
| What to do when the machine starts | **At startup** → keep the last mode or start in automatic |

The white dot on the curve is where the machine is right now. A reading turns red when it is hot.

## Shortcuts

| Key | Action |
|---|---|
| `1` `2` `3` `4` | Automatic, fixed, by temperature, maximum |
| `Space` | Full speed on / off |
| `+` `-` | Fixed speed up / down 100 rpm |
| `?` | Show the shortcuts |
| `Q` | Quit (the fan keeps its mode) |

## Command line

```sh
ventila status [--json]
ventila mode auto|max|curve|fixed <rpm>
```

## Bar widget

`barra/presionlab.temperaturas/` is an Omarchy shell plugin that shows the
hottest component in the bar (red from 75 °C) and, on click, a panel with the
CPU, both GPUs, the memory, the fan, and the four modes. Right click opens
Ventila; middle click toggles full speed. It reads the service's
`/run/ventila/estado.json`, so the shell never touches the hardware.

```sh
cp -r barra/presionlab.temperaturas ~/.config/omarchy/plugins/
omarchy bar put presionlab.temperaturas --before omarchy.network
```

## If something happens

- **It says the service is not running.** Run `sudo systemctl enable --now ventila`.
- **It cannot save a setting.** Your user is not in the `wheel` group.
- **The fan is at full speed and will not slow down.** Something reached 88 °C or a sensor stopped answering. Check
  the readings with `ventila status`.
- **You want the Mac to decide again.** Pick **Automatic**, or stop the service: it hands the fan back.

## Build

```sh
bin/test      # unit tests, offscreen
bin/install   # builds the package; installs the app and enables ventila.service
```

The service runs as root to drive the `applesmc` device. Fixed speed and By
temperature take manual control (`pwm1_enable`, `fan1_target`), so they can also
slow the fan down when the SMC holds it at full speed, as it does when it loses
some of its own sensors. In manual the fan climbs from 70 °C to full speed at
85 °C whatever the setting, and goes back to the SMC if the CPU, a GPU, or the
memory cannot be read. Automatic and Maximum leave the SMC in charge and only
set `fan1_min`. Stopping the service, a crash, or a hang (systemd watchdog)
hands the fan back to the SMC.
Settings live in `/var/lib/ventila/config.json`, writable by the `wheel` group.

## Show "FirePro" in About

Not part of Ventila, just handy on the same Mac: Omarchy's About screen
(fastfetch) names the cards after their chip, so a FirePro D700 shows up as a
Radeon R9 200 / HD 7900. This reads the name Apple gave the card and its real
memory instead.

| Before | After |
|---|---|
| AMD Radeon R9 200 / HD 7900 Series | AMD FirePro D700 (6 GB) |

1. If you have no config of your own yet, start from Omarchy's:

   ```sh
   mkdir -p ~/.config/fastfetch
   cp -n /etc/fastfetch/config.jsonc ~/.config/fastfetch/
   ```

2. In `~/.config/fastfetch/config.jsonc`, replace the whole block that has
   `"type": "gpu"` with these two, one per card:

```jsonc
{
  "type": "command",
  "key": "│ ├",
  "keyColor": "green",
  "text": "s=$(lspci -D -d ::0300 | sed -n '1p' | cut -d' ' -f1); [ -n \"$s\" ] && echo \"AMD $(lspci -D -vmm -s $s | sed -n 's/^SDevice:[[:space:]]*//p') ($(( $(cat /sys/bus/pci/devices/$s/mem_info_vram_total) / 1073741824 )) GB)\""
},
{
  "type": "command",
  "key": "│ ├",
  "keyColor": "green",
  "text": "s=$(lspci -D -d ::0300 | sed -n '2p' | cut -d' ' -f1); [ -n \"$s\" ] && echo \"AMD $(lspci -D -vmm -s $s | sed -n 's/^SDevice:[[:space:]]*//p') ($(( $(cat /sys/bus/pci/devices/$s/mem_info_vram_total) / 1073741824 )) GB)\""
},
```

3. Run `fastfetch` to see it.

It only changes the text on screen, not the driver or the speed. Tested with two
D700; the D300 and D500 should work the same way, but nobody has tried them yet.
It needs `lspci` and the `amdgpu` driver, so it is not for NVIDIA or Intel cards.

## License

See [LICENSE](LICENSE).
