#include "FreeMotionProfiles.h"
#include <cassert>
#include <iostream>
#include <limits>
int main(){using namespace FreeMotionProfiles;Command c{};
 assert(byPwm(30,c)&&c.a==307&&c.b==307);
 assert(byPwm(35,c)&&c.a==366&&c.b==350);
 assert(byPwm(40,c)&&c.a==420&&c.b==398);
 assert(byPwm(37,c)&&c.a==388&&c.b==369);
 for(int p=3000;p<=4000;++p){float q=p/100.f;assert(byPwm(q,c)&&c.reverseA&&!c.reverseB&&c.pwmI<=c.pwmD&&std::fabs((c.pwmI+c.pwmD)/2-q)<.00001f&&c.a<=614&&c.b>=256);}
 assert(byNominalSpeed(.15f,c)&&c.a>c.b);
 assert(byNominalSpeed(0,c)&&!c.a&&!c.b);
 for(float p:{-1.f,29.f,41.f,std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::infinity()}){assert(!byPwm(p,c)&&!c.a&&!c.b);}
 for(float v:{-.15f,.05f,.2f,std::numeric_limits<float>::quiet_NaN()}){assert(!byNominalSpeed(v,c)&&!c.a&&!c.b);}
 std::cout<<"PASS: 1001 points, profiles, interpolation, mapping A=D/B=I, zero, invalid range. Host only.\n";
}
