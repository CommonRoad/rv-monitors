#include "monitors/rv_algorithms/hydra_2/hydra_monitors/since_monitor.h"

#include <algorithm>
#include <cmath>

bool SinceMonitor::left(const size_t stepNumber) {
    return validAt(*domainValueArguments, timeStepsTrace.at(stepNumber)) and
           subMonitorLeft->step(monitorId, stepNumber).value;
}

bool SinceMonitor::right(const size_t stepNumber) {
    return validAt(*domainValueArguments, timeStepsTrace.at(stepNumber)) and
           subMonitorRight->step(monitorId, stepNumber).value;
}

Verdict SinceMonitor::concreteStep(size_t /*parentId*/, const size_t stepNumber) {
    if (stepNumber >= timeStepsTrace.size())
        return {false};
    const bool value{witnessSearch.evaluate(
        timeStepsTrace, interval, stepNumber, [this](const size_t step) { return left(step); },
        [this](const size_t step) { return right(step); })};
    return {timeStepsTrace.at(stepNumber), value};
}

double SinceMonitor::computeSatisfactionProbability(const std::shared_ptr<Hydra2Monitor> &left,
                                                    const std::shared_ptr<Hydra2Monitor> &right,
                                                    const IntervalTemporalOperator &iv) {
    size_t end{0};
    if (iv.isFinite() and !iv.isEmpty())
        end = iv.getEnd();
    else
        end = 100; // todo provide value as parameter
    double probability{0.0};
    for (size_t i{iv.getStart()}; i <= end; ++i) {
        probability += right->getSatisfactionProbability() *
                       std::pow(1 - right->getSatisfactionProbability(), i - iv.getStart()) *
                       std::pow(left->getSatisfactionProbability(), i);
    }
    return std::clamp(probability, 0.0, 1.0); // the sum can slightly exceed 1 due to rounding
}

void SinceMonitor::setTrace(const std::shared_ptr<Trace> &tra,
                            const std::vector<std::shared_ptr<DomainStorage>> &domains) {
    subMonitorLeft->setTrace(tra, domains);
    subMonitorRight->setTrace(tra, domains);
    timeStepsTrace = {};
    witnessSearch.reset();
    for (const auto &event : tra->getTrace())
        timeStepsTrace.push_back(event.getTimeStep());
    trace = tra;
}
void SinceMonitor::reset() {
    Hydra2Monitor::reset();
    subMonitorRight->reset();
    subMonitorLeft->reset();
    timeStepsTrace = {};
    witnessSearch.reset();
}

std::shared_ptr<Hydra2Monitor> SinceMonitor::clone(const std::vector<std::string> &domValNames) {
    if (auto tmpCopy{Hydra2Monitor::clone(domValNames)}; tmpCopy != nullptr)
        return tmpCopy;
    const auto clonedMonitor = std::make_shared<SinceMonitor>(*this);
    clonedMonitor->subMonitorRight = subMonitorRight->clone(domValNames);
    clonedMonitor->subMonitorLeft = subMonitorLeft->clone(domValNames);
    clonedMonitor->witnessSearch.reset();
    return resetClonedMonitor(clonedMonitor, domValNames);
}

std::string SinceMonitor::to_string() {
    std::string itv{" "};
    std::string end{};
    if (!interval.isEmpty()) {
        if (!interval.isFinite())
            end = "inf";
        else
            end = std::to_string(interval.getEnd());
        itv = "[" + std::to_string(interval.getStart()) + ", " + end + "] ";
    }
    return "(" + subMonitorLeft->to_string() + " S" + itv + subMonitorRight->to_string() + ")";
}

void SinceMonitor::applyDomainValues(const SharedDomainValues &vals) {
    domainValueArguments = vals;
    subMonitorRight->deferDomainValues(vals);
    subMonitorLeft->deferDomainValues(vals);
}

void SinceMonitor::to_tree(std::map<size_t, std::tuple<std::string, std::vector<size_t>>> &tree) {
    if (tree.find(monitorId) != tree.end())
        return;
    tree.insert({monitorId,
                 {formula.getExpr()->getSymbol(), {subMonitorLeft->getMonitorID(), subMonitorRight->getMonitorID()}}});
    subMonitorLeft->to_tree(tree);
    subMonitorRight->to_tree(tree);
}
