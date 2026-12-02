#include "../Armory.hpp"
#include <cassert>
int main() {
    using namespace armory::isa;
    for (string target : {"amd64","arm64","rv64"}) {
        auto db=load(target);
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
