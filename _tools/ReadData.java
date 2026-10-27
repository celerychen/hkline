// ReadData.java -- dump the numeric value of global data addresses in several interpretations.
//   args[0] = comma separated addresses (hex)
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.mem.Memory;

//@category Export
public class ReadData extends GhidraScript {

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        String list = (args.length > 0) ? args[0] : "";
        Memory mem = currentProgram.getMemory();
        for (String s : list.split(",")) {
            s = s.trim();
            if (s.isEmpty()) continue;
            try {
                Address a = currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(s);
                int i32 = mem.getInt(a);
                long i64 = mem.getLong(a);
                float f32 = Float.intBitsToFloat(i32);
                long hi = mem.getLong(a.add(8));
                double d = Double.longBitsToDouble(i64);
                double d2 = Double.longBitsToDouble(hi);
                println(String.format("%s | int32=%-12d float=%-18.9g | int64=%-22d double=%-20.12g | +8 double=%.12g",
                        a, i32, f32, i64, d, d2));
            } catch (Exception e) {
                println(s + " FAILED " + e.getMessage());
            }
        }
    }
}
