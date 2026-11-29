#include "../hydra_test_utils.h"
#include "monitors/parser/parser.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/atomic_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/next_monitor.h"
#include "monitors/utils/utils.h"
#include "test_or_monitor.h"

TEST(TestNextMonitor, testNextMonitorEvaluationStandard) {
    const std::shared_ptr<Trace> trace =
        Utils::createTrace({"a"}, {{"a"}, {}, {"a"}, {"a"}}, std::vector<size_t>{0, 1, 2, 3});
    Formula formula = Parser::parse("X[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{NextMonitor(formula, mon1, operatorInterval, 1)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    EXPECT_EQ(mon.concreteStep(0, 1).value, true);
    EXPECT_EQ(mon.concreteStep(0, 2).value, true);
    EXPECT_EQ(mon.concreteStep(0, 3).value, false);
    EXPECT_EQ(mon.concreteStep(0, 4).value, false);
}

TEST(TestNextMonitor, testNextMonitorEvaluationInterval) {
    const std::shared_ptr<Trace> trace =
        Utils::createTrace({"a"}, {{"a"}, {}, {"a"}, {"a"}}, std::vector<size_t>{0, 1, 2, 10});
    Formula formula = Parser::parse("X[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{NextMonitor(formula, mon1, operatorInterval, 1)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    EXPECT_EQ(mon.concreteStep(0, 1).value, true);
    EXPECT_EQ(mon.concreteStep(0, 2).value, false);
    EXPECT_EQ(mon.concreteStep(0, 3).value, false);
    EXPECT_EQ(mon.concreteStep(0, 4).value, false);
}

TEST(TestNextMonitor, testToString) {
    Formula formula = Parser::parse("X[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{NextMonitor(formula, mon1, operatorInterval, 1)};
    EXPECT_EQ(mon.to_string(), "X[0, 4](a)");

    formula = Parser::parse("X[0, inf](a)");
    formulaA = Parser::parse("a");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator(0);
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon = NextMonitor(formula, mon1, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "X[0, inf](a)");

    formula = Parser::parse("X(a)");
    formulaA = Parser::parse("a");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator();
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon = NextMonitor(formula, mon1, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "X(a)");
}

TEST(TestNextMonitor, testReset) {
    Formula formula = Parser::parse("X[0, 4](a)");
    Formula formulaA = Parser::parse("a");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon{NextMonitor(formula, mon1, operatorInterval, 1)};
    EXPECT_NO_THROW(mon.reset());
}

// X[l, inf] compared the lower bound with the absolute time stamp instead of the time difference.
TEST(TestNextMonitor, nextUnboundedIntervalUsesTimeDifference) {
    hydraTestUtils::expectVerdicts("G(X[2, inf](a))", Utils::createTrace({"a"}, {{}, {"a"}}, {10, 11}),
                                   {{10, false}, {11, false}});
    hydraTestUtils::expectVerdicts("G(X[2, inf](a))", Utils::createTrace({"a"}, {{}, {"a"}}, {0, 5}),
                                   {{0, true}, {5, false}});
}

// X at the last position returned true if its sub-formula is a past formula.
TEST(TestNextMonitor, nextAtLastPositionOverPastFormula) {
    hydraTestUtils::expectVerdicts("G(X(O(a)))", Utils::createTrace({"a"}, {{"a"}, {"a"}}, {0, 1}),
                                   {{0, true}, {1, false}});
    hydraTestUtils::expectVerdicts("G(X(H(a)))", Utils::createTrace({"a"}, {{"a"}, {"a"}}, {0, 1}),
                                   {{0, true}, {1, false}});
}

// X at the last position returned true over a negated sub-formula.
TEST(TestNextMonitor, nextAtLastPositionOverNegation) {
    hydraTestUtils::expectVerdicts("G(X(!(X[0, 2](a))))", Utils::createTrace({"a"}, {{}}, {0}), {{0, false}});
}

// X[l, inf] held for equal time stamps although the time difference 0 is below the lower bound.
TEST(TestNextMonitor, nextUnboundedIntervalWithEqualTimeStamps) {
    hydraTestUtils::expectVerdicts("G(X[1, inf](a))", Utils::createTrace({"a"}, {{}, {"a"}}, {4, 4}),
                                   {{4, false}, {4, false}});
}

TEST(TestNextMonitor, nextAfterSkippedSteps) {
    hydraTestUtils::expectVerdicts("G(q & X[2, 3](r))",
                                   Utils::createTrace({"q", "r"}, {{"q"}, {}, {"q"}, {"r"}}, {3, 6, 9, 9}),
                                   {{3, false}, {6, false}, {9, false}, {9, false}});
    hydraTestUtils::expectVerdicts("G(X[0, 3](q) | (p S r))",
                                   Utils::createTrace({"p", "q", "r"}, {{}, {"r"}, {}, {"q"}}, {11, 11, 13, 15}),
                                   {{11, false}, {11, true}, {13, true}, {15, false}});
}

// Verdict && threw since the next monitor returned the time stamp of a previous step after skipped steps.
TEST(TestNextMonitor, quantifiedNextAfterSkippedSteps) {
    hydraTestUtils::expectVerdicts(
        "G(E x, y in D. ((X[0, 4](p) & x) | y))",
        Utils::createTrace({"a", "b", "c", "p"}, {{"b", "c"}, {"a", "b"}, {"b", "c"}}, {3, 4, 5}),
        {{3, true}, {4, true}, {5, true}}, hydraTestUtils::threeAtomDomain());
}
