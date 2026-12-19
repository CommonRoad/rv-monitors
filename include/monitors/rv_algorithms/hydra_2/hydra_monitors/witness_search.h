#pragma once

#include "monitors/utils/interval.h"

#include <algorithm>
#include <cstddef>
#include <vector>

/**
 * Search for the witness of a since or until operator, i.e., for a step within the interval at which the right operand
 * holds while the left operand holds at all steps from the evaluated step up to the witness (exclusive).
 *
 * The result of each search is stored for the visited steps, so that the searches of later evaluations continue where
 * previous ones ended. If the operator is evaluated step by step, each operand is thus requested a constant number of
 * times per step (amortized), independently of the length of the interval.
 *
 * @tparam Backward True for since (search towards the begin of the trace), false for until (towards its end).
 */
template <bool Backward> class WitnessSearch {
    static constexpr size_t kUnknown{static_cast<size_t>(-1)};

    enum class State : unsigned char {
        unknown, //**< Step was not visited yet. */
        witness, //**< The closest witness is stored in pos. */
        blocked, //**< There is no witness: the left operand is violated or the trace ends before. */
        open     //**< No witness from this step up to pos (inclusive), but the left operand holds at all of them. */
    };

    struct Entry {
        State state{State::unknown};
        size_t pos{0};
    };

    std::vector<Entry> witnesses;    //**< Result of the witness search starting at each step. */
    std::vector<size_t> leftHoldsTo; //**< Last step up to which the left operand is known to hold from each step on. */

    /** Distance in time between a step and a step further in search direction. */
    static size_t distance(const std::vector<size_t> &timeStamps, const size_t from, const size_t to) {
        return Backward ? timeStamps[from] - timeStamps[to] : timeStamps[to] - timeStamps[from];
    }

    /** Checks whether there is no further step in search direction. */
    static bool isLast(const std::vector<size_t> &timeStamps, const size_t step) {
        return Backward ? step == 0 : step + 1 == timeStamps.size();
    }

    static size_t next(const size_t step) { return Backward ? step - 1 : step + 1; }

    /** Checks whether step is located before other in search direction. */
    static bool isBefore(const size_t step, const size_t other) { return Backward ? step > other : step < other; }

    /**
     * Checks whether the left operand holds at all steps from a step up to another one (exclusive).
     */
    template <typename Left> bool leftHoldsUntil(const size_t step, const size_t end, const Left &left) {
        size_t idx{step};
        bool holds{true};
        while (isBefore(idx, end)) {
            if (leftHoldsTo[idx] != kUnknown)
                idx = next(leftHoldsTo[idx]); // stored steps are located before the end of a search, so next exists
            else if (left(idx))
                idx = next(idx);
            else {
                holds = false;
                break;
            }
        }
        if (idx == step)
            return holds;
        // the left operand holds at all steps before idx
        const size_t last{Backward ? idx + 1 : idx - 1};
        for (size_t j{step}; isBefore(j, idx);) {
            const size_t following{leftHoldsTo[j] != kUnknown ? leftHoldsTo[j] : j};
            leftHoldsTo[j] = last;
            if (following == last)
                break;
            j = next(following);
        }
        return holds;
    }

    /**
     * Searches the closest witness from a step on without considering the interval.
     *
     * @param inRange Function which checks whether a step is close enough to be considered.
     */
    template <typename Left, typename Right, typename InRange>
    Entry findWitness(const std::vector<size_t> &timeStamps, const size_t step, const Left &left, const Right &right,
                      const InRange &inRange) {
        Entry result;
        size_t idx{step};
        while (true) { // the entry of each visited step is either unknown or open
            const Entry entry{witnesses[idx]};
            size_t last{idx};
            if (entry.state == State::witness or entry.state == State::blocked) {
                result = entry;
                break;
            }
            if (entry.state == State::open)
                last = entry.pos;
            else if (right(idx)) {
                result = {State::witness, idx};
                break;
            } else if (!left(idx)) {
                result = {State::blocked, idx};
                break;
            }
            if (isLast(timeStamps, last)) {
                result = {State::blocked, last};
                break;
            }
            if (!inRange(next(last))) {
                result = {State::open, last};
                break;
            }
            idx = next(last);
        }
        // propagate the result to the visited steps
        for (size_t j{step};;) {
            const Entry entry{witnesses[j]};
            witnesses[j] = result;
            if (j == idx)
                break;
            j = next(entry.state == State::open ? entry.pos : j);
        }
        return result;
    }

  public:
    /** Removes all stored results, e.g., since the trace or the operands changed. */
    void reset() {
        witnesses.clear();
        leftHoldsTo.clear();
    }

    /**
     * Evaluates the operator at a step.
     *
     * @param timeStamps Time stamps of the trace (non-decreasing).
     * @param interval Interval of the operator.
     * @param step Step of interest.
     * @param left Function which evaluates the left operand at a step.
     * @param right Function which evaluates the right operand at a step.
     * @return True iff there is a witness within the interval.
     */
    template <typename Left, typename Right> bool evaluate(const std::vector<size_t> &timeStamps,
                                                           const IntervalTemporalOperator &interval, const size_t step,
                                                           const Left &left, const Right &right) {
        if (witnesses.size() != timeStamps.size()) {
            witnesses.assign(timeStamps.size(), {});
            leftHoldsTo.assign(timeStamps.size(), kUnknown);
        }
        const auto inRange{[&](const size_t idx) {
            return !interval.isFinite() or distance(timeStamps, step, idx) <= interval.getEnd();
        }};

        // first step within the interval; the left operand has to hold at all steps before
        size_t start{step};
        if (interval.getStart() > 0) {
            const auto offset{interval.getStart()};
            if constexpr (Backward) {
                if (timeStamps[step] < offset)
                    return false;
                const auto iter{std::upper_bound(timeStamps.begin(),
                                                 timeStamps.begin() + static_cast<std::ptrdiff_t>(step) + 1,
                                                 timeStamps[step] - offset)};
                if (iter == timeStamps.begin())
                    return false;
                start = static_cast<size_t>(iter - timeStamps.begin()) - 1;
            } else {
                const auto iter{std::lower_bound(timeStamps.begin() + static_cast<std::ptrdiff_t>(step),
                                                 timeStamps.end(), timeStamps[step] + offset)};
                if (iter == timeStamps.end())
                    return false;
                start = static_cast<size_t>(iter - timeStamps.begin());
            }
            if (!inRange(start) or !leftHoldsUntil(step, start, left))
                return false;
        }

        const auto result{findWitness(timeStamps, start, left, right, inRange)};
        return result.state == State::witness and inRange(result.pos);
    }
};
