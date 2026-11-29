#pragma once

#include "monitors/utils/interval.h"
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

class Hydra2Monitor;

class Formula;

class Expression;

class Unary;

class Binary;

class nary_interface;

class Atomic;

class Constant;

class And;

class Or;

class Xor;

class Implication;

class Not;

class Future;

class Globally;

class NextStrong;

class NextWeak;

class Once;

class Previously;

class Release;

class Until;

class Since;

class Historically;

class Trace;

class EventOperator;

class ResolvingOperator;

class DerivingOperator;

class Equivalence;

class Predicate;

class UniversalQuantifier;

class ExistentialQuantifier;

class QuoteQuantifier;

class CountingQuantifier;

class Variable;

class DomainStorage;

/**
 * Creates Hydra2 monitors.
 */
class HydraCreationVisitor2 {
  public:
    /**
     * Constructor for Hydra2 monitor.
     *
     * @param predicateCosts Cost assigned to predicates consisting of evaluation cost in interval (0, 100],
     * satisfaction probability in interval (0, 1). Values outside are clamped (cost > 100 to 100, probability into
     * [1e-3, 1 - 1e-3]); a cost <= 0 counts as unknown. The third entry is the
     * priority (evaluation-order guard): operands are sorted by priority group first (higher first; predicates without
     * costs have priority 0, non-predicate operands form their own group), then by rank within a group.
     * @param reordering Boolean indicating whether the formula should be reordered based on the predicate costs.
     * @param shortCircuiting Boolean indicating whether short-circuiting should be used.
     */
    HydraCreationVisitor2(std::map<std::string, std::array<double, 3>> predicateCosts, bool reordering = true,
                          bool shortCircuiting = true, const std::vector<std::shared_ptr<DomainStorage>> &domains = {});

    /**
     * Base function for creating Hydra2 monitor.
     *
     * @param formula Formula for which monitor should be created.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    std::shared_ptr<Hydra2Monitor> createMonitor(const Formula &formula, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Atomic Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitAtomic(Atomic &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Constant Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitConstant(Constant &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Previous Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitPreviously(Previously &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Predicate Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitPredicate(Predicate &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Next Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitNext(NextStrong &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Since Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitSince(Since &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Until Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitUntil(Until &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Or Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitOr(Or &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 And Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitAnd(And &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Not Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitNot(Not &top, size_t parentId, bool connectedEval);

    /**
     * Visitor for creating Hydra2 Universal Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connected evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitUniversalQuantifier(UniversalQuantifier &top, size_t parentId,
                                                                          bool connectedEval);

    /**
     * Visitor for creating Hydra2 Existential Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connection evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitExistentialQuantifier(ExistentialQuantifier &top, size_t parentId,
                                                                            bool connectedEval);

    /**
     * Visitor for creating Hydra2 Quote Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connection evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitQuoteQuantifier(QuoteQuantifier &top, size_t parentId,
                                                                      bool connectedEval);

    /**
     * Visitor for creating Hydra2 Counting Monitor.
     *
     * @param top Temporal operator expression.
     * @param parentId ID of parent monitor.
     * @param connectedEval Boolean indicating whether connection evaluation should be used.
     * @return Created monitor.
     */
    [[nodiscard]] std::shared_ptr<Hydra2Monitor> visitCountingQuantifier(CountingQuantifier &top, size_t parentId,
                                                                         bool connectedEval);

  private:
    size_t maxId{0}; //**< Maximum ID which is currently assigned to sub-monitor. */
    mutable bool
        reordering; //**< Boolean indicating whether the formula should be reordered based on the predicate costs. */
    mutable bool shortCircuiting; //**< Boolean indicating whether short-circuiting should be used. */
    std::map<std::string, std::shared_ptr<Hydra2Monitor>>
        baseline; //**< Stores unique formula sub-sets which can be shared within monitor. Only relevant for connected
                  // evaluation */
    mutable std::map<std::string, std::array<double, 3>>
        predicateCosts; //**< Cost assigned to predicates consisting of evaluation cost in interval [0, 100],
                        // satisfaction probability in interval [0, 1]. Third entry is the priority. */
    static constexpr double kMaxCost{100.0}; //**< Maximum cost. */
    static constexpr double kEpsilon{1e-3};  //**< Bound of probabilities away from 0 and 1. */
    double minCost{1.0};                     //**< Smallest given cost (cost of constants), 1 if none is given. */
    double defaultCost{1.0};                 //**< Cost for operands without given cost (median of given costs or 1). */
    double defaultProbability{0.5};          //**< Satisfaction probability for operands without given probability. */
    std::vector<std::shared_ptr<DomainStorage>> domains;

    /** Cost and satisfaction probability of the predicate or atomic with the given name (defaults if unknown). */
    [[nodiscard]] std::pair<double, double> costOf(const std::string &name) const;

    /**
     * Resorts the formula based on predicate costs.
     *
     * @param monitors List of monitors.
     * @param increasing Boolean indicating whether predicates should be ordered in increasing or decreasing order based
     * on cost value (and-> increasing, or->decreasing).
     */
    void reorder(std::vector<std::shared_ptr<Hydra2Monitor>> &monitors, bool increasing) const;

    /**
     * Finds domain for variables.
     *
     * @param variables List of variables.
     * @return Map from variable name to domain.
     */
    std::map<std::string, std::shared_ptr<DomainStorage>> findDomain(const std::vector<Variable> &variables) const;
};
