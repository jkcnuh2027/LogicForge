#include "logicforge.hpp"
#include <algorithm>
#include <cctype>
#include <functional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
namespace logicforge {
namespace {
E node(Op op, E a = {}, E b = {}, std::string name = {}) {
    return std::make_shared<const Expr>(Expr{op, std::move(name), a, b});
}
E var(const std::string& n) { return node(Op::variable, {}, {}, n); }
E neg(E a) { return node(Op::neg, a); }
E land(E a,E b) { return node(Op::conjunction,a,b); }
E lor(E a,E b) { return node(Op::disjunction,a,b); }
E mux(E c,E a,E b) { return lor(land(c,a),land(neg(c),b)); }
struct Token { std::string text; std::size_t line, col; };
class Parser {
    std::vector<Token> tokens; std::size_t pos = 0;
public:
    explicit Parser(const std::string& text) {
        std::size_t i=0,line=1,col=1;
        auto advance=[&] { if(text[i++]=='\n'){++line;col=1;}else ++col; };
        while(i<text.size()) {
            unsigned char c=text[i];
            if(std::isspace(c)){advance();continue;}
            if(text.compare(i,2,"--")==0){while(i<text.size()&&text[i]!='\n')advance();continue;}
            auto begin=i, ln=line, cl=col;
            if(std::isalpha(c)) {
                while(i<text.size()&&(std::isalnum(static_cast<unsigned char>(text[i]))||text[i]=='_'))advance();
            } else if(text.compare(i,2,"<=")==0||text.compare(i,2,"=>")==0) {advance();advance();}
            else if(c=='\'') {
                advance();
                if(i+1>=text.size()||(text[i]!='0'&&text[i]!='1')||text[i+1]!='\'')
                    throw std::runtime_error("invalid bit literal at line "+std::to_string(line));
                advance();advance();
            } else if(std::string("();:,=01").find(c)!=std::string::npos) advance();
            else throw std::runtime_error("unexpected character at line "+std::to_string(line));
            auto t=text.substr(begin,i-begin);
            for(auto& ch:t)ch=static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
            tokens.push_back({t,ln,cl});
        }
        tokens.push_back({"<eof>",line,col});
    }
    const std::string& peek() const {return tokens.at(pos).text;}
    bool take(const std::string& t){if(peek()!=t)return false;++pos;return true;}
    [[noreturn]] void fail(const std::string& msg) const {
        throw std::runtime_error(msg+" at "+std::to_string(tokens[pos].line)+":"+
            std::to_string(tokens[pos].col)+" (found '"+peek()+"')");
    }
    void need(const std::string& t){if(!take(t))fail("expected '"+t+"'");}
    std::string identifier(){
        static const std::set<std::string> reserved={"entity","architecture","is","port","in","out","bit","signal","begin","end","process","if","then","else","and","or","not","xor","xnor","nand","nor"};
        if(peek().empty()||!std::isalpha(static_cast<unsigned char>(peek()[0]))||reserved.count(peek()))fail("expected identifier");
        auto t=peek();++pos;return t;
    }
    std::vector<std::string> names(){std::vector<std::string> r{identifier()};while(take(","))r.push_back(identifier());return r;}
    E atom(){
        if(take("not"))return neg(atom());
        if(take("(")){auto e=expr();need(")");return e;}
        if(take("'0'"))return node(Op::zero);
        if(take("'1'"))return node(Op::one);
        return var(identifier());
    }
    E comparison(){auto a=atom();if(take("=")){auto b=atom();return lor(land(a,b),land(neg(a),neg(b)));}return a;}
    E expr(){
        auto a=comparison();std::string family;
        const std::set<std::string> operators={"and","or","xor","xnor","nand","nor"};
        while(operators.count(peek())) {
            auto op=peek();++pos;
            if(!family.empty()&&(family!=op||op=="nand"||op=="nor"))fail("parenthesize mixed/non-associative logical operators");
            family=op;auto b=comparison();
            if(op=="and")a=land(a,b);else if(op=="or")a=lor(a,b);
            else if(op=="nand")a=neg(land(a,b));else if(op=="nor")a=neg(lor(a,b));
            else {auto x=lor(land(a,neg(b)),land(neg(a),b));a=op=="xor"?x:neg(x);}
        }
        return a;
    }
    std::map<std::string,E> statements(bool sequential=false){
        std::map<std::string,E> result;
        auto add=[&](const std::string& n,E e){if(!result.emplace(n,e).second)fail("multiple assignments to "+n);};
        while(peek()!="end"&&peek()!="else"&&peek()!="<eof>") {
            if(take("if")) {
                if(!sequential)fail("if must be inside a process");
                auto cond=expr();need("then");auto yes=statements(true);need("else");auto no=statements(true);need("end");need("if");need(";");
                if(yes.size()!=no.size())fail("both branches must assign the same signals (no latches)");
                for(auto& [n,e]:yes){if(!no.count(n))fail("incomplete branch assignment");add(n,mux(cond,e,no.at(n)));}
            }else{auto n=identifier();need("<=");auto e=expr();need(";");add(n,e);}
        }
        return result;
    }
    Circuit circuit(bool formula){
        Circuit c;
        if(formula){c.equations=statements();need("<eof>");std::set<std::string> vars;
            std::function<void(E)> walk=[&](E e){if(e->op==Op::variable)vars.insert(e->name);if(e->a)walk(e->a);if(e->b)walk(e->b);};
            for(auto& [n,e]:c.equations){c.outputs.push_back(n);walk(e);}
            for(auto& n:vars)if(!c.equations.count(n))c.inputs.push_back(n);
            return c;
        }
        need("entity");auto entity=identifier();need("is");need("port");need("(");std::set<std::string> declared;
        while(peek()!=")"){
            auto ns=names();need(":");bool input=take("in");if(!input)need("out");need("bit");
            for(auto& n:ns){if(!declared.insert(n).second)fail("duplicate declaration "+n);(input?c.inputs:c.outputs).push_back(n);}
            if(!take(";"))break;
        }
        need(")");need(";");need("end");take("entity");if(peek()!=";"&&identifier()!=entity)fail("entity end name mismatch");need(";");
        need("architecture");auto arch=identifier();need("of");if(identifier()!=entity)fail("entity mismatch");need("is");
        while(take("signal")){auto ns=names();need(":");need("bit");need(";");for(auto& n:ns)if(!declared.insert(n).second)fail("duplicate signal");}
        need("begin");
        auto merge=[&](const std::map<std::string,E>& eq){for(auto& [n,e]:eq){if(!declared.count(n))fail("undeclared target "+n);if(!c.equations.emplace(n,e).second)fail("multiple drivers for "+n);}};
        while(peek()!="end"){
            if(take("process")){
                need("(");auto sensitivity=names();need(")");need("begin");auto eq=statements(true);need("end");need("process");need(";");
                std::set<std::string> listed(sensitivity.begin(),sensitivity.end());
                for(auto& n:listed)if(!declared.count(n))fail("undeclared sensitivity signal");
                std::function<void(E)> check=[&](E e){if(e->op==Op::variable&&!listed.count(e->name))fail("incomplete sensitivity list: "+e->name);if(e->a)check(e->a);if(e->b)check(e->b);};
                for(auto& [n,e]:eq)check(e);merge(eq);
            }else{auto n=identifier();need("<=");auto e=expr();need(";");merge({{n,e}});}
        }
        need("end");take("architecture");if(peek()!=";"&&identifier()!=arch)fail("architecture end name mismatch");need(";");need("<eof>");
        return c;
    }
    Waves waves(){Waves w;while(peek()!="<eof>"){auto n=identifier();need(":");std::vector<bool> bits;while(peek()=="0"||peek()=="1"){bits.push_back(take("1"));if(!bits.back())need("0");}if(bits.empty())fail("empty waveform");need(";");if(!w.emplace(n,bits).second)fail("duplicate waveform");}return w;}
};
std::vector<std::string> order(const Circuit& c){
    std::set<std::string> inputs(c.inputs.begin(),c.inputs.end());std::map<std::string,int> state;std::vector<std::string> result;
    std::function<void(const std::string&)> visit;
    std::function<void(E)> walk=[&](E e){if(e->op==Op::variable)visit(e->name);if(e->a)walk(e->a);if(e->b)walk(e->b);};
    visit=[&](const std::string& n){if(inputs.count(n))return;if(!c.equations.count(n))throw std::runtime_error("undriven signal: "+n);if(state[n]==1)throw std::runtime_error("combinational cycle: "+n);if(state[n]==2)return;state[n]=1;walk(c.equations.at(n));state[n]=2;result.push_back(n);};
    for(auto& n:c.inputs)if(c.equations.count(n))throw std::runtime_error("assignment to input: "+n);
    for(auto& [n,e]:c.equations)visit(n);
    for(auto& n:c.outputs)visit(n);
    return result;
}
std::string expression(E e,bool cpp=false){
    switch(e->op){
    case Op::zero:return cpp?"false":"'0'";case Op::one:return cpp?"true":"'1'";
    case Op::variable:return cpp?"s_"+e->name:e->name;
    case Op::neg:return std::string(cpp?"(!":"(not ")+expression(e->a,cpp)+")";
    default:return "("+expression(e->a,cpp)+(e->op==Op::conjunction?(cpp?" && ":" and "):(cpp?" || ":" or "))+expression(e->b,cpp)+")";
    }
}
}
Circuit parse(const std::string& s,bool f){auto c=Parser(s).circuit(f);validate(c);return c;}
void validate(const Circuit& c){if(c.outputs.empty())throw std::runtime_error("circuit has no outputs");order(c);}
Circuit optimize(const Circuit& c){
    validate(c);Circuit out=c;std::unordered_map<std::string,E> intern;
    std::function<E(E)> opt=[&](E e)->E{
        E a=e->a?opt(e->a):E{},b=e->b?opt(e->b):E{};
        if(e->op==Op::neg){if(a->op==Op::zero)return opt(node(Op::one));if(a->op==Op::one)return opt(node(Op::zero));if(a->op==Op::neg)return a->a;}
        if(e->op==Op::conjunction||e->op==Op::disjunction){
            bool isand=e->op==Op::conjunction;Op identity=isand?Op::one:Op::zero,annihilator=isand?Op::zero:Op::one;
            if(a->op==annihilator||b->op==annihilator)return opt(node(annihilator));
            if(a->op==identity)return b;if(b->op==identity||a==b)return a;
            if((a->op==Op::neg&&a->a==b)||(b->op==Op::neg&&b->a==a))return opt(node(annihilator));
            Op opposite=isand?Op::disjunction:Op::conjunction;
            if(b->op==opposite&&(b->a==a||b->b==a))return a;
            if(a->op==opposite&&(a->a==b||a->b==b))return b;
            if(expression(a)>expression(b))std::swap(a,b);
        }
        auto n=node(e->op,a,b,e->name);auto key=expression(n);auto it=intern.find(key);if(it!=intern.end())return it->second;intern[key]=n;return n;
    };
    for(auto& [n,e]:out.equations)e=opt(e);
    return out;
}
Environment evaluate(const Circuit& c,const Environment& inputs){
    Environment env=inputs;for(auto& n:c.inputs)if(!env.count(n))throw std::runtime_error("missing input "+n);
    for(auto& [n,v]:inputs)if(std::find(c.inputs.begin(),c.inputs.end(),n)==c.inputs.end())throw std::runtime_error("unknown input "+n);
    std::unordered_map<const Expr*,bool> cache;
    std::function<bool(E)> eval=[&](E e){auto it=cache.find(e.get());if(it!=cache.end())return it->second;bool v=false;
        switch(e->op){case Op::zero:break;case Op::one:v=true;break;case Op::variable:v=env.at(e->name);break;case Op::neg:v=!eval(e->a);break;case Op::conjunction:v=eval(e->a)&eval(e->b);break;case Op::disjunction:v=eval(e->a)|eval(e->b);break;}cache[e.get()]=v;return v;};
    for(auto& n:order(c))env[n]=eval(c.equations.at(n));
    Environment result;for(auto& n:c.outputs)result[n]=env.at(n);return result;
}
Waves parse_waves(const std::string& s){return Parser(s).waves();}
Waves simulate(const Circuit& c,const Waves& waves){
    if(waves.size()!=c.inputs.size())throw std::runtime_error("waveforms must match circuit inputs");
    std::size_t size=waves.empty()?1:waves.begin()->second.size();
    for(auto& n:c.inputs){auto it=waves.find(n);if(it==waves.end()||it->second.size()!=size)throw std::runtime_error("missing or unequal input waveform");}
    Waves result;for(std::size_t i=0;i<size;++i){Environment in;for(auto& [n,w]:waves)in[n]=w[i];for(auto& [n,v]:evaluate(c,in))result[n].push_back(v);}return result;
}
std::string emit_formula(const Circuit& c){std::string s;for(auto& n:order(c))s+=n+" <= "+expression(c.equations.at(n))+";\n";return s;}
std::size_t node_count(const Circuit& c){std::set<const Expr*> seen;std::function<void(E)> walk=[&](E e){if(!seen.insert(e.get()).second)return;if(e->a)walk(e->a);if(e->b)walk(e->b);};for(auto& [n,e]:c.equations)walk(e);return seen.size();}
std::string emit_dot(const Circuit& c){
    std::ostringstream out;out<<"digraph circuit {\n  rankdir=LR;\n";std::map<const Expr*,std::size_t> ids;
    std::function<std::size_t(E)> walk=[&](E e){auto found=ids.find(e.get());if(found!=ids.end())return found->second;auto id=ids.size();ids[e.get()]=id;
        std::string label=e->op==Op::variable?e->name:e->op==Op::zero?"0":e->op==Op::one?"1":e->op==Op::neg?"NOT":e->op==Op::conjunction?"AND":"OR";
        out<<"  n"<<id<<" [label=\""<<label<<"\"];\n";
        for(auto child:{e->a,e->b})if(child){auto cid=walk(child);out<<"  n"<<cid<<" -> n"<<id<<";\n";}return id;};
    for(auto& [n,e]:c.equations){auto id=walk(e);out<<"  n"<<id<<" -> s_"<<n<<";\n  s_"<<n<<" [shape=box,label=\""<<n<<"\"];\n";}
    for(auto& [ptr,id]:ids)if(ptr->op==Op::variable&&c.equations.count(ptr->name))out<<"  s_"<<ptr->name<<" -> n"<<id<<";\n";
    out<<"}\n";return out.str();
}
std::string emit_cpp(const Circuit& c){
    auto sorted=order(c);std::ostringstream o;o<<"// Generated by LogicForge. Input bit order:";for(auto& n:c.inputs)o<<" "<<n;
    o<<"\n#include <iostream>\n#include <string>\nint main(int argc,char** argv) {\n  if(argc!=2) return 2;\n  std::string bits=argv[1];\n  if(bits.size()!="<<c.inputs.size()<<") return 2;\n  for(char c:bits) if(c!='0' && c!='1') return 2;\n";
    for(std::size_t i=0;i<c.inputs.size();++i)o<<"  const bool s_"<<c.inputs[i]<<"=bits["<<i<<"]=='1';\n";
    std::map<const Expr*,std::string> temps;
    std::function<std::string(E)> emit=[&](E e)->std::string{if(e->op==Op::variable)return "s_"+e->name;if(e->op==Op::zero)return "false";if(e->op==Op::one)return "true";auto it=temps.find(e.get());if(it!=temps.end())return it->second;auto a=emit(e->a);std::string value=e->op==Op::neg?"!"+a:a+(e->op==Op::conjunction?" && ":" || ")+emit(e->b);auto n="t"+std::to_string(temps.size());temps[e.get()]=n;o<<"  const bool "<<n<<"="<<value<<";\n";return n;};
    for(auto& n:sorted){auto value=emit(c.equations.at(n));o<<"  const bool s_"<<n<<"="<<value<<";\n";}
    for(auto& n:c.outputs)o<<"  std::cout << \""<<n<<"=\" << s_"<<n<<" << '\\n';\n";
    o<<"}\n";return o.str();
}
}
