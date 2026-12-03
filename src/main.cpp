#include "logicforge.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
std::string read(const std::string& p){std::ifstream f(p);if(!f)throw std::runtime_error("cannot open "+p);std::ostringstream s;s<<f.rdbuf();return s.str();}
int main(int argc,char** argv){
 try{
  if(argc<3){std::cerr<<"Usage: logicforge <ir|dot|cpp|stats|simulate> circuit.vhd [inputs.w] [--formula] [--no-opt]\n";return 2;}
  bool formula=false,opt=true;std::string wave;
  for(int i=3;i<argc;++i){std::string a=argv[i];if(a=="--formula")formula=true;else if(a=="--no-opt")opt=false;else if(wave.empty()&&a.rfind("--",0)!=0)wave=a;else throw std::runtime_error("unknown argument: "+a);}
  auto original=logicforge::parse(read(argv[2]),formula);auto c=opt?logicforge::optimize(original):original;std::string mode=argv[1];
  if(mode=="ir")std::cout<<logicforge::emit_formula(c);
  else if(mode=="dot")std::cout<<logicforge::emit_dot(c);
  else if(mode=="cpp")std::cout<<logicforge::emit_cpp(c);
  else if(mode=="stats")std::cout<<"nodes_before="<<logicforge::node_count(original)<<"\nnodes_after="<<logicforge::node_count(c)<<"\n";
  else if(mode=="simulate"){if(wave.empty())throw std::runtime_error("missing waveform file");for(auto& [n,w]:logicforge::simulate(c,logicforge::parse_waves(read(wave)))){std::cout<<n<<":";for(bool b:w)std::cout<<" "<<b;std::cout<<";\n";}}
  else throw std::runtime_error("unknown command: "+mode);
 }catch(const std::exception& e){std::cerr<<"error: "<<e.what()<<"\n";return 1;}
}
