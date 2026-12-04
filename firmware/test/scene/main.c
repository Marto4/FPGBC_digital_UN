#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <generated/csr.h>
#include <irq.h>
#include <libbase/console.h>
#include <libbase/uart.h>

#include "gfx.h"

typedef struct {
  int8_t x;
  int8_t y;
  uint8_t pattern;
  uint8_t color_idx;
  bool enable;
} sprite_state_t;

static const uint32_t PALETTE[] = {
    GFX_RGB(255, 64, 200), /* Magenta */
    GFX_RGB(0, 220, 255),  /* Cian    */
    GFX_RGB(80, 255, 80),  /* Verde   */
    GFX_RGB(255, 220, 0),  /* Amarillo*/
    GFX_RGB(255, 60, 60),  /* Rojo    */
};
#define NUM_COLORS (sizeof(PALETTE) / sizeof(PALETTE[0]))

static sprite_state_t sprites[GFX_MAX_SPRITES] = {
    {16, 24, GFX_PAT_INVADER, 0, true},
    {52, 48, GFX_PAT_SAUCER, 1, true},
    {52, 96, GFX_PAT_CANNON, 2, true},
};

static void apply_sprite(uint8_t id) {
  sprite_state_t *s = &sprites[id];
  gfx_sprite_set(id, s->x, s->y, s->pattern, PALETTE[s->color_idx], s->enable);
}

static void print_help(void) {
  printf("\n--- Demo interactiva video_scene ---\n");
  printf("  w/a/s/d : mover sprite activo\n");
  printf("  0/1/2   : seleccionar sprite (0..2)\n");
  printf("  p       : cambiar patron (invader/saucer/cannon)\n");
  printf("  c       : cambiar color\n");
  printf("  h       : mostrar / ocultar sprite\n");
  printf("  + / -   : sumar / restar puntos en HUD\n");
  printf("  ?       : ver ayuda\n");
}

int main(void) {
#ifdef CONFIG_CPU_HAS_INTERRUPT
  irq_setmask(0);
  irq_setie(1);
#endif
  uart_init();

  printf("Esperando inicializacion del panel LCD...\n");
  // gfx_wait_panel_ready();
  printf("Panel listo.\n");

  uint8_t sel = 0;
  uint16_t score = 0;

  /* Escena inicial */
  for (uint8_t i = 0; i < GFX_MAX_SPRITES; i++) {
    apply_sprite(i);
  }
  gfx_hud_puts(0, "PUNTOS:");
  gfx_hud_u16(7, score, 4);
  gfx_commit(true);

  print_help();

  while (1) {
    char ch = readchar();
    bool changed = true;

    switch (ch) {
    case 'w':
      sprites[sel].y -= 4;
      break;
    case 's':
      sprites[sel].y += 4;
      break;
    case 'a':
      sprites[sel].x -= 4;
      break;
    case 'd':
      sprites[sel].x += 4;
      break;
    case '0':
      sel = 0;
      changed = false;
      break;
    case '1':
      sel = 1;
      changed = false;
      break;
    case '2':
      sel = 2;
      changed = false;
      break;
    case 'p':
      sprites[sel].pattern = (sprites[sel].pattern + 1) % 3;
      break;
    case 'c':
      sprites[sel].color_idx = (sprites[sel].color_idx + 1) % NUM_COLORS;
      break;
    case 'h':
      sprites[sel].enable = !sprites[sel].enable;
      break;
    case '+':
      score += 10;
      gfx_hud_u16(7, score, 4);
      break;
    case '-':
      if (score >= 10)
        score -= 10;
      gfx_hud_u16(7, score, 4);
      break;
    case '?':
      print_help();
      changed = false;
      break;
    default:
      changed = false;
      break;
    }

    if (changed) {
      apply_sprite(sel);
      gfx_commit(true);
    }

    printf("Sprite %u -> pos=(%d,%d) pat=%u en=%u | score=%u\n", sel,
           sprites[sel].x, sprites[sel].y, sprites[sel].pattern,
           sprites[sel].enable, score);
  }
  return 0;
}
