
void FUN_1800178e0(int *param_1,undefined4 *param_2)

{
  undefined4 *puVar1;
  int iVar2;
  ulonglong uVar3;
  longlong lVar4;
  uint uVar5;
  ulonglong uVar6;
  undefined4 *puVar7;
  
  uVar3 = 0;
  if (param_1[0x3f76] == 0) {
    uVar6 = uVar3;
    if (0 < *param_1) {
      do {
        uVar5 = (int)uVar6 + 1;
        lVar4 = uVar3 + 0x13;
        uVar3 = uVar3 + 0x23;
        *param_2 = *(undefined4 *)(lVar4 + *(longlong *)(param_1 + 0x3e83));
        param_2 = param_2 + 1;
        uVar6 = (ulonglong)uVar5;
      } while ((int)uVar5 < *param_1);
      return;
    }
  }
  else {
    FUN_180003fb0(param_1,*param_1);
    iVar2 = FUN_180011a10(param_1,param_1[1],*(undefined8 *)(param_1 + 0x3e85),*param_1,0,0xffff,0);
    if (iVar2 != 0) {
      iVar2 = *param_1 - iVar2;
      if (iVar2 < *param_1) {
        lVar4 = 0;
        puVar7 = param_2 + iVar2;
        do {
          iVar2 = iVar2 + 1;
          puVar1 = (undefined4 *)(*(longlong *)(param_1 + 0x3e85) + 0x13 + lVar4);
          lVar4 = lVar4 + 0x23;
          *puVar7 = *puVar1;
          puVar7 = puVar7 + 1;
        } while (iVar2 < *param_1);
      }
    }
  }
  return;
}

