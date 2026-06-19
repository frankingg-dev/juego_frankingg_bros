@echo off 
gcc main.c maps.c diseno.c -IC:/msys64/mingw64/include -LC:/msys64/mingw64/lib -lallegro_main -lallegro -lallegro_primitives -lallegro_image -lallegro_ttf -lallegro_font -lm -o "game\game.exe"
if %errorlevel% equ 0 (
    echo Compilacion exitosa...
    "game\game.exe"
) else (
    echo Compilacion fallida...
)
pause
