#include "monitors/parser/parser.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/and_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/constant_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/negation_monitor.h"
#include "monitors/rv_algorithms/hydra_2/hydra_monitors/predicate_monitor.h"
#include "monitors/utils/utils.h"
#include "test_or_monitor.h"

TEST(TestAndMonitor, testSingleAndMonitorFalseEvaluation) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("false & true");
    Formula formulaFalse = Parser::parse("false");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaFalse, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 4).value, false);
}

TEST(TestAndMonitor, testSingleAndMonitorTrueEvaluation) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("true & true");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaTrue, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, true);
    mon.reset();
    EXPECT_EQ(mon.step(0, 0).value, true);
}

TEST(TestAndMonitor, testSingleAndMonitorFalseEvaluationShortCircuiting) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("false & true");
    Formula formulaFalse = Parser::parse("false");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaFalse, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 4).value, false);
}

TEST(TestAndMonitor, testSingleAndMonitorTrueEvaluationShortCircuiting) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("true & true");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaTrue, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, true);
    mon.reset();
    EXPECT_EQ(mon.step(0, 0).value, true);
}

TEST(TestAndMonitor, testSingleAndMonitorShortCircuitingForLoop) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("!(false) & false");
    Formula formulaFalse = Parser::parse("false");
    Formula formulaNegation = Parser::parse("!(false)");
    formula.setId("R1");
    auto mon1{
        std::make_shared<NegationMonitor>(formulaNegation, std::make_shared<ConstantMonitor>(formulaFalse, 4), 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaFalse, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    mon.registerParent(0);
    mon.setTrace(trace);
    EXPECT_EQ(mon.concreteStep(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 0).value, false);
    mon.reset();
    EXPECT_EQ(mon.step(0, 4).value, false);
    mon.reset();
    EXPECT_EQ(mon.concreteStep(0, 4).value, false);
}

TEST(TestAndMonitor, testToString) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("false & true");
    Formula formulaFalse = Parser::parse("false");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaFalse, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    EXPECT_EQ(mon.to_string(), "(false & true)");
}

TEST(TestAndMonitor, testReset) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, std::vector<size_t>{0, 1});
    Formula formula = Parser::parse("false & true");
    Formula formulaFalse = Parser::parse("false");
    Formula formulaTrue = Parser::parse("true");
    formula.setId("R1");
    auto mon1{std::make_shared<ConstantMonitor>(formulaFalse, 2)};
    mon1->registerParent(1);
    auto mon2{std::make_shared<ConstantMonitor>(formulaTrue, 3)};
    mon2->registerParent(1);
    auto mon{AndMonitor(formula, {mon1, mon2}, 1, false)};
    EXPECT_NO_THROW(mon.reset());
}

TEST(TestAndMonitor, testDomainValuesOnlyAppliedToEvaluatedMonitors) {
    // small(x) holds for x < 2, odd(x) holds for odd x
    const auto args{
        [](const std::vector<DomainValue> &vals) { return std::tuple{std::any_cast<size_t>(vals.at(1).getValue())}; }};
    const std::vector<std::shared_ptr<IFunction<bool>>> functions{
        std::make_shared<Function<bool, size_t>>(
            "small", std::vector<std::string>{"size_t"}, [](const size_t x) { return x < 2; }, args),
        std::make_shared<Function<bool, size_t>>(
            "odd", std::vector<std::string>{"size_t"}, [](const size_t x) { return x % 2 == 1; }, args)};
    const auto trace{
        std::make_shared<Trace>(std::vector<Event>{Event(0, false), Event(1, false), Event(2, true)}, functions)};
    const auto small{std::make_shared<PredicateMonitor>(Parser::parse("small(x)"), 2)};
    small->registerParent(1);
    const auto odd{std::make_shared<PredicateMonitor>(Parser::parse("odd(x)"), 3)};
    odd->registerParent(1);
    auto mon{AndMonitor(Parser::parse("small(x) & odd(x)"), {small, odd}, 1, true)};
    mon.registerParent(0);
    mon.setTrace(trace);

    // the ID of a value is requested once by each predicate monitor the value is applied to
    size_t numApplied{0};
    const auto defer{[&mon, &numApplied](const size_t value) {
        mon.deferDomainValues(std::make_shared<const std::vector<DomainValue>>(
            std::vector<DomainValue>{DomainValue("x", value, true, [&numApplied](const std::any &val) {
                ++numApplied;
                return std::to_string(std::any_cast<size_t>(val));
            })}));
    }};
    defer(3);
    EXPECT_EQ(numApplied, 0);
    EXPECT_FALSE(mon.step(0, 0).value); // small(3) is violated, odd(x) is skipped
    EXPECT_EQ(numApplied, 1);
    defer(0);
    EXPECT_FALSE(mon.step(0, 1).value); // odd(x) uses 0 and not the skipped value 3
    EXPECT_EQ(numApplied, 3);
    defer(1);
    EXPECT_TRUE(mon.step(0, 2).value);
    EXPECT_EQ(numApplied, 5);
}
