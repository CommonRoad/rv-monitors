#include "../hydra_test_utils.h"
#include "monitors/expression_tree/atomic/constant.h"
#include "monitors/parser/parser.h"
#include "monitors/rv_algorithms/hydra_2/hydra.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/atomic_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/until_monitor.h"
#include "monitors/utils/utils.h"
#include "test_or_monitor.h"

#include <numeric>

TEST(TestUntilMonitor, testUntilMonitorEvaluation) {
    const std::shared_ptr<Trace> trace =
        Utils::createTrace({"a", "b"}, {{"a"}, {"a"}, {"b"}, {}, {"a", "b"}, {"a"}, {"a", "b"}, {"a"}, {"b"}},
                           std::vector<size_t>{0, 1, 2, 3, 4, 5, 6, 20, 30});
    Formula formula = Parser::parse("a U[0, 4] b");
    Formula formulaA = Parser::parse("a");
    Formula formulaB = Parser::parse("b");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<AtomicMonitor>(formulaB, 3)};
    mon2->registerParent(1);
    auto mon{UntilMonitor(formula, mon1, mon2, operatorInterval, 1)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.step(0, 0).value, true);
    EXPECT_EQ(mon.step(0, 1).value, true);
    EXPECT_EQ(mon.step(0, 2).value, true);
    EXPECT_EQ(mon.step(0, 3).value, false);
    EXPECT_EQ(mon.step(0, 4).value, true);
    EXPECT_EQ(mon.step(0, 5).value, true);
    EXPECT_EQ(mon.step(0, 6).value, true);
    EXPECT_EQ(mon.step(0, 7).value, false);
    EXPECT_EQ(mon.step(0, 8).value, true);
}

TEST(TestUntilMonitor, testToString) {
    Formula formula = Parser::parse("a U[0, 4]  b");
    Formula formulaA = Parser::parse("a");
    Formula formulaB = Parser::parse("b");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<AtomicMonitor>(formulaB, 3)};
    mon2->registerParent(1);
    auto mon{UntilMonitor(formula, mon1, mon2, operatorInterval, 1)};
    EXPECT_EQ(mon.to_string(), "(a U[0, 4] b)");

    formula = Parser::parse("a U[0, inf]  b");
    formulaA = Parser::parse("a");
    formulaB = Parser::parse("b");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator(0);
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon2 = std::make_shared<AtomicMonitor>(formulaB, 3);
    mon2->registerParent(1);
    mon = UntilMonitor(formula, mon1, mon2, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "(a U[0, inf] b)");

    formula = Parser::parse("a U b");
    formulaA = Parser::parse("a");
    formulaB = Parser::parse("b");
    formula.setId("R1");
    operatorInterval = IntervalTemporalOperator();
    mon1 = std::make_shared<AtomicMonitor>(formulaA, 2);
    mon1->registerParent(1);
    mon2 = std::make_shared<AtomicMonitor>(formulaB, 3);
    mon2->registerParent(1);
    mon = UntilMonitor(formula, mon1, mon2, operatorInterval, 1);
    EXPECT_EQ(mon.to_string(), "(a U b)");
}

TEST(TestUntilMonitor, testReset) {
    Formula formula = Parser::parse("a U[0, 4]  b");
    Formula formulaA = Parser::parse("a");
    Formula formulaB = Parser::parse("b");
    formula.setId("R1");
    auto operatorInterval{IntervalTemporalOperator(0, 4)};
    auto mon1{std::make_shared<AtomicMonitor>(formulaA, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<AtomicMonitor>(formulaB, 3)};
    mon2->registerParent(1);
    auto mon{UntilMonitor(formula, mon1, mon2, operatorInterval, 1)};
    EXPECT_NO_THROW(mon.reset());
}

// Quantifiers only evaluate the sub-monitors of some combinations at a step, so the until, since, and next monitors of
// the other combinations skip steps.
TEST(TestUntilMonitor, quantifiedUntilAfterSkippedSteps) {
    hydraTestUtils::expectVerdicts(
        "G(E x in D. (x U[2, 5] true))",
        Utils::createTrace({"a", "b", "c"}, {{"a", "b"}, {"a", "c"}, {"b", "c"}, {"b", "c"}}, {1, 2, 3, 4}),
        {{1, true}, {2, true}, {3, false}, {4, false}}, hydraTestUtils::threeAtomDomain());
}

// The until monitor read the value of empty optionals (undefined behavior, non-deterministic verdicts).
TEST(TestUntilMonitor, untilWithoutUninitializedReads) {
    hydraTestUtils::expectVerdicts("G(C=2 u, v in D. (v U u))",
                                   Utils::createTrace({"a", "b", "c"}, {{}, {"c"}}, {5, 6}), {{5, false}, {6, false}},
                                   hydraTestUtils::threeAtomDomain());
}

// The operands are requested a constant number of times per step, independently of the length of the interval.
TEST(TestUntilMonitor, numEvaluationsIndependentOfInterval) {
    constexpr size_t length{400};
    std::vector<std::vector<std::string>> events(length, {"a"});
    events.at(200) = {"a", "b"};
    std::vector<size_t> timeSteps(length);
    std::iota(timeSteps.begin(), timeSteps.end(), 0);
    for (const std::string interval : {"[0, 100]", "[50, 100]", "[0, inf]", "[50, inf]"}) {
        Formula formula{Parser::parse("G(a U" + interval + " b)")};
        formula.setId("R1");
        auto monitor{Hydra2({formula}, true, false, true, FormulaEvaluationMode::globally)};
        const auto verdicts{monitor.evaluate(Utils::createTrace({"a", "b"}, events, timeSteps)).at("R1")};
        ASSERT_EQ(verdicts.size(), length);
        const size_t start{interval.substr(0, 2) == "[0" ? 0U : 50U};
        const size_t end{interval.find("inf") != std::string::npos ? length : 100U};
        for (size_t i{0}; i < length; ++i)
            EXPECT_EQ(verdicts.at(i).value, i <= 200 and 200 - i >= start and 200 - i <= end) << interval << " " << i;
        EXPECT_LE(monitor.getNumEvaluations(), 3 * length) << interval;
    }
}
