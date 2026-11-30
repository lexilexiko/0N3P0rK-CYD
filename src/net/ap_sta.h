#pragma once
#ifndef ON3PORK_VERSION
#define ON3PORK_VERSION "cyd-loot-1"
#endif
#include <WiFi.h>
namespace Net {
struct Credentials {char wpaSecKey[128]={};char pwncrackKey[128]={};char ohcEmail[128]={};};
inline Credentials& cfg(){static Credentials c;return c;}
inline bool resolveHost(const char* host,IPAddress& ip,int){return WiFi.hostByName(host,ip)==1;}
}
