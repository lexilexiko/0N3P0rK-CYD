#pragma once
#include "../storage/littlefs_ops.h"
#include "../sync/wpasec.h"
#include "../sync/pwncrack.h"
#include "../sync/ohc.h"
#include "../net/ap_sta.h"
namespace LootTouch {
static bool active=false,dirty=true,more=false,confirm=false,details=false;
static int provider=0,page=0,count=0,selected=-1;
static String names[4],status;static size_t sizes[4];
static int skipped=0;
static const char* tabs[]={"WPASEC","PWNCRACK","OHC"};
static void visit(const char* name,size_t bytes,void*){if(skipped>0){--skipped;return;}if(count==4){more=true;return;}names[count]=name;sizes[count++]=bytes;}
static void load(){count=0;more=false;selected=-1;confirm=details=false;skipped=page*4;dirty=true;
 if(!Storage::available()){status="SD NOT READY";return;}
 if(provider==1)Storage::forEachPwn(visit,nullptr);else Storage::forEachHandshake(visit,nullptr);
 status=count?"Tap file; SEND asks permission":"NO FILES - nothing to send";
}
static void open(){active=true;provider=page=0;Storage::begin();load();}
static void readCredential(const char* path,char* out,size_t size){out[0]=0;File f=SD.open(path);if(!f)return;size_t i=0;while(f.available()&&i+1<size){int c=f.read();if(c=='\r'||c=='\n')break;out[i++]=char(c);}out[i]=0;f.close();}
static void send(){
 confirm=false;dirty=true;
 if(selected<0||selected>=count){status="NO FILE SELECTED";return;}
 if(WiFi.status()!=WL_CONNECTED){status="Use CONNECT first";return;}
 auto& c=Net::cfg();const char* keyPath=provider==0?Storage::FILE_WPASEC_KEY:provider==1?Storage::FILE_PWNCRACK_KEY:Storage::FILE_OHC_EMAIL;
 char* key=provider==0?c.wpaSecKey:provider==1?c.pwncrackKey:c.ohcEmail;readCredential(keyPath,key,128);
 if(!key[0]){status="Missing SD key / account email";return;}
 bool room=provider==0?WPASec::canSync():provider==1?Pwncrack::canSync():OHC::canSync();
 if(!room){status="Not enough RAM for upload";return;}
 String path=String(Storage::DIR_HANDSHAKES)+"/"+names[selected];bool ok=false;
 if(provider==0)ok=WPASec::uploadOneFile(path.c_str(),nullptr,key);
 else if(provider==1)ok=Pwncrack::uploadOneFile(path.c_str(),key);
 else {OhcUploadResult r={};ok=OHC::uploadOneCapture(path.c_str(),key,&r);}
 status=ok?"Service accepted / already sent":String("FAILED: ")+(provider==0?WPASec::getLastError():provider==1?Pwncrack::getLastError():OHC::getLastError());
 WPASec::freeCacheMemory();Pwncrack::freeCacheMemory();OHC::freeCacheMemory();
}
static bool touch(int x,int y){dirty=true;
 if(y<22&&x<55){active=false;confirm=false;return true;}
 if(confirm){if(y>=108){if(x<120){confirm=false;status="Cancelled";}else send();}return false;}
 if(y>=24&&y<42){provider=(provider+(x<120?2:1))%3;page=0;load();return false;}
 if(y>=44&&y<104){int i=(y-44)/15;if(i<count){selected=i;details=true;status=String(sizes[i])+" bytes | tap SEND";}return false;}
 if(y>=108){if(x<60){page=max(0,page-1);load();}else if(x<120){if(more){page++;load();}}else if(x<180){load();}else if(selected>=0){confirm=true;status="Only your authorized captures!";}else status="NO FILE SELECTED";}
 return false;
}
static bool update(M5Canvas& c){if(!dirty)return false;dirty=false;c.fillSprite(0x2145);c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.setTextColor(0xFFE0);c.drawString("< BACK           LOOT",5,6);c.drawLine(5,21,235,21,0xFFE0);
 c.drawString(String("< ")+tabs[provider]+" >",65,28);c.setTextColor(0xEF5D);
 for(int i=0;i<count;i++){c.fillRect(5,44+i*15,230,14,i==selected?0xFDB6:0x3A8A);c.setTextColor(i==selected?0x2145:0xEF5D);c.drawString(names[i].substring(0,36),7,47+i*15);}
 c.setTextColor(0x9CD3);c.drawString(status.substring(0,38),5,105);c.setTextColor(0xFFE0);c.drawString(confirm?"CANCEL                 CONFIRM":"PREV     NEXT    RELOAD    SEND",5,121);return true;}
}
