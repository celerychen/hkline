
void FUN_18009c5f0(undefined8 param_1,undefined2 *param_2,undefined2 *param_3)

{
  if (param_2 != (undefined2 *)0x0) {
    *param_2 = *param_3;
    *(undefined1 *)(param_2 + 1) = *(undefined1 *)(param_3 + 1);
  }
  return;
}

