# Arquitectura MusicOS

## Capas

1. Hardware abstraction
   - Display/touch
   - microSD
   - I2S DAC
   - I2S microphone
   - Buttons / encoder
   - Battery gauge
   - Wi‑Fi / Bluetooth

2. Core
   - Event bus
   - State store
   - Settings
   - Storage manager
   - Power manager

3. Audio Engine
   - Player
   - Recorder
   - Decoder pipeline
   - Mixer / synth (posterior)
   - Metronome

4. Music Model
   - Track
   - Artist
   - Album
   - Playlist
   - Voice Note
   - Project
   - MIDI event / clip / track

5. UI
   - Boot
   - Home
   - Music
   - Now Playing
   - Voice Notes
   - Studio
   - Projects
   - Settings

## Arquitectura de tareas FreeRTOS propuesta

- `ui_task`: LVGL y touch
- `audio_task`: reproducción / grabación
- `storage_task`: indexación microSD, escritura segura
- `system_task`: batería, sleep, conectividad y eventos

La UI no debe acceder directamente a drivers. Envía comandos al Core mediante eventos.
Esto permitirá mantener el simulador conceptual y migrar a otra placa ESP32-S3 sin reescribir
la experiencia de usuario.

## Formato preliminar de proyecto

```
/MusicOS/Projects/Idea_0001/
  project.json
  voice_01.wav
  piano.mid
  drums.mid
  preview.wav
```

`project.json` mantendrá BPM, compás, tonalidad, pistas y metadatos.
