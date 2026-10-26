
undefined8 FUN_1800798b0(char param_1)

{
  if ((((param_1 < 'A') || ('Z' < param_1)) && ((param_1 < 'a' || ('z' < param_1)))) &&
     (9 < (byte)(param_1 - 0x30U))) {
    return 0;
  }
  return 1;
}

