#include "pig_news.h"
#include <Preferences.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

namespace PigNews {
uint8_t mode=0,language=0,source=0;
static String items[5], incoming[5], cityUsed, jobCity;
static volatile bool busy=false,done=false;
static uint8_t incomingCount=0,jobLanguage=0,jobSource=0;
static int incomingHttp=0;
static uint8_t count=0,pos=0,usedLanguage=255,usedSource=255;
static uint32_t attempt=0,success=0;
static int lastHttp=0;
static bool tried=false;
void begin(){Preferences p;p.begin("pig-news",true);mode=p.getUChar("mode",0)%2;language=p.getUChar("lang",0)%2;source=p.getUChar("source",0)%3;p.end();}
void save(){Preferences p;p.begin("pig-news",false);p.putUChar("mode",mode);p.putUChar("lang",language);p.putUChar("source",source);p.end();}
static String encode(const String& s){String out;const char* h="0123456789ABCDEF";for(unsigned char c:s){if(isalnum(c)&&c<128)out+=(char)c;else{out+='%';out+=h[c>>4];out+=h[c&15];}}return out;}
static String field(const String& s,const char* tag){String a=String("<")+tag;int start=s.indexOf(a);if(start<0)return "";start=s.indexOf('>',start);int end=s.indexOf(String("</")+tag+">",start);if(start<0||end<0)return "";String v=s.substring(start+1,end);v.replace("<![CDATA[","");v.replace("]]>","");v.replace("&amp;","&");v.replace("&quot;","\"");v.replace("&#39;","'");v.replace("&lt;","<");v.replace("&gt;",">");return v;}
static void fetchTask(void*){
 int lastHttp=0;
 String city=jobCity;uint8_t language=jobLanguage;

 {WiFiClientSecure client;client.setInsecure();client.setHandshakeTimeout(4);HTTPClient http;http.setConnectTimeout(3000);http.setTimeout(3000);http.useHTTP10(true);http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
 String url="https://www.bing.com/news/search?q="+encode(city)+"&format=rss"+(language?"&setlang=ru-RU&cc=ru":"&setlang=en-US&cc=us");
 if(jobSource==0)url="https://tass.ru/rss/v2.xml";else if(jobSource==1)url="https://ria.ru/export/rss2/archive/index.xml";
 if(http.begin(client,url)){
 http.addHeader("Accept-Encoding","identity");
 lastHttp=http.GET();
 if(lastHttp==200){
 auto* stream=http.getStreamPtr();String item,tail;bool inside=false;unsigned bytes=0;uint8_t found=0;uint32_t start=millis();
 while((http.connected()||stream->available())&&bytes<180000&&millis()-start<7000&&found<5){
 if(!stream->available()){delay(1);continue;}char c=stream->read();bytes++;if(bytes%256==0)delay(1);tail+=c;if(tail.length()>8)tail.remove(0,1);
 if(tail.endsWith("<item>")){inside=true;item="<item>";continue;}
 if(inside){if(item.length()<5000)item+=c;else{inside=false;item="";}if(tail.endsWith("</item>")){inside=false;String title=field(item,"title"),source=field(item,"News:Source"),date=field(item,"pubDate");if(source.isEmpty())source=field(item,"source");if(source.isEmpty())source=jobSource==0?"ТАСС (Россия)":jobSource==1?"РИА Новости (Россия)":"Bing News";if(title.length()&&date.length()){incoming[found++]=title+" | "+source+" | "+date;}item="";}}
 }
 if(found){incomingCount=found;}
 }}http.end();}
 incomingHttp=lastHttp;done=true;vTaskDelete(nullptr);
}
void update(const String& city){
 if(done){lastHttp=incomingHttp;if(incomingCount){count=incomingCount;pos=0;success=millis();for(int i=0;i<count;i++)items[i]=incoming[i];}done=false;busy=false;}
 if(busy)return;
 if(city!=cityUsed||usedLanguage!=language||usedSource!=source){cityUsed=city;usedLanguage=language;usedSource=source;count=pos=0;attempt=success=0;tried=false;lastHttp=0;}
 if(!mode||city.isEmpty()||WiFi.status()!=WL_CONNECTED)return;
 uint32_t now=millis();if(attempt&&now-attempt<(count?900000u:60000u))return;attempt=now;tried=true;lastHttp=0;
 jobCity=city;jobLanguage=language;jobSource=source;incomingCount=0;busy=true;
 if(xTaskCreate(fetchTask,"pig-news",8192,nullptr,1,nullptr)!=pdPASS){busy=false;lastHttp=-100;}
}
String next(){if(cityUsed.isEmpty())return language?"Выберите город в METEO":"Choose a city in METEO";if(WiFi.status()!=WL_CONNECTED)return language?"Нет Wi-Fi":"No Wi-Fi";if(!count||!success||millis()-success>3600000u){
 if(busy||!tried)return language?"Загружаю новости":"Loading news";
 if(lastHttp<0)return language?"Не удалось подключиться к выбранной ленте. Повтор через минуту":"Cannot connect to selected feed. Retry in a minute";
 if(lastHttp!=200)return (language?String("Ошибка новостей: "):String("News error: "))+String(lastHttp)+(language?". Повтор через минуту":". Retry in a minute");
 return language?"Лента пуста или не читается":"Feed empty or unreadable";
 }if(pos>=count)return language?"Новости прочитаны":"All headlines read";return items[pos++];}
// Word-wrapped UTF-8 lines: never split a Cyrillic character or a word.
String page(const String& text,unsigned index){
 String line,word,result;unsigned lineChars=0,wordChars=0,lineNo=0;
 auto flushLine=[&](){if(lineNo/2==index){if(result.length())result+='\n';result+=line;}lineNo++;line="";lineChars=0;};
 auto flushWord=[&](){if(!word.length())return;if(lineChars&&lineChars+1+wordChars>18)flushLine();if(lineChars){line+=' ';lineChars++;}line+=word;lineChars+=wordChars;word="";wordChars=0;};
 for(unsigned i=0;i<text.length();){unsigned start=i++;while(i<text.length()&&(uint8_t(text[i])&0xC0)==0x80)i++;
 if(text[start]==' '||text[start]=='\n'||text[start]=='\r'){flushWord();continue;}
 // Very long tokens are split only at complete UTF-8 character boundaries.
 if(wordChars==18){flushWord();flushLine();}
 word+=text.substring(start,i);wordChars++;
 }flushWord();if(line.length())flushLine();return result;
}
}
