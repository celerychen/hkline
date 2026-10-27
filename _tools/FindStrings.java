// FindStrings.java -- generic string-based function locator for already-analyzed programs.
//   args[0] = output directory
//   args[1] = comma separated ASCII strings to search for
// For every occurrence it dumps the address, a hex window around it, all references
// (both code and data) and then decompiles every function that references it.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;

//@category Export
public class FindStrings extends GhidraScript {

    private FunctionManager fm;
    private DecompInterface ifc;
    private Set<Address> done = new HashSet<>();
    private List<Function> found = new ArrayList<>();
    private int written = 0;
    private File outDir;

    private void dumpHex(Address a) {
        try {
            byte[] buf = new byte[96];
            int n = getCurrentProgram().getMemory().getBytes(a, buf);
            StringBuilder sb = new StringBuilder();
            for (int k = 0; k < n; k++) {
                if (k % 8 == 0) sb.append(String.format("\n      +%02x: ", k));
                sb.append(String.format("%02x ", buf[k] & 0xff));
            }
            println(sb.toString());
        } catch (Exception e) {
            println("      hexdump failed: " + e.getMessage());
        }
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        outDir = new File((args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_chip");
        outDir.mkdirs();
        String list = (args.length > 1) ? args[1] : "WINNER,COST";
        String[] targets = list.split(",");

        fm = getCurrentProgram().getFunctionManager();
        ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        for (String t : targets) {
            t = t.trim();
            if (t.isEmpty()) continue;
            println("=== target: " + t + " ===");
            byte[] pat;
            try {
                pat = t.getBytes("US-ASCII");
            } catch (Exception e) {
                continue;
            }
            Address a = currentProgram.getMemory().findBytes(currentProgram.getMinAddress(), pat, null, true, monitor);
            int occ = 0;
            while (a != null && occ < 30) {
                occ++;
                println("-- STR " + t + " @ " + a);
                dumpHex(a);
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
                boolean any = false;
                while (refs.hasNext()) {
                    Reference r = refs.next();
                    any = true;
                    Address from = r.getFromAddress();
                    Function f = fm.getFunctionContaining(from);
                    println("     REF[" + r.getReferenceType() + "] from " + from +
                            (f != null ? ("  fn=" + f.getName() + " @ " + f.getEntryPoint()) : "  (no fn)"));
                    if (f != null && done.add(f.getEntryPoint())) found.add(f);
                }
                if (!any) println("     (no references)");
                a = currentProgram.getMemory().findBytes(a.add(1), pat, null, true, monitor);
            }
            println("TOTAL " + t + " occurrences shown = " + occ);
        }

        println("=== decompiling " + found.size() + " candidate functions ===");
        for (Function f : found) {
            DecompileResults dr = ifc.decompileFunction(f, 240, monitor);
            if (dr == null || !dr.decompileCompleted()) {
                println("FAILDEC " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }
            String code = dr.getDecompiledFunction().getC();
            written++;
            String safe = f.getName().replaceAll("[^A-Za-z0-9_]", "_");
            if (safe.length() > 80) safe = safe.substring(0, 80);
            File out = new File(outDir, String.format("%02d_%s_%s.c", written, f.getEntryPoint(), safe));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("WROTE " + out.getName() + " (" + code.length() + " chars)");
        }
        ifc.dispose();
        println("DONE funs=" + written);
    }
}
