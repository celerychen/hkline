// FindCallImpl.java -- 在巨型函数里定位某个函数名的引用点，并反编译引用它的那个函数。
// 用于回答：「通达信怎么编译/实现 XXX」。
//   args[0] = 目标名（如 SLOPE）
//   args[1] = 输出目录
//   args[2] = 最多 dump 多少个候选函数（默认 6）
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
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

//@category Export
public class FindCallImpl extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String target = (args.length > 0) ? args[0] : "SLOPE";
        File outDir = new File((args.length > 1) ? args[1] : "C:\\new_tdx64_reversed\\decompiled_slope");
        int maxDump = (args.length > 2) ? Integer.parseInt(args[2]) : 6;
        outDir.mkdirs();

        Memory mem = currentProgram.getMemory();
        FunctionManager fm = currentProgram.getFunctionManager();
        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        // 找字符串 "SLOPE" 的所有出现
        byte[] pat = target.getBytes("US-ASCII");
        Address a = mem.findBytes(currentProgram.getMinAddress(), pat, null, true, monitor);
        int occ = 0;
        Map<Address, Function> cand = new LinkedHashMap<>();
        while (a != null) {
            occ++;
            println("-- STR " + target + " @ " + a);
            // 打印后 16 字节，看是否是 "SLOPE(" 这样带括号的函数名
            try {
                byte[] buf = new byte[24];
                int n = mem.getBytes(a, buf);
                StringBuilder sb = new StringBuilder();
                for (int k = 0; k < n; k++) {
                    int c = buf[k] & 0xff;
                    sb.append(c >= 32 && c < 127 ? (char)c : '.');
                }
                println("     ascii: " + sb);
            } catch (Exception e) { }

            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(a);
            while (refs.hasNext()) {
                Reference r = refs.next();
                Function f = fm.getFunctionContaining(r.getFromAddress());
                String rn = (f != null) ? f.getName() : "(nofn)";
                println("     REF[" + r.getReferenceType() + "] from " + r.getFromAddress() + "  fn=" + rn);
                if (f != null) cand.put(f.getEntryPoint(), f);
            }
            a = mem.findBytes(a.add(1), pat, null, true, monitor);
        }
        println("TOTAL occurrences = " + occ + ", candidate functions = " + cand.size());

        // 反编译候选函数
        int idx = 0;
        for (Function f : cand.values()) {
            if (idx >= maxDump) { println("...(skip rest)"); break; }
            DecompileResults dr = ifc.decompileFunction(f, 300, monitor);
            if (dr == null || !dr.decompileCompleted()) {
                println("FAILDEC " + f.getName() + " @ " + f.getEntryPoint());
                continue;
            }
            String code = dr.getDecompiledFunction().getC();
            idx++;
            File out = new File(outDir, String.format("%02d_%s_%s.c", idx,
                    f.getEntryPoint(), f.getName().replaceAll("[^A-Za-z0-9_]", "_")));
            try (Writer w = new OutputStreamWriter(new FileOutputStream(out), "UTF-8")) {
                w.write(code);
            }
            println("WROTE " + out.getName() + " (" + code.length() + " chars)");
        }
        ifc.dispose();
        println("DONE");
    }
}
