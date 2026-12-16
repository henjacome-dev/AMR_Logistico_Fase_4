// Host stub: verifies the observer interface and mathematical memberships, not actual eFLL.
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include "../firmware/AMR_Unificado/src/FuzzyObserver.h"
float testCentroid=14.187874f;
int main(){using namespace FuzzyObserver;
 assert(!valid(4001,10)&&!valid(50,9)&&valid(0,8)&&valid(1200,12));
 assert(std::isnan(evaluate(450,10)));assert(begin()&&begin());
 const float mm[]={0,200,300,350,450,600,650,800,360,1200};const int a[]={10,10,10,10,10,10,10,10,8,12};
 const float expected[][3]={{1,0,0},{1,0,0},{.5,.25,0},{.25,.5,0},{0,1,0},{0,.4,.2},{0,.2,.4},{0,0,1},{0,1,0},{0,0,1}};
 for(int i=0;i<10;i++){float mu[3];memberships(normalized(mm[i],a[i]),mu);for(int j=0;j<3;j++)assert(std::abs(mu[j]-expected[i][j])<1e-6);assert(evaluate(mm[i],a[i])==testCentroid);}
 assert(std::isnan(evaluate(450,9)));assert(normalized(4000,8)==100);char out[384];int n=format(out,sizeof(out),450,10,2,testCentroid,21);assert(n>0&&n<(int)sizeof(out)&&strstr(out,"\"actuacion\":false")&&strstr(out,"\"alpha10\":10"));std::cout<<"PASS input validation, 10 memberships, stub interface and JSON (not real eFLL)\n";}
