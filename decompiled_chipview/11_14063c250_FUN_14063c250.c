
void FUN_14063c250(longlong param_1)

{
  if (*(longlong **)(param_1 + 0x280) != (longlong *)0x0) {
    (**(code **)(**(longlong **)(param_1 + 0x280) + 8))();
  }
  *(undefined4 *)(param_1 + 0x290) = 0;
  return;
}

