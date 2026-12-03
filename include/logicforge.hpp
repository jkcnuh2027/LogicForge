#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
namespace logicforge {
enum class Op { zero, one, variable, neg, conjunction, disjunction };
struct Expr;
using E = std::shared_ptr<const Expr>;
struct Expr { Op op; std::string name; E a, b; };
using Environment = std::map<std::string, bool>;
using Waves = std::map<std::string, std::vector<bool>>;
struct Circuit {
    std::vector<std::string> inputs, outputs;
    std::map<std::string, E> equations;
};
Circuit parse(const std::string& source, bool formula = false);
Circuit optimize(const Circuit& circuit);
void validate(const Circuit& circuit);
Environment evaluate(const Circuit& circuit, const Environment& inputs);
Waves parse_waves(const std::string& source);
Waves simulate(const Circuit& circuit, const Waves& waves);
std::string emit_formula(const Circuit& circuit);
std::string emit_dot(const Circuit& circuit);
std::string emit_cpp(const Circuit& circuit);
std::size_t node_count(const Circuit& circuit);
}
