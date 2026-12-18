#ifndef ___IPC_H__
#define ___IPC_H__

#include <wayland-server-core.h>

void ipc_init(struct wl_event_loop *event_loop);
void ipc_cleanup(void);
void workspace_notify(void);

#endif
