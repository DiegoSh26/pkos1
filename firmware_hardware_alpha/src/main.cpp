#include <Arduino.h>
#include <BluetoothSerial.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <SD.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include "pkos_brand.h"
#include "music_engine.h"

namespace {
constexpr char kVersion[] = "Beta 1.0.0";
constexpr uint8_t kDisplayRotation = 0;
constexpr int kTouchIrq = 36;
// Portrait: raw X drives screen X and raw Y drives screen Y.
// Element [4] uses bitmask: 1=rotate, 2=invert X, 4=invert Y. Invert X to fix mapping.
// Reduced minimums (243->100, 293->150) to prevent underflow at the screen edges (back button).
constexpr uint16_t kTouchCalibration[5] = {100, 3592, 150, 3547, 2};
constexpr uint16_t kInk = 0x0801, kPanel = 0x2844, kText = 0xFFDF;
constexpr uint16_t kMuted = 0xC3D3, kBlue = 0xFAB6, kGreen = 0xE8F1, kWarning = 0xFB8E;
constexpr int kSdCs = 5, kSdSck = 18, kSdMiso = 19, kSdMosi = 23;
constexpr char kSystemDir[] = "/.shomar";
constexpr char kSystemInfo[] = "/.shomar/system.info";
constexpr int kCardW = 104, kCardH = 76;
constexpr int kCardX[2] = {11, 125};
constexpr int kCardY[3] = {48, 134, 220};

TFT_eSPI tft;
SPIClass sdSpi(VSPI);
Preferences prefs;
BluetoothSerial serialBt;
DNSServer dnsServer;
WebServer webServer(80);

bool sdReady = false, bluetoothReady = false, portalActive = false, portalSavePending = false;
enum class WifiState { Disconnected, Connecting, Connected, Error };
WifiState wifiState=WifiState::Disconnected;
bool saveWifiWhenConnected=false;
uint32_t wifiConnectStarted=0;
uint32_t minimumHeap=UINT32_MAX;
uint32_t trackCount = 0;
uint64_t sdTotalBytes = 0, sdUsedBytes = 0;
uint32_t libraryScanDeadline = 0;
uint32_t lastSdRetry = 0;
String pendingSsid, pendingPassword;
String libraryCategory="Canciones";
size_t libraryOffset=0;
bool touchDown=false;
uint16_t touchStartX=0,touchStartY=0;

enum class Page { Home, Songs, Albums, Artists, Playlists, NowPlaying, Settings, Diagnostics, WifiPortal, Bluetooth };
enum class Action { Continue, Songs, Albums, Artists, Playlists, Settings, Wifi, Bluetooth, Audio, Display, Update, Diagnostics };
Page page = Page::Home;
Page navigationHistory[10];
uint8_t navigationDepth=0;
struct Card { const char *label; const char *subtitle; Action action; };
const Card kHomeCards[6] = {
  {"Continuar", "Ahora suena",Action::Continue}, {"Canciones", "Biblioteca SD",Action::Songs}, {"Albumes", "Coleccion",Action::Albums},
  {"Artistas", "Explorar",Action::Artists}, {"Playlists", "Listas",Action::Playlists}, {"Ajustes", "Sistema",Action::Settings}
};
const Card kSettingsCards[6] = {
  {"Wi-Fi", "Configurar red",Action::Wifi}, {"Bluetooth", "Emparejar",Action::Bluetooth}, {"Audio", "Altavoz mono",Action::Audio},
  {"Pantalla", "240 x 320",Action::Display}, {"Actualizar", "Sistema",Action::Update}, {"Diagnostico", "Estado",Action::Diagnostics}
};

void clearView() { tft.setTextDatum(TL_DATUM); tft.fillScreen(kInk); }
void text(const String &v, int x, int y, uint8_t font=2, uint16_t color=kText, uint16_t bg=kInk) {
  tft.setTextDatum(TL_DATUM); tft.setTextFont(font); tft.setTextColor(color, bg); tft.drawString(v, x, y);
}
void header(const char *title, bool back=false) {
  tft.fillRect(0,0,240,38,kInk);
  if(back){tft.fillRoundRect(4,3,38,31,9,kPanel);text("<",18,9,2,kBlue,kPanel);}
  text(title,back?48:12,9,2);
  tft.fillCircle(205,18,4,WiFi.status()==WL_CONNECTED?kGreen:kMuted);
  tft.fillCircle(223,18,4,bluetoothReady?kBlue:kMuted);
  tft.drawFastHLine(0,37,240,0x294A);
}
void footer(const String &msg) {
  tft.fillRect(0,302,240,18,kInk);tft.drawFastHLine(0,302,240,0x294A);
  tft.setTextDatum(MC_DATUM);tft.setTextFont(1);tft.setTextColor(kMuted,kInk);tft.drawString(msg,120,311);
  tft.setTextDatum(TL_DATUM);
}
void card(int i, const char *label, const char *subtitle) {
  int col=i%2,row=i/2,x=kCardX[col],y=kCardY[row];
  tft.fillRoundRect(x,y,kCardW,kCardH,14,kPanel);
  uint16_t accent=i==0?kBlue:(i==1?kGreen:(i==2?0xED89:(i==3?0xB34D:(i==4?0x7C9F:0x9D33))));
  int cx=x+kCardW/2,cy=y+25;tft.fillCircle(cx,cy,18,accent);
  tft.setTextDatum(MC_DATUM);tft.setTextFont(2);tft.setTextColor(TFT_WHITE,accent);
  const char *glyphs[6]={">","M","A","@","L","*"};tft.drawString(glyphs[i],cx,cy);
  tft.setTextFont(2);tft.setTextColor(kText,kPanel);tft.drawString(label,cx,y+53);
  tft.setTextFont(1);tft.setTextColor(kMuted,kPanel);tft.drawString(subtitle,cx,y+68);tft.setTextDatum(TL_DATUM);
}
void drawHome() {
  portalActive=false; page=Page::Home; clearView(); header("PK OS1");
  for(int i=0;i<6;i++) card(i,kHomeCards[i].label,kHomeCards[i].subtitle);footer(kVersion);
}
const char *pageTitle(Page target){
  switch(target){case Page::Songs:return "Canciones";case Page::Albums:return "Albumes";case Page::Artists:return "Artistas";case Page::Playlists:return "Playlists";default:return "Canciones";}
}
bool isLibraryPage(Page target){return target==Page::Songs||target==Page::Albums||target==Page::Artists||target==Page::Playlists;}
void drawLibrary(Page target) {
  page=target;libraryCategory=pageTitle(target);clearView();header(libraryCategory.c_str(),true);
  if(!sdReady||shomarLibraryScanning||shomarTrackCount==0){tft.setTextDatum(MC_DATUM);tft.setTextFont(2);tft.setTextColor(shomarLibraryScanning?kBlue:kWarning,kInk);tft.drawString(!sdReady?"microSD no disponible":shomarLibraryScanning?"Analizando biblioteca...":"No hay canciones compatibles",120,155);tft.setTextDatum(TL_DATUM);footer("MP3 y WAV");return;}
  for(int row=0;row<5;row++){size_t index=libraryOffset+row;if(index>=shomarTrackCount)break;TrackInfo &track=shomarTracks[index];int y=46+row*49;tft.fillRoundRect(8,y,224,43,9,kPanel);
    String primary=track.title,secondary=track.artist+" - "+track.album;if(libraryCategory=="Albumes"){primary=track.album;secondary=track.title;}else if(libraryCategory=="Artistas"){primary=track.artist;secondary=track.title;}else if(libraryCategory=="Playlists"){primary="Toda la musica";secondary=track.title;}
    if(primary.length()>22)primary=primary.substring(0,21)+"…";if(secondary.length()>31)secondary=secondary.substring(0,30)+"…";
    text(primary,18,y+6,2,kText,kPanel);text(secondary,18,y+26,1,kMuted,kPanel);text(">",213,y+13,2,kBlue,kPanel);
  }footer("Pagina  "+String(libraryOffset+1)+"-"+String(min(libraryOffset+5,shomarTrackCount))+" / "+String(shomarTrackCount));
}
void drawNowPlaying() {
  page=Page::NowPlaying;clearView();header("Ahora suena",true);tft.fillRoundRect(45,51,150,150,18,kPanel);
  tft.setTextDatum(MC_DATUM);tft.setTextColor(kBlue,kPanel);tft.setTextFont(4);tft.drawString("S",120,126);
  String title=shomarCurrentTrack>=0?shomarTracks[shomarCurrentTrack].title:"Sin reproduccion";if(title.length()>25)title=title.substring(0,24)+"…";
  tft.setTextColor(kText,kInk);tft.setTextFont(2);tft.drawString(title,120,219);tft.setTextColor(kMuted,kInk);tft.setTextFont(1);tft.drawString(shomarCurrentTrack>=0?shomarTracks[shomarCurrentTrack].artist:"Selecciona una cancion",120,239);
  uint16_t progress=musicProgressPermille();tft.fillRoundRect(25,257,190,5,2,kPanel);tft.fillRoundRect(25,257,(190*progress)/1000,5,2,kBlue);
  tft.fillCircle(55,282,20,kPanel);tft.fillCircle(120,282,25,kBlue);tft.fillCircle(185,282,20,kPanel);tft.setTextFont(2);tft.setTextColor(kText,kPanel);tft.drawString("<<",55,282);tft.drawString(">>",185,282);tft.setTextFont(4);tft.setTextColor(TFT_WHITE,kBlue);tft.drawString(shomarPaused?">":"||",120,282);tft.setTextDatum(TL_DATUM);
}
void drawSettings() {
  page=Page::Settings; clearView(); header("Ajustes",true);
  for(int i=0;i<6;i++) card(i,kSettingsCards[i].label,kSettingsCards[i].subtitle); footer(kVersion);
}
void drawDiagnostics() {
  page=Page::Diagnostics;clearView();header("Diagnostico",true);tft.fillRoundRect(10,50,220,230,12,kPanel);
  text("PK OS1",24,65,4,kText,kPanel);text(kVersion,24,95,2,kMuted,kPanel);
  text("Heap: "+String(ESP.getFreeHeap()/1024)+" KB",24,132,2,kText,kPanel);
  text("microSD: "+String(sdReady?String(sdTotalBytes/(1024*1024))+" MB":"no detectada"),24,164,2,kText,kPanel);
  text("Wi-Fi: "+String(WiFi.status()==WL_CONNECTED?"conectado":"desconectado"),24,196,2,kText,kPanel);
  text("Bluetooth: "+String(bluetoothReady?"visible":"apagado"),24,228,2,kText,kPanel);
  text("ILI9341 + XPT2046",24,258,1,kMuted,kPanel);footer("Regresar: esquina superior");
}
void drawInfo(const char *title,const char *line1,const char *line2,const char *line3) {
  page=Page::Diagnostics;clearView();header(title,true);tft.fillRoundRect(10,55,220,190,12,kPanel);
  text(line1,24,79,2,kText,kPanel);text(line2,24,126,2,kText,kPanel);text(line3,24,173,2,kMuted,kPanel);footer("Regresar a Ajustes");
}
void drawWifiPortal() {
  page=Page::WifiPortal;clearView();header("Configurar Wi-Fi",true);tft.fillRoundRect(10,52,220,225,12,kPanel);
  text("1. Abre Wi-Fi",24,72,2,kText,kPanel);text("2. PKOS1-Setup",24,112,2,kText,kPanel);
  text("3. Clave: pkos1setup",24,152,2,kText,kPanel);text("4. Abre 192.168.4.1",24,192,2,kText,kPanel);
  text("Esperando configuracion...",24,239,1,kBlue,kPanel);footer("Regresar cancela el portal");
}
void drawBluetooth() {
  page=Page::Bluetooth;clearView();header("Bluetooth",true);tft.fillRoundRect(10,56,220,205,14,kPanel);
  tft.setTextDatum(MC_DATUM);tft.fillCircle(120,105,34,kBlue);tft.setTextFont(4);tft.setTextColor(TFT_WHITE,kBlue);tft.drawString("B",120,105);
  tft.setTextFont(4);tft.setTextColor(kText,kPanel);tft.drawString(bluetoothReady?"Visible":"No disponible",120,164);
  tft.setTextFont(2);tft.drawString("PK OS1",120,201);tft.setTextFont(1);tft.setTextColor(kMuted,kPanel);tft.drawString("SPP; A2DP no disponible",120,233);
  tft.setTextDatum(TL_DATUM);footer("Regresar: esquina superior");
}

bool isAudioFile(const char *name) { String s(name); s.toLowerCase(); return s.endsWith(".mp3")||s.endsWith(".wav"); }
void countTracks(File dir,int depth=0) {
  if(!dir||depth>5||(int32_t)(millis()-libraryScanDeadline)>=0)return;
  for(File item=dir.openNextFile();item;item=dir.openNextFile()) {
    if((int32_t)(millis()-libraryScanDeadline)>=0){item.close();return;}
    String path=item.path();
    if(path==kSystemDir||path.startsWith(String(kSystemDir)+"/")){item.close();continue;}
    if(item.isDirectory())countTracks(item,depth+1); else if(isAudioFile(item.name()))trackCount++;
    item.close();
  }
}
void prepareSystemStorage() {
  if(!SD.exists(kSystemDir)&&!SD.mkdir(kSystemDir))Serial.println("SD_SYSTEM mkdir_failed");
  if(!SD.exists(kSystemInfo)){
    File info=SD.open(kSystemInfo,FILE_WRITE);
    if(info){info.println("SHOMAR_OS_STORAGE=1");info.println("FORMAT_VERSION=1");info.close();}
  }
  const char*dirs[]={"/PKOS1","/System","/System/icons","/System/fonts","/System/themes","/Music","/Music/Artwork","/Music/Playlists","/Recordings","/Instruments","/User"};
  for(const char*dir:dirs)if(!SD.exists(dir)){bool ok=SD.mkdir(dir);Serial.printf("[SD] mkdir %s=%d\n",dir,ok);}
}
void initSd() {
  SD.end();sdReady=false;trackCount=0;shomarTrackCount=0;
  pinMode(TFT_CS,OUTPUT);digitalWrite(TFT_CS,HIGH);pinMode(TOUCH_CS,OUTPUT);digitalWrite(TOUCH_CS,HIGH);
  pinMode(kSdCs,OUTPUT);digitalWrite(kSdCs,HIGH);sdSpi.begin(kSdSck,kSdMiso,kSdMosi,kSdCs);
  const uint32_t frequencies[]={1000000,400000};
  for(uint32_t frequency:frequencies){
    sdReady=SD.begin(kSdCs,sdSpi,frequency,"/sd",12,false);
    Serial.printf("SD_MOUNT frequency=%u result=%d\n",frequency,sdReady);
    if(sdReady)break;
    SD.end();delay(120);
  }
  if(sdReady){
    sdTotalBytes=SD.totalBytes();prepareSystemStorage();libraryScanDeadline=millis()+2500;
    musicStartLibraryScan();
    Serial.printf("SD_READY type=%u total=%llu scan=background\n",SD.cardType(),sdTotalBytes);
  }
  lastSdRetry=millis();
}
const char *wifiStateText(){switch(wifiState){case WifiState::Connecting:return "conectando";case WifiState::Connected:return "conectado";case WifiState::Error:return "error";default:return "desconectado";}}
void beginWifiConnection(const String &ssid,const String &pass,bool saveOnSuccess){
  if(ssid.isEmpty())return;pendingSsid=ssid;pendingPassword=pass;saveWifiWhenConnected=saveOnSuccess;
  WiFi.mode(WIFI_STA);WiFi.setAutoReconnect(true);WiFi.persistent(true);WiFi.begin(ssid.c_str(),pass.c_str());wifiState=WifiState::Connecting;wifiConnectStarted=millis();
  Serial.printf("[WIFI] connecting ssid=%s heap=%u\n",ssid.c_str(),ESP.getFreeHeap());
}
void connectSavedWifi(uint32_t timeoutMs=0) {
  (void)timeoutMs;prefs.begin("shomar-net",false);String ssid=prefs.isKey("ssid")?prefs.getString("ssid",""):"";String pass=prefs.isKey("password")?prefs.getString("password",""):"";prefs.end();
  if(!ssid.isEmpty())beginWifiConnection(ssid,pass,false);
}
void serviceWifi(){
  wl_status_t status=WiFi.status();
  if(status==WL_CONNECTED&&wifiState!=WifiState::Connected){
    wifiState=WifiState::Connected;Serial.printf("[WIFI] connected ip=%s heap=%u\n",WiFi.localIP().toString().c_str(),ESP.getFreeHeap());
    if(saveWifiWhenConnected){prefs.begin("shomar-net",false);prefs.putString("ssid",pendingSsid);prefs.putString("password",pendingPassword);prefs.end();saveWifiWhenConnected=false;}
  }else if(wifiState==WifiState::Connecting&&millis()-wifiConnectStarted>15000){
    wifiState=WifiState::Error;saveWifiWhenConnected=false;WiFi.disconnect(false,false);Serial.printf("[WIFI] connection timeout status=%d\n",status);
  }else if(wifiState==WifiState::Connected&&status!=WL_CONNECTED){wifiState=WifiState::Connecting;wifiConnectStarted=millis();Serial.println("[WIFI] reconnecting");}
}
String wifiForm() {
  String options;int n=WiFi.scanComplete();
  for(int i=0;i<n&&i<15;i++){String s=WiFi.SSID(i);s.replace("&","&amp;");s.replace("<","&lt;");options+="<option value=\""+s+"\">"+s+" ("+String(WiFi.RSSI(i))+" dBm)</option>";}
  return "<!doctype html><meta name=viewport content='width=device-width'><style>body{font-family:-apple-system;background:#080108;color:#fff4fa;max-width:420px;margin:40px auto;padding:20px}select,input,button{box-sizing:border-box;width:100%;padding:14px;margin:8px 0;border-radius:10px;border:1px solid #ff57b2;background:#2d0b20;color:white}button{background:#e91e8b;border:0;font-weight:600}</style><h1>PK OS1</h1><p>Selecciona Wi-Fi 2.4 GHz.</p><form action='/save' method='post'><select name='ssid'>"+options+"</select><input name='ssid_manual' placeholder='O escribe el nombre de red'><input name='password' type='password' placeholder='Contrasena'><button>Guardar y conectar</button></form>";
}
void startWifiPortal() {
  WiFi.mode(WIFI_AP_STA);WiFi.softAP("PKOS1-Setup","pkos1setup");WiFi.scanNetworks(true,true);dnsServer.start(53,"*",WiFi.softAPIP());
  webServer.on("/",[]{webServer.send(200,"text/html; charset=utf-8",wifiForm());});
  webServer.on("/save",HTTP_POST,[]{pendingSsid=webServer.arg("ssid_manual");if(pendingSsid.isEmpty())pendingSsid=webServer.arg("ssid");pendingPassword=webServer.arg("password");webServer.send(200,"text/html","<h2>Conectando</h2><p>La red se guardara cuando la conexion sea correcta.</p>");portalSavePending=!pendingSsid.isEmpty();});
  webServer.onNotFound([]{webServer.sendHeader("Location","/",true);webServer.send(302,"text/plain","");});
  webServer.begin(); portalActive=true; drawWifiPortal();
}
void stopWifiPortal(){portalActive=false;dnsServer.stop();webServer.stop();WiFi.softAPdisconnect(true);}
void saveAndConnectWifi() {
  portalSavePending=false;stopWifiPortal();beginWifiConnection(pendingSsid,pendingPassword,true);clearView();header("Conectando",true);text("Red: "+pendingSsid,18,95);text("Puedes seguir usando",18,145,2,kMuted);text("el sistema",18,170,2,kMuted);
}
void initBluetooth(){if(!bluetoothReady){if(WiFi.getMode()!=WIFI_OFF){WiFi.disconnect(false,false);WiFi.mode(WIFI_OFF);delay(180);}if(ESP.getFreeHeap()<100000){Serial.printf("[BT] deferred low_heap=%u\n",ESP.getFreeHeap());}else bluetoothReady=serialBt.begin("PK OS1");}drawBluetooth();}
void leaveBluetooth(){if(bluetoothReady){serialBt.end();bluetoothReady=false;delay(100);}connectSavedWifi();}
void initTouch() {
  pinMode(kTouchIrq, INPUT);
  tft.setTouch(const_cast<uint16_t *>(kTouchCalibration));
  Serial.printf("TOUCH_READY cs=%d irq=%d irq_idle=%d cal=%u,%u,%u,%u,%u\n",TOUCH_CS,kTouchIrq,
    digitalRead(kTouchIrq),kTouchCalibration[0],kTouchCalibration[1],kTouchCalibration[2],kTouchCalibration[3],kTouchCalibration[4]);
}
void displaySelfTest() {
  const uint16_t colors[] = {TFT_RED, TFT_GREEN, TFT_BLUE, TFT_BLACK};
  for (uint16_t color : colors) { tft.fillScreen(color); delay(180); }
  tft.fillScreen(kInk); tft.drawRect(0,0,tft.width(),tft.height(),TFT_WHITE);
  tft.drawFastVLine(119,0,320,0x294A);tft.drawFastHLine(0,159,240,0x294A);
  tft.setTextDatum(MC_DATUM); tft.setTextColor(kText,kInk); tft.setTextFont(2);
  tft.drawString("240 x 320 VERTICAL",120,139);
  tft.setTextFont(1);tft.setTextColor(kMuted,kInk);tft.drawString("Prueba de pantalla PK OS1",120,180);
  delay(900); tft.setTextDatum(TL_DATUM);
}
void drawSplash(){clearView();tft.pushImage(56,45,PKOS_LOGO_WIDTH,PKOS_LOGO_HEIGHT,pkos_logo_rgb565);tft.setTextDatum(MC_DATUM);tft.setTextFont(4);tft.setTextColor(kText,kInk);tft.drawString("PK OS1",120,206);tft.setTextFont(1);tft.setTextColor(kMuted,kInk);tft.drawString(kVersion,120,247);tft.setTextDatum(TL_DATUM);delay(1200);}
void drawUpdateProgress(const char *stage,uint8_t percent){
  clearView();tft.pushImage(56,18,PKOS_LOGO_WIDTH,PKOS_LOGO_HEIGHT,pkos_logo_rgb565);
  tft.setTextDatum(MC_DATUM);tft.setTextFont(4);tft.setTextColor(kText,kInk);tft.drawString("Actualizando",120,151);tft.drawString("PK OS1",120,180);
  tft.setTextFont(2);tft.setTextColor(kMuted,kInk);tft.drawString(stage,120,219);
  tft.fillRoundRect(20,250,200,9,4,kPanel);tft.fillRoundRect(20,250,(200*percent)/100,9,4,kBlue);
  tft.setTextFont(1);tft.drawString(String(percent)+"%  No desconectes",120,282);tft.setTextDatum(TL_DATUM);
}
int cardAt(uint16_t x,uint16_t y){for(int i=0;i<6;i++){int c=i%2,r=i/2;if(x>=kCardX[c]&&x<kCardX[c]+kCardW&&y>=kCardY[r]&&y<kCardY[r]+kCardH)return i;}return -1;}
void renderPage(Page target){
  switch(target){
    case Page::Home:drawHome();break;case Page::Songs:case Page::Albums:case Page::Artists:case Page::Playlists:drawLibrary(target);break;
    case Page::NowPlaying:drawNowPlaying();break;case Page::Settings:drawSettings();break;case Page::Diagnostics:drawDiagnostics();break;
    case Page::WifiPortal:drawWifiPortal();break;case Page::Bluetooth:drawBluetooth();break;
  }
}
void rememberPage(){if(navigationDepth<10)navigationHistory[navigationDepth++]=page;else{for(int i=1;i<10;i++)navigationHistory[i-1]=navigationHistory[i];navigationHistory[9]=page;}}
void navigateTo(Page target){rememberPage();renderPage(target);}
void navigateBack(){
  if(portalActive)stopWifiPortal();
  if(page==Page::Bluetooth)leaveBluetooth();
  if(navigationDepth==0){drawHome();return;}
  renderPage(navigationHistory[--navigationDepth]);
}
void handleTouch(uint16_t x,uint16_t y) {
  if(x<64&&y<56&&page!=Page::Home){Serial.println("[NAV] back");navigateBack();return;}
  if(page==Page::NowPlaying){if(y>=258&&y<305){if(x<85)musicPrevious();else if(x<155)musicTogglePause();else musicNext();drawNowPlaying();}return;}
  if(isLibraryPage(page)){
    if(y>=46&&y<291){size_t index=libraryOffset+(y-46)/49;if(index<shomarTrackCount&&musicPlay(index))navigateTo(Page::NowPlaying);}return;
  }
  // Only Home and Settings own the icon grid. Other pages ignore body taps.
  if(page!=Page::Home&&page!=Page::Settings)return;
  int i=cardAt(x,y);if(i<0)return;Action action=page==Page::Home?kHomeCards[i].action:kSettingsCards[i].action;
  Serial.printf("[NAV] page=%u icon=%d action=%u\n",(unsigned)page,i,(unsigned)action);
  switch(action){
    case Action::Continue:navigateTo(Page::NowPlaying);break;case Action::Songs:libraryOffset=0;navigateTo(Page::Songs);break;
    case Action::Albums:libraryOffset=0;navigateTo(Page::Albums);break;case Action::Artists:libraryOffset=0;navigateTo(Page::Artists);break;
    case Action::Playlists:libraryOffset=0;navigateTo(Page::Playlists);break;case Action::Settings:navigateTo(Page::Settings);break;
    case Action::Wifi:rememberPage();startWifiPortal();break;case Action::Bluetooth:rememberPage();initBluetooth();break;
    case Action::Audio:rememberPage();drawInfo("Audio","Salida: altavoz interno","DAC GPIO 26 / volumen 72%","MP3 y WAV habilitados");break;
    case Action::Display:rememberPage();drawInfo("Pantalla","Resolucion: 240 x 320","Orientacion vertical","ILI9341_2 / brillo fijo");break;
    case Action::Update:rememberPage();drawInfo("Actualizar","PK OS1 - Beta 1.0.0","Sistema instalado correctamente","USB disponible como rescate");break;
    case Action::Diagnostics:navigateTo(Page::Diagnostics);break;
  }
}
}

void setup(){
  Serial.begin(115200);Serial.printf("[BOOT] reset_reason=%d heap=%u\n",esp_reset_reason(),ESP.getFreeHeap());pinMode(TFT_BL,OUTPUT);digitalWrite(TFT_BL,HIGH);tft.init();tft.setRotation(kDisplayRotation);tft.setSwapBytes(true);tft.fillScreen(TFT_BLACK);delay(50);
  Serial.printf("DISPLAY_READY width=%d height=%d driver=ILI9341_2 rotation=%u\n",tft.width(),tft.height(),kDisplayRotation);
  // La prueba de colores queda reservada al modo de desarrollo (BOOT pulsado).
  pinMode(0,INPUT_PULLUP);if(digitalRead(0)==LOW)displaySelfTest();drawSplash();
  prefs.begin("shomar-system",false);String installedVersion=prefs.isKey("version")?prefs.getString("version",""):"";bool installing=installedVersion!=kVersion;prefs.end();
  if(installing){drawUpdateProgress("Preparando componentes",15);delay(350);}initTouch();
  if(installing){drawUpdateProgress("Configurando almacenamiento",42);delay(350);}initSd();
  if(installing){drawUpdateProgress("Configurando conectividad",68);delay(350);}connectSavedWifi();
  if(installing){drawUpdateProgress("Finalizando instalacion",100);prefs.begin("shomar-system",false);prefs.putString("version",kVersion);prefs.end();delay(900);}
  drawHome();
  Serial.printf("PK OS1 %s; display=%dx%d; heap=%u; sd=%d; library_scan=%s; wifi=%d\n",kVersion,tft.width(),tft.height(),ESP.getFreeHeap(),sdReady,shomarLibraryScanning?"active":"idle",WiFi.status());
}
void loop(){
  uint32_t heap=ESP.getFreeHeap();if(heap<minimumHeap){minimumHeap=heap;if(minimumHeap<90000)Serial.printf("[MEM] low_heap=%u largest=%u\n",minimumHeap,heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));}
  musicLoop();
  serviceWifi();
  if(!sdReady&&millis()-lastSdRetry>5000){Serial.println("SD_RETRY");initSd();if(sdReady)drawHome();}
  if(portalActive){dnsServer.processNextRequest();webServer.handleClient();if(portalSavePending){delay(200);saveAndConnectWifi();}}
  bool pressed=digitalRead(kTouchIrq)==LOW;
  if(pressed&&!touchDown){uint16_t x=0,y=0;if(tft.getTouch(&x,&y,150)){touchDown=true;touchStartX=x;touchStartY=y;Serial.printf("TOUCH_ACTION x=%u y=%u page=%u\n",x,y,(unsigned)page);handleTouch(x,y);}}
  else if(!pressed&&touchDown){touchDown=false;Serial.println("TOUCH_RELEASE");}
  delay(8);
}
