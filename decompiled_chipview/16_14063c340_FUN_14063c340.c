
undefined8 FUN_14063c340(longlong param_1)

{
  undefined8 uVar1;
  
  if (*(longlong *)(param_1 + 0x280) != 0) {
    uVar1 = (**(code **)(**(longlong **)(param_1 + 0x280) + 0x78))();
    return uVar1;
  }
  return 0;
}

