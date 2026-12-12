#include "NavWire.h"
#include <cassert>
#include <iostream>
int main(){
 NavWire::StartGate g;
 assert(!g.live(0));g.arm(1,2,3,100);assert(g.live(100));
 assert(!g.consume(2,2,3,110));assert(!g.consume(1,4,3,110));assert(!g.consume(1,2,5,110));assert(g.consume(1,2,3,1099));assert(!g.consume(1,2,3,1099));
 g.arm(1,2,3,100);assert(!g.consume(1,2,3,1100));g.arm(1,2,3,UINT32_MAX-100);assert(g.consume(1,2,3,50));g.arm(1,2,3,200);g.clear();assert(!g.consume(1,2,3,201));
 uint32_t a[7];const char* msg="start 8 9 50 15000 3 1 123456";assert(NavWire::args((const uint8_t*)msg,strlen(msg),"start",a,7)&&a[6]==123456);assert(!NavWire::args((const uint8_t*)msg,strlen(msg),"start",a,6));
 std::cout<<"PASS V174: prepare nonce, owner, guard, one-shot, expiry, wrap, cancel and strict commit parser.\n";
}
