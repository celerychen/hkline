// DumpFuncHelp.java -- 按「名称+用法+说明」的成组结构，dump 通达信函数帮助表。
//
// 通达信把每个函数的帮助放在 .rdata 里，形式是连续若干个以 \0 结尾的字符串，
// 其中包含函数名的那个就是该函数的帮助块。本脚本：
//   1) 在内存里找出所有「含 ASCII 函数名的字符串块」
//   2) 对指定的函数名，打印它所在块及其前后各 K 个字符串
//
//   args[0] = 目标函数名（逗号分隔多个）
//   args[1] = 前后各打印几个字符串（默认 6）
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import java.util.ArrayList;
import java.util.List;

public class DumpFuncHelp extends GhidraScript {

    // 从 addr 起读一段连续的非 \0 字节，返回字符串
    private String strAt(Address addr) {
        try {
            byte[] buf = new byte[512];
            int n = currentProgram.getMemory().getBytes(addr, buf);
            int end = 0;
            for (int i = 0; i < n; i++) { if (buf[i] == 0) { end = i; break; } }
            if (end == 0) return null;
            return new String(buf, 0, end, "GBK");
        } catch (Exception e) { return null; }
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String list = (args.length > 0) ? args[0] : "SUMBARS";
        int ctx = (args.length > 1) ? Integer.parseInt(args[1]) : 6;

        Memory mem = currentProgram.getMemory();
        MemoryBlock rdata = null;
        for (MemoryBlock b : mem.getBlocks()) {
            if (b.getName().toLowerCase().contains(".rdata")) { rdata = b; break; }
        }
        if (rdata == null) { println("no .rdata"); return; }
        println(".rdata = " + rdata.getStart() + " .. " + rdata.getEnd());

        for (String target : list.split(",")) {
            target = target.trim();
            if (target.isEmpty()) continue;
            println("\n================ " + target + " ================");
            byte[] pat = target.getBytes("US-ASCII");
            Address a = mem.findBytes(rdata.getStart(), pat, null, true, monitor);
            int shown = 0;
            while (a != null && shown < 6) {
                // 往回退到该字符串的开头（往前找 \0）
                Address p = a;
                for (int guard = 0; guard < 600; guard++) {
                    byte[] one = new byte[1];
                    try { mem.getBytes(p.subtract(1), one, 0, 1); } catch (Exception e) { break; }
                    if (one[0] == 0) break;
                    p = p.subtract(1);
                }
                // 往后打印若干个字符串
                println("-- block @ " + p);
                Address q = p;
                for (int i = 0; i < ctx * 2 + 1; i++) {
                    String s = strAt(q);
                    if (s == null || s.isEmpty()) break;
                    // 中文按 GBK 原样输出（控制台可能是 UTF-8，交给外层重定向）
                    println(String.format("   [%02d] %s", i, s));
                    q = q.add(s.length() + 1);
                }
                shown++;
                a = mem.findBytes(a.add(1), pat, null, true, monitor);
            }
        }
    }
}
