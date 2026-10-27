
void FUN_14063c550(longlong param_1)

{
  int iVar1;
  undefined4 uVar2;
  undefined8 uVar3;
  
  if ((*(longlong *)(param_1 + 0x288) != 0) &&
     (*(char *)(*(longlong *)(param_1 + 0x288) + 0xb4) != '\0')) {
    FUN_140235360(600,0,0);
    if ('\x01' < *(char *)(*(longlong *)(param_1 + 0x288) + 0xb4)) {
      iVar1 = FUN_1408b0e70();
      if (iVar1 != 0) {
        FUN_140225480(600);
      }
    }
  }
  if (*(longlong *)(param_1 + 0x248) == 0) {
    uVar3 = 0;
  }
  else {
    uVar3 = *(undefined8 *)(*(longlong *)(param_1 + 0x248) + 0x40);
  }
  uVar2 = (**(code **)(**(longlong **)(param_1 + 0x280) + 0x10))
                    (*(longlong **)(param_1 + 0x280),uVar3);
  *(undefined4 *)(param_1 + 0x290) = uVar2;
  return;
}

