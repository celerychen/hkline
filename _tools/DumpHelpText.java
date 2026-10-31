// DumpHelpText.java -- dump help-text strings around a keyword in a DLL.
// 通达信把函数帮助文本（"SUMBARS(X,N) ..."）以连续字符串形式放在 .rdata，
// 本脚本找到关键字后，向前后各取若干字节，把可打印部分打出来（GBK 原样）。
//   args[0] = 关键字（如 SUMBARS）
//   args[1] = 前后各取多少字节（默认 400）
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;

public class DumpHelpText extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String kw = (args.length > 0) ? args[0] : "SUMBARS";
        int span = (args.length > 1) ? Integer.parseInt(args[1]) : 400;

        Memory mem = currentProgram.getMemory();
        byte[] pat = kw.getBytes("US-ASCII");
        Address a = mem.findBytes(currentProgram.getMinAddress(), pat, null, true, monitor);
        int occ = 0;
        while (a != null && occ < 12) {
            occ++;
            Address lo = a.subtract(span);
            Address hi = a.add(span);
            StringBuilder sb = new StringBuilder();
            try {
                long start = lo.getOffset();
                long end = hi.getOffset();
                byte[] buf = new byte[(int)(end - start)];
                int n = mem.getBytes(lo, buf);
                sb.append("---- @").append(a).append(" ----\n");
                // 按 \0 切分，打印每段的可打印 ASCII（中文按 GBK 原样输出）
                int segStart = 0;
                for (int i = 0; i < n; i++) {
                    if (buf[i] == 0) {
                        if (i - segStart >= 4) {
                            sb.append("  [").append(new String(buf, segStart, i - segStart, "GBK")).append("]\n");
                        }
                        segStart = i + 1;
                    }
                }
            } catch (Exception e) {
                sb.append("  read failed: ").append(e.getMessage());
            }
            println(sb.toString());
            a = mem.findBytes(a.add(1), pat, null, true, monitor);
        }
        println("occurrences=" + occ);
    }
}
