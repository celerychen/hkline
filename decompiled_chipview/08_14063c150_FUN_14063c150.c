
undefined8 FUN_14063c150(longlong param_1)

{
  undefined8 uVar1;
  
  if (*(longlong *)(param_1 + 0x280) != 0) {
                    /* WARNING: Could not recover jumptable at 0x00014063c164. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    uVar1 = (**(code **)(**(longlong **)(param_1 + 0x280) + 0x98))();
    return uVar1;
  }
  return 0;
}

