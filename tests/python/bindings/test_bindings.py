import pytest
import rvm


@pytest.mark.parametrize("monitor", [rvm.Hydra, rvm.Hydra2])
def test_F4_1(monitor):
    formula = rvm.Parser.parse("G((a)S[1, inf](b))", "F4_1")

    trace = rvm.create_trace(
        {"a", "b", "c"},
        [
            [],
            ["a"],
            ["a"],
            ["a"],
            [],
            ["a"],
            ["b"],
            ["a"],
            ["a"],
            ["a", "b"],
            ["a", "b"],
            ["a", "b"],
            ["a"],
            ["a", "b"],
            ["a", "b"],
            ["a", "b"],
            ["a"],
            ["a"],
            ["a", "b"],
            ["a"],
            ["a", "b"],
            ["a", "b"],
            ["b"],
            ["a", "b"],
            ["a"],
            ["a"],
            ["b"],
            ["b"],
            ["a", "b"],
            [],
            ["b"],
            ["a", "b"],
        ],
        [
            0,
            0,
            0,
            0,
            4,
            4,
            4,
            4,
            8,
            8,
            8,
            8,
            9,
            9,
            9,
            9,
            10,
            10,
            10,
            10,
            13,
            13,
            13,
            13,
            15,
            15,
            15,
            15,
            16,
            16,
            16,
            16,
        ],
    )

    mon = monitor([formula])
    res = mon.evaluate(trace)["F4_1"]

    expected = [
        rvm.Verdict(0, False),
        rvm.Verdict(0, False),
        rvm.Verdict(0, False),
        rvm.Verdict(0, False),
        rvm.Verdict(4, False),
        rvm.Verdict(4, False),
        rvm.Verdict(4, False),
        rvm.Verdict(4, False),
        rvm.Verdict(8, True),
        rvm.Verdict(8, True),
        rvm.Verdict(8, True),
        rvm.Verdict(8, True),
        rvm.Verdict(9, True),
        rvm.Verdict(9, True),
        rvm.Verdict(9, True),
        rvm.Verdict(9, True),
        rvm.Verdict(10, True),
        rvm.Verdict(10, True),
        rvm.Verdict(10, True),
        rvm.Verdict(10, True),
        rvm.Verdict(13, True),
        rvm.Verdict(13, True),
        rvm.Verdict(13, False),
        rvm.Verdict(13, False),
        rvm.Verdict(15, True),
        rvm.Verdict(15, True),
        rvm.Verdict(15, False),
        rvm.Verdict(15, False),
        rvm.Verdict(16, True),
        rvm.Verdict(16, False),
        rvm.Verdict(16, False),
        rvm.Verdict(16, False),
    ]

    for v_actual, v_expected in zip(res, expected):
        assert v_actual == v_expected


@pytest.mark.parametrize(
    "monitor",
    [
        rvm.EventConsumingLTL,
        rvm.MTLEventConsuming,
        rvm.DynamicProgrammingLTL,
        rvm.BttFsm,
        rvm.MtFsm,
    ],
)
def test_G1(monitor):
    formula = rvm.Parser.parse("G(b -> (X(a)))", "G1")

    trace = rvm.create_trace({"a", "b", "c"}, [["b"], ["a"], ["b"]])

    mon = monitor([formula])
    res = mon.evaluate(trace)[formula.id]

    assert len(res) == 1
    assert res[0].value is False


@pytest.mark.parametrize("monitor", [rvm.Hydra, rvm.Hydra2])
def test_G1_hydra(monitor):
    formula = rvm.Parser.parse("G(b -> (X(a)))", "G1")

    trace = rvm.create_trace({"a", "b", "c"}, [["b"], ["a"], ["b"]])

    mon = monitor([formula])
    res = mon.evaluate(trace)[formula.id]

    assert len(res) == 3
    assert res[0].value is True
    assert res[1].value is True
    assert res[2] == rvm.Verdict(2, False)


def make_event_list(size):
    return [rvm.Event(i, i == size - 1) for i in range(size)]


def one_higher(time_step: int, fst_val: int, snd_val: int):
    return fst_val > time_step or snd_val > time_step


def equal_to_time_step_with_unused_arg(time_step: int, random_value: int, value: int):
    return time_step == value


def equals_three(time_step: int, value: int):
    return value == 3


def test_universal_monitor():
    formula = rvm.Parser.parse("A x in D0, y in D1. one_higher(x, y)", "R1")

    dom1 = rvm.DomainStorage("D0", [1, 2, 3, 4, 5, 6])
    dom2 = rvm.DomainStorage("D1", [3, 4, 5])

    event_list = make_event_list(5)
    trace = rvm.Trace(event_list, [rvm.Function(one_higher)])

    mon = rvm.Hydra2([formula], domains=[dom1, dom2])
    res = mon.evaluate(trace)["R1"]

    assert res[0].value is True
    assert res[1].value is True
    assert res[2].value is True
    assert res[3].value is False
    assert res[4].value is False


def test_universal_monitor_dynamic_domain():
    formula = rvm.Parser.parse("A x in D0, y in D1. one_higher(x, y)", "R1")

    def createDomain2(step_number):
        return [1, 2, 3, 4, 5, 6]

    dom1 = rvm.DomainStorage("D0", createDomain2)
    dom2 = rvm.DomainStorage("D1", [3, 4, 5])

    event_list = make_event_list(5)
    trace = rvm.Trace(event_list, [rvm.Function(one_higher)])

    mon = rvm.Hydra2([formula], domains=[dom1, dom2])
    res = mon.evaluate(trace)["R1"]

    assert res[0].value is True
    assert res[1].value is True
    assert res[2].value is True
    assert res[3].value is False
    assert res[4].value is False


def test_existence_variable_domain_lazy_predicate():
    formula = rvm.Parser.parse(
        "E x_o in D0. equal_to_time_step_with_unused_arg('x_ego', x_o) & equals_three(x_o)",
        "R1",
    )

    def create_domain(step_number: int):
        if step_number == 0:
            return [1, 2, 3, 4]
        if step_number == 1:
            return [1, 2, 3]
        if step_number == 2:
            return [0]
        if step_number == 3:
            return [3]
        return []

    dom1 = rvm.DomainStorage("D0", create_domain)

    event_list = make_event_list(5)
    trace = rvm.Trace(
        event_list,
        [rvm.Function(equal_to_time_step_with_unused_arg), rvm.Function(equals_three)],
        rvm.ConstantCollection([rvm.ConstantValue("x_ego", 0)]),
    )

    mon = rvm.Hydra2([formula], domains=[dom1])
    res = mon.evaluate(trace)["R1"]

    assert res[0].value is False
    assert res[1].value is False
    assert res[2].value is False
    assert res[3].value is True


def test_to_tree1():
    specs = [
        ("S1", "G((a) S[0, 4] (b))"),
        (
            "S2",
            "G((a) U[0, 4] (b))",
        ),
        ("S3", "G((a) U[0, 4] (b) & (a) S[0, 4] (b))"),
    ]

    formulas = [rvm.Parser.parse(form[1], form[0]) for form in specs]
    mon = rvm.Hydra2(formulas)
    tree_vis = mon.to_tree()
    assert tree_vis.tree[0] == [2, 1]
    assert tree_vis.tree[1] == []
    assert tree_vis.nodeTypes[0] == "S[0, 4]"
    assert tree_vis.nodeTypes[1] == "b"
    assert tree_vis.nodeTypes[4] == "&"
    assert tree_vis.rootIDs == [0, 3, 4]


def test_history_requirement():
    assert rvm.Parser.parse("G(a -> P[0, 3] b)", "R1").history_requirement == 3
    assert rvm.Parser.parse("O[0, 2] (a S[0, 4] b)", "R2").history_requirement == 6
    assert rvm.Parser.parse("a U[0, 4] b", "R3").history_requirement == 0
    assert rvm.Parser.parse("G(O a)", "R4").history_requirement is None

    formulas = [rvm.Parser.parse("G(P[0, 3] a)", "R1"), rvm.Parser.parse("G(O[0, 5] a)", "R2")]
    mon = rvm.Hydra2(formulas)
    assert mon.get_history_requirement("R1") == 3
    assert mon.get_history_requirement("R2") == 5
    assert mon.get_max_history_requirement() == 5
    with pytest.raises(ValueError):
        mon.get_history_requirement("R3")

    unbounded = rvm.Hydra2([*formulas, rvm.Parser.parse("G(a S b)", "R3")])
    assert unbounded.get_history_requirement("R3") is None
    assert unbounded.get_max_history_requirement() is None


def test_hydra2_statistics():
    formula = rvm.Parser.parse("G(a S[0, 3] b)", "R1")
    trace = rvm.create_trace({"a", "b"}, [["a", "b"], ["a"], ["a"], ["a"], []])
    mon = rvm.Hydra2([formula])
    assert mon.get_num_evaluations() == 0
    assert mon.get_num_stored_verdicts() == 0
    mon.evaluate(trace)
    assert mon.get_num_evaluations() == 14
    assert mon.get_num_stored_verdicts() == 8
    # evaluating the same trace again resets the monitor: counts are not doubled
    mon.evaluate(trace)
    assert mon.get_num_evaluations() == 14
    assert mon.get_num_stored_verdicts() == 8


def test_hydra2_record_verdicts():
    formula = rvm.Parser.parse("G(a | b)", "R1")
    num_columns = {}
    for record in (False, True):
        trace = rvm.create_trace({"a", "b"}, [["a"], ["b"], []])
        assert not trace.record_verdicts
        trace.record_verdicts = record
        assert [bool(v) for v in rvm.Hydra2([formula]).evaluate(trace)["R1"]] == [True, True, False]
        num_columns[record] = len(trace.to_csv().splitlines()[0].split(";"))
    # time step, a, b, and the disjunction if recording is enabled
    assert num_columns == {False: 3, True: 4}
