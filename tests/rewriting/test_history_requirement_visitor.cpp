#include "monitors/parser/parser.h"
#include "monitors/rewriting/history_requirement_visitor.h"
#include "monitors/rv_algorithms/rv_monitor.h"
#include <gtest/gtest.h>

namespace {
HistoryRequirement hr(const std::string &formula) { return Parser::parse(formula).getHistoryRequirement(); }
} // namespace

TEST(TestHistoryRequirement, atomicAndPropositional) {
    EXPECT_EQ(hr("a"), 0U);
    EXPECT_EQ(hr("true"), 0U);
    EXPECT_EQ(hr("p('x', 'y')"), 0U);
    EXPECT_EQ(hr("!a"), 0U);
    EXPECT_EQ(hr("a & b"), 0U);
    EXPECT_EQ(hr("a | b"), 0U);
    EXPECT_EQ(hr("a ^ b"), 0U);
    EXPECT_EQ(hr("a -> b"), 0U);
    EXPECT_EQ(hr("a & b & c"), 0U);
}

TEST(TestHistoryRequirement, previous) {
    EXPECT_EQ(hr("P[0, 3] a"), 3U);
    EXPECT_EQ(hr("P[2, 5] a"), 5U);
    EXPECT_EQ(hr("!P[0, 1] a"), 1U);
    EXPECT_EQ(hr("P[0, 0] a"), 0U);
}

TEST(TestHistoryRequirement, since) {
    EXPECT_EQ(hr("a S[0, 4] b"), 4U);
    EXPECT_EQ(hr("a S[1, 7] b"), 7U);
    // since adds its bound to the maximum of both operands
    EXPECT_EQ(hr("(P[0, 2] a) S[0, 4] b"), 6U);
    EXPECT_EQ(hr("a S[0, 4] (P[0, 5] b)"), 9U);
}

TEST(TestHistoryRequirement, once) {
    EXPECT_EQ(hr("O[0, 6] a"), 6U);
    EXPECT_EQ(hr("O[3, 6] a"), 6U);
    EXPECT_EQ(hr("O[0, 2] (P[0, 3] a)"), 5U);
}

TEST(TestHistoryRequirement, historically) {
    EXPECT_EQ(hr("H[0, 5] a"), 5U);
    EXPECT_EQ(hr("H[0, 5] (O[0, 2] a)"), 7U);
}

TEST(TestHistoryRequirement, futureOperatorsDoNotAddHistory) {
    EXPECT_EQ(hr("X a"), 0U);
    EXPECT_EQ(hr("X[0, 4] a"), 0U);
    EXPECT_EQ(hr("W[0, 4] a"), 0U);
    EXPECT_EQ(hr("F[0, 4] a"), 0U);
    EXPECT_EQ(hr("G[0, 4] a"), 0U);
    EXPECT_EQ(hr("G a"), 0U);
    EXPECT_EQ(hr("a U[0, 4] b"), 0U);
    EXPECT_EQ(hr("a U b"), 0U);
    EXPECT_EQ(hr("a R[0, 4] b"), 0U);
}

TEST(TestHistoryRequirement, futureOperatorsPropagateHistoryOfOperands) {
    EXPECT_EQ(hr("X[0, 4] (P[0, 3] a)"), 3U);
    EXPECT_EQ(hr("G(P[0, 3] a)"), 3U);
    EXPECT_EQ(hr("F[0, 10] (O[0, 3] a)"), 3U);
    // until: maximum of both operands, bound not added
    EXPECT_EQ(hr("(P[0, 2] a) U[0, 4] (P[0, 5] b)"), 5U);
    EXPECT_EQ(hr("(P[0, 2] a) R[0, 4] b"), 2U);
}

TEST(TestHistoryRequirement, maximumOverOperands) {
    EXPECT_EQ(hr("P[0, 2] a & O[0, 7] b"), 7U);
    EXPECT_EQ(hr("P[0, 2] a | (O[0, 7] b & H[0, 3] c)"), 7U);
    EXPECT_EQ(hr("P[0, 2] a -> O[0, 7] b"), 7U);
    EXPECT_EQ(hr("P[0, 9] a ^ O[0, 7] b"), 9U);
}

TEST(TestHistoryRequirement, nestedPastOperatorsAddUp) {
    EXPECT_EQ(hr("P[0, 1] (P[0, 2] (P[0, 3] a))"), 6U);
    EXPECT_EQ(hr("O[0, 1] (a S[0, 2] (H[0, 3] b))"), 6U);
    // nesting below a future operator and below a negation
    EXPECT_EQ(hr("G(!O[0, 4] (H[0, 3] a))"), 7U);
}

TEST(TestHistoryRequirement, quantifiers) {
    EXPECT_EQ(hr("A x in D. p(x)"), 0U);
    EXPECT_EQ(hr("A x in D. P[0, 3] (p(x))"), 3U);
    EXPECT_EQ(hr("E x in D. O[0, 5] (p(x))"), 5U);
    EXPECT_EQ(hr("C >= 2 x in D. O[0, 5] (p(x))"), 5U);
    EXPECT_EQ(hr("A x in D. E y in D. ((P[0, 1] (p(x, y))) & (O[0, 5] (q(x))))"), 5U);
    EXPECT_EQ(hr("O[0, 2] (A x in D. P[0, 3] (p(x)))"), 5U);
    EXPECT_EQ(hr("A x in D. G(O[0, 4] (p(x)))"), 4U);
}

TEST(TestHistoryRequirement, unboundedPastOperators) {
    EXPECT_FALSE(hr("P a").has_value());
    EXPECT_FALSE(hr("P[0, inf] a").has_value());
    EXPECT_FALSE(hr("O a").has_value());
    EXPECT_FALSE(hr("O[2, inf] a").has_value());
    EXPECT_FALSE(hr("H a").has_value());
    EXPECT_FALSE(hr("H[0, inf] a").has_value());
    EXPECT_FALSE(hr("a S b").has_value());
    EXPECT_FALSE(hr("a S[0, inf] b").has_value());
    // unbounded is not reported as an error and is propagated to all enclosing operators
    EXPECT_FALSE(hr("!P a").has_value());
    EXPECT_FALSE(hr("G(P[0, 1] (O a))").has_value());
    EXPECT_FALSE(hr("P[0, 2] a & O b").has_value());
    EXPECT_FALSE(hr("A x in D. E y in D. ((a S[0, 3] b) & (H (p(x))))").has_value());
    EXPECT_FALSE(hr("(P[0, 3] a) U[0, 4] (H b)").has_value());
    EXPECT_FALSE(hr("P[0, 3] (a S b)").has_value());
}

TEST(TestHistoryRequirement, unboundedFutureOperatorsAreNotPast) {
    EXPECT_EQ(hr("G a"), 0U);
    EXPECT_EQ(hr("F a"), 0U);
    EXPECT_EQ(hr("a U[0, inf] b"), 0U);
    EXPECT_EQ(hr("X[0, inf] a"), 0U);
}

TEST(TestHistoryRequirement, monitorInterface) {
    auto bounded{Parser::parse("G(P[0, 3] a)", "R1")};
    auto deeper{Parser::parse("G(O[0, 2] (P[0, 5] b))", "R2")};
    auto unbounded{Parser::parse("G(O a)", "R3")};

    auto monitor{RVMonitor(std::vector<Formula>{bounded, deeper}, MonitorConfiguration(hydra_2_mtl, false))};
    EXPECT_EQ(monitor.getHistoryRequirement("R1"), 3U);
    EXPECT_EQ(monitor.getHistoryRequirement("R2"), 7U);
    EXPECT_EQ(monitor.getMaxHistoryRequirement(), 7U);
    EXPECT_THROW((void)monitor.getHistoryRequirement("R4"), std::invalid_argument);

    auto monitorUnbounded{
        RVMonitor(std::vector<Formula>{bounded, unbounded}, MonitorConfiguration(hydra_2_mtl, false))};
    EXPECT_EQ(monitorUnbounded.getHistoryRequirement("R1"), 3U);
    EXPECT_FALSE(monitorUnbounded.getHistoryRequirement("R3").has_value());
    EXPECT_FALSE(monitorUnbounded.getMaxHistoryRequirement().has_value());
}
