# PK OS1 — Beta 1.0.0

Firmware funcional para la ESP32-2432S024R con:

- splash con el logo rosa PK OS1 aportado por el propietario;
- nombre `PK OS1` dibujado por separado para ahorrar flash;
- pantalla ILI9341 vertical de 240 × 320;
- touch XPT2046 calibrado;
- navegación principal tipo reproductor dedicado;
- biblioteca recursiva MP3/WAV desde microSD;
- reproducción por DAC interno GPIO 26 que continúa al volver al menú;
- páginas Canciones, Álbumes, Artistas, Playlists y Ahora suena;
- Ajustes y Diagnóstico;
- particiones duales compatibles con OTA.

Wi-Fi se guarda en NVS interno y reconecta después de reiniciar. Bluetooth clásico SPP es visible como `PK OS1`; esta compilación no incluye salida A2DP para audífonos/bocinas. Para evitar el reinicio observado, Wi-Fi se apaga temporalmente al activar Bluetooth y vuelve al regresar.

El Bluetooth de esta versión sirve para comprobar encendido, visibilidad y emparejamiento de control. El perfil de audio A2DP se incorporará con el motor MP3.

Para conservar dos slots OTA con Wi-Fi y Bluetooth clásico, cada aplicación dispone de `0x1F0000` bytes. No se reserva SPIFFS: música, carátulas y recursos grandes permanecen en microSD.

Los datos críticos se guardan en NVS interno (`shomar-net`, `shomar-audio`). `/.shomar` contiene sólo información reconstruible y las canciones de la SD no se modifican.

## Primera prueba

1. Al arrancar debe aparecer el logo.
2. Debe aparecer Inicio con seis tarjetas.
4. Probar todas las filas y el botón `<`.
5. Abrir Ajustes → Diagnóstico.
6. Insertar una microSD antes de reiniciar y abrir Canciones.

Mantener **BOOT** al encender activa la prueba de pantalla de desarrollo. El arranque normal es negro → logotipo → Inicio.

## Compilar

```bash
pio run
```

## Instalar por USB

```bash
pio run --target upload --upload-port /dev/cu.usbserial-110
```

## Logs

```bash
pio device monitor --port /dev/cu.usbserial-110 --baud 115200
```

## Recuperación

El respaldo íntegro de fábrica permanece en la carpeta original `MusicOS_Beta_1.0.0/backups`. Restaurarlo sobrescribe el firmware; verificar primero su SHA-256. Actualizar PK OS1 no requiere formatear la microSD.
