# Changelog

## [Unreleased]

### Added

- `MonitorInterface::setEvaluationStartTimeStep` / `RVMonitor::verify(..., startTimeStep)` (Python: `set_evaluation_start_time_step`):
  `Hydra2` only evaluates, reports, and terminates early on events from this time step on. Earlier events (e.g., the
  history of a vehicle) stay in the trace as context for past operators. This also applies to `initial_step`, which now
  evaluates the first event at or after the start time step.
- `Trace::setRecordVerdicts` (Python: `Trace.record_verdicts`) to add the verdicts of subformulas to the trace.

### Changed

- Predicate costs are `[cost, probability]` pairs (`std::array<double, 2>`); the third entry (priority group) is removed.
  `Hydra2` sorts the operands of conjunctions and disjunctions by rank only.
- Given satisfaction probabilities are clamped into [1e-4, 1 - 1e-4] instead of [1e-3, 1 - 1e-3], so that the
  probabilities 0.01 % and 99.99 % of the paper's reordering example are used as given.
- `Hydra2` no longer adds the verdicts of subformulas to the trace by default, and only builds debug messages if they are
  logged. Both slowed down the evaluation. Set `Trace.record_verdicts` to get the subformulas in `Trace.to_csv()`.
- `Hydra2` assigns the values of quantified variables to a submonitor only when it is evaluated, so submonitors skipped by
  short-circuiting cause no effort.
- The since and until monitors of `Hydra2` continue the search of previous evaluations instead of scanning the whole
  interval again. The operands are requested a constant number of times per step (amortized), independently of the
  length of the interval.
- `Hydra2` no longer copies the event of a step to evaluate a constant and no longer copies the constants to update
  constant domains.
- `Hydra2` only visits the monitors that store verdicts to remove verdicts which are no longer required, instead of all
  monitors.

### Fixed

- Negation binds to the next unary expression. `!` followed by a predicate with arguments or by a temporal operator
  (e.g., `!lo(x) & X(hi(x))`, `!X(q) & p`) negated the remainder of the conjunction, disjunction, implication, until,
  or since formula (`!(lo(x) & X(hi(x)))`). Formulas that negate a bracketed expression, an atomic proposition, or a
  boolean were not affected.

## [1.0.0]

First public release.

### Added

- Runtime verification algorithms for finite traces:
  - Dynamic Programming (`DynamicProgrammingLTL`)
  - Event Consuming (`EventConsumingLTL`), including past-time evaluation
  - MTL Event Consuming (`MTLEventConsuming`)
  - Multi-transition and binary-transition finite state machines (`MtFsm`, `BttFsm`)
  - Multi-head monitoring (`Hydra`) and extended multi-head monitoring for first-order MTL (`Hydra2`)
    with predicate reordering, short-circuiting, connected evaluation, and several formula evaluation modes
- ANTLR 4–based parsers for formulas and logs.
- Domains and functions for first-order formulas (`DomainStorage`, `DomainCollection`, `ConstantCollection`, `Function`).
- Python bindings (`rvm`) based on nanobind.
- Documentation on development, documentation generation, and licensing.

### Changed

- Relicensed from CC BY-NC-SA 4.0 to the BSD 3-Clause License (see `THIRD_PARTY_NOTICES.md` for third-party components).

[1.0.0]: https://github.com/CommonRoad/rv-monitors/releases/tag/1.0.0
