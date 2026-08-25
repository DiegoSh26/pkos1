# PK OS1 — Beta 1.0.0

## PK OS1 Beta 1.0.0

- Derivado del firmware hardware funcional MusicOS/Shomar OS Beta 1.1.0.
- Identidad, logo, splash, colores, Wi-Fi y nombre Bluetooth cambiados a PK OS1.
- Se conserva compatibilidad con rutas y preferencias antiguas.
- Wi-Fi y Bluetooth Classic se alternan para proteger el heap.
- Slots OTA ampliados y recursos grandes mantenidos en microSD.

## Beta 1.1.0

- Interfaz reconstruida en formato vertical 240 × 320.
- Inicio con seis iconos y nombres, inspirado en un reproductor dedicado con identidad propia.
- Calibración táctil transformada para orientación vertical.
- Cada pantalla acepta únicamente sus propios controles; se eliminó la reutilización accidental del mapa de Ajustes.
- Botón Regresar con zona táctil independiente y prioridad sobre el resto de acciones.
- Reproductor, biblioteca, Wi‑Fi, Bluetooth y diagnóstico adaptados a la geometría vertical.

- Corregido el mapeo semántico de Inicio y Ajustes.
- Añadido historial jerárquico para Regresar.
- Lectura recursiva de microSD en segundo plano, con reintento de montaje y protección del watchdog.
- Biblioteca MP3/WAV con título, artista y álbum mediante ID3v1 y valores alternativos.
- Reproductor MP3/WAV con play, pausa, continuar, anterior, siguiente, progreso y volumen persistente.
- Wi‑Fi no bloqueante, portal cautivo y reconexión persistente tras reinicio.
- Arranque negro, logotipo oficial y entrada directa a Inicio; prueba de pantalla sólo con BOOT pulsado.
- Diagnóstico de causa de reinicio, memoria, SD, Wi‑Fi y Bluetooth.

## Limitaciones conocidas

- Bluetooth clásico SPP permite visibilidad/emparejamiento de control, pero esta compilación no incluye A2DP Source: no puede enviar audio a audífonos o bocinas Bluetooth.
- La biblioteca interpreta ID3v1. ID3v2, carátulas y duración exacta requieren un indexador adicional.
- MP3 y WAV son los formatos verificados por el motor incluido; FLAC, AAC/M4A y OGG no se anuncian como compatibles.
- La aplicación ocupa más del 96 % de cada slot OTA. Añadir A2DP o decodificadores exige primero reducir recursos embebidos o cambiar la distribución de flash.
