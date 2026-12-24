@echo off
rem for weak or older computers: OpenGL instead of Vulkan
cd /d "%~dp0"
start "" TrapsAndManners.exe --rendering-method gl_compatibility -- --again
