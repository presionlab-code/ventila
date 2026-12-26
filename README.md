# Ventila

Fan control for the Mac Pro (Late 2013) on Omarchy, in the spirit of Macs Fan Control.

![Ventila](captura.png)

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
To remove it: `sudo pacman -R ventila`.

**En español:** controla el ventilador de la Mac Pro de 2013 en Omarchy. La app
sale en español si el sistema está en español. Se instala con la línea de arriba.

> This program controls real cooling hardware. Use it at your own risk and only
> on a Mac Pro (Late 2013).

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

**En español:** Acerca de muestra las tarjetas con el nombre del chip (Radeon R9
200 / HD 7900). Para que diga FirePro D700 (6 GB), cambia el bloque `"type": "gpu"` de
`~/.config/fastfetch/config.jsonc` por los dos de arriba. Solo cambia el texto.
