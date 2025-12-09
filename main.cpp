#include <WiFiManager.h>
#include <ArduinoOTA.h>
#include "AudioOutputI2SNoDAC.h"
#include "AudioFileSourceHTTPStream.h"
#include "AudioGeneratorMP3.h"

AudioOutputI2SNoDAC *out;
AudioFileSourceHTTPStream *file;
AudioGeneratorMP3 *mp3;

void setup()
{
  // Pyroelectric ("Passive") InfraRed Sensor
  pinMode(D0, INPUT);
  // Control audio
  pinMode(D1, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  // Blink while not online
  tone(LED_BUILTIN, 1);

  WiFi.mode(WIFI_STA);
  WiFiManager wm;
  //   wm.resetSettings();
  // Auto-exit after 30 seconds if no connection
  wm.setConfigPortalTimeout(30);
  // Try to connect to saved WiFi; if failed, start config portal
  if (!wm.autoConnect("WeMos-Config"))
    ESP.restart();

  ArduinoOTA.setHostname(HostName);
  ArduinoOTA.begin();

  noTone(LED_BUILTIN);
  digitalWrite(LED_BUILTIN, 0);
}

void loop()
{
  ArduinoOTA.handle();

  static String TextToSay = "";

  if (TextToSay == "")
  {
    {
      WiFiClientSecure secureClient;
      HTTPClient http;
      secureClient.setInsecure();
      http.begin(secureClient, "https://naas.isalman.dev/no");
      http.GET();
      TextToSay = http.getString();
      TextToSay = TextToSay.substring(TextToSay.indexOf("\":\"") + 3, TextToSay.lastIndexOf("\""));
      TextToSay.replace(" ", "%20");
      http.end();
    }
    digitalWrite(LED_BUILTIN, 1);
  }

  if (TextToSay && digitalRead(D0))
  {
    digitalWrite(LED_BUILTIN, 0);
    out = new AudioOutputI2SNoDAC();
    file = new AudioFileSourceHTTPStream(String("http://translate.google.com/translate_tts?ie=UTF-8&tl=en&client=tw-ob&q=" + TextToSay).c_str());
    file->useHTTP10();
    mp3 = new AudioGeneratorMP3();
    mp3->begin(file, out);
    digitalWrite(D1, 1);
    while (mp3->loop())
      ;
    digitalWrite(D1, 0);
    mp3->stop();
    TextToSay = "";
  }
}