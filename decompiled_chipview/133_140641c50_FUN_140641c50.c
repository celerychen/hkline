
void FUN_140641c50(longlong param_1)

{
  int iVar1;
  int *piVar2;
  longlong *plVar3;
  longlong *plVar4;
  longlong lVar5;
  ulonglong uVar6;
  int iVar7;
  
  plVar4 = (longlong *)(param_1 + 0x638);
  lVar5 = 6;
  *plVar4 = param_1 + 0x560;
  iVar7 = 1;
  *(longlong *)(param_1 + 0x608) = param_1 + 0x4b8;
  *(longlong *)(param_1 + 0x640) = param_1 + 0x57c;
  *(longlong *)(param_1 + 0x610) = param_1 + 0x4d4;
  *(longlong *)(param_1 + 0x648) = param_1 + 0x598;
  *(longlong *)(param_1 + 0x618) = param_1 + 0x4f0;
  *(longlong *)(param_1 + 0x650) = param_1 + 0x5b4;
  *(longlong *)(param_1 + 0x620) = param_1 + 0x50c;
  *(longlong *)(param_1 + 0x658) = param_1 + 0x5d0;
  *(longlong *)(param_1 + 0x628) = param_1 + 0x528;
  *(longlong *)(param_1 + 0x660) = param_1 + 0x5ec;
  *(longlong *)(param_1 + 0x630) = param_1 + 0x544;
  do {
    if (iVar7 < 6) {
      plVar3 = plVar4 + -5;
      uVar6 = (ulonglong)(6 - iVar7);
      do {
        piVar2 = (int *)*plVar4;
        iVar1 = *piVar2;
        if ((*(int *)plVar3[6] < iVar1) || (iVar1 == 0)) {
          *plVar4 = plVar3[6];
          plVar3[6] = (longlong)piVar2;
        }
        piVar2 = (int *)plVar4[-6];
        iVar1 = *piVar2;
        if ((iVar1 < *(int *)*plVar3) || (iVar1 == 0)) {
          plVar4[-6] = *plVar3;
          *plVar3 = (longlong)piVar2;
        }
        plVar3 = plVar3 + 1;
        uVar6 = uVar6 - 1;
      } while (uVar6 != 0);
    }
    iVar7 = iVar7 + 1;
    plVar4 = plVar4 + 1;
    lVar5 = lVar5 + -1;
  } while (lVar5 != 0);
  return;
}

