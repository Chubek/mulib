module test_isa;
import Armory;
unittest {
    foreach (target; ["amd64","arm64","rv64"]) {
        auto db = ISA.load(target);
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
