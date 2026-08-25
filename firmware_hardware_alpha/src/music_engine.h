#pragma once
#include <Arduino.h>

struct TrackInfo {
  String path;
  String title;
  String artist;
  String album;
};

constexpr size_t SHOMAR_MAX_TRACKS = 96;
extern TrackInfo shomarTracks[SHOMAR_MAX_TRACKS];
extern size_t shomarTrackCount;
extern int shomarCurrentTrack;
extern bool shomarPaused;
extern volatile bool shomarLibraryScanning;

void musicScanLibrary();
void musicStartLibraryScan();
bool musicPlay(size_t index);
void musicStop();
void musicTogglePause();
void musicNext();
void musicPrevious();
void musicLoop();
bool musicIsRunning();
uint16_t musicProgressPermille();
uint8_t musicVolumePercent();
void musicSetVolumePercent(uint8_t percent);
