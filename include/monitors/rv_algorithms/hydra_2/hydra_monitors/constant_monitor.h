#pragma once

#include "hydra_monitor.h"
#include <memory>
#include <utility>

/**
 * Hydra2 monitor representing Constant (true/false).
 */
class ConstantMonitor final : public Hydra2Monitor {
  public:
    /**
     * Constructor.
     *
     * @param formula Formula to be monitored.
     * @param monitorId ID of monitor.
     * @param evalCost Evaluation cost used for reordering, in (0, 100].
     * @param satisfactionProbability Satisfaction probability used for reordering, in (0, 1).
     */
    ConstantMonitor(Formula formula, const size_t monitorId, const double evalCost = 1.0,
                    const double satisfactionProbability = 0.5)
        : Hydra2Monitor(std::move(formula), monitorId, evalCost, satisfactionProbability) {}

    /**
     * Performs concrete step of constant monitor. It evaluates the trace element of the concrete step. Returns false if
     * stepNumber >= traceLength.
     *
     * @param parentId ID of parent monitor.
     * @param stepNumber Current step/position in trace.
     * @return Verdict for monitoring step result.
     */
    Verdict concreteStep(size_t parentId, size_t stepNumber) override;

    /**
     * Setter for trace.
     *
     * @param tra Trace.
     * @param domains List of domains.
     */
    void setTrace(const std::shared_ptr<Trace> &tra,
                  const std::vector<std::shared_ptr<DomainStorage>> &domains = {}) override;

    /**
     * Adds domain value in other monitors. Not relevant for constant monitor.
     *
     * @param vals Domain values which should be added.
     */
    void addDomainValues(const std::vector<DomainValue> &vals) override;

    /**
     * Clones this monitor.
     *
     * @param domValNames List of domain value names.
     * @return New shared_ptr of this monitor.
     */
    std::shared_ptr<Hydra2Monitor> clone(const std::vector<std::string> &domValNames) override;

    /**
     * Creates string representation of monitor.
     *
     * @return String representing monitor.
     */
    std::string to_string() override;
};
