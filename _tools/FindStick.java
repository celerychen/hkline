// FindStick.java -- 定位 STICKLINE 在 TCalc64.dll 中的实现函数并反编译
//   1) 搜符号表里含 STICK 的符号
//   2) 搜函数名含 STICK/DRAW 的函数
//   3) 搜字符串 "STICKLINE"，通过交叉引用找到引用它的函数（通常是函数表/分发表）
//   4) 反编译上述候选函数并写出
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolTable;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Set;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class FindStick extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outDirPath = (args.length > 0) ? args[0] : "C:\\new_tdx64_reversed\\decompiled_stick";
        File outDir = new File(outDirPath);
        outDir.mkdirs();

        FunctionManager fm = currentProgram.getFunctionManager();
        SymbolTable st = currentProgram.getSymbolTable();

        // ---- 1) 符号表里含 STICK ----
        println("=== [1] symbols containing STICK ===");
        SymbolIterator all = st.getAllSymbols(true);
        long symTotal = 0;
        while (all.hasNext()) {
            Symbol s = all.next();
            symTotal++;
            String up = s.getName().toUpperCase();
            if (up.contains("STICK")) {
                println("SYM " + s.getName() + " @ " + s.getAddress());
            }
        }
        println("symbols scanned = " + symTotal);

        // ---- 2) 函数名含 STICK / DRAW ----
        println("=== [2] functions with STICK/DRAW in name ===");
        List<Function> cands = new ArrayList<>();
        for (Function f : fm.getFunctions(true)) {
            String up = f.getName().toUpperCase();
            if (up.contains("STICK") || up.contains("DRAW")) {
                println("FUN " + f.getName() + " @ " + f.getEntryPoint());
                cands.add(f);
            }
        }

        // ---- 3) 字符串 STICKLINE + 交叉引用 ----
        println("=== [3] string refs to STICKLINE ===");
        Memory mem = currentProgram.getMemory();
        byte[] pat = "STICKLINE".getBytes("US-ASCII");
        Set<Function> refFns = new LinkedHashSet<>();
        Address a = mem.findBytes(currentProgram.getMinAddress(), pat, null, true, monitor);
        int strCount = 0;
        while (a != null) {
            strCount++;
            println("STR @ " + a);
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
            while (refs.hasNext()) {
                Reference r = refs.next();
                Address from = r.getFromAddress();
                Function f = fm.getFunctionContaining(from);
                println("  REF from " + from +
                        (f != null ? ("  fn=" + f.getName() + " @ " + f.getEntryPoint()) : "  (no fn)"));
                if (f != null) refFns.add(f);
            }
            a = mem.findBytes(a.add(1), pat, null, true, monitor);
        }
        println("STICKLINE string occurrences = " + strCount);

        // ---- 4) 反编译候选 ----
        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        List<Function> toDecompile = new ArrayList<>();
        toDecompile.addAll(cands);
        toDecompile.addAll(refFns);

        Set<Address> done = new HashSet<>();
        int idx = 0;
        for (Function f : toDecompile) {
            if (!done.add(f.getEntryPoint())) continue;
            DecompileResults dr = ifc.decompileFunction(f, 180, monitor);
            if (dr == null || !dr.decompileCompleted()) {
                println("FAILDEC " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }
            String code = dr.getDecompiledFunction().getC();
            idx++;
            String safe = f.getName().replaceAll("[^A-Za-z0-9_]", "_");
            if (safe.length() > 90) safe = safe.substring(0, 90);
            File out = new File(outDir, String.format("%02d_%s_%s.c", idx, f.getEntryPoint().toString(), safe));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("WROTE " + out.getAbsolutePath() + "  (" + code.length() + " chars)");
        }
        ifc.dispose();
        println("DONE decompiled=" + idx);
    }
}
