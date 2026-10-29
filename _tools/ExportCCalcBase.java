// ExportCCalcBase.java -- 反编译 CCalcBase 相关函数，看通达信的执行存储设计
//   args[0] = 输出文件路径
//   args[1] = 起始地址（十六进制）
//   args[2] = 结束地址（十六进制）
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.address.Address;
import java.io.FileWriter;
import java.io.PrintWriter;

public class ExportCCalcBase extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outPath = (args.length > 0) ? args[0] : "C:/new_tdx64_reversed/_tools/ccalcbase.txt";
        long lo = (args.length > 1) ? Long.parseUnsignedLong(args[1].replace("0x",""), 16) : 0x18008f000L;
        long hi = (args.length > 2) ? Long.parseUnsignedLong(args[2].replace("0x",""), 16) : 0x180093000L;

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);

        PrintWriter out = new PrintWriter(new FileWriter(outPath));
        try {
            out.println("=== TCalc64.dll: 函数区间 0x" + Long.toHexString(lo)
                        + " .. 0x" + Long.toHexString(hi) + " ===");
            out.println();

            FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
            int count = 0;
            while (it.hasNext()) {
                Function f = it.next();
                long ea = f.getEntryPoint().getOffset();
                if (ea < lo || ea > hi) continue;
                out.println("---- " + f.getName() + " @ " + f.getEntryPoint()
                            + " (size " + f.getBody().getNumAddresses() + ") ----");
                DecompileResults res = decomp.decompileFunction(f, 90, monitor);
                if (res != null && res.decompileCompleted()) {
                    out.println(res.getDecompiledFunction().getC());
                } else {
                    out.println("(decompile failed)");
                }
                out.println();
                count++;
            }
            out.println("total functions dumped: " + count);
        } finally {
            out.close();
            decomp.dispose();
        }
        println("wrote " + outPath);
    }
}
