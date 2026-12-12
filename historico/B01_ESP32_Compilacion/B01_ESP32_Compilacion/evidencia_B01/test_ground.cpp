#include "GroundKinematics.h"
#include "Locomotion.h"
#include <cassert>
#include <limits>
#include <iostream>
int main(){float v,p;for(float x: {30.f,35.f,40.f}){assert(GroundKinematics::speed(x,v));assert(GroundKinematics::inverse(v,p));assert(std::fabs(x-p)<1e-4);}
assert(GroundKinematics::speed(0,v)&&v==0);assert(GroundKinematics::inverse(0,p)&&p==0);assert(!GroundKinematics::speed(29,v));assert(!GroundKinematics::speed(41,v));assert(!GroundKinematics::inverse(.05,p));assert(!GroundKinematics::inverse(.19,p));assert(!GroundKinematics::inverse(-.15,p));assert(!GroundKinematics::inverse(std::numeric_limits<float>::quiet_NaN(),p));Locomotion::Command c{};assert(Locomotion::solve(.2,0,c)==Locomotion::OK);std::cout<<"PASS B01 forward/inverse, zero, domain, NaN, legacy solve\n";}
