# PK OS1 — Hardware Beta

PK OS1 es un sistema embebido dedicado principalmente a música, derivado de la base funcional MusicOS/Shomar OS:
- Escuchar música
- Capturar notas de voz
- Crear bocetos musicales
- Preparar exportación MIDI/proyectos para computadora

## Contenido
- `simulator/` — prototipo interactivo que funciona en navegador, sin placa.
- `firmware/` — esqueleto de proyecto ESP-IDF preparado para migrar la UI a LVGL.
- `firmware_hardware_alpha/` — primera versión compilable e instalada para la ESP32-2432S024R.
- `docs/ARCHITECTURE.md` — arquitectura técnica propuesta.
- `docs/BETA_SCOPE.md` — alcance de esta beta.
- `docs/HARDWARE_PROFILE.md` — identificación y límites de la ESP32-2432S024R.
- `docs/SHOMAR_OS_DESIGN_240X320.md` — diseño de Shomar OS adaptado a pantalla, touch y memoria reales.
- `docs/IMPLEMENTATION_PLAN.md` — plan por fases, verificaciones, OTA y recuperación.
- `docs/MANUAL_TESTS_AND_USER_ACTIONS.md` — preparación y pruebas manuales del propietario.
- `backups/factory-2026-08-21/` — respaldo íntegro y verificable del firmware de fábrica.

## Probar ahora, sin placa

### Opción 1 — directa
Abre `simulator/index.html` en Chrome, Edge, Firefox o Safari.

### Opción 2 — servidor local (recomendado)
Desde la carpeta `simulator`:

```bash
python3 -m http.server 8080
```

y abre `http://localhost:8080`.

No requiere instalar Node.js.

## Qué funciona en el simulador
- Home de MusicOS
- Biblioteca de música
- Vista Now Playing y Play/Pause visual
- Grabadora simulada con temporizador
- Studio con teclado y secuencia de notas
- Navegación inferior
- Layout pensado para 240 × 320 y adaptado visualmente al dispositivo

## Qué NO hace todavía
El navegador no reproduce archivos locales del futuro microSD ni graba WAV real en esta beta. Estas funciones se implementarán en la fase de hardware/firmware para evitar desarrollar dos motores incompatibles.

## Stack de hardware previsto
- ESP-IDF
- FreeRTOS
- LVGL
- esp_lvgl_port
- ESP-ADF (audio)
- FATFS / microSD
- I2S
- MIDI SMF writer propio o librería compatible con licencia permisiva

## Diseño
La interfaz toma principios de diseño premium: jerarquía fuerte, profundidad suave,
navegación mínima, controles grandes y estados claros. No copia componentes de Apple.

Iconos del simulador: SVG originales simples inspirados en geometría de iconos lineales.
Para producción se recomienda Lucide (ISC) o Material Symbols (Apache-2.0), según memoria
y estrategia de conversión a recursos LVGL.

## Beta
Versión: 1.0.0-beta
Objetivo: validar navegación, lenguaje visual y modelo de interacción antes de fijar drivers.
