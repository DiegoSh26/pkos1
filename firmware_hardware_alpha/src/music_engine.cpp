#include "music_engine.h"
#include <AudioFileSourceSD.h>
#include <AudioGeneratorMP3.h>
#include <AudioGeneratorWAV.h>
#include <AudioOutputI2S.h>
#include <SD.h>
#include <Preferences.h>

TrackInfo shomarTracks[SHOMAR_MAX_TRACKS];
size_t shomarTrackCount=0;
int shomarCurrentTrack=-1;
bool shomarPaused=false;
volatile bool shomarLibraryScanning=false;

namespace {
AudioFileSourceSD *source=nullptr;
AudioGeneratorMP3 *mp3=nullptr;
AudioGeneratorWAV *wav=nullptr;
AudioOutputI2S *output=nullptr;
size_t scannedEntries=0;
uint8_t volumePercent=72;
Preferences audioPrefs;

String cleanField(const uint8_t *data,size_t length){
  String value;for(size_t i=0;i<length&&data[i];i++)value+=(char)data[i];value.trim();return value;
}
String basenameWithoutExtension(const String &path){
  int slash=path.lastIndexOf('/'),dot=path.lastIndexOf('.');if(dot<=slash)dot=path.length();return path.substring(slash+1,dot);
}
void readId3v1(TrackInfo &track){
  File file=SD.open(track.path);if(!file)return;size_t size=file.size();
  if(size>=128&&file.seek(size-128)){uint8_t tag[128];if(file.read(tag,128)==128&&tag[0]=='T'&&tag[1]=='A'&&tag[2]=='G'){
    String value=cleanField(tag+3,30);if(!value.isEmpty())track.title=value;
    value=cleanField(tag+33,30);if(!value.isEmpty())track.artist=value;
    value=cleanField(tag+63,30);if(!value.isEmpty())track.album=value;
  }}file.close();
}
void scanDir(File dir,int depth){
  if(!dir||depth>7||shomarTrackCount>=SHOMAR_MAX_TRACKS||scannedEntries>=512)return;
  for(File item=dir.openNextFile();item&&shomarTrackCount<SHOMAR_MAX_TRACKS&&scannedEntries<512;item=dir.openNextFile()){
    scannedEntries++;
    String path=item.path();
    if(path=="/.shomar"||path.startsWith("/.shomar/")){item.close();continue;}
    if(item.isDirectory())scanDir(item,depth+1);
    else {String lower=path;lower.toLowerCase();if(lower.endsWith(".mp3")||lower.endsWith(".wav")){
      TrackInfo &track=shomarTracks[shomarTrackCount++];track.path=path;track.title=basenameWithoutExtension(path);track.artist="Desconocido";
      int slash=path.lastIndexOf('/');String parent=slash>0?path.substring(0,slash):"";int parentSlash=parent.lastIndexOf('/');track.album=parent.substring(parentSlash+1);if(track.album.isEmpty())track.album="Sin album";
      readId3v1(track);
    }}item.close();
    // The SD card can fall back to 400 kHz. A real delay is required so the
    // Core 0 idle/Wi-Fi tasks run and feed the task watchdog during long scans.
    vTaskDelay(pdMS_TO_TICKS(3));
  }
}
void releaseDecoder(){if(mp3){mp3->stop();delete mp3;mp3=nullptr;}if(wav){wav->stop();delete wav;wav=nullptr;}if(source){source->close();delete source;source=nullptr;}}
}

void musicScanLibrary(){
  shomarTrackCount=0;scannedEntries=0;if(!SD.exists("/Music"))SD.mkdir("/Music");File root=SD.open("/");scanDir(root,0);root.close();
  Serial.printf("MUSIC_INDEX root=/ entries=%u tracks=%u\n",scannedEntries,shomarTrackCount);
}
void libraryScanTask(void *){
  Serial.printf("[SD] scan started heap=%u\n",ESP.getFreeHeap());musicScanLibrary();shomarLibraryScanning=false;
  Serial.printf("[SD] scan completed tracks=%u heap=%u\n",shomarTrackCount,ESP.getFreeHeap());vTaskDelete(nullptr);
}
void musicStartLibraryScan(){
  if(shomarLibraryScanning)return;shomarLibraryScanning=true;
  if(xTaskCreatePinnedToCore(libraryScanTask,"shomar_storage",6144,nullptr,1,nullptr,0)!=pdPASS){shomarLibraryScanning=false;Serial.println("[SD] scan task creation failed");}
}
bool musicPlay(size_t index){
  if(index>=shomarTrackCount)return false;releaseDecoder();if(!output){audioPrefs.begin("shomar-audio",true);volumePercent=audioPrefs.getUChar("volume",72);audioPrefs.end();output=new AudioOutputI2S(0,AudioOutputI2S::INTERNAL_DAC);}output->SetGain(volumePercent/100.0f);
  source=new AudioFileSourceSD(shomarTracks[index].path.c_str());String lower=shomarTracks[index].path;lower.toLowerCase();bool ok=false;
  if(lower.endsWith(".mp3")){mp3=new AudioGeneratorMP3();ok=mp3->begin(source,output);}else{wav=new AudioGeneratorWAV();ok=wav->begin(source,output);}
  if(!ok){Serial.printf("[AUDIO] decoder failed: %s\n",shomarTracks[index].path.c_str());releaseDecoder();return false;}shomarCurrentTrack=index;shomarPaused=false;Serial.printf("[AUDIO] playing: %s format=%s volume=%u\n",shomarTracks[index].path.c_str(),lower.endsWith(".mp3")?"MP3":"WAV",volumePercent);return true;
}
void musicStop(){releaseDecoder();shomarCurrentTrack=-1;shomarPaused=false;}
void musicTogglePause(){if(shomarCurrentTrack>=0)shomarPaused=!shomarPaused;}
void musicNext(){if(shomarTrackCount)musicPlay((shomarCurrentTrack+1+shomarTrackCount)%shomarTrackCount);}
void musicPrevious(){if(shomarTrackCount)musicPlay((shomarCurrentTrack-1+shomarTrackCount)%shomarTrackCount);}
bool musicIsRunning(){return shomarCurrentTrack>=0&&(mp3||wav);}
uint16_t musicProgressPermille(){if(!source)return 0;uint32_t size=source->getSize();return size?min((uint32_t)1000,(uint32_t)(((uint64_t)source->getPos()*1000)/size)):0;}
uint8_t musicVolumePercent(){return volumePercent;}
void musicSetVolumePercent(uint8_t percent){volumePercent=min((uint8_t)100,percent);if(output)output->SetGain(volumePercent/100.0f);audioPrefs.begin("shomar-audio",false);audioPrefs.putUChar("volume",volumePercent);audioPrefs.end();Serial.printf("[AUDIO] volume=%u\n",volumePercent);}
void musicLoop(){
  if(shomarPaused)return;bool running=false;if(mp3)running=mp3->isRunning()&&mp3->loop();else if(wav)running=wav->isRunning()&&wav->loop();
  if(shomarCurrentTrack>=0&&!running)musicNext();
}
