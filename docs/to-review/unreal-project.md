# Unreal project setup (26 December 2026)

1. **Where it lives.** Picked `~/Dev/FeloniousActivity`, a fresh copy: no space in the path, and the old folder
   keeps its unsaved work. Other option: move it elsewhere; nothing depends on the spot.
2. **Who writes the project files.** Claude wrote them, so you skip Unreal's New Project window. Other option:
   make them in that window (project-setup step 5).
3. **The simulation plugin is on from day one** (the build-weeks guide had it in week 1). It compiles, so
   leaving it off only delays finding errors. Other option: switch it off in `FeloniousActivity.uproject`.
4. **Unreal MCP starts with the editor** on your PC only (a setting under `Saved/`), so Claude can work inside
   it. Other option: Edit → Editor Preferences → Model Context Protocol, untick Auto Start Server.
5. **First level** is Unreal's plain test level until the studio room exists.
6. **The tests inside Unreal stay off** for now ([how to switch them on](../guides/tests-in-unreal.md)).
7. **Cache with the VPN on.** NordVPN switches IPv6 off, which made Unreal crash at start. Picked a cache
   folder, set on your PC only ([why and how](../guides/first-build.md#the-editor-wont-open-the-project)); the VPN
   stays on. Other option: delete that file and turn IPv6 back on, which the VPN may undo.
