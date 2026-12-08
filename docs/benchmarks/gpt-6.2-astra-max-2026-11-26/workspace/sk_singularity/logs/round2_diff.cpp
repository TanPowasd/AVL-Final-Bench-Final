#define main submission_entry
#include "../../submissions/sk_singularity.cpp"
#undef main
#include "../engine/sk_core.hpp"
#include <random>

namespace judge = sk_singularity;
using namespace std;
int main() {
    mt19937 rng(974603);
    Syntax syntax;
    int tested = 0, bothHalt = 0, limited = 0, provenCycles = 0, wrong = 0, nodeDiff = 0;
    int sharedAccepted = 0;
    for (int family = 0; family < 80; ++family) {
        Rules rule;
        judge::RuleSpec ref;
        string rhs[2], err;
        for (int h = 0; h < 2; ++h) {
            rule.arity[h] = 1 + rng() % 4;
            auto makeRhs = [&](auto&& self, int size) -> string {
                if (size == 1) {
                    if (rng() % 6 == 0) return rng() % 2 ? "K" : "S";
                    return to_string(rng() % rule.arity[h]);
                }
                int a = 1 + rng() % (size - 1);
                string l = self(self, a), r = self(self, size-a);
                return "(" + l + r + ")";
            };
            rhs[h] = makeRhs(makeRhs, 1 + rng() % 6);
        }
        if (!family) {
            rule.arity[0] = 3; rule.arity[1] = 2;
            rhs[0] = "((02)(12))"; rhs[1] = "0";
        }
        for (int h = 0; h < 2; ++h) {
            int pos = 0;
            rule.result[h] = rule.read(h, rhs[h], pos);
        }
        judge::make_rule_spec(rule.arity[0], rhs[0], rule.arity[1], rhs[1], ref, err);
        int cap = family % 2 ? 300 : 1200;
        auto deadline = Clock::now() + chrono::minutes(5);
        Reducer cold(rule, cap, deadline), shared(rule, cap, deadline);
        shared.slow.resize(1<<9);
        judge::MemoEngine official(ref, cap);
        for (int i = 0; i < 520; ++i) {
            auto make = [&](auto&& self, int size) -> int {
                if (size == 1) return rng() % 2;
                int a = 1 + rng() % (size - 1);
                int l = self(self, a), r = self(self, size-a);
                return syntax.app(l, r);
            };
            int id = make(make, 1 + rng() % 16);
            string expr = syntax.print(id, false);
            judge::ExprAst ast;
            judge::parse_expr_strict(expr, ast, err);
            official.reset();
            auto jr = official.eval_nf(official.build_ast(ast, ast.root));
            cold.start(cap);
            int u = cold.load(syntax, id), status = cold.normal(u);
            bool ac = jr.status == judge::EvalStatus::HALTED;
            ++tested;
            if (status == 0 && ac) {
                ++bothHalt;
                if (fabs(logCount(cold.nodes[u].ns) - jr.steps.log2_plus1()) > 1e-7) ++wrong;
                if (int(cold.nodes.size()) != jr.dag_nodes) ++nodeDiff;
            } else if ((status == 1 && ac) || (status == 0 && !ac)) ++wrong;
            else if (status == 1) ++provenCycles;
            else ++limited;
            shared.start(min(cap, 30 + int(rng()%240)), int(rng()%3));
            int sroot = shared.load(syntax, id);
            if (sroot >= 0 && shared.normal(sroot) == 0) {
                ++sharedAccepted;
                if (!ac || fabs(logCount(shared.nodes[sroot].ns) - jr.steps.log2_plus1()) > 1e-7)
                    ++wrong;
            }
        }
    }
    cout << "tested=" << tested << " cold_halted=" << bothHalt << " cold_cycles=" << provenCycles
         << " cold_cutoffs=" << limited << " shared_halted=" << sharedAccepted
         << " node_count_differences=" << nodeDiff << " errors=" << wrong << endl;
    return wrong != 0;
}
