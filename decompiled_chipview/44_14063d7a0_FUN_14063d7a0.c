
undefined8 FUN_14063d7a0(longlong param_1,int param_2)

{
  undefined8 uVar1;
  
  if (param_2 == 0xff0) {
    if (*(longlong *)(param_1 + 0x88) != 0) {
      FUN_14063d1b0();
    }
    return 1;
  }
  uVar1 = FUN_14063bed0();
  return uVar1;
}

