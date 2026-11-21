#pragma once
#include "../storage/littlefs_ops.h"
namespace FilesTouch {
static bool active=false,dirty=true,more=false;
static String path="/",names[4],status;
static bool dirs[4];
static int page=0,count=0;
static void load(){
 dirty=true;count=0;more=false;
 for(int i=0;i<4;i++){names[i]="";dirs[i]=false;}
 if(!Storage::available()){status="No card / mount failed";return;}
 File root=SD.open(path);
 if(!root||!root.isDirectory()){status="Cannot read folder";if(root)root.close();return;}
 status=String(SD.cardSize()/1024/1024)+" MB  |  read only";
 int skip=page*4;
 while(true){File f=root.openNextFile();if(!f)break;
 if(skip>0){--skip;f.close();continue;}
 if(count==4){more=true;f.close();break;}
 String name=f.name();int slash=name.lastIndexOf('/');if(slash>=0)name=name.substring(slash+1);
 names[count]=name;dirs[count]=f.isDirectory();count++;f.close();
 }
 root.close();
}
static void open(){active=true;path="/";page=0;Storage::begin();load();}
static bool touch(int x,int y){
 if(y<22&&x<55){if(path=="/"){active=false;return true;}int slash=path.lastIndexOf('/');path=slash<=0?String("/"):path.substring(0,slash);page=0;load();return false;}
 if(y>=108){if(x<80){page=max(0,page-1);load();}else if(x<160){if(more){page++;load();}}else{
 // Explicit retry only; no background SD activity or formatting.
 SD.end();Storage::mounted()=false;Storage::begin();page=0;load();
 }return false;}
 if(y>=44&&y<104){int i=(y-44)/15;if(i<count&&dirs[i]){path=(path=="/"?path:path+"/")+names[i];page=0;load();}}
 return false;
}
static bool update(M5Canvas& c){
 if(!dirty)return false;dirty=false;
 c.fillSprite(0x2145);c.setTextSize(1);c.setTextDatum(lgfx::TL_DATUM);c.setTextColor(0xFFE0);
 c.drawString("< BACK       SD FILES",4,6);c.drawLine(5,21,235,21,0xFFE0);
 c.setTextColor(Storage::available()?0x07E0:0xF800);c.drawString(Storage::available()?"SD DETECTED":"SD NOT READY",5,25);
 c.setTextColor(0xEF5D);c.drawString(status,5,35);
 for(int i=0;i<count;i++){int y=44+i*15;c.fillRect(5,y,230,14,0x3A8A);c.drawString(String(dirs[i]?"[DIR] ":"      ")+names[i].substring(0,31),7,y+3);}
 if(!count&&Storage::available())c.drawString("Empty or unreadable folder",5,52);
 c.setTextColor(0x9CD3);c.drawString(path.substring(0,30),5,105);
 c.setTextColor(0xFFE0);c.drawString("< PREV",5,121);c.drawString(more?"NEXT >":"--",88,121);c.drawString("REFRESH",177,121);return true;
}
}
