#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <RTClib.h>
#include <esp_timer.h>
#include <math.h>
RTC_DS3231 rtc;
File logFile;
int64_t baseUs;
uint32_t baseUtc;
int64_t nextFlush;
void stopNode(const char *why) {
  Serial.println(why);
  if (logFile) logFile.close();
  while (true) delay(1000);
}
void setupStorage() {
  Serial.begin(115200);
  Wire.begin(8, 9);
  SPI.begin(12, 13, 11, 10);
  pinMode(15, OUTPUT);
  digitalWrite(15, HIGH);
  if (!rtc.begin()) stopNode("RTC missing");
  Serial.setTimeout(200);
  // Send a POSIX second over USB during the first eight seconds of boot.
  for (int i=0; i<80; ++i) {
    if (Serial.available()) {
      String line=Serial.readStringUntil('\n');
      line.trim();
      if (line.length()==10 && line.toInt()>=1704067200L) {
        rtc.adjust(DateTime((uint32_t)line.toInt()));
        break;
      }
    }
    delay(100);
  }
  if (rtc.lostPower()) stopNode("Set RTC in UTC over USB and restart");
  uint32_t old=rtc.now().unixtime();
  int64_t deadline=esp_timer_get_time()+1500000;
  do {
    baseUtc=rtc.now().unixtime();
    baseUs=esp_timer_get_time();
    if (baseUs>deadline) stopNode("RTC did not tick");
  } while (baseUtc==old);
  if (!SD.begin(10)) stopNode("SD mount failed");
  char path[24];
  for (unsigned i=0; i<100000; ++i) {
    snprintf(path,sizeof(path),"/run%05u.csv",i);
    if (!SD.exists(path)) {
      logFile=SD.open(path,FILE_WRITE);
      break;
    }
  }
  if (!logFile) stopNode("Cannot create run file");
  analogReadResolution(12);
}
uint64_t utcMs() {
  return uint64_t(baseUtc)*1000+(esp_timer_get_time()-baseUs)/1000;
}
void row(const char *line) {
  if (!logFile.println(line)) stopNode("SD write failed");
  if (esp_timer_get_time()>=nextFlush) {
    logFile.flush();
    if (logFile.getWriteError()) stopNode("SD flush failed");
    nextFlush=esp_timer_get_time()+1000000;
  }
}
void waitSlot(int64_t &next, int64_t period) {
  int64_t now=esp_timer_get_time();
  if (next==0) next=now;
  while (next<now-period) next+=period;
  while (next-esp_timer_get_time()>3000) delay(1);
  while (esp_timer_get_time()<next) delayMicroseconds(80);
  next+=period;
}
#include <Adafruit_BME280.h>
Adafruit_BME280 bme;
void initAir() {
  if (!bme.begin(0x76)) stopNode("Check BME280 address");
}
void setup() {
  setupStorage(); initAir();
  Serial1.begin(115200,SERIAL_8N1,16,17); Serial1.setTimeout(500);
  row("utc_ms,live_samples,events,peak_counts,rail_samples,temp_c,rh_pct,hpa,status");
}
void loop() {
  static int64_t slot=0; waitSlot(slot,1000000);
  while (Serial1.available()) Serial1.read();
  uint64_t start=utcMs();
  Serial1.write('B');
  String msg=Serial1.readStringUntil('\n');
  int samples=0,events=0,peak=0,rails=0;
  bool ok=sscanf(msg.c_str(),"%d,%d,%d,%d",&samples,&events,&peak,&rails)==4 && samples==62500;
  char line[180];
  snprintf(line,sizeof(line),"%llu,%d,%d,%d,%d,%.2f,%.2f,%.2f,%s",start,ok?samples:0,ok?events:0,peak,rails,bme.readTemperature(),bme.readHumidity(),bme.readPressure()/100,ok?(rails?"rail":"ok"):"capture_lost");
  row(line);
}
