#include "monitors/rewriting/history_requirement_visitor.h"
#include "monitors/expression_tree/binary/binary.h"
#include "monitors/expression_tree/binary/temporal/since.h"
#include "monitors/expression_tree/nary/nary_interface.h"
#include "monitors/expression_tree/unary/temporal/historically.h"
#include "monitors/expression_tree/unary/temporal/once.h"
#include "monitors/expression_tree/unary/temporal/previously.h"
#include "monitors/expression_tree/unary/unary.h"
#include <algorithm>

namespace {
HistoryRequirement maxRequirement(const HistoryRequirement &first, const HistoryRequirement &second) {
    if (!first.has_value() or !second.has_value())
        return std::nullopt;
    return std::max(*first, *second);
}
} // namespace

HistoryRequirement HistoryRequirementVisitor::addBound(const Expression &pastOperator,
                                                       const HistoryRequirement &operands) {
    const Interval *interval{nullptr};
    if (const auto *prev = dynamic_cast<const Previously *>(&pastOperator))
        interval = prev->getInterval().get();
    else if (const auto *once = dynamic_cast<const Once *>(&pastOperator))
        interval = once->getInterval().get();
    else if (const auto *hist = dynamic_cast<const Historically *>(&pastOperator))
        interval = hist->getInterval().get();
    else if (const auto *since = dynamic_cast<const Since *>(&pastOperator))
        interval = since->getInterval().get();
    if (interval == nullptr or !operands.has_value() or !interval->isFinite())
        return std::nullopt;
    return static_cast<size_t>(std::max(interval->getEnd(), 0)) + *operands;
}

HistoryRequirement HistoryRequirementVisitor::compute(const std::shared_ptr<Expression> &expr) {
    if (expr == nullptr)
        return 0;

    // Binary: Since adds the bound, all others (And-like, Until, Release, Implication, Equivalence) take the maximum
    if (const auto binary = std::dynamic_pointer_cast<Binary>(expr)) {
        const auto operands{maxRequirement(compute(binary->getLeft()), compute(binary->getRight()))};
        if (std::dynamic_pointer_cast<Since>(expr))
            return addBound(*expr, operands);
        return operands;
    }

    // Unary: past operators add the bound, all others (Not, Next, Future, Globally, quantifiers, ...) keep the value
    if (const auto unary = std::dynamic_pointer_cast<Unary>(expr)) {
        const auto operand{compute(unary->getLeft())};
        if (std::dynamic_pointer_cast<Previously>(expr) or std::dynamic_pointer_cast<Once>(expr) or
            std::dynamic_pointer_cast<Historically>(expr))
            return addBound(*expr, operand);
        return operand;
    }

    // Nary: maximum over all operands
    if (const auto nary = std::dynamic_pointer_cast<NaryInterface>(expr)) {
        HistoryRequirement result{0};
        for (const auto &child : *nary)
            result = maxRequirement(result, compute(child));
        return result;
    }

    // Predicates, atomic propositions, and constants
    return 0;
}
