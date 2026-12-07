/*
 * fuzz_ipc: one client message on the keyd daemon's unix-socket IPC protocol.
 *
 * The input is the raw bytes of a `struct ipc_message` (type, timeout,
 * data[MAX_IPC_MESSAGE_SIZE], sz), exactly what `keyd bind|do|input` clients
 * write and what the daemon reads with xread(); short inputs are zero-padded
 * to sizeof(struct ipc_message). The bytes go over a real socketpair into the
 * daemon's own per-connection handler (handle_client in src/daemon.c, which is
 * static, so daemon.c is included here), and the reply is drained.
 *
 * The daemon is set up as run_daemon would after loading one config
 * (t/test.conf, embedded at build time), minus the evdev/uinput/realtime
 * setup that needs root and devices. vkbd output goes to a silent backend
 * (mayhem/harnesses/vkbd_null.c).
 *
 * State: IPC_BIND edits the loaded keyboard's config, so it is restored from
 * the pristine parsed config before every input. IPC_RELOAD (re-reads
 * CONFIG_DIR and rescans devices) and IPC_LAYER_LISTEN (keeps the connection
 * open as a listener) change process-global daemon state and are rejected.
 */
#include "../../src/daemon.c"
#include "common.h"
#include "ipc_conf.h"

static void setup_daemon(void)
{
	/* The same output callbacks load_configs() gives each keyboard. */
	static const struct output kbd_output = {
		.send_key = send_key,
		.on_layer_change = on_layer_change,
	};
	struct config_ent *ent = calloc(1, sizeof(struct config_ent));
	const char *path = fuzz_write_file("ipc.conf", ipc_conf, sizeof(ipc_conf) - 1);

	if (config_parse(&ent->config, path) < 0) {
		fprintf(stderr, "fuzz_ipc: failed to parse embedded config\n");
		abort();
	}
	unlink(path);

	ent->kbd = new_keyboard(&ent->config, &kbd_output);
	ent->next = NULL;
	configs = ent;
	active_kbd = ent->kbd;
}

int LLVMFuzzerInitialize(int *argc, char ***argv)
{
	(void)argc;
	(void)argv;
	setup_daemon();
	return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	static struct ipc_message msg;
	char reply[sizeof(struct ipc_message)];
	struct config_ent *ent;
	int sv[2];

	memset(&msg, 0, sizeof msg);
	memcpy(&msg, data, size < sizeof msg ? size : sizeof msg);

	if (msg.type == IPC_RELOAD || msg.type == IPC_LAYER_LISTEN)
		return -1;

	for (ent = configs; ent; ent = ent->next)
		memcpy(&ent->kbd->config, ent->kbd->original_config, sizeof(struct config));

	if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) < 0) {
		perror("socketpair");
		abort();
	}

	xwrite(sv[0], &msg, sizeof msg);
	handle_client(sv[1]); /* closes sv[1] */
	while (read(sv[0], reply, sizeof reply) > 0)
		;
	close(sv[0]);
	clear_vkbd();
	return 0;
}
