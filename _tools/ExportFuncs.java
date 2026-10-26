// ExportFuncs.java -- 预建 Symbol(name->address) 映射，精确匹配后导出伪代码
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import ghidra.program.model.symbol.SymbolTable;
import ghidra.program.model.address.Address;

//@category Export
public class ExportFuncs extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) { println("usage: <outDir> <namesFile>"); return; }

        java.io.File outDir = new java.io.File(args[0]);
        outDir.mkdirs();
        java.io.File namesFile = new java.io.File(args[1]);

        java.util.List<String> targets = new java.util.ArrayList<>();
        try (java.io.BufferedReader br = new java.io.BufferedReader(
                new java.io.InputStreamReader(new java.io.FileInputStream(namesFile), "UTF-8"))) {
            String line;
            while ((line = br.readLine()) != null) {
                line = line.trim();
                if (!line.isEmpty()) targets.add(line);
            }
        }

        FunctionManager fm = currentProgram.getFunctionManager();
        SymbolTable st = currentProgram.getSymbolTable();

        // 预建 name -> Address（全量符号，一次遍历）
        java.util.Map<String, Address> symMap = new java.util.HashMap<>();
        SymbolIterator all = st.getAllSymbols(true);
        long total = 0;
        while (all.hasNext()) {
            Symbol s = all.next();
            total++;
            String n = s.getName();
            if (!symMap.containsKey(n)) symMap.put(n, s.getAddress());
        }
        println("symbols indexed = " + total + ", unique names = " + symMap.size());

        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        int ok = 0, miss = 0;
        for (int i = 0; i < targets.size(); i++) {
            String target = targets.get(i);
            Function found = null;
            String how = "";

            // 精确匹配 mangled 名 -> 地址 -> 函数
            Address a = symMap.get(target);
            if (a != null) {
                Function f = fm.getFunctionAt(a);
                if (f == null) f = fm.getFunctionContaining(a);
                if (f != null) { found = f; how = "exact"; }
            }
            if (found == null) { println("MISS " + target); miss++; continue; }

            DecompileResults dr = ifc.decompileFunction(found, 180, monitor);
            if (dr == null || !dr.decompileCompleted()) { println("FAIL " + target); miss++; continue; }

            String code = dr.getDecompiledFunction().getC();
            String safe = target.replaceAll("[^A-Za-z0-9_]", "_");
            if (safe.length() > 110) safe = safe.substring(0, 110);
            java.io.File out = new java.io.File(outDir, String.format("%02d_%s.c", i + 1, safe));
            try (java.io.Writer w = new java.io.OutputStreamWriter(
                    new java.io.FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("OK [" + how + "] " + target + " @ " + found.getEntryPoint()
                    + " (" + found.getName() + ")");
            ok++;
        }
        ifc.dispose();
        println("DONE ok=" + ok + " miss=" + miss);
    }
}
