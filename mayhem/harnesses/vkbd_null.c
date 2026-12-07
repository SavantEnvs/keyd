/* Silent virtual-keyboard backend for the fuzz harnesses: like upstream's
 * src/vkbd/stdout.c (VKBD=stdout) but without printing every event. */
#include <stdint.h>
#include <stddef.h>
#include "../../src/vkbd.h"

struct vkbd { int unused; };

struct vkbd *vkbd_init(const char *name) { (void)name; return NULL; }
void vkbd_mouse_move(const struct vkbd *vkbd, int x, int y) { (void)vkbd; (void)x; (void)y; }
void vkbd_mouse_move_abs(const struct vkbd *vkbd, int x, int y) { (void)vkbd; (void)x; (void)y; }
void vkbd_mouse_scroll(const struct vkbd *vkbd, int x, int y) { (void)vkbd; (void)x; (void)y; }
void vkbd_send_key(const struct vkbd *vkbd, uint8_t code, int state) { (void)vkbd; (void)code; (void)state; }
void free_vkbd(struct vkbd *vkbd) { (void)vkbd; }
