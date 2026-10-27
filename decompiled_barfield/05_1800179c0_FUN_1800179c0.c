
void FUN_1800179c0(int *param_1,float *param_2)

{
  ushort uVar1;
  undefined1 auVar2 [16];
  int iVar3;
  __uint64 _Var4;
  void *pvVar5;
  float *pfVar6;
  uint uVar7;
  ulonglong uVar8;
  ulonglong uVar9;
  ushort *puVar10;
  
  uVar8 = 0;
  if (param_1[0x3f76] == 0) {
    uVar9 = uVar8;
    if (0 < *param_1) {
      do {
        uVar7 = (int)uVar8 + 1;
        uVar8 = (ulonglong)uVar7;
        *param_2 = (float)*(ushort *)(uVar9 + 0x1f + *(longlong *)(param_1 + 0x3e83));
        param_2 = param_2 + 1;
        uVar9 = uVar9 + 0x23;
      } while ((int)uVar7 < *param_1);
      return;
    }
  }
  else {
    auVar2._8_8_ = 0;
    auVar2._0_8_ = (longlong)*param_1;
    _Var4 = SUB168(ZEXT816(0x23) * auVar2,0);
    if (SUB168(ZEXT816(0x23) * auVar2,8) != 0) {
      _Var4 = 0xffffffffffffffff;
    }
    pvVar5 = operator_new__(_Var4);
    if (pvVar5 != (void *)0x0) {
      iVar3 = FUN_180011a10(param_1,param_1[1],pvVar5,*param_1,0,0xffff,0);
      if (iVar3 == 0) {
        *(undefined4 *)((longlong)param_1 + 0xfdc6) = 1;
      }
      else {
        iVar3 = *param_1 - iVar3;
        if (iVar3 < *param_1) {
          puVar10 = (ushort *)((longlong)pvVar5 + 0x1f);
          pfVar6 = param_2 + iVar3;
          do {
            uVar1 = *puVar10;
            iVar3 = iVar3 + 1;
            puVar10 = (ushort *)((longlong)puVar10 + 0x23);
            *pfVar6 = (float)uVar1;
            pfVar6 = pfVar6 + 1;
          } while (iVar3 < *param_1);
        }
      }
      operator_delete__(pvVar5);
    }
  }
  return;
}

