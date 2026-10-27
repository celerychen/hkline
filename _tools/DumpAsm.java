// DumpAsm.java -- linear disassembly dump of [start,end) for grep-style inspection.
//   args[0] = start addr, args[1] = end addr
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.lang.Register;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.listing.Listing;

//@category Export
public class DumpAsm extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String sHex = (args.length > 0) ? args[0] : "180025280";
        String eHex = (args.length > 1) ? args[1] : "180026900";
        Address start = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(sHex);
        Address end = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(eHex);
        Listing listing = currentProgram.getListing();
        InstructionIterator it = listing.getInstructions(start, true);
        int n = 0;
        while (it.hasNext()) {
            Instruction ins = it.next();
            if (ins.getAddress().compareTo(end) >= 0) break;
            println(ins.getAddress() + "  " + ins.toString());
            n++;
        }
        println("TOTAL " + n);
    }
}
