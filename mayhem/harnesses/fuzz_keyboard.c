/*
 * fuzz_keyboard: a keyd config plus a stream of key events driven through the
 * remapping engine (new_keyboard + kbd_process_events), like upstream's
 * t/test-io.c and the daemon's event loop.
 *
 * Input: <config text> NUL <events>, where each event is 3 bytes:
 *   code (keyd key code), flags (bit 0 = pressed), delta (ms since the previous event).
 * Without a NUL the whole input is the config and no events are sent.
 * The keyboard and config are rebuilt for every input (no state is kept).
 */
#include "../../src/keyd.h"
#include "common.h"

#define MAX_FUZZ_EVENTS 4096

static size_t nr_out;

static void send_key(uint8_t code, uint8_t state)
{
	(void)code;
	(void)state;
	nr_out++;
}

static void on_layer_change(const struct keyboard *kbd, const struct layer *layer, uint8_t active)
{
	(void)kbd;
	(void)layer;
	(void)active;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	static struct config config;
	static struct key_event events[MAX_FUZZ_EVENTS];
	const struct output output = {
		.send_key = send_key,
		.on_layer_change = on_layer_change,
	};
	const uint8_t *sep = memchr(data, 0, size);
	size_t conf_sz = sep ? (size_t)(sep - data) : size;
	const uint8_t *ev = sep ? sep + 1 : data + size;
	size_t ev_sz = (size_t)(data + size - ev);
	size_t n = 0;
	int ts = 0;
	struct keyboard *kbd;
	const char *path = fuzz_write_file("fuzz.conf", data, conf_sz);
	int ret = config_parse(&config, path);

	unlink(path);
	if (ret < 0)
		return 0;

	while (ev_sz >= 3 && n < MAX_FUZZ_EVENTS) {
		ts += ev[2];
		events[n].code = ev[0];
		events[n].pressed = ev[1] & 1;
		events[n].timestamp = ts;
		n++;
		ev += 3;
		ev_sz -= 3;
	}

	kbd = new_keyboard(&config, &output);
	nr_out = 0;
	kbd_process_events(kbd, events, n);
	free(kbd);
	return 0;
}
