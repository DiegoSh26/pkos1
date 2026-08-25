# MusicOS — Plan de implementación y verificación

Estado: propuesta para revisión, todavía no autorizada para flashear la placa.

## 1. Objetivo del producto

Construir un reproductor portátil de música basado en el ESP32, inspirado en la claridad de uso de un iPod, sin copiar su identidad visual ni depender del teléfono para funcionar.

La primera versión de hardware debe concentrarse en:

- iniciar de manera confiable;
- leer música desde microSD;
- mostrar una biblioteca por canciones, álbumes, artistas y playlists;
- reproducir MP3 y WAV;
- ofrecer play/pausa, anterior, siguiente, volumen y navegación;
- recordar el estado del usuario;
- conectarse a Wi-Fi para actualizaciones OTA seguras;
- recuperarse automáticamente de una actualización defectuosa.

Grabación de voz, MIDI, estudio musical, streaming y Bluetooth de audio se conservarán en la arquitectura, pero no deben retrasar el reproductor base.

## 2. Hardware confirmado

Diagnóstico realizado el 21 de agosto de 2026:

- SoC: ESP32-D0WD-V3, revisión 3.1;
- CPU: doble núcleo, hasta 240 MHz;
- conectividad: Wi-Fi 2.4 GHz, Bluetooth clásico y BLE;
- flash: 4 MB;
- USB-serie: CH340 en `/dev/cu.usbserial-110`;
- firmware encontrado: demo Arduino/LVGL, construida con ESP-IDF 4.4.3;
- tabla de particiones: dos slots OTA de 0x140000 bytes cada uno;
- slot activo: `app0`; `app1` no contiene una imagen de aplicación válida.

## 3. Perfil de hardware identificado

La fotografía y la ficha técnica identifican la placa como ESP32-2432S024R:

- ESP-WROOM-32 con 4 MB de flash;
- TFT IPS ILI9341 de 2.4 pulgadas y 240 × 320;
- touch resistivo, no capacitivo;
- microSD, controlador XPT2046, amplificador mono FM8002A y circuito de batería integrados;
- USB-C, BOOT, RESET, sensor de luz, RGB e interfaces auxiliares.

Los detalles están registrados en `HARDWARE_PROFILE.md`. No se implementará ni flasheará un driver hasta respaldar la flash y confirmar el mapa GPIO completo, audio y batería.

Verificación de salida:

- ningún pin tiene dos funciones incompatibles;
- los pines de arranque del ESP32 no quedan forzados a un estado incorrecto;
- ILI9341, touch, SD y audio funcionan individualmente antes de combinarlos;
- el consumo máximo no supera la capacidad de alimentación.

## 4. Decisiones que deben aprobarse

### Interacción

Elegir una de estas variantes:

1. Pantalla táctil: navegación por listas y controles en pantalla.
2. Botones/encoder: experiencia más cercana a un reproductor dedicado.
3. Híbrida: touch para navegación y botones físicos para reproducción y volumen.

Recomendación: híbrida. Los controles físicos permiten operar el reproductor con la pantalla apagada y reducen consumo.

### Salida de audio

Definir qué debe soportar la primera versión:

- DAC I2S y jack/altavoz;
- audífonos o bocina Bluetooth A2DP;
- ambas opciones.

Recomendación: audio local I2S primero y Bluetooth después. Facilita aislar fallos de reproducción, radio y memoria.

### Almacenamiento

Recomendación: microSD para música y recursos grandes; flash interna sólo para firmware, configuración, diagnósticos y recursos mínimos de recuperación.

## 5. Arquitectura propuesta

### Capas

- `board`: definición única de pines y capacidades de la placa.
- `drivers`: pantalla, controles, microSD, I2S, batería y energía.
- `audio`: archivos, decodificación, buffer, volumen y salida.
- `library`: escaneo de microSD, metadatos e índice persistente.
- `core`: estado, comandos, eventos y configuración.
- `ui`: vistas y navegación; nunca controla directamente los drivers.
- `connectivity`: Wi-Fi, BLE, Bluetooth A2DP y hora.
- `update`: manifiesto, descarga, validación, OTA y rollback.
- `diagnostics`: registros, causa de reinicio, coredumps y modo seguro.

### Tareas FreeRTOS

- UI: LVGL, entrada y actualización visual.
- Audio: decodificación y alimentación continua del I2S.
- Storage: lectura anticipada, índice y escrituras atómicas.
- Connectivity: Wi-Fi/Bluetooth sin bloquear audio.
- System: batería, suspensión, watchdog, temperatura y eventos.
- OTA: sólo se ejecuta cuando el sistema autoriza la actualización.

La UI enviará comandos como `PLAY`, `PAUSE`, `NEXT`, `SET_VOLUME` y `OPEN_TRACK`. El motor de audio publicará estados y errores. Esto evita que una pantalla lenta provoque cortes de sonido.

## 6. Estrategia de memoria y particiones

La tabla encontrada contiene:

| Nombre | Offset | Tamaño | Uso |
|---|---:|---:|---|
| `nvs` | `0x9000` | 20 KB | configuración |
| `otadata` | `0xE000` | 8 KB | selección OTA |
| `app0` | `0x10000` | 1.25 MB | firmware A |
| `app1` | `0x150000` | 1.25 MB | firmware B |
| `spiffs` | `0x290000` | 1.375 MB | recursos internos |
| `coredump` | `0x3F0000` | 64 KB | fallos |

Antes de congelarla se compilará un prototipo con Wi-Fi, LVGL y MP3. Si no cabe con al menos 10% de margen, se evaluará:

- reducir fuentes, imágenes y componentes;
- mover recursos a microSD;
- reducir SPIFFS y ampliar ambos slots por igual;
- cambiar a un módulo con 8/16 MB de flash y PSRAM si el hardware lo permite.

No se cambiará la tabla de particiones mediante una actualización OTA rutinaria.

## 7. Actualización inalámbrica y recuperación

### Primera instalación

La primera versión de MusicOS se instalará por USB. Incluirá desde el principio el cliente OTA, validación y rollback.

### Flujo OTA

1. Consultar por HTTPS un manifiesto de versión.
2. Validar modelo de placa, canal, versión mínima y tamaño.
3. Exigir batería suficiente o alimentación externa.
4. Detener Bluetooth de audio y operaciones de escritura.
5. Descargar al slot inactivo.
6. Calcular SHA-256 durante la descarga.
7. Verificar hash y firma del firmware.
8. Marcar la imagen como pendiente de verificación.
9. Reiniciar en el nuevo slot.
10. Ejecutar pruebas de arranque.
11. Confirmar la imagen sólo si las pruebas terminan bien.
12. Hacer rollback automático si hay fallo, watchdog o reinicios repetidos.

El manifiesto deberá incluir como mínimo:

```json
{
  "product": "musicos",
  "board": "board-id-pending",
  "channel": "stable",
  "version": "1.0.0",
  "min_version": "0.1.0",
  "size": 0,
  "sha256": "pending",
  "url": "https://example.invalid/musicos.bin",
  "signature": "pending"
}
```

### Recuperación

- rollback automático al firmware anterior;
- modo seguro tras tres arranques fallidos;
- pantalla de diagnóstico con código de error;
- restablecimiento de configuración sin borrar la microSD;
- actualización local desde microSD como alternativa;
- USB como último método de recuperación del bootloader o particiones.

## 8. Fases de implementación

### Fase 0 — preservar y reproducir el estado actual

Trabajo:

- crear respaldo completo de los 4 MB de flash;
- guardar hash SHA-256 y diagnóstico del chip;
- documentar cómo restaurarlo;
- fijar versión de herramientas y compilación reproducible.

Verificaciones:

- el respaldo mide exactamente 4 MB;
- el hash se registra y vuelve a coincidir;
- la tabla de particiones extraída coincide con el diagnóstico;
- se conserva una copia fuera de la carpeta de compilación.

Criterio de salida: podemos regresar al firmware original mediante USB.

### Fase 1 — bring-up de hardware

Trabajo:

- crear el perfil de placa;
- inicializar consola, NVS y watchdog;
- probar pantalla con patrón de color/contraste;
- probar controles y touch;
- montar microSD y verificar lectura/escritura;
- generar tono I2S y medir canal izquierdo/derecho;
- leer batería y detectar alimentación externa.

Verificaciones:

- 100 reinicios consecutivos sin bloqueo;
- pantalla sin artefactos;
- cada control produce un único evento;
- prueba de microSD con archivo de 100 MB sin errores;
- tono continuo de diez minutos sin cortes;
- medición de batería coherente en varios niveles.

Criterio de salida: todos los periféricos funcionan de forma aislada y combinada.

### Fase 2 — MusicOS mínimo

Trabajo:

- pantalla de arranque;
- arquitectura de eventos y estado;
- menú principal simplificado;
- Ajustes y Diagnóstico;
- persistencia de idioma, brillo y volumen;
- suspensión y reactivación.

Verificaciones:

- arranque hasta UI en el objetivo acordado;
- navegación durante 30 minutos sin fuga creciente de memoria;
- configuración sobrevive 50 reinicios;
- corte de energía durante una escritura no corrompe NVS;
- watchdog identifica y recupera un bloqueo provocado.

Criterio de salida: el sistema base es estable aunque todavía no reproduzca música.

### Fase 3 — reproductor MP3 local

Trabajo:

- escaneo incremental de microSD;
- soporte inicial MP3 y WAV;
- lectura de metadatos ID3;
- índice por canción, artista, álbum y playlist;
- cola de reproducción;
- play, pausa, anterior, siguiente, seek, volumen, shuffle y repeat;
- reanudación de pista y posición;
- carátula opcional con límites de tamaño;

Verificaciones:

- corpus de archivos válidos, dañados y con metadatos extraños;
- MP3 de diferentes bitrates y sample rates;
- 8 horas de reproducción continua sin corte ni fuga significativa;
- navegación de UI mientras reproduce sin audio entrecortado;
- retirar microSD se maneja sin bloqueo;
- reinsertar microSD recupera la biblioteca;
- nombres UTF-8 y pistas sin etiquetas se presentan correctamente;
- volumen nunca excede el límite configurado al arrancar.

Criterio de salida: funciona como MP3 autónomo y confiable.

### Fase 4 — OTA segura

Trabajo:

- Wi-Fi provisioning por portal local o BLE;
- cliente HTTPS;
- manifiesto versionado;
- actualización al slot inactivo;
- firma, SHA-256, confirmación y rollback;
- pantalla de progreso y errores;
- canal estable/beta.

Verificaciones obligatorias:

- actualización `app0` a `app1` y de regreso;
- firmware con hash incorrecto es rechazado;
- firmware para otra placa es rechazado;
- corte de Wi-Fi conserva el firmware actual;
- corte de alimentación durante descarga conserva el firmware actual;
- nueva versión que falla al arrancar vuelve a la anterior;
- batería baja impide iniciar actualización;
- actualización no borra biblioteca ni configuración;
- servidor no disponible produce un error recuperable.

Criterio de salida: diez ciclos OTA alternos y tres pruebas de fallo completas sin necesidad de USB.

### Fase 5 — Bluetooth

Trabajo:

- BLE para configuración y control;
- A2DP Source para audífonos/bocinas, si se aprueba;
- almacenamiento seguro de dispositivos emparejados;
- reconexión y selección de salida;
- política de coexistencia Wi-Fi/Bluetooth.

Verificaciones:

- emparejar, olvidar y volver a emparejar;
- reconectar después de reiniciar;
- llamadas o desconexiones del dispositivo no bloquean MusicOS;
- una hora de reproducción sin cortes anormales;
- OTA detiene A2DP de manera controlada;
- ningún PIN, contraseña o clave se muestra en logs.

Criterio de salida: Bluetooth no degrada la estabilidad del reproductor local.

### Fase 6 — energía y experiencia portátil

Trabajo:

- indicador de batería calibrado;
- brillo y apagado de pantalla;
- light sleep cuando sea posible;
- bloqueo de controles;
- apagado seguro;
- arranque rápido y restauración de reproducción;

Verificaciones:

- medir consumo reproduciendo, en pausa, con pantalla apagada y en reposo;
- prueba real de autonomía;
- 50 apagados y encendidos sin corrupción;
- no hay chasquidos peligrosos al encender o apagar audio;
- batería crítica guarda estado y apaga ordenadamente.

Criterio de salida: autonomía y comportamiento térmico aceptados.

### Fase 7 — funciones posteriores

Después de aprobar el MP3 base:

- notas de voz WAV;
- bocetos MIDI;
- metrónomo;
- sincronización inalámbrica de biblioteca;
- streaming por Wi-Fi;
- búsqueda y favoritos avanzados.

Cada módulo será opcional en compilación para proteger tamaño y estabilidad.

## 9. Diseño de experiencia tipo iPod

Principios:

- Música es la función principal, accesible al arrancar;
- jerarquía simple: Biblioteca → categoría → lista → Ahora suena;
- máximo de acciones principales visibles;
- reproducción controlable sin mirar la pantalla cuando haya botones físicos;
- estado de batería, salida y reproducción siempre inequívoco;
- animaciones breves que nunca retrasen controles;
- interfaz original de MusicOS, inspirada en simplicidad y no en copiar recursos de Apple.

La pantalla inicial propuesta para la versión MP3 debe mostrar:

- Continuar escuchando;
- Canciones;
- Álbumes;
- Artistas;
- Playlists;
- Ajustes.

Notas de voz y Studio pasarán a una sección secundaria hasta que el reproductor esté validado.

## 10. Puertas de aprobación

No se avanza automáticamente entre fases. Al terminar cada fase se entregará:

- binario y versión;
- reporte de pruebas;
- uso de flash y RAM;
- errores conocidos;
- instrucciones de prueba manual;
- decisión explícita de continuar, corregir o regresar.

No se habilitarán Secure Boot ni Flash Encryption durante el bring-up. Se evaluarán antes de producción porque su configuración puede ser irreversible.

## 11. Definición de versión lista para uso diario

La primera versión se considerará lista cuando:

- reproduce la biblioteca local durante ocho horas sin fallo;
- sobrevive reinicios y cortes de energía controlados;
- recupera una OTA deliberadamente defectuosa;
- conserva configuración y biblioteca;
- no requiere computadora para actualizaciones normales;
- muestra errores comprensibles;
- puede restaurarse por USB si ocurre una avería excepcional.
