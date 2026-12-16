#include "../firmware/AMR_Unificado/src/MLP_Observer.h"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <vector>
int main(int argc,char** argv){
 using namespace MLPObserver;
 Sample s{26,35,45,88,1,0,true,1,1,true};
 auto o=evaluate(s);assert(o.result.cls==0);assert(std::string(o.status)=="predicted");
 char out[768];int n=format(out,sizeof(out),s,o,0,10,123456,123456,110000,2000000);assert(n>0&&n<int(sizeof(out)));std::cout<<out<<'\n';
 auto invalid=[&](Sample a,const char* status){auto x=evaluate(a);assert(x.result.cls==-1);assert(std::string(x.status)==status);assert(format(out,sizeof(out),a,x,2,0,0,0,0,0)>0);assert(std::string(out).find("\"probabilities\":null")!=std::string::npos);};
 auto a=s;a.count=0;invalid(a,"no_data");a=s;a.valid=false;invalid(a,"no_data");a=s;a.age_ms=181;invalid(a,"stale");a=s;a.mode=0;invalid(a,"wrong_mode");a=s;a.applied=-1;invalid(a,"wrong_mode");a=s;a.requested=false;invalid(a,"wrong_mode");a=s;a.c=59;invalid(a,"out_of_range");a=s;a.c=16128;invalid(a,"out_of_range");a=s;a.r=21504;invalid(a,"out_of_range");a=s;a.r=a.g=a.b=0;invalid(a,"out_of_range");
 a=s;a.age_ms=180;assert(evaluate(a).result.cls>=0);
 std::ifstream f(argc>1?argv[1]:"pruebas/vectores_mlp_referencia.csv");assert(f);std::string line;std::getline(f,line);int rows=0;double maxerr=0;
 while(std::getline(f,line)){if(line.empty())continue;std::stringstream ss(line);std::string item;std::vector<std::string> v;while(std::getline(ss,item,','))v.push_back(item);assert(v.size()==11);Sample x{uint16_t(std::stoi(v[0])),uint16_t(std::stoi(v[1])),uint16_t(std::stoi(v[2])),uint16_t(std::stoi(v[3])),1,0,true,1,1,true};auto r=evaluate(x);assert(std::string(MLP::label(r.result.cls))==v[6]);double sum=0;for(int j=0;j<4;j++){double e=fabs(double(r.result.prob[j])-std::stod(v[7+j]));if(e>maxerr)maxerr=e;sum+=r.result.prob[j];}assert(fabs(sum-1)<1e-6);++rows;}
 assert(rows==1700);assert(maxerr<1e-5);assert(MLP::PARAM_BYTES==272&&MLP::SCALER_BYTES==24);std::cout<<"PASS "<<rows<<"/1700 predictions; max probability error="<<maxerr<<"; 10 invalid states; age boundary; JSON; parameter sizes\n";
}
