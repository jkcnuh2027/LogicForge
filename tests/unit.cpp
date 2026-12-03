#include "logicforge.hpp"
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>
using namespace logicforge;
int checks=0;
void check(bool ok){++checks;if(!ok)throw std::runtime_error("check failed "+std::to_string(checks));}
void rejects(const std::function<void()>& f){bool caught=false;try{f();}catch(const std::exception&){caught=true;}check(caught);}
void equivalent(const Circuit& a,const Circuit& b){for(unsigned mask=0;mask<(1u<<a.inputs.size());++mask){Environment env;for(unsigned i=0;i<a.inputs.size();++i)env[a.inputs[i]]=(mask>>i)&1;check(evaluate(a,env)==evaluate(b,env));}}
std::string random_expr(std::mt19937& rng,int depth){if(!depth)return std::vector<std::string>{"a","b","c","'0'","'1'"}[rng()%5];if(rng()%4==0)return "not ("+random_expr(rng,depth-1)+")";auto a=random_expr(rng,depth-1),b=random_expr(rng,depth-1);return "("+a+(rng()%2?" and ":" or ")+b+")";}
int main(){try{
 for(auto op:{"and","or","xor","xnor","nand","nor","="}){
  auto c=parse(std::string("y <= a ")+op+" b;",true);
  for(bool a:{false,true})for(bool b:{false,true}){std::string o=op;bool expected=o=="and"?(a&&b):o=="or"?(a||b):o=="xor"?(a!=b):o=="nand"?!(a&&b):o=="nor"?!(a||b):(a==b);check(evaluate(c,{{"a",a},{"b",b}}).at("y")==expected);}
  equivalent(c,optimize(c));
 }
 std::mt19937 rng(351);for(int i=0;i<250;++i){auto c=parse("result <= "+random_expr(rng,4)+";",true);equivalent(c,optimize(c));}
 auto shared=optimize(parse("x <= a and b; y <= b and a;",true));check(shared.equations.at("x")==shared.equations.at("y"));
 auto simple=optimize(parse("x <= (a and '1') or (a and b);",true));check(simple.equations.at("x")->op==Op::variable);
 rejects([]{parse("x <= y; y <= x;",true);});rejects([]{parse("x <= a; x <= b;",true);});
 rejects([]{parse("x <= a or b and c;",true);});rejects([]{parse("x <= '2';",true);});
 rejects([]{parse_waves("a: 0 1; a: 1;");});rejects([]{parse_waves("a:;");});
 auto formula=parse("z <= a and b;",true);
 rejects([&]{simulate(formula,parse_waves("a: 0 1; b: 0;"));});
 rejects([&]{evaluate(formula,{{"a",true}});});
 auto v=parse("entity unit is port(a,b,s: in bit; x,y: out bit); end unit; architecture rtl of unit is begin process(a,b,s) begin if s='1' then x<=a; y<=not a; else x<=b; y<=not b; end if; end process; end rtl;");
 equivalent(v,optimize(v));for(bool a:{false,true})for(bool b:{false,true})for(bool s:{false,true}){auto out=evaluate(v,{{"a",a},{"b",b},{"s",s}});check(out.at("x")== (s?a:b));check(out.at("y")!=out.at("x"));}
 const std::string prefix="entity unit is port(a,b: in bit; x: out bit); end unit; architecture rtl of unit is begin ",suffix=" end rtl;";
 rejects([&]{parse(prefix+"x <= unknown;"+suffix);});rejects([&]{parse(prefix+"a <= b; x<=a;"+suffix);});
 rejects([&]{parse(prefix+"process(a) begin x<=b; end process;"+suffix);});
 rejects([&]{parse(prefix+"process(a,b) begin if a='1' then x<=b; end if; end process;"+suffix);});
 auto nested=parse(prefix+"process(a,b) begin if a='1' then if b='1' then x<='0'; else x<='1'; end if; else x<=b; end if; end process;"+suffix);
 for(bool a:{false,true})for(bool b:{false,true})check(evaluate(nested,{{"a",a},{"b",b}}).at("x")== (a!=b));
 equivalent(nested,optimize(nested));
 rejects([&]{parse(prefix+"x<=a; end wrong;");});
 rejects([&]{parse(prefix+"x<=a;"+suffix+" garbage");});
 std::cout<<checks<<" checks passed (including 250 randomized expression equivalence tests)\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
