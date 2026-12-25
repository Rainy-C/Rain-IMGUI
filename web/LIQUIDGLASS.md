## LiquidGlass-Cpp preview

Uses the original C++/GLES3 rendering and component library by SilentEaves, pinned at `b7df81d8f8ed9eec718427afb46a6ed51c7ba46d`. Source: https://github.com/SilentEaves/LiquidGlass-Cpp . Apache-2.0, with upstream LICENSE and NOTICE copied into the deployment. Original work: Kyant0/AndroidLiquidGlass. The Rain canvas adapter and WebGL host are separate; this is a Web compatibility experiment, not an Android build.

Web compatibility changes (v0.8): explicitly render into RGBA8 framebuffer before presenting. A small compatibility patch in Context.cpp provides complete inactive sampler textures. Original upstream shaders are unchanged. The CI smoke test validates GL errors and panel callbacks, and saves a screenshot; it does not establish visual equivalence to macOS.
