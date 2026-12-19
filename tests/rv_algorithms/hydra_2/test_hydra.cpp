#include "test_hydra.h"
#include "../test_database.h"
#include "hydra_test_utils.h"
#include "monitors/collections/domain.h"
#include "monitors/expression_tree/unary/temporal/globally.h"
#include "monitors/parser/parser.h"
#include "monitors/rewriting/hydra_rewrite_visitor.h"

TEST(TestHydra2, testFormulaType) {
    Formula formulaOne = Parser::parse("G(a -> F(b))", "R1");
    Formula formulaTwo = Parser::parse("H(a -> F(b))", "R1");
    Formula formulaThree = Parser::parse("G(a -> F(b) & O(c))", "R1");
    Formula formulaFour = Parser::parse("a U b", "R1");
    EXPECT_NO_THROW(Hydra2({formulaOne}));
    EXPECT_THROW(Hydra2({formulaTwo}), std::logic_error);
    EXPECT_NO_THROW(Hydra2({formulaThree}));
    EXPECT_THROW(Hydra2({formulaFour}), std::logic_error);
}

TEST(TestHydra2, specificFormulaTest) {
    auto testDataBase{TestDataBase()};
    auto testCase = testDataBase.getTestSample("F97_1");
    hydraTestUtils::executeHydraEval(testCase.trace, {*testCase.formula}, {testCase.expectedResult}, testCase.domains);
}

TEST(TestHydra2, formulaTest) {
    std::vector<std::string> excludedTestCases{"F49_1"}; // TODO add Weak next support
    size_t failures{0};
    auto testDataBase{TestDataBase()};
    auto numEval{0};
    for (const auto &testCase : testDataBase.getDatabaseEntries(supportedFormulaTypes.at(AlgorithmType::hydra_2_mtl))) {
        if (std::any_of(excludedTestCases.begin(), excludedTestCases.end(),
                        [testCase](const std::string &name) { return name == testCase.formula->getId(); }))
            continue;
        failures += hydraTestUtils::executeHydraEval(testCase.trace, {*testCase.formula}, {testCase.expectedResult},
                                                     testCase.domains);
        numEval++;
    }
    std::cout << "Hydra Formula Test: " << std::to_string(failures) << "/" << std::to_string(numEval)
              << " failing formulas.";
}

TEST(TestHydra2, formulaTestEarlyTermination) {
    std::vector<std::string> excludedTestCases{"F49_1"};
    size_t failures{0};
    auto testDataBase{TestDataBase()};
    auto testCases{testDataBase.getDatabaseEntries(supportedFormulaTypes.at(AlgorithmType::hydra_2_mtl))};
    for (const auto &testCase : testCases) {
        if (std::any_of(excludedTestCases.begin(), excludedTestCases.end(),
                        [testCase](const std::string &name) { return name == testCase.formula->getId(); }))
            continue;
        auto monitor{Hydra2({*testCase.formula}, false, false, false, globally_early_termination, testCase.domains)};
        auto trace{testCase.trace};
        EXPECT_TRUE(TestDataBase::mergeResult(monitor.evaluate(trace).at(testCase.formula->getId())) ==
                    TestDataBase::mergeResult(testCase.expectedResult))
            << "Hydra Formula Test Early Termination " << testCase.formula->getId() << " failed.";
        if (!(TestDataBase::mergeResult(monitor.evaluate(trace).at(testCase.formula->getId())) ==
              TestDataBase::mergeResult(testCase.expectedResult)))
            failures++;
    }
    std::cout << "Hydra Formula Test Early Termination: " << std::to_string(failures) << "/"
              << std::to_string(testCases.size()) << " failing formulas.";
}

TEST(TestHydra2, formulaTestInitialStepEvaluationWithGlobally) {
    std::vector<std::string> excludedTestCases{"F1_1", "F49_1"}; // F1_1 does not provide a trace
    size_t failures{0};
    auto testDataBase{TestDataBase()};
    auto testCases{testDataBase.getDatabaseEntries(supportedFormulaTypes.at(hydra_2_mtl))};
    for (const auto &testCase : testCases) {
        if (std::any_of(excludedTestCases.begin(), excludedTestCases.end(),
                        [testCase](const std::string &name) { return name == testCase.formula->getId(); })) {
            continue;
        }
        auto monitor{Hydra2({*testCase.formula}, false, false, false, initial_step, testCase.domains)};
        auto trace{testCase.trace};
        auto actual = monitor.evaluate(trace).at(testCase.formula->getId());
        auto expected = TestDataBase::mergeResult(testCase.expectedResult).value;
        EXPECT_EQ(actual.at(0).value, expected)
            << "Hydra Formula Test Initial Step Evaluation with Globally " << testCase.formula->getId() << " failed.";
        if (actual.at(0).value != expected) {
            failures++;
        }
    }
    std::cout << "Hydra Formula Test Initial Step Evaluation with Globally: " << std::to_string(failures) << "/"
              << std::to_string(testCases.size()) << " failing formulas.";
}

TEST(TestHydra2, formulaTestInitialStepEvaluationWithoutGlobally) {
    std::vector<std::string> excludedTestCases{"F1_1", "F49_1"}; // F1_1 does not provide a trace
    size_t failures{0};
    auto testDataBase{TestDataBase()};
    auto testCases{testDataBase.getDatabaseEntries(supportedFormulaTypes.at(AlgorithmType::hydra_2_mtl))};
    for (const auto &testCase : testCases) {
        if (std::any_of(excludedTestCases.begin(), excludedTestCases.end(),
                        [testCase](const std::string &name) { return name == testCase.formula->getId(); })) {
            continue;
        }
        auto globally = std::dynamic_pointer_cast<Globally>(testCase.formula->getExpr());
        if (!globally) {
            // This should never happen, since we only select formulas supported by the Hydra monitor, i.e., ones that
            // start with globally
            ASSERT_TRUE(false) << "Hydra Formula Test Initial Step Evaluation without Globally "
                               << testCase.formula->getId() << ": Formula does not start with globally.";
        }
        auto monitor{Hydra2({Formula(globally->getLeft(), testCase.formula->getId())}, false, false, false,
                            FormulaEvaluationMode::initial_step, testCase.domains)};
        auto trace{testCase.trace};
        auto actual = monitor.evaluate(trace).at(testCase.formula->getId());

        auto expected = std::find_if(testCase.expectedResult.begin(), testCase.expectedResult.end(),
                                     [](const auto &verdict) { return verdict.timeStamp == 0; });
        EXPECT_TRUE(expected != testCase.expectedResult.end())
            << "Hydra Formula Test Initial Step Evaluation without Globally " << testCase.formula->getId()
            << ": No expected verdict for initial step.";
        EXPECT_EQ(actual.at(0).value, expected->value) << "Hydra Formula Test Initial Step Evaluation without Globally "
                                                       << testCase.formula->getId() << " failed.";
        if (actual.at(0).value != expected->value) {
            failures++;
        }
    }
    std::cout << "Hydra Formula Test Initial Step Evaluation without Globally: " << std::to_string(failures) << "/"
              << std::to_string(testCases.size()) << " failing formulas.";
}

TEST(TestHydra2, testToString) {
    Formula formula = Parser::parse("G(P(c))");
    formula.setId("R1");
    auto monitor{Hydra2({formula}, false, false, false)};
    EXPECT_EQ(monitor.to_string(), "G(P(c))");
}

TEST(TestHydra2, testNoValidId) {
    Formula formula = Parser::parse("G(P[0, 1](c))");
    EXPECT_THROW(auto monitor{Hydra2({formula}, false, false, false)}, std::logic_error);
}

TEST(TestHydra2, testGetFormula) {
    Formula formula = Parser::parse("G(P[0, 1](c))");
    formula.setId("R1");
    auto monitor{Hydra2({formula}, false, false, false)};
    EXPECT_EQ(monitor.getFormulas().size(), 1);
    EXPECT_EQ(monitor.getFormulas().at(0).getId(), "R1");
    EXPECT_EQ(monitor.getFormulas().at(0).to_string(), "G(P[0, 1](c))");
}

TEST(TestHydra2, testCombinedSinceUntilFormulas) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a", "b"}, {{"a"}, {"a"}, {"a"}, {"a", "b"}, {"a"}, {"b"}},
                                                            std::vector<size_t>{0, 0, 2, 4, 5, 10});
    std::vector<Formula> formulas = {Parser::parse("G((a)S[0, 4](b))"), Parser::parse("G((a)U[0, 4](b))"),
                                     Parser::parse("G(((a)U[0, 4](b)) and a)"),
                                     Parser::parse("G((a)S[0, 4](b) or (a)U[0, 4](b))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");
    formulas[2].setId("R3");
    formulas[3].setId("R4");
    std::vector<std::vector<Verdict>> expSolutions{
        {Verdict{0, false}, Verdict{0, false}, Verdict{2, false}, Verdict{4, true}, Verdict{5, true},
         Verdict{10, true}},
        {Verdict{0, true}, Verdict{0, true}, Verdict{2, true}, Verdict{4, true}, Verdict{5, false}, Verdict{10, true}},
        {Verdict{0, true}, Verdict{0, true}, Verdict{2, true}, Verdict{4, true}, Verdict{5, false}, Verdict{10, false}},
        {Verdict{0, true}, Verdict{0, true}, Verdict{2, true}, Verdict{4, true}, Verdict{5, true}, Verdict{10, true}}};
    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions);
}

TEST(TestHydra2, testToTree) {
    std::vector<Formula> formulas = {Parser::parse("G((a)S[0, 4](b))"), Parser::parse("G((a)U[0, 4](b))"),
                                     Parser::parse("G(((a)U[0, 4](b)) and a)"),
                                     Parser::parse("G((a)S[0, 4](b) or (a)U[0, 4](b))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");
    formulas[2].setId("R3");
    formulas[3].setId("R4");
    std::vector<size_t> expectedRootIDs{0, 3, 4, 5};
    auto mon{Hydra2(formulas, true, true, true, globally)};
    auto tree{mon.to_tree()};
    ASSERT_EQ(tree.getRootIDs().size(), 4) << "Vectors x and y are of unequal length";
    for (int i = 0; i < tree.getRootIDs().size(); ++i) {
        EXPECT_EQ(tree.getRootIDs()[i], expectedRootIDs[i]) << "Vectors x and y differ at index " << i;
    }
    EXPECT_EQ(tree.getNodeTypes().at(0), "S[0, 4]");
    EXPECT_EQ(tree.getTree().at(0).size(), 2);
    EXPECT_EQ(tree.getTree().at(0).at(0), 2);
    EXPECT_EQ(tree.getTree().at(0).at(1), 1);
    EXPECT_EQ(tree.getNodeTypes().at(1), "b");
    EXPECT_EQ(tree.getTree().at(1).size(), 0);
    EXPECT_EQ(tree.getNodeTypes().at(2), "a");
    EXPECT_EQ(tree.getNodeTypes().at(3), "U[0, 4]");
    EXPECT_EQ(tree.getNodeTypes().at(4), "&");
    EXPECT_EQ(tree.getTree().at(4).size(), 2);
    EXPECT_EQ(tree.getNodeTypes().at(5), "|");
}

TEST(TestHydra2, testCombinedExistentialQuantifier) {
    const std::shared_ptr<Trace> trace = Utils::createTrace(
        {"a", "b", "d"}, {{"a"}, {"a"}, {"a"}, {"a", "b"}, {"a"}, {"b"}}, std::vector<size_t>{0, 0, 2, 4, 5, 10});
    std::vector<Formula> formulas = {Parser::parse("G(E x in D. x)"), Parser::parse("G(E x in D. (P(x) & x))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");

    std::vector<std::shared_ptr<DomainStorage>> domains{{std::make_shared<DomainStorage>(
        DomainStorage("D", {"a", "b", "d"}, [](const std::any &val) { return std::any_cast<const char *>(val); }))}};

    auto monitor1{Hydra2({formulas[0]}, true, true, true, globally)};
    auto monitor2{Hydra2({formulas[1]}, true, true, true, globally)};
    auto res1{monitor1.evaluate(trace, domains)};
    auto res2{monitor2.evaluate(trace, domains)};

    std::vector<std::vector<Verdict>> expSolutions{res1.at("R1"), res2.at("R2")};

    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

TEST(TestHydra2, testCombinedUniversalQuantifier) {
    const std::shared_ptr<Trace> trace = Utils::createTrace(
        {"a", "b", "d"}, {{"a"}, {"a"}, {"a"}, {"a", "b"}, {"a"}, {"b"}}, std::vector<size_t>{0, 0, 2, 4, 5, 10});
    std::vector<Formula> formulas = {Parser::parse("G(A x in D. x)"), Parser::parse("G(A x in D. (P(x) & x))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");

    std::vector<std::shared_ptr<DomainStorage>> domains{{std::make_shared<DomainStorage>(
        DomainStorage("D", {"a", "b", "d"}, [](const std::any &val) { return std::any_cast<const char *>(val); }))}};

    auto monitor1{Hydra2({formulas[0]}, true, true, true, globally)};
    auto monitor2{Hydra2({formulas[1]}, true, true, true, globally)};
    auto res1{monitor1.evaluate(trace, domains)};
    auto res2{monitor2.evaluate(trace, domains)};

    std::vector<std::vector<Verdict>> expSolutions{res1.at("R1"), res2.at("R2")};

    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

TEST(TestHydra2, testCombinedUniversalQuantifierDynamicDomain) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4, {std::make_shared<Function<bool, size_t, size_t>>(
                Function<bool, size_t, size_t>("divisible_by_time_step", {"timeStep", "val"},
                                               hydraTestUtils::divisible_by_time_step, hydraTestUtils::twoSizeTArgs)),
            std::make_shared<Function<bool, size_t, size_t>>(
                Function<bool, size_t, size_t>("higher_than_time_step", {"timeStep", "val"},
                                               hydraTestUtils::higher_than_time_step, hydraTestUtils::twoSizeTArgs))});
    std::vector<Formula> formulas = {
        Parser::parse("A x in D. (X(divisible_by_time_step(x)) U higher_than_time_step(x))"),
        Parser::parse("A x in D. (divisible_by_time_step(x) -> higher_than_time_step(x))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");

    std::vector<std::shared_ptr<DomainStorage>> domains{{std::make_shared<DomainStorage>(DomainStorage(
        "D", {2ul, 3ul, 4ul}, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }))}};

    auto monitor1{Hydra2({formulas[0]}, true, true, true, globally)};
    auto monitor2{Hydra2({formulas[1]}, true, true, true, globally)};
    auto res1{monitor1.evaluate(trace, domains)};
    auto res2{monitor2.evaluate(trace, domains)};

    std::vector<std::vector<Verdict>> expSolutions{res1.at("R1"), res2.at("R2")};

    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

TEST(TestHydra2, testFutureOnceLazy) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        6, {std::make_shared<Function<bool, size_t, std::string>>(Function<bool, size_t, std::string>(
               "test_domain", {"timeStep", "val"}, hydraTestUtils::test_domain, hydraTestUtils::sizeTStringArgs))});
    std::vector formulas = {Parser::parse("E x in D. (O(test_domain(x)) & F(test_domain(x)))")};
    formulas[0].setId("R1");

    auto functionDom{std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
        "testname", {"stepNumber"}, hydraTestUtils::createStringDomain3, hydraTestUtils::createDomain3Arguments))};
    DomainStorage dom1{"D", functionDom, [](const std::any &val) { return std::any_cast<std::string>(val); },
                       [](size_t, const std::any &) { return true; }};
    std::vector domains{std::make_shared<DomainStorage>(dom1)};

    auto monitor1{Hydra2({formulas[0]}, true, true, true, FormulaEvaluationMode::globally)};
    const auto res1{monitor1.evaluate(trace, domains)};
    const std::vector<std::vector<Verdict>> expSolutions{
        {{0, true}, {1, true}, {2, true}, {3, false}, {4, false}, {5, true}}};

    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

TEST(TestHydra2, testExistentialStepLooping) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a", "b", "c"}, {{"a", "b", "c"}, {}, {"b"}, {"a", "c"}});
    Formula formula = Parser::parse("G(C<=2 x in D. x)");
    formula.setId("R1");
    const std::vector<Formula> formulas = {formula};
    std::vector<std::vector<Verdict>> expSolutions{
        {Verdict{0, false}, Verdict{1, true}, Verdict{2, true}, Verdict{3, true}}};
    DomainStorage dom1{"D", {"a", "b", "c"}, [](const std::any &val) { return std::any_cast<const char *>(val); }};
    std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(dom1)};
    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

std::vector<std::any> createStringDomain(size_t stepNumber) { return {"a", "b", "c"}; }

std::tuple<size_t> createDomain2Arguments(const std::vector<DomainValue> &args) {
    return {std::any_cast<size_t>(args.at(0).getValue())};
}

TEST(TestHydra2, testExistentialStepLoopingDynamicDomain) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a", "b", "c"}, {{"a", "b", "c"}, {}, {"b"}, {"a", "c"}});
    Formula formula = Parser::parse("G(C<=2 x in D. x)");
    formula.setId("R1");
    std::vector<Formula> formulas = {formula};
    std::vector<std::vector<Verdict>> expSolutions{
        {Verdict{0, false}, Verdict{1, true}, Verdict{2, true}, Verdict{3, true}}};
    auto functionDom{std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
        "testname", {"stepNumber"}, createStringDomain, createDomain2Arguments))};
    DomainStorage dom1{"D", functionDom, [](const std::any &) { return "name"; },
                       [](size_t, const std::any &) { return true; }};
    std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(dom1)};
    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

std::vector<std::any> domain(size_t stepNumber, std::vector<std::vector<std::any>> possibleSets) {
    switch (stepNumber) {
    case 0:
        return possibleSets[0];
    case 1:
        return possibleSets[1];
    case 2:
        return possibleSets[2];
    case 3:
        return possibleSets[3];
    default:
        return {};
    }
}

TEST(TestHydra2, testExistenceVariableDomainLazyPredicate) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4,
        {std::make_shared<Function<bool, size_t, size_t, size_t>>(Function<bool, size_t, size_t, std::size_t>(
             "equal_to_time_step_with_unused_arg", {"timeStep", "randomValue", "value"},
             hydraTestUtils::equal_to_time_step_with_unused_arg, hydraTestUtils::threeSizeTArgs)),
         std::make_shared<Function<bool, size_t, size_t>>(Function<bool, size_t, size_t>(
             "equals_three", {"timeStep", "val"}, hydraTestUtils::equals_three, hydraTestUtils::twoSizeTArgs))},
        ConstantCollection({ConstantValue{
            "x_ego", 0ul, [](const std::any &val) { return std::to_string(std::any_cast<std::size_t>(val)); }}}));
    Formula formula =
        Parser::parse("E x_o in D0. equal_to_time_step_with_unused_arg('x_ego', x_o) & equals_three(x_o)");
    formula.setId("R1");
    std::vector<Formula> formulas = {formula};
    std::vector<std::vector<Verdict>> expSolutions{
        {Verdict{0, false}, Verdict{1, false}, Verdict{2, false}, Verdict{3, true}}};
    std::vector<std::vector<std::any>> possibleSets{{1ul, 2ul, 3ul, 4ul}, {1ul, 2ul, 3ul}, {0ul}, {3ul}};
    auto functionDom{std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
        "testname", {"stepNumber"}, [possibleSets](size_t stepNumber) { return domain(stepNumber, possibleSets); },
        createDomain2Arguments))};
    DomainStorage dom1{"D0", functionDom,
                       [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); },
                       [](size_t, const std::any &) { return true; }};
    std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(dom1)};
    hydraTestUtils::executeHydraEval(trace, formulas, expSolutions, domains);
}

TEST(TestHydra2, testLazyEvaluationComplexPredicate) {
    auto traceAtomic{Utils::createTrace({"a"}, {{}, {}, {"a"}})};
    const std::vector<Event> eventList{traceAtomic->getEvent(0), traceAtomic->getEvent(1), traceAtomic->getEvent(2)};
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4,
        {std::make_shared<Function<bool, size_t, size_t>>(
            Function<bool, size_t, size_t>("raise_if_step_less_than_two", {"timeStep", "randomValue"},
                                           hydraTestUtils::raiseIfStepLessThanTwo, hydraTestUtils::twoSizeTArgs))},
        ConstantCollection({ConstantValue{
            "2", 2ul, [](const std::any &val) { return std::to_string(std::any_cast<std::size_t>(val)); }}}),
        eventList);

    Formula formula = Parser::parse("G(a & raise_if_step_less_than_two('2'))");
    formula.setId("R1");
    std::vector<Formula> formulas = {formula};
    std::vector<std::vector<Verdict>> expSolutions{{Verdict{0, false}, Verdict{1, false}, Verdict{2, true}}};

    auto monitor{Hydra2(formulas, true, true, true, globally)};
    hydraTestUtils::evalHydra(formulas, expSolutions, monitor, trace, "ttt", {});
}

TEST(TestHydra2, testHierachicalEval) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4,
        {std::make_shared<Function<bool, size_t, size_t, size_t>>(Function<bool, size_t, size_t, std::size_t>(
             "equal_to_time_step_with_unused_arg", {"timeStep", "randomValue", "value"},
             hydraTestUtils::equal_to_time_step_with_unused_arg, hydraTestUtils::threeSizeTArgs)),
         std::make_shared<Function<bool, size_t, size_t>>(Function<bool, size_t, size_t>(
             "equals_three", {"timeStep", "val"}, hydraTestUtils::equals_three, hydraTestUtils::twoSizeTArgs))},
        ConstantCollection({ConstantValue{
            "x_ego", 0ul, [](const std::any &val) { return std::to_string(std::any_cast<std::size_t>(val)); }}}));
    Formula formula1 =
        Parser::parse("E x_o in D0. equal_to_time_step_with_unused_arg('x_ego', x_o) & equals_three(x_o)");
    formula1.setId("R1");
    Formula formula2 = Parser::parse("A x_o in D0. equals_three(x_o)");
    formula2.setId("R2");
    std::vector<Formula> formulas = {formula1, formula2};
    std::vector<std::vector<Verdict>> expSolutions{
        {Verdict{0, false}, Verdict{1, false}, Verdict{2, false}, Verdict{3, true}}};
    std::vector<std::vector<std::any>> possibleSets{{1ul, 2ul, 3ul, 4ul}, {1ul, 2ul, 3ul}, {0ul}, {3ul}};
    auto functionDom{std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
        "testname", {"stepNumber"}, [possibleSets](size_t stepNumber) { return domain(stepNumber, possibleSets); },
        createDomain2Arguments))};
    DomainStorage dom1{"D0", functionDom,
                       [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); },
                       [](size_t, const std::any &) { return true; }};
    std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(dom1)};
    auto monitor{Hydra2(formulas, true, true, true, globally)};
    auto solution{monitor.evaluate(trace, domains, {"R1"})};
    EXPECT_EQ(solution["R1"].at(0).value, expSolutions.at(0).at(0).value);
    EXPECT_EQ(solution["R1"].at(1).value, expSolutions.at(0).at(1).value);
    EXPECT_EQ(solution["R1"].at(2).value, expSolutions.at(0).at(2).value);
    EXPECT_EQ(solution["R1"].at(3).value, expSolutions.at(0).at(3).value);
    auto solution2{monitor.evaluate({}, {}, {"R2"})};
    EXPECT_EQ(solution2["R2"].at(0).value, false);
    EXPECT_EQ(solution2["R2"].at(1).value, false);
    EXPECT_EQ(solution2["R2"].at(2).value, false);
    EXPECT_EQ(solution2["R2"].at(3).value, true);

    auto monitor2{Hydra2(formulas, true, true, true, globally)};
    auto solution21{monitor2.evaluate(trace, domains, {"R1"})};
    EXPECT_EQ(solution21["R1"].at(0).value, expSolutions.at(0).at(0).value);
    EXPECT_EQ(solution21["R1"].at(1).value, expSolutions.at(0).at(1).value);
    EXPECT_EQ(solution21["R1"].at(2).value, expSolutions.at(0).at(2).value);
    EXPECT_EQ(solution21["R1"].at(3).value, expSolutions.at(0).at(3).value);
}

TEST(TestHydra2, testPredicateCostOutsideRangesDoesNotAbort) {
    Formula formula = Parser::parse("G(P[0, 1](c))", "R1");
    EXPECT_NO_THROW(Hydra2({formula}, false, false, false, globally, {}, {{"test", {1, 2}}}));
}

namespace {
constexpr size_t kLongTraceLength{200};

bool atomA(const size_t i) { return i % 3 == 0 or i % 7 == 1; }
bool atomB(const size_t i) { return i % 5 == 1; }
bool atomC(const size_t i) { return i % 2 == 0 or i % 11 == 3; }

// Equidistant trace of length kLongTraceLength over the atoms a, b, and c.
std::shared_ptr<Trace> longTrace() {
    std::vector<std::vector<std::string>> events;
    std::vector<size_t> timeStamps;
    for (size_t i{0}; i < kLongTraceLength; ++i) {
        std::vector<std::string> event;
        if (atomA(i))
            event.emplace_back("a");
        if (atomB(i))
            event.emplace_back("b");
        if (atomC(i))
            event.emplace_back("c");
        events.push_back(event);
        timeStamps.push_back(i);
    }
    return Utils::createTrace({"a", "b", "c"}, events, timeStamps);
}
} // namespace

// Verdicts are only stored if they can be requested several times and are removed once no parent can request them
// anymore, so the number of stored verdicts does not grow with the trace length.
TEST(TestHydra2, testStoredVerdictsAreBounded) {
    const auto trace{longTrace()};
    for (const bool connectedEval : {false, true})
        for (const bool reordering : {false, true})
            for (const bool shortCircuiting : {false, true}) {
                // no temporal operator and no shared sub-formula: every verdict is requested once
                auto propositional{Hydra2({Parser::parse("G(a & (b | c))", "R1")}, connectedEval, reordering,
                                          shortCircuiting, globally)};
                propositional.evaluate(trace);
                EXPECT_EQ(propositional.getNumStoredVerdicts(), 0);

                // the children of since and until are requested repeatedly; only the window of since (4 steps) and
                // the current step of until are kept
                auto temporal{Hydra2(
                    {Parser::parse("G((a S[0, 3] b) | (c U[1, 4] a))", "R1"), Parser::parse("G(P(a) -> X(b))", "R2")},
                    connectedEval, reordering, shortCircuiting, globally)};
                temporal.evaluate(trace);
                EXPECT_LE(temporal.getNumStoredVerdicts(), 20);
            }
}

// The verdicts of the monitors created for values of quantified variables are also removed, and the number of stored
// verdicts is the same if the monitor is used again.
TEST(TestHydra2, testStoredVerdictsOfQuantifiedMonitors) {
    const auto trace{longTrace()};
    for (const bool shortCircuiting : {false, true}) {
        auto monitor{Hydra2({Parser::parse("G(E x in D. (x & O[0, 3](E y in D. (x S[0, 2] y))))", "R1")}, true, true,
                            shortCircuiting, globally, hydraTestUtils::threeAtomDomain())};
        const auto verdicts{monitor.evaluate(trace, hydraTestUtils::threeAtomDomain())};
        const auto stored{monitor.getNumStoredVerdicts()};
        EXPECT_GT(stored, 0);
        EXPECT_LE(stored, 200);
        EXPECT_EQ(monitor.evaluate(trace, hydraTestUtils::threeAtomDomain()).at("R1").size(), verdicts.at("R1").size());
        EXPECT_EQ(monitor.getNumStoredVerdicts(), stored);
    }
}

// Pruning does not change the verdicts on traces that are longer than the intervals.
TEST(TestHydra2, testPrunedVerdictsOnLongTrace) {
    const auto trace{longTrace()};
    std::vector<Verdict> expected;
    for (size_t i{0}; i < kLongTraceLength; ++i) {
        // a S[0, 3] b: b at j with i - j <= 3 and a at all steps after j up to i
        bool since{false};
        for (size_t j{i + 1}; j-- > 0 and i - j <= 3;) {
            if (atomB(j)) {
                since = true;
                break;
            }
            if (!atomA(j))
                break;
        }
        // c U[1, 4] a: a at j with 1 <= j - i <= 4 and c at all steps from i before j
        bool until{false};
        for (size_t j{i}; j < kLongTraceLength and j - i <= 4; ++j) {
            if (j - i >= 1 and atomA(j)) {
                until = true;
                break;
            }
            if (!atomC(j))
                break;
        }
        expected.emplace_back(i, since or until);
    }
    std::vector<Formula> formulas{Parser::parse("G((a S[0, 3] b) | (c U[1, 4] a))", "R1"),
                                  Parser::parse("G(a S[0, 3] b)", "R2")};
    std::vector<Verdict> expectedSince;
    for (size_t i{0}; i < kLongTraceLength; ++i) {
        bool since{false};
        for (size_t j{i + 1}; j-- > 0 and i - j <= 3;) {
            if (atomB(j)) {
                since = true;
                break;
            }
            if (!atomA(j))
                break;
        }
        expectedSince.emplace_back(i, since);
    }
    hydraTestUtils::executeHydraEval(trace, formulas, {expected, expectedSince});
}

namespace {
// Asymmetric, time-dependent relation between two values.
bool asymmetricRelation(size_t timeStep, size_t x, size_t y) { return (7 * x + 13 * y + timeStep + x * y) % 5 < 2; }
} // namespace

// The clones of a sub-monitor are cached per variable and domain value. With connected evaluation, rel(x, y) is shared
// by both formulas, whose quantifiers bind x and y in different orders, so the formulas must not receive each other's
// clones (including their cached verdicts).
TEST(TestHydra2, testQuantifierClonesDistinguishVariables) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4, {std::make_shared<Function<bool, size_t, size_t, size_t>>(Function<bool, size_t, size_t, size_t>(
               "rel", {"timeStep", "x", "y"}, asymmetricRelation, hydraTestUtils::threeSizeTArgs))});
    const std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", {0ul, 1ul, 2ul}, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }))};
    const auto verdicts = [](const std::vector<bool> &values) {
        std::vector<Verdict> result;
        for (size_t idx{0}; idx < values.size(); ++idx)
            result.emplace_back(idx, values[idx]);
        return result;
    };
    // formula R1, formula R2, expected verdicts of R1, expected verdicts of R2
    const std::vector<std::tuple<std::string, std::string, std::vector<bool>, std::vector<bool>>> cases{
        {"G(E x in D. A y in D. rel(x, y))",
         "G(E y in D. A x in D. rel(x, y))",
         {false, true, true, false},
         {false, false, false, false}},
        {"G(A x in D. E y in D. rel(x, y))",
         "G(A y in D. E x in D. rel(x, y))",
         {false, true, false, false},
         {true, true, true, false}},
        {"G(E x in D. C=1 y in D. rel(x, y))",
         "G(E y in D. C=1 x in D. rel(x, y))",
         {false, true, true, true},
         {true, true, true, true}},
        {"G(A x in D. C>=1 y in D. rel(x, y))",
         "G(C=1 y in D. A x in D. rel(x, y))",
         {false, true, false, false},
         {false, false, false, false}}};
    for (const auto &[first, second, expectedFirst, expectedSecond] : cases) {
        std::vector<Formula> formulas{Parser::parse(first), Parser::parse(second)};
        formulas[0].setId("R1");
        formulas[1].setId("R2");
        SCOPED_TRACE(first + " / " + second);
        hydraTestUtils::executeHydraEval(trace, formulas, {verdicts(expectedFirst), verdicts(expectedSecond)}, domains);
    }
}

// With lazy evaluation, the unbounded since is skipped as long as a holds and catches up on the skipped steps at the
// last step. It evaluates its children at most at the steps at which they are evaluated without lazy evaluation, so
// lazy evaluation computes fewer verdicts in total.
TEST(TestHydra2, testLazyEvaluationComputesNoAdditionalVerdicts) {
    constexpr size_t traceLength{50};
    std::vector<std::vector<std::string>> events;
    std::vector<size_t> timeStamps;
    for (size_t i{0}; i < traceLength; ++i) {
        std::vector<std::string> event{"b"};
        if (i + 1 < traceLength)
            event.emplace_back("a");
        if (i == 0)
            event.emplace_back("c");
        events.push_back(event);
        timeStamps.push_back(i);
    }
    const auto trace{Utils::createTrace({"a", "b", "c"}, events, timeStamps)};
    for (const bool connectedEval : {false, true}) {
        auto notLazy{Hydra2({Parser::parse("G(a | (b S c))", "R1")}, connectedEval, false, false, globally)};
        auto lazy{Hydra2({Parser::parse("G(a | (b S c))", "R1")}, connectedEval, false, true, globally)};
        const auto resultNotLazy{notLazy.evaluate(trace)};
        const auto resultLazy{lazy.evaluate(trace)};
        for (size_t i{0}; i < traceLength; ++i) {
            EXPECT_TRUE(resultNotLazy.at("R1").at(i).value);
            EXPECT_TRUE(resultLazy.at("R1").at(i).value);
        }
        EXPECT_EQ(notLazy.getNumEvaluations(), 249U);
        EXPECT_EQ(lazy.getNumEvaluations(), 199U);
    }
}

namespace {
bool notOne(size_t, size_t x) { return x != 1; }
bool alwaysFalseUnary(size_t, size_t) { return false; }
bool alwaysFalseRelation(size_t, size_t, size_t) { return false; }
} // namespace

// A shared closed quantifier that is stepped at top level (R1) and used as the template of the clones of another
// quantifier (R2) must not hand its own evaluation monitors to the clones. The domain values 1, 10, 101 would also
// collide as keys (y=10, x=1 vs. x=101) if the IDs were concatenated without separator.
TEST(TestHydra2, testSharedClosedQuantifierUnderQuantifier) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        4, {std::make_shared<Function<bool, size_t, size_t>>(
                Function<bool, size_t, size_t>("lo", {"timeStep", "x"}, notOne, hydraTestUtils::twoSizeTArgs)),
            std::make_shared<Function<bool, size_t, size_t>>(
                Function<bool, size_t, size_t>("hi", {"timeStep", "x"}, notOne, hydraTestUtils::twoSizeTArgs)),
            std::make_shared<Function<bool, size_t, size_t>>(Function<bool, size_t, size_t>(
                "f", {"timeStep", "x"}, alwaysFalseUnary, hydraTestUtils::twoSizeTArgs))});
    const std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(DomainStorage(
        "N", {1ul, 10ul, 101ul}, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }))};
    std::vector<Formula> formulas{Parser::parse("A x in N. (lo(x) S hi(x))", "R1"),
                                  Parser::parse("E y in N. (f(y) | (A x in N. (lo(x) S hi(x))))", "R2")};
    const std::vector<Verdict> allFalse{{0, false}, {1, false}, {2, false}, {3, false}};
    // x = 1 violates lo S hi at every step, so both formulas are false at every step
    hydraTestUtils::executeHydraEval(trace, formulas, {allFalse, allFalse}, domains);
}

// Short-circuiting is only disabled for the top-level universal quantifier (it records every violating domain value).
// The nested universal quantifier stops at its first violating value, so it evaluates fewer predicates.
TEST(TestHydra2, testNestedUniversalQuantifierShortCircuits) {
    constexpr size_t traceLength{4};
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        traceLength, {std::make_shared<Function<bool, size_t, size_t, size_t>>(Function<bool, size_t, size_t, size_t>(
                         "rel", {"timeStep", "x", "y"}, alwaysFalseRelation, hydraTestUtils::threeSizeTArgs))});
    const std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", {0ul, 1ul, 2ul}, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }))};
    const auto formula{Parser::parse("A x in D. G(A y in D. rel(x, y))", "R1")};

    auto shortCircuit{Hydra2({formula}, true, false, true, globally, domains)};
    auto noShortCircuit{Hydra2({formula}, true, false, false, globally, domains)};
    const auto resultShortCircuit{shortCircuit.evaluate(trace)};
    const auto resultNoShortCircuit{noShortCircuit.evaluate(trace)};
    for (size_t i{0}; i < traceLength; ++i) {
        EXPECT_FALSE(resultShortCircuit.at("R1").at(i).value);
        EXPECT_FALSE(resultNoShortCircuit.at("R1").at(i).value);
    }
    // top-level quantifier: all three values of x are recorded as violating at every step
    for (const auto &mon : {&shortCircuit, &noShortCircuit}) {
        const auto violations{mon->getViolatingDomainValues().at("R1")};
        for (size_t i{0}; i < traceLength; ++i)
            EXPECT_EQ(violations.at(i).size(), 3U);
    }
    // nested quantifier: one instead of three evaluations of rel per value of x
    EXPECT_LT(shortCircuit.getNumEvaluations(), noShortCircuit.getNumEvaluations());
}

namespace {

std::vector<std::shared_ptr<DomainStorage>> atomDomain() {
    return {std::make_shared<DomainStorage>(
        DomainStorage("D", {"a", "b"}, [](const std::any &val) { return std::any_cast<const char *>(val); }))};
}

// D = {a} at time step 0 and {b} afterwards
std::vector<std::shared_ptr<DomainStorage>> dynamicDomain() {
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"},
            [](const size_t step) { return step == 0 ? std::vector<std::any>{"a"} : std::vector<std::any>{"b"}; },
            [](const std::vector<DomainValue> &args) {
                return std::tuple<size_t>{std::any_cast<size_t>(args.at(0).getValue())};
            }))};
    return {std::make_shared<DomainStorage>(DomainStorage(
        "D", domainFunction, [](const std::any &val) { return std::any_cast<const char *>(val); },
        [](size_t, const std::any &) { return true; }))};
}

// D is empty at time step 0 and {a} afterwards.
std::vector<std::shared_ptr<DomainStorage>> initiallyEmptyDomain() {
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"},
            [](const size_t step) { return step == 0 ? std::vector<std::any>{} : std::vector<std::any>{"a"}; },
            [](const std::vector<DomainValue> &args) {
                return std::tuple<size_t>{std::any_cast<size_t>(args.at(0).getValue())};
            }))};
    return {std::make_shared<DomainStorage>(DomainStorage(
        "D", domainFunction, [](const std::any &val) { return std::any_cast<const char *>(val); },
        [](size_t, const std::any &) { return true; }))};
}

std::vector<std::shared_ptr<DomainStorage>> emptyConstantDomain() {
    return {std::make_shared<DomainStorage>(
        DomainStorage("D", {}, [](const std::any &val) { return std::any_cast<const char *>(val); }))};
}

// Evaluates the formula with a monitor which knows the domains when it is created (and thus when it is rewritten).
void expectVerdictsWithKnownDomains(const std::string &formulaString, const std::shared_ptr<Trace> &trace,
                                    const std::vector<Verdict> &expected,
                                    const std::vector<std::shared_ptr<DomainStorage>> &domains) {
    Formula formula = Parser::parse(formulaString);
    formula.setId("R1");
    SCOPED_TRACE(formulaString);
    for (const bool connected : {false, true})
        for (const bool reordering : {false, true}) {
            auto monitor{Hydra2({formula}, connected, reordering, false, globally, domains)};
            const auto result{monitor.evaluate(trace, domains).at("R1")};
            ASSERT_EQ(result.size(), expected.size());
            for (size_t idx{0}; idx < expected.size(); ++idx)
                EXPECT_EQ(result.at(idx).value, expected.at(idx).value) << "step " << idx;
        }
}

} // namespace

// In mode globally_early_termination, the short-circuited O[1, 1] ignored its lower bound at the violating step.
TEST(TestHydra2, earlyTerminationAfterSkippedSteps) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"p", "q"}, {{}, {"p", "q"}}, {6, 7});
    Formula formula = Parser::parse("G(q -> O[1, 1](p))");
    formula.setId("R1");
    for (const bool connectedEval : {false, true})
        for (const bool reordering : {false, true})
            for (const bool shortCircuiting : {false, true}) {
                auto monitor{Hydra2({formula}, connectedEval, reordering, shortCircuiting, globally_early_termination)};
                for (size_t run{0}; run < 2; ++run)
                    EXPECT_EQ(monitor.evaluate(trace).at("R1"), (std::vector<Verdict>{{7, false}}));
            }
}

// In mode initial_step, the short-circuited S[2, 5] ignored its lower bound.
TEST(TestHydra2, initialStepAfterSkippedSteps) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"p", "q"}, {{"p"}, {"p"}, {"q"}}, {1, 2, 3});
    Formula formula = Parser::parse("F((q S[2, 5] p) & !p)");
    formula.setId("R1");
    for (const bool connectedEval : {false, true})
        for (const bool reordering : {false, true})
            for (const bool shortCircuiting : {false, true}) {
                auto monitor{Hydra2({formula}, connectedEval, reordering, shortCircuiting, initial_step)};
                for (size_t run{0}; run < 2; ++run)
                    EXPECT_FALSE(monitor.evaluate(trace).at("R1").at(0).value);
            }
}

// For a right-hand side probability of 0.32, rounding made the satisfaction probability of `true U right` and
// `true S right` 1.0000000000000004, which triggered the assertion in the Hydra2Monitor constructor (debug builds).
TEST(TestHydra2, satisfactionProbabilityIsClamped) {
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        3,
        {std::make_shared<Function<bool, size_t, size_t>>(
            Function<bool, size_t, size_t>("equal_to_time_step", {"timeStep", "val"},
                                           hydraTestUtils::equal_to_time_step, hydraTestUtils::twoSizeTArgs))},
        ConstantCollection({ConstantValue{
            "one", 1ul, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }}}));
    const std::map<std::string, std::array<double, 2>> costs{{"equal_to_time_step", {1.0, 0.32}}};
    std::vector<Formula> formulas{Parser::parse("G(F(equal_to_time_step('one')))"),
                                  Parser::parse("G(O(equal_to_time_step('one')))")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");
    for (const bool connectedEval : {false, true})
        for (const bool reordering : {false, true})
            for (const bool shortCircuiting : {false, true}) {
                auto monitor{Hydra2(formulas, connectedEval, reordering, shortCircuiting, globally, {}, costs)};
                const auto result{monitor.evaluate(trace)};
                EXPECT_EQ(result.at("R1"), (std::vector<Verdict>{{0, true}, {1, true}, {2, false}}));
                EXPECT_EQ(result.at("R2"), (std::vector<Verdict>{{0, false}, {1, true}, {2, true}}));
            }
}

// With connected evaluation, identical root formulas share a monitor and the formula ID of the first formula was
// overwritten by the one of the second formula.
TEST(TestHydra2, identicalFormulasWithConnectedEvaluation) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a"}, {{"a"}, {}}, {0, 1});
    std::vector<Formula> formulas{Parser::parse("G(a)"), Parser::parse("G(a)"), Parser::parse("G(!a)")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");
    formulas[2].setId("R3");
    for (const auto mode : {globally, globally_early_termination}) {
        auto monitor{Hydra2(formulas, true, false, false, mode)};
        const auto result{monitor.evaluate(trace)};
        EXPECT_EQ(result.size(), 3);
        EXPECT_EQ(result.count("R1"), 1);
        EXPECT_EQ(result.count("R2"), 1);
        EXPECT_EQ(result.count("R3"), 1);
    }
    hydraTestUtils::executeHydraEval(trace, formulas,
                                     {{{0, true}, {1, false}}, {{0, true}, {1, false}}, {{0, false}, {1, true}}});
}

// E x. !φ was rewritten to !E x. φ.
TEST(TestHydra2, existentialQuantifierNotSwappedWithNegation) {
    hydraTestUtils::expectVerdicts("G(E x in D. !x)", Utils::createTrace({"a", "b"}, {{"a"}, {"a", "b"}}, {0, 1}),
                                   {{0, true}, {1, false}}, atomDomain());
}

// E x in D. O(φ) and E x in D. F(φ) were rewritten to O(E x in D. φ) and F(E x in D. φ) even if D depends on the time
// step. Then D is evaluated at another time step (preliminaries: the domain of a quantifier is the one at the time step
// where it is evaluated).
TEST(TestHydra2, existentialQuantifierNotSwappedWithTemporalOperatorForDynamicDomain) {
    // At step 1, x ranges over D(1) = {b}, and b never held, so the formula is violated.
    expectVerdictsWithKnownDomains("G(E x in D. O(x))", Utils::createTrace({"a", "b"}, {{"a"}, {}}, {0, 1}),
                                   {{0, true}, {1, false}}, dynamicDomain());
    // At step 0, x ranges over D(0) = {a}, and a holds at step 1 only; at step 1, x ranges over {b}.
    expectVerdictsWithKnownDomains("G(E x in D. F(x))", Utils::createTrace({"a", "b"}, {{}, {"a"}}, {0, 1}),
                                   {{0, true}, {1, false}}, dynamicDomain());
}

// E x in D. O(φ) is still swapped for constant domains known at creation, and the verdicts do not depend on whether
// the domain is known at creation.
TEST(TestHydra2, existentialQuantifierSwappedWithTemporalOperatorForConstantDomain) {
    Formula formula = Parser::parse("E x in D. O(x)");
    HydraRewriteVisitor rwv{atomDomain()};
    rwv.rewrite(formula);
    EXPECT_EQ(formula.getExpr()->to_string(), "(true S E x in D. x)");
    Formula formula2 = Parser::parse("E x in D. O(x)");
    HydraRewriteVisitor rwvUnknown;
    rwvUnknown.rewrite(formula2);
    EXPECT_EQ(formula2.getExpr()->to_string(), "E x in D. (true S x)");

    const auto trace{Utils::createTrace({"a", "b"}, {{"a"}, {}, {"b"}}, {0, 1, 2})};
    expectVerdictsWithKnownDomains("G(E x in D. O(x))", trace, {{0, true}, {1, true}, {2, true}}, atomDomain());
    expectVerdictsWithKnownDomains("G(E x in D. F(x))", trace, {{0, true}, {1, true}, {2, true}}, atomDomain());
    hydraTestUtils::expectVerdicts("G(E x in D. O(x))", trace, {{0, true}, {1, true}, {2, true}}, atomDomain());
    hydraTestUtils::expectVerdicts("G(E x in D. F(x))", trace, {{0, true}, {1, true}, {2, true}}, atomDomain());
}

// C=1 x. !φ was rewritten to !C=1 x. φ and C=1 x. F φ to F C=1 x. φ.
TEST(TestHydra2, countingQuantifierNotSwappedWithUnaryOperator) {
    hydraTestUtils::expectVerdicts("G(C=1 x in D. !x)", Utils::createTrace({"a", "b"}, {{"a"}}, {0}), {{0, true}},
                                   atomDomain());
    hydraTestUtils::expectVerdicts("G(C=1 x in D. F(x))", Utils::createTrace({"a", "b"}, {{"a"}, {"b"}}, {0, 1}),
                                   {{0, false}, {1, true}}, atomDomain());
}

// Q[0.0, 0.4] x. !φ was rewritten to !Q[0.0, 0.4] x. φ.
TEST(TestHydra2, quoteQuantifierNotSwappedWithUnaryOperator) {
    hydraTestUtils::expectVerdicts("G(Q[0.0, 0.4] x in D. !x)", Utils::createTrace({"a", "b"}, {{"a"}}, {0}),
                                   {{0, false}}, atomDomain());
}

// E x. G φ was rewritten to G E x. φ.
TEST(TestHydra2, existentialQuantifierNotSwappedWithGlobally) {
    hydraTestUtils::expectVerdicts("G(E x in D. G(x))", Utils::createTrace({"a", "b"}, {{"a"}, {"b"}}, {0, 1}),
                                   {{0, false}, {1, true}}, atomDomain());
}

// E x. H φ was rewritten to H E x. φ.
TEST(TestHydra2, existentialQuantifierNotSwappedWithHistorically) {
    hydraTestUtils::expectVerdicts("G(E x in D. H(x))", Utils::createTrace({"a", "b"}, {{"a"}, {"b"}}, {0, 1}),
                                   {{0, true}, {1, false}}, atomDomain());
}

// φ U_I φ was rewritten to φ even if I does not contain 0.
TEST(TestHydra2, untilWithIdenticalOperandsAndLowerBound) {
    hydraTestUtils::expectVerdicts("G(a U[1, 2] a)", Utils::createTrace({"a"}, {{"a"}, {}}, {0, 1}),
                                   {{0, false}, {1, false}});
}

// φ S_I φ was rewritten to φ even if I does not contain 0.
TEST(TestHydra2, sinceWithIdenticalOperandsAndLowerBound) {
    hydraTestUtils::expectVerdicts("G(a S[1, 2] a)", Utils::createTrace({"a"}, {{}, {"a"}}, {0, 1}),
                                   {{0, false}, {1, false}});
}

// G_I(false) was rewritten to false even if I does not contain 0 (it holds if no step lies within I).
TEST(TestHydra2, globallyFalseWithLowerBound) {
    hydraTestUtils::expectVerdicts("G(G[1, 2](false))", Utils::createTrace({"a"}, {{}, {}}, {0, 5}),
                                   {{0, true}, {5, true}});
}

// H_I(false) was rewritten to false even if I does not contain 0 (it holds if no step lies within I).
TEST(TestHydra2, historicallyFalseWithLowerBound) {
    hydraTestUtils::expectVerdicts("G(H[1, 2](false))", Utils::createTrace({"a"}, {{}, {}}, {0, 5}),
                                   {{0, true}, {5, true}});
}

// Idempotence F(F(φ)) = F(φ), G(G(φ)) = G(φ), O(O(φ)) = O(φ), and H(H(φ)) = H(φ) was applied to bounded operators.
// Note: these rules do not fire at the moment since the sub-formulas are rewritten to U/S before, so this test and the
// next one guard against the unsound rules becoming active, e.g., if the rewriting order changes.
TEST(TestHydra2, idempotenceOnlyWithoutInterval) {
    hydraTestUtils::expectVerdicts("G(F[0, 1](F[0, 1](a)))", Utils::createTrace({"a"}, {{}, {}, {"a"}}, {0, 1, 2}),
                                   {{0, true}, {1, true}, {2, true}});
    hydraTestUtils::expectVerdicts("G(G[0, 1](G[0, 1](a)))", Utils::createTrace({"a"}, {{"a"}, {"a"}, {}}, {0, 1, 2}),
                                   {{0, false}, {1, false}, {2, false}});
    hydraTestUtils::expectVerdicts("G(O[0, 1](O[0, 1](a)))", Utils::createTrace({"a"}, {{"a"}, {}, {}}, {0, 1, 2}),
                                   {{0, true}, {1, true}, {2, true}});
    hydraTestUtils::expectVerdicts("G(H[0, 1](H[0, 1](a)))", Utils::createTrace({"a"}, {{}, {"a"}, {"a"}}, {0, 1, 2}),
                                   {{0, false}, {1, false}, {2, false}});
}

// Absorption F(G(F(φ))) = G(F(φ)), G(F(G(φ))) = F(G(φ)), and H(O(H(φ))) = O(H(φ)) was applied to bounded operators.
TEST(TestHydra2, absorptionOnlyWithoutInterval) {
    hydraTestUtils::expectVerdicts("G(F(G[0, 1](F[0, 1](a))))",
                                   Utils::createTrace({"a"}, {{}, {}, {}, {"a"}}, {0, 1, 2, 3}),
                                   {{0, true}, {1, true}, {2, true}, {3, true}});
    hydraTestUtils::expectVerdicts("G(G(F[0, 1](G[0, 1](a))))",
                                   Utils::createTrace({"a"}, {{"a"}, {"a"}, {}, {}}, {0, 1, 2, 3}),
                                   {{0, false}, {1, false}, {2, false}, {3, false}});
    hydraTestUtils::expectVerdicts("G(H(O[0, 1](H[0, 1](a))))",
                                   Utils::createTrace({"a"}, {{}, {}, {"a"}, {"a"}}, {0, 1, 2, 3}),
                                   {{0, false}, {1, false}, {2, false}, {3, false}});
}

// C=1 x. C=1 y. φ was merged to C=1 x, y. φ.
TEST(TestHydra2, nestedCountingQuantifiersNotMerged) {
    hydraTestUtils::expectVerdicts("G(C=1 x in D. C=1 y in D. (x | y))", Utils::createTrace({"a", "b"}, {{"a"}}, {0}),
                                   {{0, true}}, atomDomain());
}

// Unused variables of counting quantifiers were removed, e.g., C=1 x. a was rewritten to a.
TEST(TestHydra2, unusedVariableOfCountingQuantifierNotRemoved) {
    hydraTestUtils::expectVerdicts("G(C=1 x in D. a)", Utils::createTrace({"a", "b"}, {{"a"}, {}}, {0, 1}),
                                   {{0, false}, {1, false}}, atomDomain());
    hydraTestUtils::expectVerdicts("G(C=2 x in D. a)", Utils::createTrace({"a", "b"}, {{"a"}, {}}, {0, 1}),
                                   {{0, true}, {1, false}}, atomDomain());
}

// Q[0.5, 1.0] x. Q[0.5, 1.0] y. φ was merged to Q[0.5, 1.0] x, y. φ.
TEST(TestHydra2, nestedQuoteQuantifiersNotMerged) {
    hydraTestUtils::expectVerdicts("G(Q[0.5, 1.0] x in D. Q[0.5, 1.0] y in D. (x & y))",
                                   Utils::createTrace({"a", "b"}, {{"a"}}, {0}), {{0, true}}, atomDomain());
}

// All unused variables of quote quantifiers were removed, so that the quantifier evaluated to its sub-formula.
TEST(TestHydra2, quoteQuantifierKeepsLastVariable) {
    hydraTestUtils::expectVerdicts("G(Q[0.0, 0.5] x in D. a)", Utils::createTrace({"a", "b"}, {{}, {"a"}}, {0, 1}),
                                   {{0, true}, {1, false}}, atomDomain());
}

// In mode initial_step, the evaluation returned after the first formula, so the other formulas kept the placeholder
// verdict true.
TEST(TestHydra2, initialStepEvaluatesAllFormulas) {
    const std::shared_ptr<Trace> trace = Utils::createTrace({"a", "b"}, {{"a"}, {"b"}}, {0, 1});
    std::vector<Formula> formulas{Parser::parse("a"), Parser::parse("b"), Parser::parse("F(b)"),
                                  Parser::parse("a & b")};
    formulas[0].setId("R1");
    formulas[1].setId("R2");
    formulas[2].setId("R3");
    formulas[3].setId("R4");
    for (const bool connectedEval : {false, true})
        for (const bool reordering : {false, true})
            for (const bool shortCircuiting : {false, true}) {
                auto monitor{Hydra2(formulas, connectedEval, reordering, shortCircuiting, initial_step)};
                for (size_t run{0}; run < 2; ++run) {
                    const auto result{monitor.evaluate(trace)};
                    ASSERT_EQ(result.size(), 4);
                    EXPECT_EQ(result.at("R1"), (std::vector<Verdict>{{0, true}}));
                    EXPECT_EQ(result.at("R2"), (std::vector<Verdict>{{0, false}}));
                    EXPECT_EQ(result.at("R3"), (std::vector<Verdict>{{0, true}}));
                    EXPECT_EQ(result.at("R4"), (std::vector<Verdict>{{0, false}}));
                }
                const auto filtered{monitor.evaluate(trace, {}, {"R2", "R4"})};
                ASSERT_EQ(filtered.size(), 2);
                EXPECT_EQ(filtered.at("R2"), (std::vector<Verdict>{{0, false}}));
                EXPECT_EQ(filtered.at("R4"), (std::vector<Verdict>{{0, false}}));
            }
}

// E x in D. b was rewritten to b and A x in D. !b to !b even if D is empty at some time steps (E x in D. b is false and
// A x in D. !b is true then).
TEST(TestHydra2, unusedVariableOfDynamicDomainNotRemoved) {
    const auto trace{Utils::createTrace({"a", "b"}, {{"b"}, {"b"}}, {0, 1})};
    expectVerdictsWithKnownDomains("G(E x in D. b)", trace, {{0, false}, {1, true}}, initiallyEmptyDomain());
    expectVerdictsWithKnownDomains("G(A x in D. !b)", trace, {{0, true}, {1, false}}, initiallyEmptyDomain());
}

// The same holds if the domain is not known when the monitor is created.
TEST(TestHydra2, unusedVariableOfUnknownDomainNotRemoved) {
    const auto trace{Utils::createTrace({"a", "b"}, {{"b"}, {"b"}}, {0, 1})};
    hydraTestUtils::expectVerdicts("G(E x in D. b)", trace, {{0, false}, {1, true}}, initiallyEmptyDomain());
    hydraTestUtils::expectVerdicts("G(A x in D. !b)", trace, {{0, true}, {1, false}}, initiallyEmptyDomain());
}

// For a constant empty domain, E x in D. φ is false and A x in D. φ is true, and unused variables of non-empty constant
// domains are still removed.
TEST(TestHydra2, unusedVariableOfConstantDomain) {
    const auto trace{Utils::createTrace({"a", "b"}, {{"b"}, {"b"}}, {0, 1})};
    expectVerdictsWithKnownDomains("G(E x in D. b)", trace, {{0, false}, {1, false}}, emptyConstantDomain());
    expectVerdictsWithKnownDomains("G(A x in D. !b)", trace, {{0, true}, {1, true}}, emptyConstantDomain());
    Formula formula = Parser::parse("E x in D. b");
    HydraRewriteVisitor rwv{atomDomain()};
    rwv.rewrite(formula);
    EXPECT_EQ(formula.getExpr()->to_string(), "b");
    Formula formulaEmpty = Parser::parse("E x in D. b");
    HydraRewriteVisitor rwvEmpty{emptyConstantDomain()};
    rwvEmpty.rewrite(formulaEmpty);
    EXPECT_EQ(formulaEmpty.getExpr()->to_string(), "false");
}

// Several variables of a quantifier shared a dynamic domain, so updating the domain for the second variable invalidated
// the iterator of the first one (undefined behavior).
TEST(TestHydra2, severalVariablesOverDynamicDomain) {
    // D = {} at time step 0, {a, b} at time step 1, and {a} at time step 2
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"},
            [](const size_t step) {
                return step == 0   ? std::vector<std::any>{}
                       : step == 1 ? std::vector<std::any>{"a", "b"}
                                   : std::vector<std::any>{"a"};
            },
            [](const std::vector<DomainValue> &args) {
                return std::tuple<size_t>{std::any_cast<size_t>(args.at(0).getValue())};
            }))};
    const std::vector domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", domainFunction, [](const std::any &val) { return std::any_cast<const char *>(val); },
        [](size_t, const std::any &) { return true; }))};
    const auto trace{Utils::createTrace({"a", "b"}, {{"a"}, {"a", "b"}, {"b"}}, {0, 1, 2})};
    expectVerdictsWithKnownDomains("G(A u, v in D. (u | v))", trace, {{0, true}, {1, true}, {2, false}}, domains);
    expectVerdictsWithKnownDomains("G(E u, v in D. (u & v))", trace, {{0, false}, {1, true}, {2, false}}, domains);
}

// A quantifier over an empty dynamic domain and a non-empty constant one iterated over the constant domain with an
// invalid iterator of the empty one (undefined behavior); there is no combination if one domain is empty.
TEST(TestHydra2, quantifierOverEmptyDynamicAndConstantDomain) {
    auto domains{initiallyEmptyDomain()};
    domains.push_back(std::make_shared<DomainStorage>(
        DomainStorage("N", {"a", "b"}, [](const std::any &val) { return std::any_cast<const char *>(val); })));
    // D is empty at time step 0 and {a} afterwards; N is {a, b}
    const auto trace{Utils::createTrace({"a", "b"}, {{"a", "b"}, {"a", "b"}, {"b"}}, {0, 1, 2})};
    expectVerdictsWithKnownDomains("G(A u in D, x in N. (x | u))", trace, {{0, true}, {1, true}, {2, false}}, domains);
    expectVerdictsWithKnownDomains("G(E u in D, x in N. (x | u))", trace, {{0, false}, {1, true}, {2, true}}, domains);
}

// The combinations of three variables skipped some combinations, e.g., (a, b, a) for D = {a, b}.
TEST(TestHydra2, quantifierOverThreeVariables) {
    const auto trace{Utils::createTrace({"a", "b"}, {{"a"}}, {0})};
    hydraTestUtils::expectVerdicts("G(E u, v, w in D. (u & !v & w))", trace, {{0, true}}, atomDomain());
    hydraTestUtils::expectVerdicts("G(A u, v, w in D. (u | !v | w))", trace, {{0, false}}, atomDomain());
}

// A variable shadowed by an inner quantifier of the same name (A x in D0. E x in D1. φ) resolved to the outer value if
// the outer variable was not removed as unused (unknown or dynamic D0).
TEST(TestHydra2, shadowedVariable) {
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"}, [](const size_t) { return std::vector<std::any>{std::string("a")}; },
            [](const std::vector<DomainValue> &args) {
                return std::tuple<size_t>{std::any_cast<size_t>(args.at(0).getValue())};
            }))};
    const std::vector domains{
        std::make_shared<DomainStorage>(DomainStorage(
            "D0", domainFunction, [](const std::any &val) { return std::any_cast<std::string>(val); },
            [](size_t, const std::any &) { return true; })),
        std::make_shared<DomainStorage>(DomainStorage(
            "D1", {std::string("c")}, [](const std::any &val) { return std::any_cast<std::string>(val); }))};
    // p holds for "c" only
    const auto trace{hydraTestUtils::createTraceWithVariable(
        2, {std::make_shared<Function<bool, size_t, std::string>>(Function<bool, size_t, std::string>(
               "p", {"timeStep", "val"}, [](size_t, const std::string &val) { return val == "c"; },
               hydraTestUtils::sizeTStringArgs))})};
    // dynamic D0 known at creation, and D0 known only at evaluation
    expectVerdictsWithKnownDomains("G(A x in D0. E x in D1. p(x))", trace, {{0, true}, {1, true}}, domains);
    hydraTestUtils::expectVerdicts("G(A x in D0. E x in D1. p(x))", trace, {{0, true}, {1, true}}, domains);
}

// Nested quantifiers over the same dynamic domain share its storage. The inner quantifier replaced the values the outer
// one iterated over (heap-use-after-free), and under a temporal operator it also changed them to the domain of another
// time step.
TEST(TestHydra2, nestedQuantifiersOverSameDynamicDomain) {
    // D = {} at time step 0, {a, b} at time step 1, and {a} at time step 2
    auto domainFunction{
        std::make_shared<Function<std::vector<std::any>, size_t>>(Function<std::vector<std::any>, size_t>(
            "dynDomain", {"stepNumber"},
            [](const size_t step) {
                return step == 0   ? std::vector<std::any>{}
                       : step == 1 ? std::vector<std::any>{"a", "b"}
                                   : std::vector<std::any>{"a"};
            },
            [](const std::vector<DomainValue> &args) {
                return std::tuple<size_t>{std::any_cast<size_t>(args.at(0).getValue())};
            }))};
    const std::vector domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", domainFunction, [](const std::any &val) { return std::any_cast<const char *>(val); },
        [](size_t, const std::any &) { return true; }))};
    const auto trace{Utils::createTrace({"a", "b"}, {{"a"}, {"b"}, {"a", "b"}}, {0, 1, 2})};
    // step 1: u = a is false, step 2: u = a holds for v = a
    expectVerdictsWithKnownDomains("G(A u in D. E v in D. (u & v))", trace, {{0, true}, {1, false}, {2, true}},
                                   domains);
    // O(E v in D. ...) evaluates the inner domain at earlier time steps
    expectVerdictsWithKnownDomains("G(A u in D. O(E v in D. (v & u)))", trace, {{0, true}, {1, false}, {2, true}},
                                   domains);
    hydraTestUtils::expectVerdicts("G(A u in D. E v in D. (u & v))", trace, {{0, true}, {1, false}, {2, true}},
                                   domains);
}

// A direct chain of universal quantifiers is one top-level quantifier over both variables: all violating
// combinations are recorded.
TEST(TestHydra2, recordSubformulaVerdictsInTrace) {
    const auto formula{Parser::parse("G(a | b)", "R1")};
    const auto evaluate{[&formula](const bool record) {
        const auto trace{Utils::createTrace({"a", "b"}, {{"a"}, {"b"}, {}}, std::vector<size_t>{0, 1, 2})};
        trace->setRecordVerdicts(record);
        auto monitor{Hydra2({formula})};
        const auto result{monitor.evaluate(trace)};
        return std::make_pair(result.at("R1"), trace);
    }};
    const auto [verdictsDefault, traceDefault]{evaluate(false)};
    const auto [verdictsRecorded, traceRecorded]{evaluate(true)};

    EXPECT_FALSE(Trace().getRecordVerdicts());
    const std::vector<bool> expected{true, true, false};
    ASSERT_EQ(verdictsDefault.size(), expected.size());
    ASSERT_EQ(verdictsRecorded.size(), expected.size());
    for (size_t step{0}; step < expected.size(); ++step) {
        EXPECT_EQ(verdictsDefault.at(step).value, expected.at(step));
        EXPECT_EQ(verdictsRecorded.at(step).value, expected.at(step));
        // only the atomic propositions are in the trace by default, the disjunction is added if recording is enabled
        EXPECT_EQ(traceDefault->getEvent(step).getEventMap().size(), 2);
        EXPECT_EQ(traceRecorded->getEvent(step).getEventMap().size(), 3);
    }
}

TEST(TestHydra2, testUniversalQuantifierChainRecordsViolations) {
    constexpr size_t traceLength{4};
    const std::shared_ptr<Trace> trace = hydraTestUtils::createTraceWithVariable(
        traceLength, {std::make_shared<Function<bool, size_t, size_t, size_t>>(Function<bool, size_t, size_t, size_t>(
                         "rel", {"timeStep", "x", "y"}, alwaysFalseRelation, hydraTestUtils::threeSizeTArgs))});
    const std::vector<std::shared_ptr<DomainStorage>> domains{std::make_shared<DomainStorage>(DomainStorage(
        "D", {0ul, 1ul, 2ul}, [](const std::any &val) { return std::to_string(std::any_cast<size_t>(val)); }))};
    auto monitor{Hydra2({Parser::parse("A x in D. A y in D. rel(x, y)", "R1")}, true, false, true, globally, domains)};
    const auto result{monitor.evaluate(trace)};
    const auto violations{monitor.getViolatingDomainValues().at("R1")};
    for (size_t i{0}; i < traceLength; ++i) {
        EXPECT_FALSE(result.at("R1").at(i).value);
        EXPECT_EQ(violations.at(i).size(), 9U);
    }
}
