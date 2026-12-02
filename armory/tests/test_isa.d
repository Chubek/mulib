module test_isa;
import Armory;
unittest {
    auto wasm = ISA.load("wasm");
    assert(wasm.machines.length == 36 && wasm.operations.length == 0);
    assert(wasm.machines[wasm.byMnemonic["i32.add"][0]]["encoding"].str == "6a");
    assert(wasm.byMnemonic["i64.const"].length == 1);
    foreach (target; ["amd64","arm64","rv64"]) {
        auto db = ISA.load(target);
        import std.exception : assertThrown;
        auto g = new EGraph;
        auto x=g.add("x"), y=g.add("y");
        auto root=g.add("(twice (mul x y))");
        g.saturate([sexpr_rule("(= (twice ?v) (add ?v ?v))")]);
        g.unite(root,g.add("(add (twice (mul x y)) zero)"));
        auto rules = [
            ISA.SelectionRule("(add ?a ?b)","add",["?a","?b"]),
            ISA.SelectionRule("(twice ?a)","add",["?a","?a"],9),
            ISA.SelectionRule("(mul ?a ?b)","mul",["?a","?b"],2)];
        auto p=ISA.selectInstructions(db,g,root,"l",[x,y,g.add("zero")],rules);
        assert(p.cost==5 && p.instructions.length==2);
        auto product=p.instructions[0].result;
        assert(p.instructions[0].operation==ISA.selectOperation(db,"mul","l"));
        assert(p.instructions[1].result==p.root);
        assert(p.instructions[1].sources==[product,product]);
        assertThrown(ISA.selectInstructions(db,g,root,"l",[x],rules));
        rules[$-1].cost=size_t.max;
        assertThrown(ISA.selectInstructions(db,g,root,"l",[x,y],rules));
        rules[$-1].cost=0;
        assertThrown(ISA.selectInstructions(db,g,root,"l",[root],rules));
        assert(ISA.selectOperation(db,"mul","s") != ISA.selectOperation(db,"mul","l"));
        assert(db.machines.length == (target=="amd64"?4690:target=="arm64"?3585:1158));
        assert(db.byMnemonic["add"].length);
        auto add = db.operations[db.byOperation["add"][0]];
        assert(add.operands.length == 3 && add.parts.length >= 4);
        if (target=="amd64") assert(db.registers["AH"].offset==8);
        if (target=="arm64") assert(db.registers["WZR"].index==31);
        if (target=="rv64") assert(db.machines[db.byMnemonic["add"][0]]["mask"].str=="0xfe00707f");
    }
}
