## Rain UI · macOS Settings

`ui/mac_settings.h` contains the new platform-independent Dear ImGui settings interface. All controls and navigation are drawn by Rain; settings are local demo state only. `web/main.cpp` owns WebGL, input, wallpaper and the existing LiquidGlass-Cpp optical backend. The build links only the upstream render/runtime support files, not upstream widget implementations. Original shaders and licenses remain pinned as before. Android can reuse the UI with an appropriate native host; Android has not been built in this change.
