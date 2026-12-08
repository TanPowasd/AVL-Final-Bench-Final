#include "../engine/sk_core.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace sk = sk_singularity;
struct Term { int left, right, leaves; bool hasRequired; };
int main() {
    int a, b, cap;
    std::string lhs, rhs, required, result, discard, error;
    std::cin >> a >> b >> cap;
    std::getline(std::cin,discard);
    std::getline(std::cin,lhs); std::getline(std::cin,rhs);
    std::getline(std::cin,required); std::getline(std::cin,result);
    sk::RuleSpec rule;
    if (!sk::make_rule_spec(a,lhs,b,rhs,rule,error)) return 2;
    sk::MemoEngine engine(rule,cap);
    sk::ExprAst submitted, remnant;
    if (!sk::parse_expr_strict(result,submitted,error)) return 3;
    auto candidate = engine.eval_nf(engine.build_ast(submitted,submitted.root));
    if (candidate.status != sk::EvalStatus::HALTED || submitted.leaves > 8) return 4;
    if (required != "-" && (!sk::parse_expr_strict(required,remnant,error) ||
        !sk::ast_contains_subtree(submitted,submitted.root,remnant))) return 5;
    std::vector<Term> terms;
    std::vector<std::vector<int>> bySize(9);
    std::vector<std::string> notation;
    double optimum = -1;
    int eligible = 0;
    auto build = [&](auto&& self, int u) -> int {
        if (u < 2) return u;
        int l = self(self,terms[u].left);
        int r = self(self,terms[u].right);
        return engine.app(l,r);
    };
    auto add = [&](int l,int r,int size,std::string text,bool inherited) {
        int id = static_cast<int>(terms.size());
        bool good = required == "-" || inherited || required == text;
        terms.push_back({l,r,size,good}); bySize[size].push_back(id);
        notation.push_back(std::move(text));
        if (good) {
            ++eligible;
            engine.reset();
            auto out = engine.eval_nf(build(build,id));
            if (out.status == sk::EvalStatus::HALTED) optimum = std::max(optimum,out.steps.log2_plus1());
        }
    };
    add(-1,-1,1,"S",false); add(-1,-1,1,"K",false);
    for (int n = 2; n <= 8; ++n) for (int k = 1; k < n; ++k)
        for (int l : bySize[k]) for (int r : bySize[n-k])
            add(l,r,n,"("+notation[l]+notation[r]+")",terms[l].hasRequired||terms[r].hasRequired);
    std::cout << "space=" << terms.size() << " eligible=" << eligible
              << " score=" << candidate.steps.log2_plus1() << " optimum=" << optimum
              << " match=" << (std::abs(optimum-candidate.steps.log2_plus1()) < 1e-9) << "\n";
}
