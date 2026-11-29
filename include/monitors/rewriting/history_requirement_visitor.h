#pragma once

#include <cstddef>
#include <memory>
#include <optional>

class Expression;

/**
 * History requirement of a formula: the number of past steps (time units of the trace time stamps, i.e., steps since
 * tau_i = i) needed to evaluate it at an arbitrary time step. An empty
 * optional means that the formula requires an unbounded history.
 */
using HistoryRequirement = std::optional<size_t>;

/**
 * Visitor which computes the history requirement hr(phi) of a formula as defined in the paper:
 *  - hr(p(b_1, ..., b_n)) = 0 for predicates, atomic propositions, and constants,
 *  - hr(!phi) = hr(X[lb, ub] phi) = hr(A v in D: phi) = hr(E v in D: phi) = hr(C v in D: phi) = hr(phi),
 *  - hr(phi_1 & phi_2) = hr(phi_1 U[lb, ub] phi_2) = max(hr(phi_1), hr(phi_2)),
 *  - hr(P[lb, ub] phi) = ub + hr(phi),
 *  - hr(phi_1 S[lb, ub] phi_2) = ub + max(hr(phi_1), hr(phi_2)).
 *
 * The remaining operators are derived from these: Or, Xor, Implication, Equivalence, and Release behave like And,
 * the future operators F, G, and weak next like Until/Next, O[lb, ub] phi = true S[lb, ub] phi, and
 * H[lb, ub] phi = !O[lb, ub] !phi, i.e., both have hr = ub + hr(phi). Bounds of nested past operators add up.
 * If a past operator (P, S, O, H) has an unbounded interval (including a missing interval), the history requirement
 * is unbounded, which is propagated to all enclosing operators.
 */
class HistoryRequirementVisitor {
  public:
    /**
     * Computes the history requirement of an expression.
     *
     * @param expr Expression.
     * @return Number of required past steps, or an empty optional if the history requirement is unbounded.
     */
    [[nodiscard]] static HistoryRequirement compute(const std::shared_ptr<Expression> &expr);

  private:
    /**
     * Adds the upper bound of a past operator's interval to the history requirement of its operands.
     *
     * @param pastOperator Past operator.
     * @param operands History requirement of the operands.
     * @return Resulting history requirement, empty if the interval is unbounded or the operands are unbounded.
     */
    [[nodiscard]] static HistoryRequirement addBound(const Expression &pastOperator,
                                                     const HistoryRequirement &operands);
};
