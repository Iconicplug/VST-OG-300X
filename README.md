# OG-300X — Analog Guitar Synthesizer (ICONICO)

![Interfaz](docs/preview.png)

Sintetizador de guitarra por seguimiento de forma de onda (sin MIDI), inspirado en la arquitectura del GR-300. JUCE 8 + CMake.

## Descargar binarios sin instalar nada
Sube el repositorio a GitHub → pestaña **Actions** → *Build OG-300X* → descarga `OG-300X-Windows` o `OG-300X-macOS`.

## Compilar en local
Requisitos: CMake 3.22+, Git y Visual Studio 2022 (Windows) o Xcode (macOS).

    cmake -S . -B build
    cmake --build build --config Release

Resultado en `build/OG300X_artefacts/Release/` (VST3, Standalone y, en macOS, AU).

## Instalar
- Windows: copia la carpeta `OG-300X.vst3` a `C:\Program Files\Common Files\VST3\`
- macOS: `~/Library/Audio/Plug-Ins/VST3/` o `~/Library/Audio/Plug-Ins/Components/` (el build no está firmado ni notarizado)

## Sobre el formato .dll (VST2)
Steinberg dejó de licenciar VST2 en 2018. Solo si ya tienes el SDK con licencia válida:
`cmake -S . -B build -DVST2_SDK_PATH=C:/ruta/vstsdk2.4`
En Windows, el binario VST3 es internamente una DLL; renombrarlo a `.dll` no lo convierte en VST2.

## Uso
- Abre sin preset (sonido inicial neutro). Elige uno en la casilla PRESET o con ◀ ▶.
- Perillas: arrastrar, rueda, doble clic (reset), Shift (ajuste fino).
- SAVE / LOAD usan archivos `.og300x`.
- TRACKING FAST para solos rápidos; SMOOTH para notas largas.

## Límites del diseño
- El tracking es **monofónico**: toca notas sueltas y apaga las demás cuerdas.
- POLY añade la guitarra completa saturada al filtro (acordes); no son varios osciladores.
- El detector necesita 1–3 ciclos para reconocer una nota (más en las graves).
- La opción Hex ajusta ganancia y filtro; no procesa seis canales separados.

## Pruebas
`cmake -S . -B build -DOG_BUILD_TESTS=ON && cmake --build build --target og_test`

## Licencias
JUCE se distribuye bajo AGPLv3 o licencia comercial: para vender el plugin con código cerrado revisa https://juce.com/get-juce.
