# Roadmap

Estado por fases (ver especificación original, sección 11).

| Fase | Entregable | Estado |
|---|---|---|
| 1 | Esqueleto: CMake + JUCE 8, VST3/AU/CLAP/Standalone passthrough, CI Win/Mac/Linux, pluginval | ✅ Hecho (prueba manual en FL pendiente) |
| 2 | PitchDetector (YIN/MPM) + perfiles + voicing + medidor de afinación | ✅ Hecho (prueba manual en FL pendiente) |
| 3 | NoteMapper + CorrectionCurve + PSOLA (Live/Tracking) + transposición + mezcla + latencia | ✅ Hecho (prueba manual en FL pendiente) |
| 4 | FormantProcessor + motor HQ (signalsmith-stretch) + modo Vintage | ✅ Hecho (prueba manual en FL pendiente) |
| 5 | VibratoAnalyzer / Conservar vibrato / VibratoSynth / visualizador | ✅ Hecho (prueba manual en FL pendiente) |
| 6 | UI completa + presets + redimensionado + MIDI Learn | ✅ Hecho (pendiente tu revisión visual y prueba en FL) |
| 7 | HarmonyEngine (4 voces) + MIDI Target + aprender escala + acordes MIDI | ✅ Hecho (prueba manual en FL pendiente) |
| 8 | Modo gráfico sin ARA (captura por reproducción, objetos, undo/redo) | ✅ Hecho (prueba manual en FL pendiente) |
| 9 | Corrección temporal, detector de tonalidad + sync de instancias, ARA2, AAX, Linux | ✅ Hecho salvo ARA2 (pospuesto por decisión tuya) y AAX (requiere SDK de Avid); Linux en CI |
| 10 | Instaladores (Inno Setup / .pkg firmado y notarizado), guía de usuario | ✅ Hecho (firma de Apple y Authenticode pendientes de tus certificados; prueba en máquina limpia pendiente) |

## Pendientes registrados

### Fase 1
- [ ] **Prueba manual en FL Studio** Windows y macOS (VST3, CLAP, AU) según `docs/TESTING_FL.md` — requiere tu máquina.
- [ ] Validador VST3 de Steinberg (`validator` del SDK) como paso independiente en CI. Hoy la cobertura viene de pluginval (que ejecuta los tests de conformidad VST3 en strictness ≥ 5).
- [ ] Caché de compilación en CI (ccache / sccache) para acelerar los jobs.
- [ ] clap-validator 0.3.2 es la última versión con binarios publicados detectables; revisar versiones nuevas (existe el tag 0.4.1).
- [ ] Evaluar migración a JUCE 9.x (existe 9.0.6). La especificación exige JUCE 8; revisar licencia, cambios de API y compatibilidad con clap-juce-extensions y ARA antes de migrar.
- [ ] Sustituir URLs `example.com` (web, manual, soporte) y `COMPANY_NAME` por los definitivos antes de publicar.

### Fase 2
- [ ] Prueba manual con voz real en FL Studio (Windows y Mac): el medidor debe seguir la voz de forma estable (`docs/TESTING_FL.md`, sección Fase 2).
- [ ] Afinar umbrales de voicing con grabaciones reales de voz (hasta ahora solo señales sintéticas).
- [ ] Referencia A4 (400–480 Hz) para el medidor: llega con el parámetro de la Fase 3.
- [ ] MIDI Learn (Fase 6) en VST3: sin emulación de CC, el aprendizaje interno solo verá CC en CLAP/AU; en VST3 se documentará "Link to controller" de FL.

### Fase 3
- [ ] Prueba de escucha con voz real en FL Studio (Windows y Mac) — `docs/TESTING_FL.md`, sección Fase 3. También se puede usar `tools/render` con tomas propias.
- [x] Retardo de detección en los cambios de nota: el PSOLA sigue el periodo real de la onda en las transiciones (auditoría de funciones).
- [ ] Modo Live: retardo extra de hasta ~1 periodo en partes con voz (documentado en DSP_NOTES); valorar ventanas asimétricas más cortas.
- [x] Teclado de 12 notas en la UI: pestaña Notas (auditoría de funciones).
- [x] HQ (signalsmith-stretch) y Vintage reales (Fase 4).

### Fase 4
- [x] Submódulos `signalsmith-stretch` 1.4.0 y `signalsmith-linear` 0.6.4 (sin FetchContent).
- [ ] Prueba de escucha en FL (Windows y Mac) de HQ, Vintage y formantes — `docs/TESTING_FL.md`, sección Fase 4.
- [ ] Cambio de modo a/desde HQ sin hueco: hoy el motor nuevo arranca desde cero (~100 ms de silencio y fundido). Opción: alimentar ambos motores durante un crossfade corto.
- [ ] CPU de HQ a 96/192 kHz (8–16 % de un núcleo en Linux y 12–22 % en la CI de Windows, tras la optimización del detector): procesar HQ a una frecuencia interna de 48 kHz con re-muestreo, o bloque/intervalo escalados. Ambas cambian algo el sonido (banda > 20 kHz, o resolución temporal): decisión del usuario.
- [ ] Sesgo residual de HQ en transposiciones grandes hacia arriba (~+2 ¢ a +12 st). Investigar con signalsmith (peak mapping) o compensar con la frecuencia detectada.
- [ ] Formant shift en PSOLA con factores > 2 (p. ej. +12 st + carácter): los granos dejan de solaparse y el sonido se vuelve "zumbante"; documentar o limitar en la UI.

### Fase 5
- [ ] Prueba con voz real en FL: vibrato conservado con corrección rápida, eliminado al 0 %, exagerado al 200 %, vibrato artificial — `docs/TESTING_FL.md`, sección Fase 5.
- [ ] El analizador necesita ~0,6 s de oscilación para reconocer el vibrato: con velocidad rápida el inicio del vibrato de cada nota se aplana. Opción: ventana adaptativa (más corta para velocidades altas) o detección provisional con menos confianza.
- [ ] Preset "Hard tune" (Fase 6) con Conservar vibrato = 0 % (el valor por defecto 100 % deja pasar el vibrato natural incluso con velocidad 0).

### Fase 6
- [x] Pestañas Corrección / Formantes / Vibrato (adelantado en la Fase 5).
- [x] Presets de fábrica (Por defecto, Corrección natural, Pop moderno, Hard tune, Trap / urbano latino, Directo, Voz grave) y de usuario (`Documentos/NovaPitch/Presets/*.novapreset`).
- [x] MIDI Learn (clic derecho en cualquier knob), mapeos guardados en el proyecto.
- [x] Color de acento configurable (guardado en el proyecto).
- [ ] **Revisión visual por tu parte** (criterio de aceptación de la Fase 6): capturas en el artefacto `UI-snapshots-*` de cada ejecución de CI.
- [x] Preset "Armonías 3as" (Fase 7).
- [x] Indicador de preset modificado ("*") y comparación A/B (auditoría de funciones).
- [ ] Archivo global de usuario para mapeos MIDI por defecto (opcional en la especificación; hoy se guardan en cada proyecto).
- [x] Teclado de 12 notas en la UI: pestaña Notas (auditoría de funciones).
- [ ] MIDI Learn en VST3 dentro de FL: FL no envía CC a efectos VST3 sin parámetros CC emulados (desactivados a propósito). Se documenta "Link to controller" de FL; en CLAP/AU/Standalone funciona directo.
- [ ] Guardar el tamaño de la ventana del editor en el estado del plugin.
- [x] Color de acento configurable desde la UI (`···` → Color de acento).

### Fase 7
- [ ] Prueba en FL: armonías por acordes desde el piano roll (canal MIDI Out → puerto del plugin), MIDI Target y aprender escala — `docs/TESTING_FL.md`, sección Fase 7.
- [ ] CPU (opción): FFT del detector con PFFFT (SIMD) en Windows y Linux; macOS ya usa Accelerate. Dependencia nueva y cambio a nivel de redondeo; en la CI de Windows el detector cuesta ~0,5 % de un núcleo a 48 kHz y podría bajar a ~0,3 %.
- [ ] Interfaz (opción): repintado completo del modo gráfico más barato (zoom, desplazamiento: 7–11 ms con 60 s capturados) simplificando las curvas, y capa estática del medidor de afinación en caché (0,2–0,4 ms por repintado mientras se canta).
- [ ] CPU: las voces de armonía comparten el análisis de f0 pero cada una marca sus propias épocas. Desde la optimización de 0.9.x la búsqueda de épocas solo corre cuando toca y cada voz cuesta ~0,1 % de un núcleo a 48 kHz; compartir las épocas ahorraría poco.
- [ ] Armonías en modo HQ usan PSOLA (alineado con la latencia de HQ); un modo HQ para las voces costaría ~5 % de CPU por voz.
- [ ] Asignación de voces en modo MIDI: hoy voz i = i-ésima nota más grave; opción de "nota más cercana" para voice leading.

### Fase 8
- [ ] Prueba en FL (Windows y Mac): captura, importar, editar, bucle, guardar/reabrir — `docs/TESTING_FL.md`, sección Fase 8.
- [ ] **Alineación con el PDC de FL**: comprobar si capturar en un modo (p. ej. Tracking, 10 ms) y reproducir en otro (HQ, 100 ms) desplaza los objetos. Si FL cambia la posición reportada con la latencia, guardar la latencia de la captura y compensarla.
- [ ] Los objetos se guardan en segundos de la línea de tiempo: si cambias el tempo del proyecto o mueves el clip de audio, hay que volver a capturar. Opción: anclar en PPQ (tiempo musical) o al clip.
- [ ] Captura del audio (no solo de la afinación) para dibujar la forma de onda y como base de la corrección temporal (Fase 9).
- [ ] Rejilla en compases/tiempos (BPM del host) y ajuste a la rejilla; hoy la regla es en segundos.
- [ ] Copiar/pegar objetos, mover con flechas, cuantizar notas al inicio/fin de la nota detectada.
- [x] Curva corregida prevista (captura + objetos + velocidad + vibrato) dibujada sobre la curva original.
- [ ] Atajos de teclado en FL: FL puede quedarse con algunas teclas si la ventana del plugin no tiene el foco; los botones de la barra cubren todas las acciones.
- [ ] Comprimir la curva capturada en el estado (hoy ~1,3 MB por cada 10 min de captura en el .flp).

### Fase 9
- [x] Detector de tonalidad («Escuchar» 10/20/30 s de voz, o desde la captura del modo gráfico).
- [x] Sincronizar tonalidad/escala/notas/A4 entre instancias del mismo proceso.
- [x] Captura del audio + corrección temporal no destructiva (herramienta «Tiempo»).
- [x] Linux: VST3/CLAP/Standalone compilados y validados en CI (pluginval, clap-validator, host test).
- [ ] Prueba en FL (Windows y Mac) — `docs/TESTING_FL.md`, sección Fase 9.
- [ ] **ARA2 — pospuesto a después de la Fase 10** (decisión del usuario: FL Studio no soporta ARA). Plan: ARA SDK 2.3.0 (compatible con JUCE 8.0.13+), análisis del clip sin reproducir y render en Reaper / Studio One / Logic / Cubase.
- [ ] AAX: requiere AAX SDK, cuenta de desarrollador Avid y firma PACE/wraptool (opción `NOVAPITCH_ENABLE_AAX`).
- [ ] Corrección temporal: el audio capturado vive en la carpeta del usuario, no en el proyecto. Al llevar el proyecto a otro equipo hay que volver a capturar (el resto del modo gráfico sí viaja). Opción futura: exportar/importar las capturas junto al proyecto.
- [ ] Si se clona una pista con NovaPitch, ambas instancias comparten la carpeta de captura; «Borrar la curva capturada» en una borra el audio de la otra. Opción: carpeta nueva al detectar un clon.
- [ ] Limpieza de capturas huérfanas (proyectos borrados): hoy manual desde `···` → «Abrir carpeta de capturas de audio».
- [ ] Corrección temporal más fina: anclas libres (no solo bordes de nota), arrastre de varias notas a la vez, ajuste a la rejilla del tempo.
- [ ] El detector de tonalidad propone Mayor / Menor natural; otras escalas (modos, pentatónicas) se eligen a mano.

### Auditoría de funciones (0.9.x) — `docs/AUDITORIA_FUNCIONES.md`
- [x] Teclado de 12 notas en la UI (pestaña **Notas**): cierra los pendientes de las Fases 3 y 6.
- [x] Cambios de nota inmediatos con velocidad 0 (antes la salida seguía ~20 ms en la nota anterior).
- [x] Salida MIDI de las notas corregidas, octava exacta en la nota objetivo MIDI, forma del vibrato artificial.
- [x] Modo gráfico: detalle de importación, importar como curvas, escalar el vibrato de una curva, mover con flechas.
- [x] Comparación A/B de sonidos e indicador de preset modificado («*»).
- [x] Desafinación por nota (±50 ¢, escalas microtonales) en la pestaña Notas.
- [ ] Saltos de más de ~4 semitonos: la salida sigue el cambio cuando el detector lo confirma (~20 ms); ampliar la búsqueda de épocas sin crear errores de octava.

### Pruebas automáticas de la interfaz (0.9.x) — `docs/TESTING_AUTOMATICO.md`
- [x] `NovaPitchUiTests`: el editor real en una ventana, manejado con ratón y teclado por el *peer* (cada control, menús, diálogos, modo gráfico completo); maquetación automática en 75–200 %; capturas por escenario en la CI.
- [x] Ventana real de host (`NovaPitchHostTest --show-editor`): el VST3/AU dibuja su editor en una ventana de host al 100 % y 200 %; captura de pantalla verificada en Linux.
- [x] Corregido: cierre con menú o diálogo abierto (memoria liberada), textos comprimidos, menús sin el aspecto de NovaPitch, «*» con retraso, captura antes del 0:00 y herramienta Tiempo en la primera nota.
- [ ] Capturas de pantalla reales también en Windows y macOS (hoy la ventana real se verifica ahí sin captura; la captura de pantalla automática es solo de Linux).
- [ ] Pruebas con AddressSanitizer en la CI (hoy se ejecutan en local antes de cada entrega).
- [ ] Probar los menús emergentes haciendo clic en sus elementos dentro de la ventana del menú (hoy se comprueba que el clic abre el menú y se ejecuta el mismo manejador que el elemento).

### Compatibilidad con proyectos guardados
- [x] `tests/unit/CompatibilityTests.cpp`: códigos del plugin, lista de parámetros (`tests/data/parameters-0.9.0.txt`) y un proyecto completo de 0.9.0 (`tests/data/state-0.9.0.bin`) congelados. Al publicar la 1.0.0, añadir también su estado de referencia (`state-1.0.0.bin`) y mantener el de 0.9.0.

### Fase 10
- [x] `docs/USER_GUIDE_es.md` completa (+ HTML autónomo con imágenes, `tools/docs/build_guide.py`, incluido en los instaladores).
- [x] Instalador de Windows (Inno Setup 6): VST3/CLAP en `Common Files`, aplicación + guía en `Program Files\NovaPitch`, componentes, desinstalador, cierre de FL si tiene el plugin cargado. En CI: se instala en silencio, se pasa el host test al VST3 instalado y se desinstala.
- [x] Instalador de macOS (`.pkg` Universal, productbuild): VST3/AU/CLAP en `/Library/Audio/Plug-Ins`, app en `/Applications`, guía en `/Library/Application Support/NovaPitch`; bundles no reubicables; caché AU refrescada. En CI: se instala con `installer`, se verifican firmas, auval y host test sobre lo instalado.
- [ ] **Firma Developer ID + notarización en macOS**: el script ya lo hace con `DEVELOPER_ID_APP`, `DEVELOPER_ID_INSTALLER` y `NOTARY_PROFILE` (secretos de GitHub o variables locales); requiere tu cuenta de Apple Developer. Sin ellos el `.pkg` sale sin firmar (clic derecho → Abrir).
- [ ] Firma Authenticode opcional del instalador de Windows (evita el aviso de SmartScreen); requiere certificado de firma de código.
- [ ] **Prueba en máquinas limpias** (sin herramientas de desarrollo) y escaneo en FL Studio — `docs/TESTING_FL.md`, sección Fase 10.
- [ ] **Licencia del producto**: definir el EULA y la licencia de JUCE (comercial o AGPLv3; con AGPLv3 habría que publicar el código fuente) antes de distribuir públicamente. El instalador hoy solo muestra los avisos de terceros.
- [ ] Publicar *Releases* en GitHub (hoy los instaladores son artefactos de CI) y pasar a 1.0.0 tras la prueba en FL.
- [ ] Sustituir `example.com` y el nombre de empresa provisional (ver Fase 1).
