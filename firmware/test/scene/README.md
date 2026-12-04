# Demo interactiva de pantalla (`video_scene`)

Aplicación bare-metal de referencia para probar el motor gráfico `video_scene` sobre el SoC principal (`soc/FPGBC_unal_target.py --video scene`) y usarla como plantilla para nuevos juegos.

## Requisitos previos

Desde la raíz de `FPGBC_digital_UN` (con el entorno Pixi activo):

```bash
python3 soc/FPGBC_unal_target.py --video scene --build --load
```

## Compilar y cargar en la placa

```bash
cd firmware/test/scene
make
litex_term /dev/ttyUSB0 --kernel=demo.bin
```

## Controles por consola serie

- `w` / `a` / `s` / `d`: mover el sprite seleccionado
- `0` / `1` / `2`: seleccionar sprite (`0..2`)
- `p`: cambiar patrón (invasor, platillo, cañón)
- `c`: cambiar color
- `h`: mostrar / ocultar sprite
- `+` / `-`: sumar / restar puntos en el HUD
- `?`: mostrar ayuda

## Documentación completa

- Guía paso a paso para el equipo de juego: [`docs/guia_equipo_juego.md`](../../../docs/guia_equipo_juego.md)
- Referencia completa de la API `gfx.h`: [`soc/FPGBC_pantalla/docs/api_grafica.md`](../../../soc/FPGBC_pantalla/docs/api_grafica.md)
