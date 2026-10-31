// ScanLinReg.java -- 在 TCalc64.dll 全量函数中搜索「线性回归」实现特征。
//
// 特征（与 src/formula/FnStat.cpp 的 LinReg 同构）：
//   · 循环内同时累加 x*y 与 x*x 两类乘积
//   · 有 N*sxx - sx*sx 形式的分母
//   · 出现 (float)k 之类的序号递增
// 判定：反编译文本里同时出现 "sxy"/"sxx" 之外，改用**数值特征**：
//   含有 >=2 处形如 "x * x" / "x*x" 的乘积，且含 "/ (float)" 或 "/ (double)" 除法
//
// 用法：FindLinReg.java <输出文件> [关键词正则]
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import java.io.File;
import java.io.FileOutputStream;
import java.io.OutputStreamWriter;
import java.io.Writer;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

//@category Export
public class ScanLinReg extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String outPath = (args.length > 0) ? args[0]
                : "C:\\new_tdx64_reversed\\_tools\\linreg_scan.txt";
        String kw = (args.length > 1) ? args[1] : "";

        DecompInterface ifc = new DecompInterface();
        ifc.toggleCCode(true);
        ifc.openProgram(currentProgram);

        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        int total = 0, scanned = 0, hit = 0;
        List<String> hits = new ArrayList<>();
        StringBuilder dump = new StringBuilder();

        while (it.hasNext()) {
            Function f = it.next();
            total++;
            DecompileResults dr = ifc.decompileFunction(f, 60, monitor);
            if (dr == null || !dr.decompileCompleted()) continue;
            String code = dr.getDecompiledFunction().getC();
            scanned++;

            if (!kw.isEmpty() && !code.matches("(?s).*" + kw + ".*")) continue;

            // ---- 线性回归特征打分 ----
            int score = 0;
            // 1) 有 x*x 或 x * x 这类平方乘积
            if (code.matches("(?s).*[A-Za-z_][A-Za-z_0-9]*\\s*\\*\\s*[A-Za-z_][A-Za-z_0-9]*.*")) score++;
            // 2) 有两处以上不同的乘积累加（典型 sxx 与 sxy）
            int mulCount = countMatches(code, "\\*");
            if (mulCount >= 4) score++;
            // 3) 有除法
            if (code.matches("(?s).*/[^/*].*")) score++;
            // 4) 有循环（for/while）
            if (code.contains("for (") || code.contains("while (")) score++;
            // 5) 出现浮点转换 (float)/(double)
            if (code.contains("(float)") || code.contains("(double)")) score++;
            // 6) 有序列索引运算 buf[...] 形式
            if (code.matches("(?s).*\\[[^\\]]*[+\\-][^\\]]*\\].*")) score++;

            if (score >= 6) {
                hit++;
                hits.add(f.getName() + " @ " + f.getEntryPoint() + "  score=" + score
                        + " size=" + f.getBody().getNumAddresses());
                dump.append("\n\n==================== ")
                     .append(f.getName()).append(" @ ").append(f.getEntryPoint())
                     .append("  score=").append(score).append(" ====================\n");
                dump.append(code);
            }
        }

        try (Writer w = new OutputStreamWriter(new FileOutputStream(outPath), "UTF-8")) {
            w.write("total=" + total + " scanned=" + scanned + " hit=" + hit + "\n");
            for (String h : hits) w.write("HIT " + h + "\n");
            w.write(dump.toString());
        }
        println("total=" + total + " scanned=" + scanned + " hit=" + hit);
        for (String h : hits) println("  " + h);
        println("wrote " + outPath);
        ifc.dispose();
    }

    private static int countMatches(String s, String pat) {
        int n = 0;
        Matcher m = Pattern.compile(pat).matcher(s);
        while (m.find()) n++;
        return n;
    }
}
