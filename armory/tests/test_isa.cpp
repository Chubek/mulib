#include "../Armory.hpp"
#include <cassert>
int main() {
    using namespace armory::isa;
    auto wasm=load("wasm");
    assert(wasm.machines.size()==36 && wasm.operations.empty());
    assert(wasm.machines[wasm.byMnemonic.at("i32.add")[0]]["encoding"].scalar=="6a");
    assert(wasm.byMnemonic.at("i64.const").size()==1);
    for (string target : {"amd64","arm64","rv64"}) {
        auto db=load(target);
        armory::EGraph g;
        auto x=g.add("x"), y=g.add("y");
        auto root=g.add("(twice (mul x y))");
        g.saturate({armory::sexpr_rule("(= (twice ?v) (add ?v ?v))")});
        g.unite(root,g.add("(add (twice (mul x y)) zero)"));
        std::vector<SelectionRule> rules{
            {"(add ?a ?b)","add",{"?a","?b"}},
            {"(twice ?a)","add",{"?a","?a"},9},
            {"(mul ?a ?b)","mul",{"?a","?b"},2}};
        auto p=selectInstructions(db,g,root,"l",{x,y,g.add("zero")},rules);
        assert(p.cost==5 && p.instructions.size()==2);
        auto product=p.instructions[0].result;
        assert(p.instructions[0].operation==selectOperation(db,"mul","l"));
        assert(p.instructions[1].result==p.root);
        assert((p.instructions[1].sources==std::vector<armory::EClassId>{product,product}));
        auto fails=[&](std::vector<armory::EClassId> inputs) {
            try { selectInstructions(db,g,root,"l",inputs,rules); }
            catch(const std::exception&) { return true; }
            return false;
        };
        assert(fails({x}));
        rules.back().cost=std::numeric_limits<size_t>::max();
        assert(fails({x,y}));
        rules.back().cost=0;
        assert(fails({root}));
        assert(selectOperation(db,"mul","s") != selectOperation(db,"mul","l"));
        assert(db.machines.size()==(target=="amd64"?4690:target=="arm64"?3585:1158));
        assert(db.byMnemonic.at("add").size()>0);
        auto add=db.operations.at(db.byOperation.at("add").front());
        assert(add.operands.size()==3 && add.parts.size()>=4);
        if(target=="amd64") assert(db.registers.at("AH").offset==8);
        if(target=="arm64") assert(db.registers.at("WZR").index==31);
        if(target=="rv64") assert(db.machines[db.byMnemonic.at("add")[0]]["mask"].scalar=="0xfe00707f");
    }
}
