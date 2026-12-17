---
name: Bug report
about: Something in melonwc isn't working correctly
title: ""
labels: "A: bug"
assignees: ""
---

## Checklist

- [ ] I have tested this on the latest melonwc version (main branch) and the required wlroots / 我已使用最新版本测试过此问题

## Info

melonwc version(melonwc -v):
wlroots version:

## Crash track
1. you need to build melonwc by enabling the asan flag.
```bash
make ASAN=1