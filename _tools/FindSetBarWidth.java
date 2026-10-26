// FindSetBarWidth.java -- 找谁在设置柱宽（CChartBarSerie::SetBarWidth @ 18001c9b0）
//   目的：确认 STICKLINE 的 WIDTH 参数 -> 像素柱宽 的映射
//   同时看 GetBarWidth(180015d30) 的引用者（谁在读柱宽）
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.address.Address;
import java.util.ArrayList;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class FindSetBarWidth extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outDirPath = (args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_barwidth";
        File outDir = new File(outDirPath);
        outDir.mkdirs();

        FunctionManager fm = currentProgram.getFunctionManager();

        long[] targets = { 0x18001c9b0L, 0x180015d30L };   // SetBarWidth / GetBarWidth
        String[] names  = { "SetBarWidth", "GetBarWidth" };

        Set<Function> callers = new LinkedHashSet<>();
        for (int t = 0; t < targets.length; t++) {
            Address a = currentProgram.getAddressFactory().getDefaultAddressSpace()
                            .getAddress(targets[t]);
            println("=== refs to " + names[t] + " @ " + a + " ===");
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
            while (refs.hasNext()) {
                Reference r = refs.next();
                Address from = r.getFromAddress();
                Function f = fm.getFunctionContaining(from);
                println("  REF from " + from +
                        (f != null ? ("  fn=" + f.getName() + " @ " + f.getEntryPoint()) : "  (no fn)"));
                if (f != null) callers.add(f);
            }
        }

        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        int idx = 0;
        for (Function f : callers) {
            DecompileResults dr = ifc.decompileFunction(f, 180, monitor);
            if (dr == null || !dr.decompileCompleted()) {
                println("FAILDEC " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }
            idx++;
            String safe = f.getName().replaceAll("[^A-Za-z0-9_]", "_");
            if (safe.length() > 90) safe = safe.substring(0, 90);
            File out = new File(outDir, String.format("%02d_%s_%s.c", idx, f.getEntryPoint().toString(), safe));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(dr.getDecompiledFunction().getC());
            }
            println("WROTE " + out.getAbsolutePath());
        }
        ifc.dispose();
        println("DONE decompiled=" + idx);
    }
}
