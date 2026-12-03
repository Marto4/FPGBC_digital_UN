# Guía de inicio rápido para el equipo de juego

Esta guía explica el flujo completo para compilar el SoC con pantalla, probar la demo base y empezar a programar un juego en C en la **FPGBC** usando este repositorio (`FPGBC_digital_UN`).

---

## Resumen del flujo

```text
1. Preparar entorno (una vez)
   git submodule update --init --recursive
   pixi install  ──►  pixi run setup-env  ──►  pixi shell

2. Sintetizar y cargar el SoC con pantalla (solo cuando cambie el hardware o los .hex)
   python3 soc/FPGBC_unal_target.py --video scene --build --load

3. Ciclo rápido de desarrollo del juego en C (iteras en segundos)
   Editar firmware/<tu_juego>/main.c
        │
        ▼
      make
        │
        ▼
   litex_term /dev/ttyUSB0 --kernel=demo.bin
```

> **Idea clave:** una vez cargado el bitstream del SoC en la FPGA, **no necesitas volver a sintetizar** para probar cambios en tu juego en C. Solo recompilas con `make` y recargas `demo.bin` por serial con `litex_term`.

---

## 1. Preparar el entorno (una sola vez)

Si acabas de clonar el repositorio o necesitas actualizar submódulos (incluyendo `soc/FPGBC_pantalla`):

```bash
git submodule update --init --recursive
pixi install
pixi run setup-env
```

> `pixi run setup-env` descarga el toolchain RISC-V y compila `nextpnr-himbaechel` localmente (toma unos minutos la primera vez).

Abre una terminal nueva y activa el entorno desde la raíz de `FPGBC_digital_UN`:

```bash
pixi shell
```

---

## 2. Construir y cargar el SoC con pantalla (`--video scene`)

El SoC principal ([`soc/FPGBC_unal_target.py`](../soc/FPGBC_unal_target.py)) ya integra todo lo que necesita el juego:

- **CPU RISC-V**: `femtorv` (variante `intermissum` con soporte de interrupciones).
- **Pantalla MIPI DSI**: motor gráfico en hardware (`VideoSceneMIPIDSIPHY`) a **~63 Hz** automáticos. El juego no dibuja píxeles: solo mueve sprites y actualiza el HUD.
- **8 botones físicos**: `A`, `B`, `START`, `SELECT`, `UP`, `DOWN`, `LEFT`, `RIGHT` (`game_buttons`).
- **Consola UART por GB Link**: sirve para cargar el juego con `litex_term` y ver `printf()` de depuración.

Compila y carga el SoC en la SRAM de la FPGA:

```bash
python3 soc/FPGBC_unal_target.py --video scene --build --load
```

### ¿Cuánta RAM tengo para el juego?

- **Por defecto (16 KiB de RAM integrada)**: es el modo más rápido para empezar y funciona directo con `--video scene` (porque los gráficos base están en ROMs internas y no usan PSRAM).
- **4 MiB de PSRAM interna**: si tu juego crece y supera los 16 KiB, compila el SoC agregando `--integrated-main-ram-size 0`:

```bash
python3 soc/FPGBC_unal_target.py --video scene --integrated-main-ram-size 0 --build --load
```

Los archivos generados por LiteX (incluyendo `<generated/csr.h>`, `variables.mak` y `regions.ld`) quedan en `build/FPGBC_unal_platform/`.

---

## 3. Probar la demo interactiva de pantalla

Antes de escribir tu juego, verifica que tu entorno y tu placa funcionan compilando y cargando la demo incluida en [`firmware/test/scene/`](../firmware/test/scene/):

```bash
cd firmware/test/scene
make
litex_term /dev/ttyUSB0 --kernel=demo.bin
```

*(Cambia `/dev/ttyUSB0` por el puerto serie que corresponda en tu equipo.)*

Cuando cargue el programa, podrás probar los sprites y el HUD desde la consola:

| Tecla | Acción |
| :---: | :--- |
| `w` / `a` / `s` / `d` | Mover el sprite activo |
| `0` / `1` / `2` | Seleccionar sprite (`0`, `1` o `2`) |
| `p` | Cambiar patrón (invasor / platillo / cañón) |
| `c` | Cambiar color |
| `h` | Mostrar / ocultar sprite |
| `+` / `-` | Sumar / restar puntos en el HUD |
| `?` | Mostrar ayuda |

---

## 4. Crear la carpeta de tu juego

La forma más rápida de empezar es copiar la demo como plantilla:

```bash
cp -r firmware/test/scene firmware/mi_juego
cd firmware/mi_juego
make clean
```

El proyecto mínimo tiene solo 3 archivos fuente:

- `main.c`: el código de tu juego.
- `Makefile`: ya está configurado para compilar `soc/FPGBC_pantalla/sw/gfx.c` e incluir `soc/FPGBC_pantalla/sw/gfx.h`, `lib_unal` y los headers generados de `build/FPGBC_unal_platform/`.
- `linker.ld`: mapa de memoria enlazado contra `generated/regions.ld`.

Si agregas más archivos `.c` a tu juego (por ejemplo `enemigos.c`), simplemente añádelos a la línea `OBJECTS` del `Makefile`:

```makefile
OBJECTS = crt0.o main.o gfx.o enemigos.o
```

Cada vez que hagas un cambio en C:

```bash
make
litex_term /dev/ttyUSB0 --kernel=demo.bin
```

---

## 5. Qué ofrece el hardware a tu código en C

### A. Pantalla (`gfx.h`)

Referencia completa de funciones, coordenadas, CSRs y ejemplos en **[`soc/FPGBC_pantalla/docs/api_grafica.md`](../soc/FPGBC_pantalla/docs/api_grafica.md)**.

Resumen rápido:

- **Rejilla lógica**: `120 × 120` píxeles (el hardware la escala ×6 a `720 × 720`). Origen `(0, 0)` arriba a la izquierda.
- **3 sprites simultáneos** (`id = 0, 1, 2`), cada uno de `16 × 16` píxeles lógicos (`int8_t x, y` en `-128..127` para entrar/salir suave por los bordes).
- **3 patrones en ROM**: `GFX_PAT_INVADER` (`0`), `GFX_PAT_SAUCER` (`1`), `GFX_PAT_CANNON` (`2`).
- **HUD superior**: 15 columnas (`0..14`) en `y = 0..7`, color fijo amarillo `#FFF080`.
  - **Ojo con los caracteres**: la fuente actual ([`hud_font.hex`](../soc/FPGBC_pantalla/rtl/video_source/hud_font.hex)) solo tiene glifos para **`0`–`9`**, **`:`**, **`N`, `O`, `P`, `S`, `T`, `U`** y espacio (`' '`). Cualquier otra letra se verá en blanco hasta agregarla en `hud_font.hex`.
- **Prioridad de capas**: `HUD` > `Sprite 0` > `Sprite 1` > `Sprite 2` > `Fondo`.
- **Publicación atómica y VSync**: todos los cambios se aplican juntos al llamar `gfx_commit(true)` (~63 Hz, ~15,8 ms por cuadro), lo que sirve a la vez para evitar *tearing* y regular la velocidad del juego.
- **Estado inicial tras reset**: los 3 sprites arrancan **visibles** en `y = 10` y el HUD muestra `"PUNTOS:0000    "`. Oculta con `gfx_sprite_hide(id)` los que no uses.

### B. Botones físicos (`lib_unal/game_buttons.h`)

Los 8 botones físicos de la consola (`game_buttons_n`) son **activos en bajo** (`0` = presionado, `1` = suelto). Sus bits están definidos en [`firmware/lib_unal/game_buttons.h`](../firmware/lib_unal/game_buttons.h):

`GAME_BUTTONS_A`, `GAME_BUTTONS_B`, `GAME_BUTTONS_START`, `GAME_BUTTONS_SELECT`, `GAME_BUTTONS_RIGHT`, `GAME_BUTTONS_UP`, `GAME_BUTTONS_DOWN`, `GAME_BUTTONS_LEFT`.

Para un bucle de juego sincronizado con `gfx_commit(true)` (~63 Hz), la forma más simple y predecible es leerlos directamente por *polling*:

```c
#include <generated/csr.h>
#include <lib_unal/game_buttons.h>

static inline bool boton_presionado(uint32_t bit) {
    return (game_buttons_in_read() & (1u << bit)) == 0u;
}
```

*(Si necesitas interrupciones de botones, revisa [`firmware/lib_unal/game_buttons.c`](../firmware/lib_unal/game_buttons.c) y [`firmware/test/buttons/main.c`](../firmware/test/buttons/main.c).)*

### C. Plantilla mínima de `main.c`

```c
#include <stdbool.h>
#include <stdint.h>

#include <generated/csr.h>
#include <irq.h>
#include <libbase/uart.h>
#include <lib_unal/game_buttons.h>

#include "gfx.h"

static inline bool btn(uint32_t offset) {
    return (game_buttons_in_read() & (1u << offset)) == 0u;
}

int main(void) {
#ifdef CONFIG_CPU_HAS_INTERRUPT
    irq_setmask(0);
    irq_setie(1);
#endif
    uart_init();

    /* 1. Esperar a que termine el encendido del LCD */
    gfx_wait_panel_ready();

    /* 2. Configurar escena inicial */
    int8_t player_x = 52;
    uint16_t score = 0;

    gfx_sprite_hide(0);
    gfx_sprite_hide(1);
    gfx_sprite_set(2, player_x, 96, GFX_PAT_CANNON, GFX_RGB(80, 255, 80), true);
    gfx_hud_puts(0, "PUNTOS:");
    gfx_hud_u16(7, score, 4);
    gfx_commit(true);

    /* 3. Bucle principal (~63 cuadros por segundo) */
    while (1) {
        if (btn(GAME_BUTTONS_LEFT) && player_x > 0) {
            player_x -= 2;
        }
        if (btn(GAME_BUTTONS_RIGHT) && player_x < (GFX_SCREEN_W - GFX_SPRITE_W)) {
            player_x += 2;
        }
        if (btn(GAME_BUTTONS_A)) {
            score += 1;
            gfx_hud_u16(7, score, 4);
        }

        gfx_sprite_set(2, player_x, 96, GFX_PAT_CANNON, GFX_RGB(80, 255, 80), true);
        gfx_commit(true);
    }
    return 0;
}
```

---

## 6. Personalizar gráficos del juego (sprites, fuente y fondo)

Los gráficos actuales viven en ROM dentro del submódulo `soc/FPGBC_pantalla/rtl/video_source/`:

| Recurso | Archivo |
| :--- | :--- |
| Patrón 0 (`GFX_PAT_INVADER`) | `soc/FPGBC_pantalla/rtl/video_source/sprite_pattern.hex` |
| Patrón 1 (`GFX_PAT_SAUCER`) | `soc/FPGBC_pantalla/rtl/video_source/sprite_fixed_pattern.hex` |
| Patrón 2 (`GFX_PAT_CANNON`) | `soc/FPGBC_pantalla/rtl/video_source/sprite_cannon.hex` |
| Fuente del HUD | `soc/FPGBC_pantalla/rtl/video_source/hud_font.hex` |
| Fondo de pantalla | `soc/FPGBC_pantalla/rtl/video_source/video_image.hex` |

Consulta el formato exacto de cada archivo en [`soc/FPGBC_pantalla/docs/api_grafica.md`](../soc/FPGBC_pantalla/docs/api_grafica.md#6-personalización-de-gráficos-en-rom). Después de editar cualquier `.hex`, vuelve a sintetizar y cargar el SoC:

```bash
python3 soc/FPGBC_unal_target.py --video scene --build --load
```

---

## 7. Problemas frecuentes

| Síntoma | Causa probable | Solución |
| :--- | :--- | :--- |
| El programa se queda colgado en `gfx_wait_panel_ready()` o `gfx_commit(true)` | Se llamó `gfx_commit(true)` antes de que el LCD terminara su secuencia de arranque, o no hay panel conectado | Llamar `gfx_wait_panel_ready()` una vez al inicio (si depuras por UART sin LCD conectado, omite la espera temporalmente). |
| Algunas letras no aparecen en el HUD | `hud_font.hex` solo trae `0–9`, `:`, `N, O, P, S, T, U` y espacio | Usar esos caracteres o agregar los glifos `8 × 8` faltantes en `hud_font.hex` y resintetizar. |
| Aparecen sprites que no configuré al arrancar | Al salir de reset, los 3 sprites arrancan habilitados en `y = 10` | Llamar `gfx_sprite_hide(id)` para cada slot que no uses antes del primer `gfx_commit(true)`. |
| El binario no cabe en `main_ram` al enlazar | El SoC por defecto usa 16 KiB de RAM integrada | Recompilar el SoC con `--integrated-main-ram-size 0` para habilitar los 4 MiB de PSRAM interna. |
| Error `generated/csr.h: No such file or directory` | No se ha construido el SoC o `BUILD_DIR` apunta a otra ruta | Ejecutar primero `python3 soc/FPGBC_unal_target.py --video scene --build` desde la raíz de `FPGBC_digital_UN`. |
