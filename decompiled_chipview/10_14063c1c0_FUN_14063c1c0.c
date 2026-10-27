
undefined8 * FUN_14063c1c0(longlong param_1,undefined8 *param_2)

{
  if (*(longlong *)(param_1 + 0x280) != 0) {
    (**(code **)(**(longlong **)(param_1 + 0x280) + 0xa8))();
    return param_2;
  }
  *param_2 = 0;
  param_2[1] = 0;
  param_2[2] = 0;
  param_2[3] = 0;
  param_2[4] = 0;
  *(undefined1 *)(param_2 + 5) = 0;
  return param_2;
}

