// Unidad privada astra / AmrWebSocket.h
#pragma once
// dependencia global: WebSocketsServer.h
// dependencia global: lwip/sockets.h
// dependencia global: errno.h
#include "BoundedWsTx.h"
// ESP32, local ws:// only. Keep the library's handshake, receive parser and
// connection management; bypass synchronous WiFiClient::write for app text.
// One owner (Arduino loop), no callback/task uses this buffer concurrently.
class AmrWebSocketServer : public WebSocketsServer {
 uint8_t frame[BoundedWsTx::MAX_FRAME];
public:
 explicit AmrWebSocketServer(uint16_t port):WebSocketsServer(port){}
 bool sendTXT(uint8_t c,uint8_t* payload,size_t len){
  if(c>=WEBSOCKETS_SERVER_CLIENT_MAX)return false;
  auto& cl=_clients[c];
  if(cl.status!=WSC_CONNECTED||!cl.tcp)return false;
  size_t n=BoundedWsTx::encode(frame,sizeof(frame),payload,len);
  if(!n)return false;
  int fd=cl.tcp->fd();if(fd<0)return false;
  const int written=lwip_send(fd,frame,n,MSG_DONTWAIT);
  const int e=errno;
  const auto result=BoundedWsTx::outcome(written,n,e==EAGAIN||e==EWOULDBLOCK||e==EINTR);
  // Don't free the client inside a receive callback. The library detects the
  // closed transport in its next poll; motor watchdog is still independent.
  if(result==BoundedWsTx::CLOSE)cl.tcp->stop();
  return result==BoundedWsTx::SENT;
 }
};
