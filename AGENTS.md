Objective

- Fork Wayland-only de mangowc/mango para Void Linux llamado melonwc (ejecutable melon), con config compilada en config.def.h, solo tiling+Floating sin overview, sin mangonag, y documentar el repo en AGENTS.md.

Requirements

- Sin código X11/XWayland, sin Nix/Guix, sin docs/manpages/comentarios en código; build con Make, -O3 -flto -march=native y mold.
- Sin sudo para permisos normales; borrados movidos a /tmp/opencode, nunca rm -rf.
- Config solo en tiempo de compilación estilo dwl/dwm: sin config.conf/config.toml, sin watcher/hot reload, sin CLI -c/-p.
- Rename completo mango→melonwc; binario principal melon; Makefile debe stripear binarios.
- Solo tiling normal + floating; quitar demás layouts y overview; borrar implementación y código muerto de mangonag.
- Preferir herramientas OpenCode (write/edit/read) sobre shell/Python, especialmente en programación (anotado en ~/.config/opencode/AGENTS.md).

Decisions

- Meson → Makefile propio; OPTFLAGS ?= -O3 -flto -march=native, USE_MOLD ?= 1, STRIP ?= strip tras enlazar melon y mmsg.
- Config dwl-style: config.def.h en raíz con Config config = {...} (no const: runtime muta campos), arrays estáticos y un solo TU src/config/config.c que lo incluye; Makefile copia config.def.h → config.h (en .gitignore).
- Queda solo layout tile; floating es estado por cliente (isfloating), no layout.
- scenefx-devel no reducible sin reescribir render (27 archivos, 147 llamadas solo-scenefx).
- Rename: include/mango/→include/melonwc/, mango_*/Mango*/MANGO_*→melonwc_*/Melonwc*/MELONWC_*; mmsg conserva nombre.

Work State

Completed

- Eliminados X11/XWayland, Nix/Guix, docs/manpages/README, y 1463 comentarios C/H.
- Config compilada: creado config.def.h (defaults de set_value_default() + config personal del usuario de ~/.config/mango/conf/*.conf), nuevo src/config/config.c con config_init(); borrados parser/TOML/expand-vars/watcher/error_nag/error_store (load.c, option_defs.c, toml_parse.c, value_parse.c, cleanup.c, conflict_check.c, watcher.c, headers asociados, assets/config.conf|toml) a /tmp/opencode/melonwc-deleted/config-compiletime/.
- Recortados binding_parse.c (queda parse_func_name para IPC dispatch + resolución keycodes) y reapply.c (queda set_env/run_exec[_once]/set_xcursor_env/tag rules); fuera setoption, load_config_file, reload_config, auto_reload_config, vars; main.c sin -c/-p ni watcher.
- Makefile con strip en melon/mmsg, sin SYSCONFDIR; binario build/melon, install de melon+mmsg.
- Rename mango→melonwc verificado por grep (0 coincidencias mango/Mango/MANGO); assets renombrados (assets/melonwc.desktop con Exec=melon, melonwc-portals.conf, melonwc-session.target, melonwc.svg); XDG_CURRENT_DESKTOP=melonwc, IPC env MELONWC_INSTANCE_SIGNATURE, socket melonwc-%d.sock.
- Layouts: borrados src/layout/scroll.c, vertical.c, dwindle.c, overview.c y headers; horizontal.c solo tile(); layouts[1] solo tile; fuera switch_layout/set_layout/set_proportion/switch_proportion_preset/binds dwindle/scroller y campos config/cliente/monitor asociados (scroller/dwindle/grid/jump/hotarea/wsov).
- Overview: borrados src/workspace_overview/ (12 .c), src/overview/, headers workspace_overview/*, overview/*, layout/overview.h; fuera toggle_overview/toggle_jump/set_overview, hooks en cliente/monitor/input/animación, jump-labels en draw/text-node.*, y drag-card wsov; src/manage/drag_drop.c/.h reescritos solo con drag normal.
- mangonag: directorio y reglas NAG_* eliminados del Makefile (movido a /tmp/opencode/melonwc-deleted/rename-cleanup/mangonag/).
- Preferencia de herramientas anotada en ~/.config/opencode/AGENTS.md (línea Tools).
- Verificación: make -n all y make -n install exit 0, con strip build/melon/strip build/mmsg y sin objetos borrados; grep sin referencias a símbolos eliminados.

Active

- Crear/actualizar AGENTS.md en la raíz del repo (compacto, solo hechos verificables de alto valor). Ya leídos: Makefile, .gitignore, .clang-format, format.sh, listado de .github/; confirmado que no hay AGENTS.md, README* ni opencode.json en el repo.

Blocked

- Compilación completa sin verificar: faltan headers de scenefx-devel (wlroots-0.20 presente, librería scenefx presente sin headers); sin sudo/xbps-fetch para instalarlos.
- Nada bloquea escribir AGENTS.md

Relevant Files

- /home/void-prime/proyectos/melonwc/Makefile: build real; binarios melon/mmsg, STRIP, pkgs, protocolos wayland-scanner.
- /home/void-prime/proyectos/melonwc/config.def.h: toda la config compilada (binds, rules, env, exec_once).
- /home/void-prime/proyectos/melonwc/src/config/config.c: único TU que incluye config.def.h; config_init(), resolución keysym→keycode, override_config().
- /home/void-prime/proyectos/melonwc/src/main.c: entrypoint compositor; sin -c/-p.
- /home/void-prime/proyectos/melonwc/include/melonwc/layout/layout.h: layouts[1] solo TILE.
- /home/void-prime/proyectos/melonwc/src/layout/horizontal.c: solo tile().
- /home/void-prime/proyectos/melonwc/src/layout/arrange.c: arrange(), resize_tile_client() simplificado a tile.
- /home/void-prime/proyectos/melonwc/include/melonwc/config/parse.h: struct Config y tipos de binds/rules runtime.
- /home/void-prime/proyectos/melonwc/.clang-format: LLVM, tabs siempre, SortIncludes.
- /home/void-prime/proyectos/melonwc/format.sh: clang-format -i include/melonwc/*/*.h -i src/*/*.c -i src/main.c -i mmsg/mmsg.c.
- /home/void-prime/proyectos/melonwc/.github/CONTRIBUTING.md: resto de .github/ por leer para AGENTS.md.
- /home/void-prime/.config/opencode/AGENTS.md: memoria global; preferencia write/edit/read sobre shell/Python ya anotada.

Important Context

- No hay README, docs ni tests en el repo; el Makefile es la fuente de verdad del build.
- Runtime muta config.* (p. ej. config.animations, config.tag_gather), por eso Config config no es const; campos runtime-only: xkb_rules, ctx, keymap.
- Bindings IPC por nombre (parse_func_name en binding_parse.c, usado en src/ipc/ipc.c) se conservan, pero sin funciones de layout/overview/scroller/dwindle.
- tag_ratio.c se conserva: mantiene proporciones master/stack de tile, no es un layout.
- Binds alt+l (switch_layout) y alt+o (toggle_overview) eliminados de config.def.h; usuario debe recompilar tras editar config.def.h.
- El replace global cambió la ruta del wallpaper en config.def.h a ~/.config/melonwc/lain.jpg (el archivo sigue en ~/.config/mango/).
- Quedan helpers inofensivos siempre-falsos en src/input/seat.c (*_is_blocked_client) y sistema tab de monocle/deck neutralizado en src/manage/tab.c; no reintroducir overview desde ahí.
