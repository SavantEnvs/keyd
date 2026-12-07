/*
 * fuzz_config: a keyd config file, parsed exactly as `keyd check <file>` and
 * the daemon do it (config_parse: ini sections, [ids], [global], layer
 * bindings, action/macro/chord/unicode descriptors, `include`).
 */
#include "../../src/keyd.h"
#include "common.h"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	/* config_parse reads a file; struct config is large, keep it off the stack. */
	static struct config config;
	const char *path = fuzz_write_file("fuzz.conf", data, size);

	config_parse(&config, path);
	unlink(path);
	return 0;
}
