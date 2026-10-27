
void FUN_14063c5d0(longlong param_1)

{
  BOOL BVar1;
  undefined4 uVar2;
  int iVar3;
  CRuntimeClass *pCVar4;
  int iVar5;
  
  BVar1 = IsWindow(*(HWND *)(*(longlong *)(param_1 + 0x248) + 0x40));
  if (BVar1 == 0) {
    return;
  }
  if ((*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8) < 0x14) ||
     (*(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc) < 0x14)) {
    uVar2 = 1;
  }
  else {
    uVar2 = 0;
  }
  *(undefined4 *)(param_1 + 0x294) = uVar2;
  if (*(int *)(param_1 + 0x2c) == 0) {
LAB_14063c63f:
    if (*(int *)(param_1 + 0x294) == 0) {
      iVar5 = *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc);
      iVar3 = *(int *)(param_1 + 0x10) - *(int *)(param_1 + 8);
      goto LAB_14063c67e;
    }
  }
  else {
    pCVar4 = (CRuntimeClass *)FUN_1400d5350();
    iVar3 = CObject::IsKindOf(*(CObject **)(param_1 + 0x18),pCVar4);
    if ((iVar3 == 0) || (*(int *)(*(longlong *)(param_1 + 0x18) + 0x81d8) == 0)) goto LAB_14063c63f;
  }
  iVar5 = 0;
  iVar3 = 0;
LAB_14063c67e:
  CWnd::SetWindowPos(*(CWnd **)(param_1 + 0x248),(CWnd *)0x0,*(int *)(param_1 + 8),
                     *(int *)(param_1 + 0xc),iVar3,iVar5,0x40);
  (**(code **)(**(longlong **)(param_1 + 0x280) + 0x18))
            (*(longlong **)(param_1 + 0x280),*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8),
             *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc));
  return;
}

