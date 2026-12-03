#include "logicforge.hpp"
#include <chrono>
#include <iostream>
#include <string>
using namespace logicforge;
int main(){
 std::cout<<"outputs,nodes_before,nodes_after,optimization_us,raw_evaluation_us,optimized_evaluation_us\n";
 for(int count:{16,64,256}){
  std::string input;for(int i=0;i<count;++i)input+="y"+std::to_string(i)+" <= ((a and b) or (a and b)) and '1';\n";
  auto c=parse(input,true);auto begin=std::chrono::steady_clock::now();auto o=optimize(c);
  auto cost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count();
  volatile std::size_t sink=0;
  auto measure=[&](const Circuit& net){auto start=std::chrono::steady_clock::now();for(int i=0;i<1000;++i)sink+=evaluate(net,{{"a",bool(i&1)},{"b",bool(i&2)}}).size();return std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/1000;};
  // Verify every possible input before measuring execution time.
  for(bool a:{false,true})for(bool b:{false,true})if(evaluate(c,{{"a",a},{"b",b}})!=evaluate(o,{{"a",a},{"b",b}}))return 1;
  auto raw=measure(c), optimized=measure(o);
  std::cout<<count<<','<<node_count(c)<<','<<node_count(o)<<','<<cost<<','<<raw<<','<<optimized<<'\n';
 }
}
