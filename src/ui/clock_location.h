#pragma once
#include <HTTPClient.h>
#include "ui_language.h"
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
void releaseSceneForNetwork();
void restoreSceneAfterNetwork();
namespace ClockLocation {
struct Place { String name, region, zone; float lat=0, lon=0; };
static Place saved, results[3];
static String query, status="City in Latin letters";
static int count=0;
static bool choosing=false;
static bool searched=false;
static String weatherCity, weatherStatus="Choose LOCATION for weather";
static float temperature=0;
struct ForecastDay {String date; float low=0, high=0; int code=0;};
static ForecastDay forecastDays[2];
static bool forecastValid=false;
static String skyLabel(int c){return UiLanguage::text(c>=95?"Storm":((c>=71&&c<=77)||c==85||c==86)?"Snow":c>=51?"Rain":c>=45?"Fog":c>=1?"Cloudy":"Clear");}
static uint32_t lastAttempt=0,lastSuccess=0;
static volatile bool fetching=false,ready=false;
static int fetchedCode=0,fetchedOffset=0;
static float fetchedTemperature=0;
static bool fetchOK=false;
static String fetchError, dataTime, fetchedTime;
static float taskLat=0,taskLon=0;
static uint8_t provider=0;
static String keys[4], keyInput;
static bool keyUpper=false;
static const char* providerName(){const char* n[]={"Open-Meteo","WeatherAPI","OpenWeather","Yandex"};return n[provider];}
static void selectProvider(int dir){
 provider=(provider+4+dir)%4;
 Preferences p;p.begin("pig-place",false);p.putUChar("provider",provider);p.end();
 forecastValid=false;LiveWeather::valid=false;fetchOK=false;dataTime="";lastAttempt=lastSuccess=0;weatherStatus=String(providerName())+" selected";
}
static void saveKey(){keys[provider]=keyInput;Preferences p;p.begin("pig-place",false);p.putString((String("key")+provider).c_str(),keyInput);p.end();lastAttempt=0;weatherStatus="Key saved";}
static void epochTime(time_t stamp,int offset){struct tm tm;stamp+=offset;gmtime_r(&stamp,&tm);char b[24];strftime(b,sizeof(b),"%Y-%m-%dT%H:%M",&tm);fetchedTime=b;}
static int waCode(int c){
 if(c==1000)return 0;if(c==1003)return 1;if(c==1006)return 2;if(c==1009)return 3;
 if(c==1087||c==1273||c==1276||c==1279||c==1282)return 95;
 if(c==1066||c==1069||c==1114||c==1117||c==1204||c==1207||(c>=1210&&c<=1237)||(c>=1249&&c<=1264))return 73;
 if(c==1063||c==1072||(c>=1150&&c<=1201)||(c>=1240&&c<=1246))return 63;
 return 45;
}

static void fetchWeather(void*){
 WiFiClientSecure client;client.setInsecure();client.setHandshakeTimeout(8);
 HTTPClient http;http.setConnectTimeout(6000);http.setTimeout(6000);http.useHTTP10(true);
 String coords="latitude="+String(taskLat,5)+"&longitude="+String(taskLon,5);
 String url;
 if(provider==0)url="https://api.open-meteo.com/v1/forecast?"+coords+"&current=temperature_2m,weather_code&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=auto&forecast_days=3";
 if(provider==1)url="https://api.weatherapi.com/v1/current.json?key="+keys[1]+"&q="+String(taskLat,5)+","+String(taskLon,5)+"&aqi=no";
 if(provider==2)url="https://api.openweathermap.org/data/2.5/weather?lat="+String(taskLat,5)+"&lon="+String(taskLon,5)+"&units=metric&appid="+keys[2];
 if(provider==3)url="https://api.weather.yandex.ru/graphql/query";
 fetchOK=false;forecastValid=false;fetchError="Weather connection failed";
 if(http.begin(client,url)){
 int response;
 if(provider==3){
  http.addHeader("X-Yandex-Weather-Key",keys[3]);http.addHeader("Content-Type","application/json");
  String body="{\"query\":\"{ serverTime weatherByPoint(request: { lat: "+String(taskLat,5)+", lon: "+String(taskLon,5)+" }) { now { temperature condition } } }\"}";
  response=http.POST(body);
 }else response=http.GET();
 if(response==200){
  JsonDocument filter;
  if(provider==0){filter["current"]["time"]=true;filter["current"]["temperature_2m"]=true;filter["current"]["weather_code"]=true;filter["utc_offset_seconds"]=true;filter["daily"]=true;}
  if(provider==1){filter["current"]["temp_c"]=true;filter["current"]["condition"]["code"]=true;filter["current"]["last_updated_epoch"]=true;filter["location"]["localtime"]=true;filter["location"]["localtime_epoch"]=true;}
  if(provider==2){filter["main"]["temp"]=true;filter["weather"][0]["id"]=true;filter["timezone"]=true;filter["dt"]=true;}
  if(provider==3){filter["data"]["serverTime"]=true;filter["data"]["weatherByPoint"]["now"]=true;filter["errors"]=true;}
  JsonDocument doc;
  if(!deserializeJson(doc,http.getStream(),DeserializationOption::Filter(filter))){
   if(provider==0&&!doc["current"]["weather_code"].isNull()&&!doc["current"]["temperature_2m"].isNull()){
    fetchedTime=doc["current"]["time"].as<String>();fetchedCode=doc["current"]["weather_code"];fetchedTemperature=doc["current"]["temperature_2m"];fetchedOffset=doc["utc_offset_seconds"];fetchOK=true;
    if(doc["daily"]["time"].size()>=3){
     forecastValid=true;
     for(int i=0;i<2;i++){auto& d=forecastDays[i];int j=i+1;
      if(doc["daily"]["temperature_2m_min"][j].isNull()||doc["daily"]["temperature_2m_max"][j].isNull()||doc["daily"]["weather_code"][j].isNull()){forecastValid=false;break;}
      d.date=doc["daily"]["time"][j].as<String>();d.low=doc["daily"]["temperature_2m_min"][j];d.high=doc["daily"]["temperature_2m_max"][j];d.code=doc["daily"]["weather_code"][j];
     }
    }
   }
   if(provider==1&&!doc["current"]["temp_c"].isNull()&&!doc["current"]["condition"]["code"].isNull()){
    fetchedTemperature=doc["current"]["temp_c"];fetchedCode=waCode(doc["current"]["condition"]["code"]);
    String local=doc["location"]["localtime"].as<String>();int yy,mm,dd,hh,mi;
    if(sscanf(local.c_str(),"%d-%d-%d %d:%d",&yy,&mm,&dd,&hh,&mi)==5){
     struct tm civil={};civil.tm_year=yy-1900;civil.tm_mon=mm-1;civil.tm_mday=dd;civil.tm_hour=hh;civil.tm_min=mi;
     time_t epoch=doc["location"]["localtime_epoch"].as<time_t>();
     // mktime uses the current zone; gmtime permits recovering the civil/UTC difference without changing TZ.
     struct tm utc;gmtime_r(&epoch,&utc);time_t u=mktime(&utc),l=mktime(&civil);fetchedOffset=int(l-u);fetchedOffset=int(round(fetchedOffset/900.0))*900;
     epochTime(doc["current"]["last_updated_epoch"].as<time_t>(),fetchedOffset);fetchOK=true;
    }
   }
   if(provider==2&&!doc["main"]["temp"].isNull()&&!doc["weather"][0]["id"].isNull()){
    fetchedTemperature=doc["main"]["temp"];int c=doc["weather"][0]["id"];
    fetchedCode=c<300?95:c<600?63:c<700?73:c<800?45:c==800?0:3;fetchedOffset=doc["timezone"];epochTime(doc["dt"].as<time_t>(),fetchedOffset);fetchOK=true;
   }
   if(provider==3&&doc["errors"].isNull()){
    JsonVariant v=doc["data"]["weatherByPoint"]["now"];
    if(!v["temperature"].isNull()&&!v["condition"].isNull()){
     fetchedTemperature=v["temperature"];String c=v["condition"].as<String>();
     fetchedCode=c.indexOf("THUNDER")>=0?95:(c.indexOf("SNOW")>=0||c=="SLEET"||c=="HAIL")?73:(c.indexOf("RAIN")>=0||c=="SHOWERS")?63:c=="CLEAR"?0:3;
     // Yandex serverTime is not the city's timezone. Preserve the configured city/manual zone.
     fetchedOffset=2147483647;fetchedTime=doc["data"]["serverTime"].as<String>();fetchOK=true;
    }
   }
  }
  if(!fetchOK)fetchError="Invalid reply / key or API access";
 }else fetchError=response<0?String("Weather: ")+HTTPClient::errorToString(response):String("Weather HTTP ")+response;
 }

 http.end();client.stop();ready=true;
}
static String weatherLabel(){
 if(!LiveWeather::enabled)return "Game weather / season cycle";
 if(!LiveWeather::valid)return weatherStatus;
 int c=LiveWeather::code;const char* sky=c>=95?"Storm":c>=71&&c<=77?"Snow":c==85||c==86?"Snow":c>=51?"Rain":c>=45?"Fog":c>=1?"Cloudy":"Clear";
 return saved.name.substring(0,16)+" "+String(temperature,0)+"C "+sky+(fetchOK?"":" *");
}
static void refresh(){if(fetching)return;lastAttempt=0;weatherStatus="Refresh requested";}
static String weatherDetail(){
 if(fetching)return String("Updating ")+providerName()+"...";
 if(!fetchOK)return weatherStatus;
 return String(providerName())+" "+dataTime.substring(11,16)+" / "+String((millis()-lastSuccess)/60000)+"m ago";
}
static void updateWeather(){
 if(ready){ready=false;fetching=false;
  if(fetchOK){dataTime=fetchedTime;LiveWeather::code=fetchedCode;temperature=fetchedTemperature;LiveWeather::temperature=fetchedTemperature;LiveWeather::valid=true;lastSuccess=millis();weatherStatus=String(providerName())+" updated";
   // Preserve minutes for cities with half-hour / quarter-hour offsets.
   if(fetchedOffset!=2147483647){char z[32];int off=fetchedOffset;snprintf(z,sizeof(z),"UTC%s%d:%02d",off>=0?"-":"+",abs(off)/3600,(abs(off)%3600)/60);setenv("TZ",z,1);tzset();}
  }else weatherStatus=fetchError;
 }
 if(fetching)return;
 if(saved.name.isEmpty()){weatherStatus="Choose LOCATION for weather";return;}
 if(WiFi.status()!=WL_CONNECTED){weatherStatus="Weather needs Wi-Fi / CONNECT";return;}
 LiveWeather::southern=saved.lat<0;
 if(weatherCity!=saved.name){weatherCity=saved.name;LiveWeather::valid=false;lastAttempt=lastSuccess=0;}
 if(provider&&keys[provider].isEmpty()){weatherStatus=String(providerName())+": set API KEY";return;}
 uint32_t now=millis();if(lastAttempt&&now-lastAttempt<(fetchOK?(provider==3?7200000u:900000u):60000u))return;
 taskLat=saved.lat;taskLon=saved.lon;lastAttempt=now;fetching=true;weatherStatus=String("Updating ")+providerName()+"...";
 // TLS needs a large contiguous block. Drawing buffers are recreated only
 // after the synchronous request has released its client and JSON objects.
 releaseSceneForNetwork();
 fetchWeather(nullptr);
 restoreSceneAfterNetwork();
}

static void begin(){Preferences p;p.begin("pig-place",true);saved.name=p.getString("name","");saved.region=p.getString("region","");saved.zone=p.getString("zone","");saved.lat=p.getFloat("lat",0);saved.lon=p.getFloat("lon",0);provider=p.getUChar("provider",0);if(provider>3)provider=0;for(int i=1;i<4;i++)keys[i]=p.getString((String("key")+i).c_str(),"");p.end();}
static void choose(int i){if(i<0||i>=count)return;saved=results[i];Preferences p;p.begin("pig-place",false);p.putString("name",saved.name);p.putString("region",saved.region);p.putString("zone",saved.zone);p.putFloat("lat",saved.lat);p.putFloat("lon",saved.lon);p.end();choosing=false;status="Saved: "+saved.name;IdleClock::lastDraw=0;}
static void search(){
 count=0;choosing=false;searched=true;
 if(WiFi.status()!=WL_CONNECTED){status="Connect Wi-Fi in CONNECT";return;}
 if(query.length()<(PigNews::language?4:2)){status="Enter at least 2 letters";return;}
 String encoded;const char* hex="0123456789ABCDEF";for(size_t i=0;i<query.length();i++){uint8_t ch=query[i];if(isalnum(ch))encoded+=char(ch);else{encoded+='%';encoded+=hex[ch>>4];encoded+=hex[ch&15];}}
 releaseSceneForNetwork();
 struct Restore {~Restore(){restoreSceneAfterNetwork();}} restore;
 WiFiClientSecure client;client.setInsecure();client.setHandshakeTimeout(12);HTTPClient http;http.setConnectTimeout(10000);http.setTimeout(12000);
 if(!http.begin(client,String("https://geocoding-api.open-meteo.com/v1/search?count=3&language=")+(PigNews::language?"ru":"en")+"&name="+encoded)){status="Search unavailable. Retry";return;}
 http.useHTTP10(true);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
 int code=http.GET();if(code<0){http.end();client.stop();delay(50);http.begin(client,String("https://geocoding-api.open-meteo.com/v1/search?count=3&language=")+(PigNews::language?"ru":"en")+"&name="+encoded);http.useHTTP10(true);code=http.GET();}if(code!=200){http.end();status=code<0?String("Wi-Fi/TLS: ")+HTTPClient::errorToString(code):String("Server error ")+code;return;}
 JsonDocument filter;for(const char* key:{"name","country_code","admin1","timezone","latitude","longitude"})filter["results"][0][key]=true;
 JsonDocument doc;auto err=deserializeJson(doc,http.getStream(),DeserializationOption::Filter(filter));http.end();if(err){status="Invalid reply. Try again";return;}
 for(JsonObject v:doc["results"].as<JsonArray>()){if(count==3)break;auto& r=results[count++];r.name=v["name"].as<String>();r.region=v["country_code"].as<String>()+" "+v["admin1"].as<String>();r.zone=v["timezone"].as<String>();r.lat=v["latitude"].as<float>();r.lon=v["longitude"].as<float>();}
 choosing=count>0;status=count?"Select your city":"No cities found. Try again";
}
}
