#include "../AMR_MLP_Bench/MLP_Model.h"
#include <iostream>
#include <iomanip>
int main(){unsigned R,G,B,C; while(std::cin>>R>>G>>B>>C){auto r=MLP::infer(R,G,B,C);std::cout<<MLP::label(r.cls);for(float q:r.prob)std::cout<<" "<<std::setprecision(9)<<q;std::cout<<"\n";} }
