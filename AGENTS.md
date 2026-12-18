Objective

- Fork Wayland-only de mangowc/mango para Void Linux llamado melonwc (ejecutable melon), con config compilada en config.def.h, solo tiling+Floating sin overview, sin mangonag, y documentar el repo en AGENTS.md.

Requirements

- Sin código X11/XWayland, sin Nix/Guix, sin docs/manpages/comentarios en código; sin scenefx; build con Make, -O3 -flto -march=native y mold.
- Sin sudo para permisos normales; borrados movidos a /tmp/opencode, nunca rm -rf.
- Config solo en tiempo de compilación estilo dwl/dwm: sin config.conf/config.toml, sin watcher/hot reload, sin CLI -c/-p.
- Rename completo mango→melonwc; binario principal melon; Makefile debe stripear binarios.
- Solo tiling normal + floating; quitar demás layouts y overview; borrar implementación y código muerto de mangonag.
- Preferir herramientas OpenCode (write/edit/read) sobre shell/Python, especialmente en programación (anotado en ~/.config/opencode/AGENTS.md).

Decisions

- Meson → Makefile propio; OPTFLAGS ?= -O3 -flto -march=native, USE_MOLD ?= 1, STRIP ?= strip tras enlazar melon.
- Config dwl-style: config.def.h en raíz con Config config = {...} (no const: runtime muta campos), arrays estáticos y un solo TU src/config/config.c que lo incluye; Makefile copia config.def.h → config.h (en .gitignore).
- Queda solo layout tile; floating es estado por cliente (isfloating), no layout.
- Sin scenefx: renderer wlroots (`wlr_renderer_autocreate`), `wlr_scene` estándar, sin blur/shadows/rounded corners/dim; animaciones de geometría/opacidad con curvas y duraciones actuales de config.def.h.
- Window rules solo transparencia (`id`/`title` + `focused_opacity`/`unfocused_opacity`); sin reglas de floating/tamaño/tags/monitor/globalkeybinding; gaps se conservan.
- Arranque rápido: socket Wayland creado antes de backend; autostart (`exec`/`exec_once`, incluido quickshell/pipewire) se lanza tras crear renderer y antes de protocolos/backend; `spawn_shell` ejecuta directo comandos simples; cursor inicial diferido 5 ms. Sin systemctl/systemd.
- Fondo de pantalla embebido en melonwc (`config.wallpaper`, JPEG/PNG): `src/manage/wallpaper.c` decodifica una vez con libjpeg-turbo/libpng, sube la imagen a un `wlr_buffer` DMA-BUF del allocator y libera la copia CPU; se pinta con un único `wlr_scene_buffer` bajo `layers_wrap[LyrBg]` cubriendo `scene_geometry` con recorte central; sin spawn de wbg.
- IPC mínimo: sin mmsg ni ext-workspace; `src/ipc/ipc.c` expone `$XDG_RUNTIME_DIR/melonwc-workspace.sock` (env `MELONWC_WORKSPACE_SOCKET`) con el workspace actual por línea, acepta `view N` y `quit`; `WorkspacesMango.qml` escucha con `Socket` de Quickshell.
- Keymap XKB compilado una sola vez en `config_init()` (`config.keymap`) y reutilizado por teclado base, virtuales y standalone; sin compilación por dispositivo/regla ni keymaps por layout; `reset_keyboard_layout` y fallback keymap eliminados.
- Borde de cliente con 4 `wlr_scene_rect` (frame) en `client->border[4]` para que la opacidad revele el fondo y no el borde blanco detrás; ventana focused/unfocused, fullscreen y animaciones preservan enabled/orden; los bordes se mantienen por encima del surface (floating incluido).
- Animaciones: solver Bézier Newton-Raphson (8 iteraciones, tolerancia 1e-7), interpolación redondeada con `llround`, duraciones/curvas suavizadas en config.def.h y fade de foco 120 ms.
- Rename: include/mango/→include/melonwc/, mango_*/Mango*/MANGO_*→melonwc_*/Melonwc*/MELONWC_*; mmsg eliminado.

Work State

Completed

- Eliminados X11/XWayland, Nix/Guix, docs/manpages/README, y 1463 comentarios C/H.
- Config compilada: creado config.def.h (defaults de set_value_default() + config personal del usuario de ~/.config/mango/conf/*.conf), nuevo src/config/config.c con config_init(); borrados parser/TOML/expand-vars/watcher/error_nag/error_store (load.c, option_defs.c, toml_parse.c, value_parse.c, cleanup.c, conflict_check.c, watcher.c, headers asociados, assets/config.conf|toml) a /tmp/opencode/melonwc-deleted/config-compiletime/.
- Recortados binding_parse.c (solo resolución keycodes/parse helpers; parse_func_name eliminado) y reapply.c (queda set_env/run_exec[_once]/set_xcursor_env/tag rules); fuera setoption, load_config_file, reload_config, auto_reload_config, vars; main.c sin -c/-p ni watcher.
- Makefile con strip en melon, sin SYSCONFDIR; binario build/melon, install solo de melon; sin libcjson.
- mmsg y su IPC (comandos/watches/cJSON) y protocolo ext-workspace eliminados (movidos a /tmp/opencode/melonwc-deleted/mmsg-removal/); socket minimal workspace implementado; Quickshell actualizado (PowerMenu salida con pkill -x melon).
- Rename mango→melonwc verificado por grep (0 coincidencias mango/Mango/MANGO); assets renombrados (assets/melonwc.desktop con Exec=melon, melonwc-portals.conf, melonwc.svg); XDG_CURRENT_DESKTOP=melonwc, env socket MELONWC_WORKSPACE_SOCKET.
- Layouts: borrados src/layout/scroll.c, vertical.c, dwindle.c, overview.c y headers; horizontal.c solo tile(); layouts[1] solo tile; fuera switch_layout/set_layout/set_proportion/switch_proportion_preset/binds dwindle/scroller y campos config/cliente/monitor asociados (scroller/dwindle/grid/jump/hotarea/wsov).
- Overview: borrados src/workspace_overview/ (12 .c), src/overview/, headers workspace_overview/*, overview/*, layout/overview.h; fuera toggle_overview/toggle_jump/set_overview, hooks en cliente/monitor/input/animación, jump-labels en draw/text-node.*, y drag-card wsov; src/manage/drag_drop.c/.h reescritos solo con drag normal.
- mangonag: directorio y reglas NAG_* eliminados del Makefile (movido a /tmp/opencode/melonwc-deleted/rename-cleanup/mangonag/).
- Preferencia de herramientas anotada en ~/.config/opencode/AGENTS.md (línea Tools).
- Sin scenefx: Makefile sin pkg `scenefx-0.5`; conexiones a `scenefx/types|render` reemplazadas por `<wlr/types/wlr_scene.h>` y `<wlr/render/wlr_renderer.h>`; `client.c`/`layer.c`/`animation/*` sin blur, shadow, corner radius, clipped region ni dim-node (borrados a /tmp/opencode/melonwc-deleted/scenefx-removal/); config.def.h/parse.h/config.c sin campos blur/shadow/radius/dim; texto/barras con `wlr_scene_rect` planos.
- Verificación: `make -j` OK sin `libscenefx` en ldd; `st-wl` abre/cierra y dos instancias simultáneas estables en backend wayland anidado; salida limpia rc=0; grep sin referencias scenefx/fx_/corner_radii/clipped_region/blur/shadow/dim-node.
- Transparencia arreglada: borde era rect opaco full-size detrás del surface y al 0.8 se veía gris/blanco; ahora frame de 4 rects; `st-wl` con focused_opacity 0.8 muestra el wallpaper atenuado.
- Arranque Quickshell optimizado en ~/.config/quickshell: shell.qml importa solo calendar/bar/media/services/Osd, paneles media/network/control/power y Calendar se cargan con Loader fuente URL (PowerMenu y MediaPill diferidos; Calendar precargado 600 ms); servicios System/Network retrasan probes/iwctl 350 ms y se quitó timer duplicado de brillo; config.def.h lanza `quickshell -n` (spawn ya hace setsid; sin doble fork de `-d`). Medido en anidado: superficies quickshell ~670 ms → ~540 ms desde arranque de melon.

Active

- Nada pendiente.

Blocked

- Nada bloqueado.

Relevant Files

- /home/void-prime/proyectos/melonwc/Makefile: build real; binario melon, STRIP, pkgs, protocolos wayland-scanner.
- /home/void-prime/proyectos/melonwc/config.def.h: toda la config compilada (binds, rules, env, exec_once).
- /home/void-prime/proyectos/melonwc/src/config/config.c: único TU que incluye config.def.h; config_init(), resolución keysym→keycode, override_config().
- /home/void-prime/proyectos/melonwc/src/main.c: entrypoint compositor; `wlr_renderer_autocreate`, escena wlroots; sin -c/-p.
- /home/void-prime/proyectos/melonwc/include/melonwc/layout/layout.h: layouts[1] solo TILE.
- /home/void-prime/proyectos/melonwc/src/layout/horizontal.c: solo tile().
- /home/void-prime/proyectos/melonwc/src/layout/arrange.c: arrange(), resize_tile_client() simplificado a tile.
- /home/void-prime/proyectos/melonwc/include/melonwc/config/parse.h: struct Config y tipos de binds/rules runtime.
- /home/void-prime/proyectos/melonwc/.clang-format: LLVM, tabs siempre, SortIncludes.
- /home/void-prime/proyectos/melonwc/format.sh: clang-format -i include/melonwc/*/*.h -i src/*/*.c -i src/main.c.
- /home/void-prime/proyectos/melonwc/.github/CONTRIBUTING.md: resto de .github/ por leer para AGENTS.md.
- /home/void-prime/.config/opencode/AGENTS.md: memoria global; preferencia write/edit/read sobre shell/Python ya anotada.

Important Context

- No hay README, docs ni tests en el repo; el Makefile es la fuente de verdad del build.
- Runtime muta config.* (p. ej. config.animations, config.tag_gather), por eso Config config no es const; campos runtime-only: xkb_rules, ctx, keymap.
- IPC reducido a socket de workspace; bindings por nombre eliminados junto a mmsg; Quickshell usa `Socket` (Quickshell.Io) para workspace actual y `pkill -x melon` para salir.
- tag_ratio.c se conserva: mantiene proporciones master/stack de tile, no es un layout.
- Binds alt+l (switch_layout) y alt+o (toggle_overview) eliminados de config.def.h; usuario debe recompilar tras editar config.def.h.
- El replace global cambió la ruta del wallpaper en config.def.h a ~/.config/melonwc/lain.jpg (el archivo sigue en ~/.config/mango/).
- Quedan helpers inofensivos siempre-falsos en src/input/seat.c (*_is_blocked_client) y sistema tab de monocle/deck neutralizado en src/manage/tab.c; no reintroducir overview desde ahí.
