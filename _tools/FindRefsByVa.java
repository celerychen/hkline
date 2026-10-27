// FindRefsByVa.java -- locate code that references a list of virtual addresses.
//   args[0] = output directory
//   args[1] = comma separated hex VAs (no 0x prefix needed)
//   args[2] = optional window size (default 0): also test VA+k for k in 0..window
// For every hit it prints the referencing instruction/function and decompiles the
// containing function into the output directory.
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

//@category Export
public class FindRefsByVa extends GhidraScript {

    private FunctionManager fm;
    private DecompInterface ifc;
    private final Set<Address> done = new HashSet<>();
    private final List<Function> found = new ArrayList<>();
    private int written = 0;
    private File outDir;

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        outDir = new File((args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_chipui");
        outDir.mkdirs();
        String list = (args.length > 1) ? args[1] : "";
        int window = (args.length > 2) ? Integer.parseInt(args[2].trim()) : 0;

        fm = getCurrentProgram().getFunctionManager();
        ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        for (String item : list.split(",")) {
            item = item.trim();
            if (item.isEmpty()) continue;
            item = item.replace("0x", "").replace("0X", "");
            long base;
            try {
                base = Long.parseLong(item, 16);
            } catch (Exception e) {
                println("BADVA " + item);
                continue;
            }
            println("=== VA " + Long.toHexString(base) + " ===");
            int hits = 0;
            for (int k = 0; k <= window; k++) {
                Address a = toAddr(base + k);
                if (a == null) continue;
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
                while (refs.hasNext()) {
                    Reference r = refs.next();
                    hits++;
                    Address from = r.getFromAddress();
                    Function f = fm.getFunctionContaining(from);
                    println("  REF[" + r.getReferenceType() + "] to " + a + " (+" + k + ") from " + from
                            + (f != null ? ("  fn=" + f.getName() + " @ " + f.getEntryPoint()) : "  (no fn)"));
                    if (f != null && done.add(f.getEntryPoint())) found.add(f);
                }
            }
            if (hits == 0) println("  (no references)");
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
