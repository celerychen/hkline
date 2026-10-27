
void FUN_180012f30(int *param_1,longlong param_2,longlong param_3,longlong param_4)

{
  longlong lVar1;
  undefined1 auVar2 [16];
  int iVar3;
  __uint64 _Var4;
  void *pvVar5;
  int *piVar6;
  int iVar7;
  longlong lVar8;
  int iVar9;
  longlong lVar10;
  longlong lVar11;
  undefined4 *puVar12;
  int iVar13;
  int iVar14;
  undefined4 uVar15;
  undefined4 local_48;
  undefined2 local_44;
  undefined1 local_42;
  undefined4 local_38;
  undefined2 local_34;
  undefined1 local_32;
  
  if (DAT_180339930 != (code *)0x0) {
    iVar9 = (int)*(float *)(param_3 + -4 + (longlong)*param_1 * 4);
    iVar14 = 0;
    iVar13 = (int)*(float *)(param_4 + -4 + (longlong)*param_1 * 4);
    local_48 = *(undefined4 *)((longlong)param_1 + 0xfdd1);
    local_44 = *(undefined2 *)((longlong)param_1 + 0xfdd5);
    local_42 = *(undefined1 *)((longlong)param_1 + 0xfdd7);
    local_38 = *(undefined4 *)((longlong)param_1 + 0xfdca);
    local_34 = *(undefined2 *)((longlong)param_1 + 0xfdce);
    local_32 = (undefined1)param_1[0x3f74];
    iVar3 = (*DAT_180339930)(param_1 + 0x3f64,*(undefined2 *)((longlong)param_1 + 0xfda7),0x22,0,
                             0xffff,&local_38,&local_48,0,iVar9);
    auVar2._8_8_ = 0;
    auVar2._0_8_ = (longlong)(iVar3 + 1);
    _Var4 = SUB168(ZEXT816(0x20) * auVar2,0);
    if (SUB168(ZEXT816(0x20) * auVar2,8) != 0) {
      _Var4 = 0xffffffffffffffff;
    }
    pvVar5 = operator_new__(_Var4);
    local_38 = *(undefined4 *)((longlong)param_1 + 0xfdd1);
    local_44 = *(undefined2 *)((longlong)param_1 + 0xfdce);
    local_34 = *(undefined2 *)((longlong)param_1 + 0xfdd5);
    local_42 = (undefined1)param_1[0x3f74];
    local_32 = *(undefined1 *)((longlong)param_1 + 0xfdd7);
    local_48 = *(undefined4 *)((longlong)param_1 + 0xfdca);
    iVar3 = (*DAT_180339930)(param_1 + 0x3f64,*(undefined2 *)((longlong)param_1 + 0xfda7),0x22,
                             pvVar5,(short)iVar3,&local_48,&local_38,0,iVar9);
    lVar10 = 0;
    iVar9 = 0;
    lVar11 = 0;
    if (0 < *param_1) {
      lVar8 = 0;
      puVar12 = (undefined4 *)(param_2 + -4);
      do {
        lVar1 = *(longlong *)(param_1 + 0x3e83);
        iVar7 = ((uint)*(byte *)(lVar1 + 2 + lVar8) + (uint)*(ushort *)(lVar1 + lVar8) * 100) * 100
                + (uint)*(byte *)(lVar1 + 3 + lVar8);
        if (iVar13 == 2) {
          uVar15 = 0;
        }
        else {
          uVar15 = *(undefined4 *)PTR_DAT_180142038;
        }
        if (iVar9 < iVar3) {
          piVar6 = (int *)(lVar11 * 0x20 + (longlong)pvVar5);
          do {
            if (iVar7 == *piVar6) {
              uVar15 = *(undefined4 *)(lVar11 * 0x20 + 4 + (longlong)pvVar5);
LAB_180013179:
              if (iVar9 < iVar3) goto LAB_18001318e;
              break;
            }
            if (iVar7 < *piVar6) {
              if ((iVar13 == 1) && (0 < lVar10)) {
                uVar15 = *puVar12;
              }
              goto LAB_180013179;
            }
            iVar9 = iVar9 + 1;
            lVar11 = lVar11 + 1;
            piVar6 = piVar6 + 8;
          } while (iVar9 < iVar3);
        }
        if ((iVar13 == 1) && (0 < lVar10)) {
          uVar15 = *puVar12;
        }
LAB_18001318e:
        puVar12[1] = uVar15;
        iVar14 = iVar14 + 1;
        lVar10 = lVar10 + 1;
        lVar8 = lVar8 + 0x23;
        puVar12 = puVar12 + 1;
      } while (iVar14 < *param_1);
    }
    if (pvVar5 != (void *)0x0) {
      operator_delete__(pvVar5);
    }
  }
  return;
}

