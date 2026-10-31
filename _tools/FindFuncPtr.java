// FindFuncPtr.java -- 针对内置函数名，定位「名字 → 函数指针」的对应关系。
// 策略：在名字字符串出现处附近（±256 字节）扫描 8 字节值，凡是落在 .text 段内的
//       都当作候选函数指针打印出来；再反编译这些候选函数。
//   args[0] = 目标名（如 SLOPE）
//   args[1] = 输出目录
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSetView;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionManager;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

//@category Export
public class FindFuncPtr extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String target = (args.length > 0) ? args[0] : "SLOPE";
        File outDir = new File((args.length > 1) ? args[1] : "C:\\new_tdx64_reversed\\decompiled_slope");
        outDir.mkdirs();

        Memory mem = currentProgram.getMemory();
        FunctionManager fm = currentProgram.getFunctionManager();

        // 找到 .text 段范围（候选函数指针必须落在其中）
        MemoryBlock text = null;
        for (MemoryBlock b : mem.getBlocks()) {
            if (b.getName().toLowerCase().contains(".text")) { text = b; break; }
        }
        if (text == null) { println("[ERROR] no .text block"); return; }
        println(".text = " + text.getStart() + " .. " + text.getEnd());

        // 反编译器
        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        Map<Address, String> hits = new LinkedHashMap<>();   // funcAddr -> 来源说明

        byte[] pat = target.getBytes("US-ASCII");
        Address a = mem.findBytes(currentProgram.getMinAddress(), pat, null, true, monitor);
        while (a != null) {
            // 打印上下文
            StringBuilder sb = new StringBuilder();
            try {
                byte[] buf = new byte[20];
                int n = mem.getBytes(a, buf);
                for (int k = 0; k < n; k++) {
                    int c = buf[k] & 0xff;
                    sb.append(c >= 32 && c < 127 ? (char)c : '.');
                }
            } catch (Exception e) { }

            // 记录引用这个字符串的代码位置
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
            while (refs.hasNext()) {
                Reference r = refs.next();
                Function f = fm.getFunctionContaining(r.getFromAddress());
                if (f != null) {
                    hits.put(f.getEntryPoint(), "str@" + a + " ctx='" + sb + "' ref@" + r.getFromAddress());
                    println("STR @ " + a + " ctx='" + sb + "'  <- ref from " + r.getFromAddress() + " in " + f.getName());
                }
            }

            // 在字符串附近 ±512 字节内扫描指针
            Address lo = a.subtract(512);
            Address hi = a.add(512);
            for (long off = 0; off < 1024; off += 8) {
                Address p = a.add(off);
                if (p.compareTo(hi) > 0) break;
                try {
                    long v = mem.getLong(p);
                    if (v < text.getStart().getOffset() || v > text.getEnd().getOffset()) continue;
                    Address fp = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(v);
                    Function f = fm.getFunctionAt(fp);
                    if (f == null) continue;
                    // 排除与已知 ref 函数相同的
                    hits.put(f.getEntryPoint(), "ptr@" + p + " near str@" + a);
                } catch (Exception e) { }
            }
            a = mem.findBytes(a.add(1), pat, null, true, monitor);
        }

        println("=== candidate functions: " + hits.size() + " ===");
        int idx = 0;
        for (Map.Entry<Address, String> e : hits.entrySet()) {
            Function f = fm.getFunctionAt(e.getKey());
            if (f == null) continue;
            println("  CAND " + e.getKey() + " " + f.getName() + "  [" + e.getValue() + "]");
        }

        // 只反编译「小而专」的候选：直接被字符串引用到的（第一类）
        for (Map.Entry<Address, String> e : hits.entrySet()) {
            if (!e.getValue().startsWith("str@")) continue;
            Function f = fm.getFunctionAt(e.getKey());
            if (f == null) continue;
            DecompileResults dr = ifc.decompileFunction(f, 300, monitor);
            if (dr == null || !dr.decompileCompleted()) continue;
            String code = dr.getDecompiledFunction().getC();
            idx++;
            File out = new File(outDir, String.format("%02d_%s_%s.c", idx,
                    e.getKey(), f.getName().replaceAll("[^A-Za-z0-9_]", "_")));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("WROTE " + out.getName() + " (" + code.length() + " chars)");
        }
        ifc.dispose();
        println("DONE");
    }
}
