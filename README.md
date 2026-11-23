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
| Fixed speed | A constant speed between the fan's floor (790 rpm) and its top (2229 rpm) |
| By temperature | Slow below a start temperature, full speed at the top one, following the CPU, the GPUs, the memory, or the hottest of all |
| Maximum | Full speed all the time |

At 88 °C the fan goes to full speed in every mode, and a missing sensor counts
as hot. At startup it keeps the last mode or starts in automatic, as you choose.
It cannot stop the fan: the SMC never lets it spin below 790 rpm.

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

The service runs as root to write `fan1_min` on the `applesmc` device. Raising
the minimum leaves the SMC free to go faster on its own, so a crash can never
slow the fan down; stopping the service hands the fan back to the SMC.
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
