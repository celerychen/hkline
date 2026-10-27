
undefined8 FUN_180012790(int *param_1,void *param_2)

{
  ushort *puVar1;
  byte *pbVar2;
  longlong lVar3;
  undefined1 auVar4 [16];
  __uint64 _Var5;
  int *piVar6;
  ulonglong uVar7;
  uint uVar8;
  ulonglong uVar9;
  int *piVar10;
  undefined4 local_res8;
  undefined2 local_resc;
  undefined1 local_rese;
  undefined4 local_res18;
  undefined2 local_res1c;
  undefined1 local_res1e;
  
  memset(param_2,0,(longlong)*param_1 << 3);
  auVar4._8_8_ = 0;
  auVar4._0_8_ = (longlong)*param_1;
  _Var5 = SUB168(ZEXT816(4) * auVar4,0);
  if (SUB168(ZEXT816(4) * auVar4,8) != 0) {
    _Var5 = 0xffffffffffffffff;
  }
  piVar6 = operator_new__(_Var5);
  if (piVar6 != (int *)0x0) {
    uVar7 = 0;
    uVar9 = uVar7;
    piVar10 = piVar6;
    if (0 < *param_1) {
      do {
        lVar3 = *(longlong *)(param_1 + 0x3e83);
        uVar8 = (int)uVar9 + 1;
        pbVar2 = (byte *)(lVar3 + 2 + uVar7);
        puVar1 = (ushort *)(lVar3 + uVar7);
        uVar7 = uVar7 + 0x23;
        *piVar10 = ((uint)*puVar1 * 100 + (uint)*pbVar2) * 100 +
                   (uint)*(byte *)(lVar3 + -0x20 + uVar7);
        uVar9 = (ulonglong)uVar8;
        piVar10 = piVar10 + 1;
      } while ((int)uVar8 < *param_1);
    }
    if (DAT_180339930 != (code *)0x0) {
      local_res8 = 0;
      local_resc = 0;
      local_rese = 0;
      local_res18 = 0;
      local_res1c = 0;
      local_res1e = 0;
      (*DAT_180339930)(param_1 + 0x3f64,*(undefined2 *)((longlong)param_1 + 0xfda7),0x67,param_2,
                       (short)*param_1,&local_res18,&local_res8,
                       *(undefined1 *)((longlong)param_1 + 0xfdbe),(int)piVar6);
    }
    operator_delete__(piVar6);
  }
  return 1;
}

