// FindBarRect.java -- 在 TDXCtrlMore100_x64.dll 里定位柱绘制相关函数并反编译
//   关注：GetBarRectangle（柱宽如何算）、DrawBar（实心/空心如何画）
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolTable;
import ghidra.program.model.address.Address;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class FindBarRect extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outDirPath = (args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_bar";
        File outDir = new File(outDirPath);
        outDir.mkdirs();

        FunctionManager fm = currentProgram.getFunctionManager();
        SymbolTable st = currentProgram.getSymbolTable();

        println("=== symbols for bar drawing ===");
        List<Function> cands = new ArrayList<>();
        SymbolIterator all = st.getAllSymbols(true);
        while (all.hasNext()) {
            Symbol s = all.next();
            String n = s.getName();
            String up = n.toUpperCase();
            if (up.contains("GETBARRECTANGLE") || up.contains("DRAWBAR") ||
                up.contains("SETBARWIDTH") || up.contains("GETBARWIDTH")) {
                Function f = fm.getFunctionAt(s.getAddress());
                if (f == null) f = fm.getFunctionContaining(s.getAddress());
                println("SYM " + n + " @ " + s.getAddress() +
                        (f != null ? ("  fn=" + f.getName() + " @ " + f.getEntryPoint()) : "  (no fn)"));
                if (f != null) cands.add(f);
            }
        }

        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        Set<Address> done = new HashSet<>();
        int idx = 0;
        for (Function f : cands) {
            if (!done.add(f.getEntryPoint())) continue;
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
