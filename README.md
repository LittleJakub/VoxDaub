# Bleu Vox  ·  by skinboy.pro

Plugin VST3/AU para macOS (Apple Silicon + Intel) para **pintar efectos sobre la voz** y exportarlos como **stems multipista**. Nace del motor de [SauceVox FX](https://github.com/LlomenYT/saucevox-fx) (backverb FDN + stutter, latencia 0) y lo amplía a 8 pinceles con parámetros propios por trazo.

![Bleu Vox](docs/bleuvox-paint.png)

## Descargar

**macOS 11+ (Apple Silicon + Intel)**: descarga `BleuVox-<versión>-macOS.pkg` desde [Releases](https://github.com/LlomenYT/bleu-vox/releases/latest). Instala el VST3 en `/Library/Audio/Plug-Ins/VST3` y el AU en `/Library/Audio/Plug-Ins/Components` (con **Personalizar** puedes elegir solo uno).

> El instalador **no está firmado ni notarizado**. Si macOS lo bloquea, haz clic derecho sobre el `.pkg` → **Abrir**, o ve a **Ajustes del Sistema → Privacidad y seguridad → Abrir igualmente**.

**Windows**: sin instalador ni pruebas todavía.

Estética: el "vacío" de Yves Klein como chasis, la toma pintada en pigmento ultramar sobre lienzo crudo, la tríada de Klein (azul, rosa, oro) en los acentos y líneas HUD finas.

## Flujo

1. Inserta Bleu Vox en la pista de voz. La señal en directo pasa intacta (latencia 0).
2. **Capture** y play en el DAW; al parar el transporte termina la toma (hasta 3 min).
3. Con la toma ya grabada, **clic derecho (o mantener pulsado) sobre ella** abre la rueda de pinceles; también puedes usar el indicador *Brush* de la cabecera o las teclas `1`–`8`. Luego:
   - **arrastra** sobre la onda para pintar un trazo,
   - **haz clic en una palabra** para pintarla entera (detección automática),
   - **clic derecho o mantener pulsado** → rueda de pinceles (queso). Sobre un trazo lo recolorea; en vacío cambia el pincel. Al mantener pulsado puedes deslizar hasta un color y soltar.
4. Cada trazo tiene **sus propios parámetros** (panel inferior, "This stroke only"). Sin trazo seleccionado, el panel edita los valores por defecto del pincel. *Make default* copia los del trazo al pincel.
5. Arrastra los bordes para cambiar la longitud y el cuerpo para moverlo. Doble clic = escucharlo en contexto. **Play** reproduce la toma con todos los efectos desde el cursor (clic en la regla para moverlo).
6. **Drag out stems**: arrastra al DAW un WAV por efecto usado, todos con la misma longitud y empezando en una línea de compás (el pie indica *Drop stems at Bar N*). Clic = los guarda en `~/Music/Bleu Vox/Take …/` y los muestra en Finder. *Drag stroke* exporta solo el trazo seleccionado.

La línea discontinua bajo cada trazo y la "sombra" de color muestran dónde vive de verdad el audio del efecto (el backverb empieza antes de la palabra, el throw suena después).

## Pinceles

| Pincel | Qué hace | Parámetros |
|---|---|---|
| Backverb | swell de reverb inversa que entra en la palabra | Length, Decay, Size, Tone, Sweep (L↔R), Tail, Level |
| Stutter | repeticiones sincronizadas antes de la palabra | Repeats, Rate, Gate, Fade In, Pan, Pitch, Level |
| Throw | ecos de la palabra (ping-pong + reverb) | Time, Feedback, Tone, Ping-pong, Reverb, Level |
| Abyss | doble grave y oscuro (2 voces) | Pitch, Detune, Drive, Tone, Width, Level |
| Halo | armonía aguda con shimmer | Interval, Detune, Shimmer, Width, Air, Level |
| Reverse | la palabra al revés (antes / encima / después) | Position, Reverb, Fade, Pan, Level |
| Radio | banda telefónica con drive, crush y ruido | Tone, Drive, Crush, Noise, Width, Level |
| Tape Stop | frenada (o arranque) de cinta | Mode, Curve, Reverb, Level |

### Qué hay en los stems

- Los WAV son **32-bit float** (no saturan aunque subas los Level) y **nunca llevan la voz original**: tu pista ya la tiene.
- Radio y Tape Stop (y Reverse en modo *On*) **sustituyen** la palabra. Para esos casos se exporta además **Vox Edit**: la toma con esas palabras recortadas, para usarla en lugar de la pista original.
- El knob **Out** de la cabecera ajusta el nivel de todos los efectos exportados.

### Sesión

La toma (FLAC 24-bit), los trazos, los valores por pincel y el pincel activo se guardan con el proyecto del DAW. Si cambia la frecuencia de muestreo, la toma y los trazos se remuestrean.

La primera vez que se abre el plugin aparece un **tour** de 5 pasos; el botón `?` lo vuelve a mostrar (se guarda en `~/Library/Application Support/skinboy.pro/Bleu Vox.settings`).

## Atajos

`1`–`8` pincel · `Espacio` play/stop · `Supr` borrar trazo · `Cmd Z` / `Shift Cmd Z` deshacer/rehacer · `Cmd D` duplicar · `+`/`−` zoom · `Cmd`+rueda o pellizco = zoom · `Esc` cierra la rueda.

## Compilar

```sh
git clone --recurse-submodules https://github.com/LlomenYT/bleu-vox.git && cd bleu-vox
# si ya lo clonaste sin submódulos: git submodule update --init --depth 1   (JUCE 8.0.4)
cmake -B build -G Xcode -DCMAKE_POLICY_VERSION_MINIMUM=3.5
cmake --build build --config Release --target BleuVox_VST3 BleuVox_AU BleuVox_Standalone
cmake --build build --config Release --target BleuVoxTests
./build/BleuVoxTests_artefacts/Release/BleuVoxTests /ruta/para/capturas   # tests + capturas PNG de la UI
```

El VST3 y el AU se copian solos a `~/Library/Audio/Plug-Ins/`. Para el instalador: `./packaging/build_pkg.sh` → `dist/BleuVox-<versión>-macOS.pkg`.

## Dónde tocar

| Quieres cambiar… | Archivo |
|---|---|
| Pinceles: lista, colores, parámetros y render | `Source/Effects.cpp` |
| DSP (reverb FDN, stutter, pitch, throw, radio, tape) | `Source/DSP.cpp` |
| Captura, trazos, undo, preescucha, stems, estado | `Source/PluginProcessor.cpp` |
| Lienzo, regla, minimapa, rueda de pinceles | `Source/Canvas.cpp` |
| Paleta, tipografías, texturas de pigmento, iconos | `Source/Theme.cpp` |
| Layout, tarjetas, inspector, botones | `Source/PluginEditor.cpp` |

## Limitaciones conocidas

- Abyss y Halo usan un pitch shifter granular: tienen carácter, pero no son un corrector tipo Melodyne.
- Windows sin probar.
- En algunos DAW (p. ej. Logic) los atajos de teclado solo llegan al plugin si su ventana tiene el foco.

## Licencia

AGPL-3.0, igual que SauceVox FX. Ver [`LICENSE`](LICENSE).
