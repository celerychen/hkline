
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_180038f50(longlong param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  uint uVar4;
  uint uVar5;
  CChartSerie *pCVar6;
  __int64 _Var7;
  ulonglong uVar8;
  int iVar9;
  longlong *plVar10;
  uint uVar11;
  uint uVar12;
  uint uVar13;
  int iVar14;
  undefined1 auStack_68 [32];
  tagRECT local_48;
  ulonglong local_38;
  
  local_38 = DAT_180373300 ^ (ulonglong)auStack_68;
  uVar11 = 0;
  uVar13 = 0;
  local_48.left = 0;
  local_48.top = 0;
  local_48.right = 0;
  local_48.bottom = 0;
  GetWindowRect(*(HWND *)(param_1 + 0x40),&local_48);
  plVar10 = (longlong *)**(longlong **)(param_1 + 0xe8);
  iVar14 = local_48.right - local_48.left;
  uVar4 = 0;
  uVar5 = uVar11;
  uVar12 = uVar11;
  if (plVar10 != *(longlong **)(param_1 + 0xe8)) {
    do {
      pCVar6 = CChartCtrl::GetSerie(*(CChartCtrl **)(param_1 + 0x100),*(uint *)(plVar10 + 3));
      uVar13 = uVar12;
      uVar4 = uVar5;
      if (pCVar6 != (CChartSerie *)0x0) {
        uVar4 = (**(code **)(*(longlong *)pCVar6 + 0x20))(pCVar6);
        if (uVar5 < uVar4) {
          uVar5 = (**(code **)(*(longlong *)pCVar6 + 0x20))(pCVar6);
        }
        uVar4 = uVar5;
        if (((pCVar6[0x48] != (CChartSerie)0x0) && (*(int *)(param_1 + 0x118) == 0)) &&
           (*(int *)((longlong)plVar10 + 0x1c) == 3)) {
          uVar13 = uVar12 + 1;
        }
      }
      if (*(char *)((longlong)plVar10 + 0x21) == '\0') {
        plVar2 = (longlong *)plVar10[2];
        if (*(char *)((longlong)plVar2 + 0x21) == '\0') {
          cVar1 = *(char *)(*plVar2 + 0x21);
          plVar10 = plVar2;
          plVar2 = (longlong *)*plVar2;
          while (cVar1 == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x21);
            plVar10 = plVar2;
            plVar2 = (longlong *)*plVar2;
          }
        }
        else {
          cVar1 = *(char *)(plVar10[1] + 0x21);
          plVar3 = (longlong *)plVar10[1];
          plVar2 = plVar10;
          while ((plVar10 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar10[2]))) {
            cVar1 = *(char *)(plVar10[1] + 0x21);
            plVar3 = (longlong *)plVar10[1];
            plVar2 = plVar10;
          }
        }
      }
      uVar5 = uVar4;
      uVar12 = uVar13;
    } while (plVar10 != *(longlong **)(param_1 + 0xe8));
  }
  if ((*(int *)(param_1 + 0x118) == 2) &&
     (iVar9 = (int)(*(longlong *)(*(longlong *)(param_1 + 0x110) + 0x150) -
                    *(longlong *)(*(longlong *)(param_1 + 0x110) + 0x148) >> 3), uVar13 = 0,
     uVar5 = uVar11, 0 < iVar9)) {
    do {
      _Var7 = CTDXCheckBoxList::GetData(*(CTDXCheckBoxList **)(param_1 + 0x110),uVar11);
      uVar13 = uVar5;
      if ((_Var7 != 0) && (*(char *)(_Var7 + 0x48) != '\0')) {
        uVar13 = uVar5 + 1;
      }
      uVar11 = uVar11 + 1;
      uVar5 = uVar13;
    } while ((int)uVar11 < iVar9);
  }
  iVar9 = (uVar13 + 1) * uVar4;
  if (iVar9 != 0) {
    uVar8 = (longlong)(iVar14 + -0x78) / (longlong)iVar9;
    iVar14 = (int)uVar8;
    if (1 < iVar14) {
      uVar8 = uVar8 & 0xffffffff;
      if (0x2e < iVar14) {
        uVar8 = 0x2e;
      }
      return uVar8;
    }
    return 2;
  }
  return 0;
}

