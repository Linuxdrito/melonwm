#define _GNU_SOURCE
#include "melonwc/ipc/ipc.h"
#include "melonwc/common/log.h"
#include "melonwc/common/server.h"
#include "melonwc/config/parse.h"
#include "melonwc/dispatch/bind.h"
#include "melonwc/manage/monitor.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

struct workspace_client {
	struct wl_list link;
	int fd;
	struct wl_event_source *source;
	char buf[64];
	size_t len;
};

static struct wl_list workspace_clients;
static struct wl_event_loop *workspace_loop;
static struct wl_event_source *workspace_listen_source;
static int workspace_listen_fd = -1;
static char workspace_socket_path[256];
static uint32_t last_workspace;

static uint32_t current_workspace(void) {
	if (!server.selected_monitor)
		return 0;
	uint32_t tag = get_mon_curtag(server.selected_monitor);
	if (!tag)
		tag = get_tags_first_tag_num(
			get_monitor_active_tagset(server.selected_monitor));
	return tag;
}

static void workspace_client_remove(struct workspace_client *client) {
	wl_list_remove(&client->link);
	if (client->source)
		wl_event_source_remove(client->source);
	close(client->fd);
	free(client);
}

static void workspace_send(int fd, uint32_t workspace) {
	char buf[16];
	int len = snprintf(buf, sizeof(buf), "%u\n", workspace);
	if (len > 0)
		send(fd, buf, (size_t)len, MSG_NOSIGNAL);
}

void workspace_notify(void) {
	if (workspace_listen_fd < 0)
		return;
	uint32_t workspace = current_workspace();
	if (workspace == last_workspace)
		return;
	last_workspace = workspace;

	struct workspace_client *client, *tmp;
	wl_list_for_each_safe(client, tmp, &workspace_clients, link) {
		char buf[16];
		int len = snprintf(buf, sizeof(buf), "%u\n", workspace);
		if (send(client->fd, buf, (size_t)len, MSG_NOSIGNAL) < 0)
			workspace_client_remove(client);
	}
}

static void workspace_handle_command(const char *line) {
	if (strcmp(line, "quit") == 0) {
		quit(NULL);
		return;
	}
	if (strncmp(line, "view ", 5) == 0) {
		char *end = NULL;
		long tag = strtol(line + 5, &end, 10);
		if (end != line + 5 && tag >= 1 && tag <= config.tag_num)
			bind_to_view(&(Arg){.ui = 1u << (tag - 1)});
	}
}

static int workspace_client_readable(int fd, uint32_t mask, void *data) {
	struct workspace_client *client = data;
	if (mask & (WL_EVENT_HANGUP | WL_EVENT_ERROR)) {
		workspace_client_remove(client);
		return 0;
	}
	if (!(mask & WL_EVENT_READABLE))
		return 0;

	ssize_t n = recv(fd, client->buf + client->len,
					 sizeof(client->buf) - 1 - client->len, 0);
	if (n <= 0) {
		if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
			return 0;
		workspace_client_remove(client);
		return 0;
	}
	client->len += (size_t)n;
	client->buf[client->len] = '\0';

	char *nl;
	while ((nl = strchr(client->buf, '\n'))) {
		*nl = '\0';
		if (nl > client->buf && nl[-1] == '\r')
			nl[-1] = '\0';
		workspace_handle_command(client->buf);
		size_t rest = client->len - (size_t)(nl + 1 - client->buf);
		memmove(client->buf, nl + 1, rest);
		client->len = rest;
		client->buf[client->len] = '\0';
	}
	if (client->len >= sizeof(client->buf) - 1)
		client->len = 0;
	return 0;
}

static int workspace_handle_connect(int fd, uint32_t mask, void *data) {
	(void)fd;
	(void)mask;
	(void)data;

	int client_fd = accept4(workspace_listen_fd, NULL, NULL,
							SOCK_NONBLOCK | SOCK_CLOEXEC);
	if (client_fd < 0)
		return 0;

	struct workspace_client *client = calloc(1, sizeof(*client));
	if (!client) {
		close(client_fd);
		return 0;
	}
	client->fd = client_fd;
	wl_list_insert(&workspace_clients, &client->link);
	client->source = wl_event_loop_add_fd(
		workspace_loop, client_fd,
		WL_EVENT_READABLE | WL_EVENT_HANGUP | WL_EVENT_ERROR,
		workspace_client_readable, client);
	if (!client->source) {
		workspace_client_remove(client);
		return 0;
	}
	workspace_send(client_fd, current_workspace());
	return 0;
}

void ipc_init(struct wl_event_loop *loop) {
	wl_list_init(&workspace_clients);
	workspace_loop = loop;

	const char *xdg_runtime = getenv("XDG_RUNTIME_DIR");
	if (!xdg_runtime)
		return;

	int len = snprintf(workspace_socket_path, sizeof(workspace_socket_path),
					   "%s/melonwc-workspace.sock", xdg_runtime);
	if (len < 0 || (size_t)len >= sizeof(workspace_socket_path))
		return;

	workspace_listen_fd =
		socket(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
	if (workspace_listen_fd < 0)
		return;

	struct sockaddr_un addr = {.sun_family = AF_UNIX};
	if ((size_t)len >= sizeof(addr.sun_path)) {
		close(workspace_listen_fd);
		workspace_listen_fd = -1;
		return;
	}
	memcpy(addr.sun_path, workspace_socket_path, (size_t)len + 1);

	unlink(workspace_socket_path);
	if (bind(workspace_listen_fd, (struct sockaddr *)&addr, sizeof(addr)) <
			0 ||
		listen(workspace_listen_fd, 16) < 0) {
		close(workspace_listen_fd);
		workspace_listen_fd = -1;
		return;
	}

	setenv("MELONWC_WORKSPACE_SOCKET", workspace_socket_path, 1);
	workspace_listen_source = wl_event_loop_add_fd(
		loop, workspace_listen_fd, WL_EVENT_READABLE,
		workspace_handle_connect, NULL);
}

void ipc_cleanup(void) {
	if (workspace_listen_source) {
		wl_event_source_remove(workspace_listen_source);
		workspace_listen_source = NULL;
	}
	if (workspace_listen_fd >= 0) {
		close(workspace_listen_fd);
		workspace_listen_fd = -1;
	}
	if (workspace_socket_path[0]) {
		unlink(workspace_socket_path);
		workspace_socket_path[0] = '\0';
	}
	unsetenv("MELONWC_WORKSPACE_SOCKET");

	struct workspace_client *client, *tmp;
	wl_list_for_each_safe(client, tmp, &workspace_clients, link)
		workspace_client_remove(client);
}
