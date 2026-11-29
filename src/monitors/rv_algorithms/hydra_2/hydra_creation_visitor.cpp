#include "monitors/rv_algorithms/hydra_2/hydra_creation_visitor.h"
#include "monitors/expression_tree/atomic/constant.h"
#include "monitors/expression_tree/binary/temporal/since.h"
#include "monitors/expression_tree/binary/temporal/until.h"
#include "monitors/expression_tree/nary/bool/and.h"
#include "monitors/expression_tree/nary/bool/or.h"
#include "monitors/expression_tree/unary/bool/not.h"
#include "monitors/expression_tree/unary/first_order/counting_quantifier.h"
#include "monitors/expression_tree/unary/first_order/existential_quantifier.h"
#include "monitors/expression_tree/unary/first_order/quote_quantifier.h"
#include "monitors/expression_tree/unary/first_order/universal_quantifier.h"
#include "monitors/expression_tree/unary/temporal/next_strong.h"
#include "monitors/expression_tree/unary/temporal/previously.h"
#include "monitors/formula/formula.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/and_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/atomic_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/constant_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/counting_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/existential_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/negation_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/next_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/or_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/predicate_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/previous_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/quote_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/since_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/universal_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/until_monitor.h"
#include "spdlog/spdlog.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <utility>

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::createMonitor(const Formula &formula, const size_t parentId,
                                                                    const bool connectedEval) {
    auto newMonitor{formula.getExpr()->accept(*this, parentId, connectedEval)};
    newMonitor->setFormulaId(formula.getId());
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitAtomic(Atomic &top, const size_t parentId,
                                                                  const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    const auto [cost, prob]{costOf(top.to_string())};
    auto newMonitor{std::make_shared<AtomicMonitor>(Formula(std::make_shared<Atomic>(top)), idx, cost, prob)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitConstant(Constant &top, const size_t parentId,
                                                                    const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    // true and false occur in every rewritten F/G/O/H (true U phi, ...): use their real probabilities (clamped into
    // (0, 1)) and the smallest known cost, so that they do not skew the ranks of the temporal operators
    const double prob{top.getValue() ? 1.0 - kEpsilon : kEpsilon};
    auto newMonitor{std::make_shared<ConstantMonitor>(Formula(std::make_shared<Constant>(top)), idx, minCost, prob)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitPredicate(Predicate &top, const size_t parentId,
                                                                     const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    const auto [cost, prob]{costOf(top.getName())};
    auto newMonitor{std::make_shared<PredicateMonitor>(Formula(std::make_shared<Predicate>(top)), idx, cost, prob)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitPreviously(Previously &top, const size_t parentId,
                                                                      const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto opInterval{IntervalTemporalOperator(top.getInterval())};
    auto newMonitor{std::make_shared<PreviousMonitor>(
        Formula(std::make_shared<Previously>(top)), top.getLeft()->accept(*this, idx, connectedEval), opInterval, idx)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitNext(NextStrong &top, const size_t parentId,
                                                                const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto opInterval{IntervalTemporalOperator(top.getInterval())};
    auto newMonitor{std::make_shared<NextMonitor>(Formula(std::make_shared<NextStrong>(top)),
                                                  top.getLeft()->accept(*this, idx, connectedEval), opInterval, idx)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitSince(Since &top, const size_t parentId,
                                                                 const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto opInterval{IntervalTemporalOperator(top.getInterval())};
    auto newMonitor{std::make_shared<SinceMonitor>(Formula(std::make_shared<Since>(top)),
                                                   top.getLeft()->accept(*this, idx, connectedEval),
                                                   top.getRight()->accept(*this, idx, connectedEval), opInterval, idx)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitUntil(Until &top, const size_t parentId,
                                                                 const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto opInterval{IntervalTemporalOperator(top.getInterval())};
    auto newMonitor{std::make_shared<UntilMonitor>(Formula(std::make_shared<Until>(top)),
                                                   top.getLeft()->accept(*this, idx, connectedEval),
                                                   top.getRight()->accept(*this, idx, connectedEval), opInterval, idx)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitOr(Or &top, const size_t parentId,
                                                              const bool connectedEval) {
    std::vector<std::shared_ptr<Hydra2Monitor>> monitors;
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    for (const auto &expr : top.getExpressions())
        monitors.push_back(expr->accept(*this, idx, connectedEval));
    if (reordering)
        reorder(monitors, false);
    auto newMonitor{std::make_shared<OrMonitor>(Formula(std::make_shared<Or>(top)), monitors, idx, shortCircuiting)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitAnd(And &top, const size_t parentId,
                                                               const bool connectedEval) {
    std::vector<std::shared_ptr<Hydra2Monitor>> monitors;
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    for (const auto &expr : top.getExpressions())
        monitors.push_back(expr->accept(*this, idx, connectedEval));
    if (reordering)
        reorder(monitors, true);
    auto newMonitor{std::make_shared<AndMonitor>(Formula(std::make_shared<And>(top)), monitors, idx, shortCircuiting)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitNot(Not &top, const size_t parentId,
                                                               const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto newMonitor{std::make_shared<NegationMonitor>(Formula(std::make_shared<Not>(top)),
                                                      top.getLeft()->accept(*this, idx, connectedEval), idx)};
    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

HydraCreationVisitor2::HydraCreationVisitor2(std::map<std::string, std::array<double, 3>> predicateCosts,
                                             const bool reordering, const bool shortCircuiting,
                                             const std::vector<std::shared_ptr<DomainStorage>> &domains)
    : reordering(reordering), shortCircuiting(shortCircuiting), predicateCosts(std::move(predicateCosts)),
      domains(domains) {
    // Defaults for operands without given costs (unknown predicates, constants, atomics) inside the ranges
    // lambda in (0, 100], beta in (0, 1): the median of the given costs (so that unknown operands rank in the middle
    // of the known ones), or 1 if no positive cost is given; beta = 0.5 is the uninformed prior.
    std::vector<double> costs;
    for (const auto &[fst, snd] : this->predicateCosts)
        if (snd[0] > 0.0)
            costs.push_back(std::min(snd[0], kMaxCost));
    if (!costs.empty()) {
        std::sort(costs.begin(), costs.end());
        minCost = costs.front();
        const size_t n{costs.size()};
        defaultCost = n % 2 == 1 ? costs[n / 2] : 0.5 * (costs[n / 2 - 1] + costs[n / 2]);
    }
}

std::pair<double, double> HydraCreationVisitor2::costOf(const std::string &name) const {
    const auto it{predicateCosts.find(name)};
    if (it == predicateCosts.end())
        return {defaultCost, defaultProbability};
    // costs outside the ranges lambda in (0, 100], beta in (0, 1) are treated as unknown (lambda <= 0) or clamped
    const double cost{it->second[0] > 0.0 ? std::min(it->second[0], kMaxCost) : defaultCost};
    return {cost, std::clamp(it->second[1], kEpsilon, 1.0 - kEpsilon)};
}

void HydraCreationVisitor2::reorder(std::vector<std::shared_ptr<Hydra2Monitor>> &monitors,
                                    const bool increasing) const {
    // Operands are sorted by priority group first (higher priority first; used as evaluation-order guards), then by
    // rank within a group:
    //  - and-operator: stop on first FALSE -> optimal rank lambda / (1 - beta)
    //  - or-operator: stop on first TRUE -> optimal rank lambda / beta
    // Priority groups: the third entry of the predicate costs is the priority of a predicate; predicates without
    // given costs have priority 0 (lowest). Non-predicate operands form their own group: they are merged into the
    // group of priority 1 if that group exists, and otherwise sit between priority 1 and 0.
    const auto priorityOf = [this](const std::shared_ptr<Hydra2Monitor> &mon) -> double {
        if (!dynamic_cast<PredicateMonitor *>(mon.get()))
            return std::numeric_limits<double>::quiet_NaN(); // resolved below
        const std::string str{mon->to_string().substr(0, mon->to_string().find('('))};
        const auto it{predicateCosts.find(str)};
        return it == predicateCosts.end() ? 0.0 : it->second.at(2);
    };
    double maxPriority{0.0};
    std::vector<double> priorities;
    priorities.reserve(monitors.size());
    for (const auto &mon : monitors) {
        priorities.push_back(priorityOf(mon));
        if (!std::isnan(priorities.back()))
            maxPriority = std::max(maxPriority, priorities.back());
    }
    const double otherPriority{maxPriority >= 1.0 ? 1.0 : 0.5};

    constexpr double eps{1e-9};
    struct Entry {
        double priority;
        double rank;
        std::shared_ptr<Hydra2Monitor> mon;
    };
    std::vector<Entry> entries;
    entries.reserve(monitors.size());
    for (size_t i{0}; i < monitors.size(); ++i) {
        const double beta{monitors[i]->getSatisfactionProbability()};
        entries.push_back({std::isnan(priorities[i]) ? otherPriority : priorities[i],
                           monitors[i]->getEvalCost() / std::max(increasing ? 1.0 - beta : beta, eps), monitors[i]});
    }
    std::stable_sort(entries.begin(), entries.end(), [](const Entry &a, const Entry &b) {
        return a.priority != b.priority ? a.priority > b.priority : a.rank < b.rank;
    });
    for (size_t i{0}; i < entries.size(); ++i)
        monitors[i] = entries[i].mon;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitUniversalQuantifier(UniversalQuantifier &top,
                                                                               const size_t parentId,
                                                                               const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto newMonitor{std::make_shared<UniversalMonitor>(Formula(std::make_shared<UniversalQuantifier>(top)),
                                                       top.getLeft()->accept(*this, idx, connectedEval), idx,
                                                       findDomain(top.getVariables()), shortCircuiting)};

    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitExistentialQuantifier(ExistentialQuantifier &top,
                                                                                 const size_t parentId,
                                                                                 const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto newMonitor{std::make_shared<ExistentialMonitor>(Formula(std::make_shared<ExistentialQuantifier>(top)),
                                                         top.getLeft()->accept(*this, idx, connectedEval), idx,
                                                         findDomain(top.getVariables()), shortCircuiting)};

    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitQuoteQuantifier(QuoteQuantifier &top, const size_t parentId,
                                                                           const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto newMonitor{std::make_shared<QuoteMonitor>(Formula(std::make_shared<QuoteQuantifier>(top)),
                                                   top.getLeft()->accept(*this, idx, connectedEval), idx,
                                                   findDomain(top.getVariables()), top.getQuoteInterval().getMin(),
                                                   top.getQuoteInterval().getMax(), shortCircuiting)};

    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::shared_ptr<Hydra2Monitor> HydraCreationVisitor2::visitCountingQuantifier(CountingQuantifier &top,
                                                                              const size_t parentId,
                                                                              const bool connectedEval) {
    if (connectedEval and baseline.find(top.to_string()) != baseline.end()) {
        baseline.at(top.to_string())->registerParent(parentId);
        return baseline.at(top.to_string());
    }
    size_t idx{maxId++};
    auto newMonitor{std::make_shared<CountingMonitor>(
        Formula(std::make_shared<CountingQuantifier>(top)), top.getLeft()->accept(*this, idx, connectedEval), idx,
        findDomain(top.getVariables()), top.getOperator(), top.getNum(), shortCircuiting)};

    baseline.insert(std::make_pair<std::string, std::shared_ptr<Hydra2Monitor>>(top.to_string(), newMonitor));
    newMonitor->registerParent(parentId);
    return newMonitor;
}

std::map<std::string, std::shared_ptr<DomainStorage>>
HydraCreationVisitor2::findDomain(const std::vector<Variable> &variables) const {
    std::map<std::string, std::shared_ptr<DomainStorage>> variableValues;
    for (const auto &var : variables) {
        for (const auto &dom : domains) {
            if (dom->getName() == var.getDomain().getName()) {
                variableValues[var.getName()] = dom;
                break;
            }
        }
        if (variableValues.count(var.getName()) != 1)
            variableValues[var.getName()] = {std::make_shared<DomainStorage>(var.getDomain().getName())};
    }
    return variableValues;
}
