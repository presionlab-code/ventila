<p align="center"><img src="docs/icono.png" alt="Ícono de Ventila: un ventilador rojo" width="168"></p>

<h1 align="center">Ventila</h1>

<p align="center">by <b>PresionLAB</b><br>
Controla el ventilador de la Mac Pro de 2013 en Omarchy,<br>al estilo de Macs Fan Control.</p>

<p align="center"><a href="https://github.com/presionlab-code/ventila/releases/latest"><b>Última versión</b></a> · <a href="README.md">Read in English</a></p>

<p align="center">
  <img src="docs/capturas/temperatura.png" alt="Por temperatura" width="31%">
  <img src="docs/capturas/fija.png" alt="Velocidad fija" width="31%">
  <img src="docs/capturas/automatico.png" alt="Automático" width="31%">
</p>

**En esta página:** [Cómo funciona](#cómo-funciona) · [Instalar](#instalar) · [Ajustes](#ajustes) · [Atajos](#atajos) ·
[Desde la terminal](#desde-la-terminal) · [En la barra](#en-la-barra) · [Si algo pasa](#si-algo-pasa) · [Armarla](#armarla) ·
[Que diga «FirePro» en Acerca de](#que-diga-firepro-en-acerca-de)

## Cómo funciona

En Linux, el chip de la Mac que maneja el ventilador (SMC) no se entera de lo que se calientan las
gráficas: el ventilador se queda en lo mínimo mientras la máquina se calienta. Ventila pone un servicio pequeño
que lee las temperaturas cada dos segundos y mueve el ventilador según el modo que elijas. Empieza al
encender la máquina y sigue trabajando con la ventana cerrada.

| Modo | Qué hace |
|---|---|
| Automático | Decide solo el chip de la Mac, como siempre |
| Velocidad fija | Una velocidad constante, entre el mínimo (790 rpm) y el máximo |
| Por temperatura | Lento por debajo de una temperatura y a toda velocidad en otra, siguiendo el procesador, las gráficas, la memoria o la más caliente de todas |
| Máximo | A toda velocidad todo el tiempo |

A 88 °C el ventilador se pone a toda velocidad en cualquier modo, y si un sensor no contesta se toma como
caliente. No puede apagar el ventilador: el chip nunca lo deja bajar de 790 rpm.

## Instalar

En Omarchy o Arch, con una Mac Pro de finales de 2013:

```sh
git clone https://github.com/presionlab-code/ventila && cd ventila && bin/install
```

Arma el paquete, te pide la contraseña y enciende `ventila.service`. Después abre **Ventila** desde el menú de
aplicaciones, o escribe `ventila`. Para cambiar el modo, tu usuario tiene que estar en el grupo `wheel`,
como viene en Omarchy. La app sale en español si el sistema está en español.

Para actualizar, corre `git pull && bin/install` en la misma carpeta. Para quitarla: `sudo pacman -R ventila`.

> Este programa controla la ventilación real de la máquina. Úsalo bajo tu responsabilidad y solo en una Mac
> Pro de finales de 2013.

## Ajustes

<p align="center">
  <img src="docs/capturas/temperatura.png" alt="Por temperatura, con su curva" width="48%">
  <img src="docs/capturas/maximo.png" alt="Máximo" width="48%">
</p>

| Ajuste | Dónde está |
|---|---|
| Qué temperatura seguir: procesador, gráficas, memoria o la más caliente | **Por temperatura** → **Seguir** |
| Cuándo empieza a acelerar y cuándo llega al máximo | **Por temperatura** → los dos puntos encima de la curva |
| La velocidad | **Velocidad fija** → la barra, o `+` y `-` |
| Qué hacer al encender la máquina | **Al arrancar** → recordar el último modo o empezar en automático |

El punto blanco de la curva es donde está la máquina ahora mismo. Una lectura se pone roja cuando está
caliente.

## Atajos

| Tecla | Qué hace |
|---|---|
| `1` `2` `3` `4` | Automático, fija, por temperatura, máximo |
| `Espacio` | Velocidad máxima sí / no |
| `+` `-` | Velocidad fija: subir / bajar 100 rpm |
| `?` | Mostrar los atajos |
| `Q` | Salir (el ventilador sigue en su modo) |

## Desde la terminal

```sh
ventila status [--json]
ventila mode auto|max|curve|fixed <rpm>
```

## En la barra

`barra/presionlab.temperaturas/` pone en la barra de Omarchy la temperatura más caliente (en rojo desde los
75 °C). Al tocarla sale un panel con el procesador, las dos gráficas, la memoria, el ventilador y los cuatro
modos. Clic derecho abre Ventila y clic del medio pone o quita la velocidad máxima.

```sh
cp -r barra/presionlab.temperaturas ~/.config/omarchy/plugins/
omarchy bar put presionlab.temperaturas --before omarchy.network
```

## Si algo pasa

- **Dice que el servicio no está funcionando.** Corre `sudo systemctl enable --now ventila`.
- **No guarda un ajuste.** Tu usuario no está en el grupo `wheel`.
- **El ventilador está a toda velocidad y no baja.** Algo llegó a 88 °C o un sensor dejó de contestar. Mira
  las lecturas con `ventila status`.
- **Quieres que vuelva a decidir la Mac.** Elige **Automático**, o detén el servicio: al parar, le devuelve el
  ventilador al chip.

## Armarla

```sh
bin/test      # pruebas, sin abrir ventanas
bin/install   # arma el paquete, instala la app y enciende ventila.service
```

El servicio corre como root para manejar `applesmc`. Velocidad fija y Por temperatura toman el control manual; si no se
puede leer el procesador, una gráfica o la memoria, se lo devuelven al chip. También se lo devuelve si
el servicio se detiene, falla o se traba. Los ajustes viven en `/var/lib/ventila/config.json`.

## Que diga «FirePro» en Acerca de

No es parte de Ventila, pero sirve en la misma Mac. Acerca de (fastfetch) muestra las tarjetas con el nombre del
chip; así salen con el nombre que les puso Apple y su memoria real.

| Antes | Después |
|---|---|
| AMD Radeon R9 200 / HD 7900 Series | AMD FirePro D700 (6 GB) |

1. Si no tienes configuración propia, copia la de Omarchy:

   ```sh
   mkdir -p ~/.config/fastfetch
   cp -n /etc/fastfetch/config.jsonc ~/.config/fastfetch/
   ```

2. En `~/.config/fastfetch/config.jsonc`, cambia el bloque completo que tiene `"type": "gpu"` por estos dos, uno por
   tarjeta:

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

3. Corre `fastfetch` para verlo.

Solo cambia el texto, no el controlador ni la velocidad. Probado con dos D700; con las D300 y D500 debería servir igual,
pero nadie lo ha probado todavía.

## Licencia

Ver [LICENSE](LICENSE).
