// ExportTokenTypes.java -- 导出 TCalc64.dll 的"记号类型 -> 运算符名"映射表
//
// 反编译证据（FUN_18009e090 反编译伪代码第 915 行）：
//     iVar10 = _stricmp((char *)((longlong)sVar23 * 0x13 + 0x100410 + param_1),
//                       (char *)((longlong)iVar9 * 0x84 + 0x49 + param_2));
//   * sVar23 = 记号类型（0 起递增）
//   * 表基址 = param_1 + 0x100410，槽宽 0x13（19 字节）
//   * param_1 是全局上下文结构体（运行时分配）
//
// 目的：拿到**记号类型序**——它很可能就是优先级序（记号池顺序已见 OR/AND/|| 在最前）。
//   args[0] = 输出文件
//   args[1] = param_1 基址（十六进制，可选）
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;
import ghidra.program.model.mem.MemoryBlock;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;

//@category Export
public class ExportTokenTypes extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outPath = (args.length > 0) ? args[0] : "token_types.txt";

        Memory mem = currentProgram.getMemory();
        Writer w = new OutputStreamWriter(new FileOutputStream(new File(outPath)), "UTF-8");

        // ---- 1) 扫描整个内存块，找"19 字节槽 + 运算符名"的密集表 ----
        // 特征：连续若干槽，每槽以 NUL 结尾，内容是短运算符串（+ - * / 等）
        MemoryBlock[] blocks = mem.getBlocks();
        for (MemoryBlock blk : blocks) {
            if (!blk.isInitialized()) continue;
            long start = blk.getStart().getOffset();
            long size = blk.getSize();
            if (size > 0x2000000L) continue;            // 太大就跳过

            byte[] buf = new byte[(int)Math.min(size, 0x2000000L)];
            Address blkStart = blk.getStart();
            for (int off = 0; off < buf.length; off += 0x10000) {
                int chunk = Math.min(0x10000, buf.length - off);
                try {
                    mem.getBytes(blkStart.add(off), buf, off, chunk);
                } catch (Exception e) {
                    break;
                }
            }

            // 找连续 4 个以上"非空短串 + NUL 填充到 19 字节"的槽
            int SLOT = 0x13;
            int run = 0;
            int bestStart = -1, bestLen = 0;
            for (int off = 0; off + SLOT <= buf.length; off++) {
                boolean ok = true;
                int contentLen = 0;
                for (int k = 0; k < SLOT; ++k) {
                    byte b = buf[off + k];
                    if (b == 0) break;
                    if (b < 0x20 || b > 0x7e) { ok = false; break; }
                    contentLen++;
                }
                if (ok && contentLen > 0 && contentLen <= 10) {
                    if (run == 0) bestStart = off;
                    run++;
                    if (run > bestLen) { bestLen = run; }
                } else {
                    run = 0;
                }
            }
            if (bestLen >= 4) {
                w.write("=== 块 " + blk.getName() + " 内发现候选 19 字节槽表 ===\n");
                w.write("  起始偏移 0x" + Long.toHexString(start + bestStart)
                        + "，连续槽数 " + bestLen + "\n");
                for (int i = 0; i < bestLen && i < 80; ++i) {
                    int off = bestStart + i * SLOT;
                    int len = 0;
                    while (len < SLOT && buf[off + len] != 0) ++len;
                    w.write(String.format("  [%2d] 0x%08X  %s%n", i,
                            start + off, new String(buf, off, len, "ASCII")));
                }
                w.write("\n");
            }
        }

        w.close();
        println("wrote " + outPath);
    }
}
