"""Host test of the actual adapter with mock library and lwIP socket.
Validates framing, one send per message, EAGAIN and partial-frame handling.
Does not validate Arduino ABI or ESP32 networking performance.
"""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parent.parent
with tempfile.TemporaryDirectory() as d:
 d=Path(d);(d/'lwip').mkdir()
 (d/'WebSocketsServer.h').write_text(r'''#pragma once
#include <stdint.h>
#define WEBSOCKETS_SERVER_CLIENT_MAX 5
enum {WSC_NOT_CONNECTED,WSC_CONNECTED};
struct Tcp{int sock=7;bool stopped=false;int fd(){return sock;}void stop(){stopped=true;sock=-1;}};
struct WSclient_t{int status=WSC_NOT_CONNECTED;Tcp* tcp=nullptr;};
class WebSocketsServer{protected:WSclient_t _clients[5];public:explicit WebSocketsServer(uint16_t){};void configure(int n,Tcp* p,int status){_clients[n].tcp=p;_clients[n].status=status;}};
''')
 (d/'lwip'/'sockets.h').write_text(r'''#pragma once
#include <stddef.h>
#define MSG_DONTWAIT 64
extern int lwip_send(int,const void*,size_t,int);
''')
 (d/'test.cpp').write_text(r'''
#include "AmrWebSocket.h"
#include <cassert>
#include <vector>
#include <iostream>
static int rc=0,err=0,calls=0;static std::vector<uint8_t> bytes;
int lwip_send(int fd,const void* p,size_t n,int flags){assert(fd==7&&flags==MSG_DONTWAIT);++calls;auto b=(const uint8_t*)p;bytes.assign(b,b+n);errno=err;return rc;}
int main(){AmrWebSocketServer ws(81);Tcp tcp;ws.configure(1,&tcp,WSC_CONNECTED);uint8_t data[126];memset(data,65,sizeof(data));rc=130;assert(ws.sendTXT(1,data,126)&&calls==1&&bytes.size()==130&&bytes[0]==0x81&&bytes[1]==126&&bytes[2]==0&&bytes[3]==126);
 rc=-1;err=EAGAIN;assert(!ws.sendTXT(1,data,126)&&calls==2&&!tcp.stopped);rc=130;assert(ws.sendTXT(1,data,126)&&calls==3);rc=65;assert(!ws.sendTXT(1,data,126)&&calls==4&&tcp.stopped);assert(!ws.sendTXT(1,data,126)&&calls==4);assert(!ws.sendTXT(5,data,126)&&!ws.sendTXT(2,data,126));
 Tcp another;ws.configure(3,&another,WSC_CONNECTED);rc=-1;err=ECONNRESET;assert(!ws.sendTXT(3,data,126)&&another.stopped&&calls==5);std::cout<<"PASS V195 actual nonblocking adapter: single write, frame, transient drop, partial/fatal close, invalid client.\n";
}
''')
 exe=d/'test';subprocess.run(['g++','-std=c++17','-I'+str(d),'-I'+str(root),str(d/'test.cpp'),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
