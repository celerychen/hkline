// ExportTokenTable.java -- 导出 TCalc64.dll 的记号表（优先级证据）
//   DAT_180434610 : int[]   各类别的条目数
//   DAT_1804345e8 : char**  各类别字符串指针数组（每类一串，槽宽 0x13e0）
//   DAT_180339ed0 / DAT_180339ed8 : 运行时状态（与编译进度相关）
//
// 目的：拿到**真实的记号类别顺序**（很可能就是优先级顺序），
//       为 DSL 语法分析器的优先级表提供反编译实证，而不是靠惯例推测。
//   args[0] = 输出文件路径
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class ExportTokenTable extends GhidraScript {

    private static final long ADDR_COUNT_BASE = 0x180434610L;  // int[] 各类别条目数
    private static final long ADDR_PTR_BASE   = 0x1804345e8L;  // char** 指针数组
    private static final int  SLOT_WIDTH      = 0x13e0;        // 每项槽宽

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outPath = (args.length > 0) ? args[0] : "token_table.txt";

        Memory mem = currentProgram.getMemory();
        Writer w = new OutputStreamWriter(new FileOutputStream(new File(outPath)), "UTF-8");

        // ---- 1) 各类别条目数 ----
        Address base = currentProgram.getAddressFactory().getDefaultAddressSpace()
                          .getAddress(ADDR_COUNT_BASE);
        int[] counts = new int[64];
        StringBuilder countLine = new StringBuilder();
        for (int i = 0; i < counts.length; i++) {
            int v = 0;
            try { v = mem.getInt(base.add(i * 4L)); } catch (Exception e) { v = -1; }
            counts[i] = v;
            countLine.append(String.format("cat[%d]=%d\n", i, v));
        }
        w.write("=== 各类别条目数 (int[] @ " + Long.toHexString(ADDR_COUNT_BASE) + ") ===\n");
        w.write(countLine.toString());

        // ---- 2) 各���别字符串 ----
        Address ptrBase = currentProgram.getAddressFactory().getDefaultAddressSpace()
                             .getAddress(ADDR_PTR_BASE);
        for (int cat = 0; cat < counts.length; cat++) {
            int n = counts[cat];
            if (n <= 0 || n > 4096) continue;
            w.write("\n=== 类别 " + cat + "（" + n + " 项）===\n");
            long ptr = 0;
            try { ptr = mem.getLong(ptrBase.add(cat * 8L)); } catch (Exception e) { continue; }
            if (ptr == 0) {
                w.write("  <指针为 0，运行时未初始化>\n");
                continue;
            }
            // 指针数组本身是连续的指针表；逐项读字符串指针
            for (int i = 0; i < n; i++) {
                long itemPtr = 0;
                try {
                    itemPtr = mem.getLong(currentProgram.getAddressFactory()
                            .getDefaultAddressSpace().getAddress(ptr + i * 8L));
                } catch (Exception e) { break; }
                if (itemPtr == 0) { w.write("  [" + i + "] <null>\n"); continue; }
                String s = readCString(mem, itemPtr + 3, 64);   // +3 跳过头部（与反编译一致）
                w.write("  [" + i + "] " + s + "\n");
            }
        }

        w.close();
        println("wrote " + outPath);
    }

    private String readCString(Memory mem, long addr, int maxLen) {
        try {
            Address a = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(addr);
            byte[] buf = new byte[maxLen];
            int n = 0;
            while (n < maxLen) {
                byte b = mem.getByte(a.add(n));
                if (b == 0) break;
                buf[n] = b;
                n++;
            }
            return new String(buf, 0, n, "GBK");
        } catch (Exception e) {
            return "<读取失败:" + e.getMessage() + ">";
        }
    }
}
