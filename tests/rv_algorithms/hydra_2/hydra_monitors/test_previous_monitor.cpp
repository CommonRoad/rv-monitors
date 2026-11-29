#include "../hydra_test_utils.h"
#include "monitors/collections/domain.h"
#include "monitors/parser/parser.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/atomic_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/previous_monitor.h"
#include "monitors/utils/utils.h"
#include "test_or_monitor.h"

TEST(TestPreviousMonitor, testPreviousMonitorEvaluationStandard) {
    const std::shared_ptr<Trace> trace =
        Utils::createTrace({"a"}, {{"a"}, {}, {"a"}, {"a"}}, std::vector<size_t>{0, 1, 2, 3});
    Formula formula = Parser::parse("P[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{PreviousMonitor(formula, mon1, operatorInterval, 1)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    EXPECT_EQ(mon.concreteStep(0, 1).value, true);
    EXPECT_EQ(mon.concreteStep(0, 2).value, false);
    EXPECT_EQ(mon.concreteStep(0, 3).value, true);
    EXPECT_EQ(mon.concreteStep(0, 4).value, false);
}

TEST(TestPreviousMonitor, testPreviousMonitorEvaluationInterval) {
    const std::shared_ptr<Trace> trace =
        Utils::createTrace({"a"}, {{"a"}, {}, {"a"}, {"a"}}, std::vector<size_t>{0, 1, 2, 10});
    Formula formula = Parser::parse("P[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{PreviousMonitor(formula, mon1, operatorInterval, 1)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    EXPECT_EQ(mon.concreteStep(0, 1).value, true);
    EXPECT_EQ(mon.concreteStep(0, 2).value, false);
    EXPECT_EQ(mon.concreteStep(0, 3).value, false);
    EXPECT_EQ(mon.concreteStep(0, 4).value, false);
}

TEST(TestPreviousMonitor, testToString) {
    Formula formula = Parser::parse("P[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{PreviousMonitor(formula, mon1, operatorInterval, 1)};
    EXPECT_EQ(mon.to_string(), "P[0, 4](a)");

    formula = Parser::parse("P[0, inf](a)");
    formulaA = Parser::parse("a");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator(0);
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon = PreviousMonitor(formula, mon1, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "P[0, inf](a)");

    formula = Parser::parse("P(a)");
    formulaA = Parser::parse("a");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator();
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon = PreviousMonitor(formula, mon1, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "P(a)");
}

TEST(TestPreviousMonitor, testReset) {
    Formula formula = Parser::parse("P[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{PreviousMonitor(formula, mon1, IntervalTemporalOperator(0, 4), 1)};
    EXPECT_NO_THROW(mon.reset());
}

// Short-circuiting skipped steps of the temporal monitors, which left their head positions in a wrong state.
TEST(TestPreviousMonitor, previousAfterSkippedSteps) {
    hydraTestUtils::expectVerdicts("G(q -> P[0, 3](G(r)))",
                                   Utils::createTrace({"q", "r"}, {{}, {"q"}, {"q", "r"}}, {1, 2, 3}),
                                   {{1, true}, {2, false}, {3, false}});
}

TEST(TestPreviousMonitor, quantifiedPreviousAfterSkippedSteps) {
    hydraTestUtils::expectVerdicts("G(Q[0.0, 0.4] x in D. (P[0, 2](r) & x))",
                                   Utils::createTrace({"a", "b", "c", "r"}, {{"b", "c", "r"}, {"b", "c"}}, {12, 14}),
                                   {{12, true}, {14, false}}, hydraTestUtils::threeAtomDomain());
}

// P did not check whether the domain value exists at the previous step, so P(!p(x)) held for a value x which was not
// yet in the domain there (as for X, U, and S).
TEST(TestPreviousMonitor, previousChecksValidityOfDomainValueAtPreviousStep) {
    const auto trace{hydraTestUtils::createTraceWithVariable(
        3, {std::make_shared<Function<bool, size_t, std::string>>(Function<bool, size_t, std::string>(
               "p", {"timeStep", "val"}, [](size_t, const std::string &) { return false; },
               hydraTestUtils::sizeTStringArgs))})};
    // D = {a} at time step 0 and {a, b} afterwards
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"},
            [](const size_t step) {
                return step == 0 ? std::vector<std::any>{std::string("a")}
                                 : std::vector<std::any>{std::string("a"), std::string("b")};
            },
            hydraTestUtils::createDomain3Arguments))};
    const std::vector domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", domainFunction, [](const std::any &val) { return std::any_cast<std::string>(val); },
        [](const size_t timeStep, const std::any &val) {
            return std::any_cast<std::string>(val) != "b" or timeStep >= 1;
        }))};
    // At step 1, x = b does not exist at step 0, so the universally quantified P(!p(x)) is violated.
    Formula formula = Parser::parse("A x in D. P(!p(x))");
    formula.setId("R1");
    hydraTestUtils::executeHydraEval(trace, {formula}, {{{0, false}, {1, false}, {2, true}}}, domains);
}
