// DecompileRange.java -- decompile every function whose entry point lies in [start,end].
//   args[0] = output dir
//   args[1] = start address (hex, e.g. 180024000)
//   args[2] = end address   (hex, e.g. 180029000)
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.FunctionManager;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class DecompileRange extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outDirPath = (args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_chip";
        String sHex = (args.length > 1) ? args[1] : "180024000";
        String eHex = (args.length > 2) ? args[2] : "180029000";
        File outDir = new File(outDirPath);
        outDir.mkdirs();

        Address start = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(sHex);
        Address end = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(eHex);
        println("range " + start + " .. " + end);

        FunctionManager fm = getCurrentProgram().getFunctionManager();
        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        FunctionIterator it = fm.getFunctions(start, true);
        int idx = 0;
        while (it.hasNext()) {
            Function f = it.next();
            Address ep = f.getEntryPoint();
            if (ep.compareTo(end) > 0) break;
            DecompileResults dr = ifc.decompileFunction(f, 240, monitor);
            if (dr == null || !dr.decompileCompleted()) {
                println("FAILDEC " + f.getName() + " @ " + ep);
                continue;
            }
            String code = dr.getDecompiledFunction().getC();
            idx++;
            String safe = f.getName().replaceAll("[^A-Za-z0-9_]", "_");
            if (safe.length() > 80) safe = safe.substring(0, 80);
            File out = new File(outDir, String.format("%02d_%s_%s.c", idx, ep, safe));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("WROTE " + out.getName() + " (" + code.length() + " chars)");
        }
        ifc.dispose();
        println("DONE funs=" + idx);
    }
}
