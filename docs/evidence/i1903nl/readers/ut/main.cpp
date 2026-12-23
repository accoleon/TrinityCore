#include "tc_catch2.h"
int main(){ for(auto&[n,f]:Reg::L()){now=n;f();} std::cout<<Reg::L().size()<<" cases, "<<good<<" checks held, "<<bad<<" failed\n"; return bad!=0; }
