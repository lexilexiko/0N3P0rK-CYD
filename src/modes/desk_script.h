#pragma once
static const char deskScript[] PROGMEM = R"PY(import mss,cv2,socket,numpy as np,struct,time,os,sys
UDP_IP=sys.argv[1]
TOKEN=sys.argv[2]
print("Streaming. Ctrl+C to stop.")
UDP_PORT=1234
sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET,socket.SO_SNDBUF,2097152)
sock.setblocking(False)
sct=mss.mss()
mon=sct.monitors[1]
fid=0
z=1.0
q=50
px=0.5
py=0.5
w=mon['width']
h=mon['height']
while True:
    try:
        while True:
            d,a=sock.recvfrom(64)
            if a[0]!=UDP_IP or not d.startswith((TOKEN+" ").encode()):
                continue
            c=d[len(TOKEN)+1:].decode()
            if c=='STOP':
                os._exit(0)
            elif c=='Z+':
                z=max(0.05,z-0.05)
            elif c=='Z-':
                z=min(1.0,z+0.05)
            elif c=='Z0':
                z=1.0
                px=0.5
                py=0.5
            elif c=='U':
                py=max(0.0,py-z/2)
            elif c=='D':
                py=min(1.0,py+z/2)
            elif c=='L':
                px=max(0.0,px-z/2)
            elif c=='R':
                px=min(1.0,px+z/2)
    except:
        pass
    img=np.array(sct.grab(mon))
    if z<1.0:
        cw=max(1,int(w*z))
        ch=max(1,int(h*z))
        cx=int(px*max(0,w-cw))
        cy=int(py*max(0,h-ch))
        img=img[cy:cy+ch,cx:cx+cw]
    img=cv2.resize(img,(240,135),interpolation=cv2.INTER_LINEAR)
    rq=int(q*0.85) if q>10 else 10
    ok,buf=cv2.imencode('.jpg',img,[int(cv2.IMWRITE_JPEG_QUALITY),rq])
    if not ok:
        continue
    data=buf.tobytes()
    step=1400
    n=(len(data)+step-1)//step
    if n>12:
        q=max(10,q-10)
        continue
    fid=(fid+1)&0xFFFFFFFF
    for i in range(n):
        part=data[i*step:(i+1)*step]
        hdr=TOKEN.encode()+struct.pack('<BIBB',0xAA,fid,n,i)
        sock.sendto(hdr+part,(UDP_IP,UDP_PORT))
    time.sleep(0.02))PY";
