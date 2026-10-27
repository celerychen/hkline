
void FUN_1800274f0(int *param_1,longlong param_2,longlong param_3)

{
  float *pfVar1;
  float *pfVar2;
  float *pfVar3;
  float fVar4;
  float fVar5;
  float fVar6;
  float fVar7;
  float fVar8;
  int iVar9;
  undefined1 auVar10 [16];
  float fVar11;
  float fVar12;
  int iVar13;
  __uint64 _Var14;
  void *pvVar15;
  float *pfVar16;
  float *pfVar17;
  longlong lVar18;
  int iVar19;
  longlong lVar20;
  longlong lVar21;
  float *pfVar22;
  longlong lVar23;
  longlong lVar24;
  float fVar25;
  
  iVar19 = (int)*(float *)(param_3 + -4 + (longlong)*param_1 * 4);
  if (((float)iVar19 != *(float *)PTR_DAT_180142038) && (-1 < iVar19)) {
    auVar10._8_8_ = 0;
    auVar10._0_8_ = (longlong)*param_1;
    _Var14 = SUB168(ZEXT816(8) * auVar10,0);
    if (SUB168(ZEXT816(8) * auVar10,8) != 0) {
      _Var14 = 0xffffffffffffffff;
    }
    pvVar15 = operator_new__(_Var14);
    iVar13 = FUN_180012790(param_1,pvVar15);
    fVar12 = DAT_1800eb734;
    fVar11 = DAT_1800eb6c8;
    if (iVar13 != 0) {
      iVar13 = *param_1;
      lVar24 = (longlong)iVar19;
      if (iVar19 < iVar13) {
        pfVar22 = (float *)((longlong)pvVar15 + lVar24 * 8 + 4);
        lVar23 = 0;
        lVar18 = lVar24;
        do {
          lVar21 = 0;
          fVar25 = fVar12;
          if (3 < lVar24) {
            iVar9 = *(int *)((longlong)param_1 + 0xfdbe);
            pfVar16 = pfVar22 + lVar24 * -2 + 2;
            pfVar17 = (float *)(lVar23 + *(longlong *)(param_1 + 0x3e83) + 0x3e);
            lVar20 = (lVar24 - 4U >> 2) + 1;
            lVar21 = lVar20 * 4;
            do {
              if (iVar9 == 1) {
                fVar4 = *(float *)((longlong)pvVar15 + (longlong)iVar13 * 8 + -4);
              }
              else {
                fVar4 = pfVar16[-2];
              }
              pfVar1 = (float *)((longlong)pfVar17 + -0x23);
              if (iVar9 == 1) {
                fVar5 = *(float *)((longlong)pvVar15 + (longlong)iVar13 * 8 + -4);
              }
              else {
                fVar5 = *pfVar16;
              }
              fVar6 = *pfVar17;
              if (iVar9 == 1) {
                fVar7 = *(float *)((longlong)pvVar15 + (longlong)iVar13 * 8 + -4);
              }
              else {
                fVar7 = pfVar16[2];
              }
              pfVar2 = (float *)((longlong)pfVar17 + 0x23);
              if (iVar9 == 1) {
                fVar8 = *(float *)((longlong)pvVar15 + (longlong)iVar13 * 8 + -4);
              }
              else {
                fVar8 = pfVar16[4];
              }
              pfVar3 = (float *)((longlong)pfVar17 + 0x46);
              pfVar16 = pfVar16 + 8;
              pfVar17 = pfVar17 + 0x23;
              lVar20 = lVar20 + -1;
              fVar25 = fVar25 * (fVar12 - *pfVar1 / fVar4) * (fVar12 - fVar6 / fVar5) *
                       (fVar12 - *pfVar2 / fVar7) * (fVar12 - *pfVar3 / fVar8);
            } while (lVar20 != 0);
          }
          if (lVar21 < lVar24) {
            pfVar17 = (float *)(lVar21 * 0x23 + 0x1b + lVar23 + *(longlong *)(param_1 + 0x3e83));
            lVar20 = lVar24 - lVar21;
            pfVar16 = (float *)((longlong)pvVar15 + ((lVar21 - lVar24) + lVar18) * 8 + 4);
            do {
              if (*(int *)((longlong)param_1 + 0xfdbe) == 1) {
                fVar4 = *(float *)((longlong)pvVar15 + (longlong)iVar13 * 8 + -4);
              }
              else {
                fVar4 = *pfVar16;
              }
              fVar5 = *pfVar17;
              pfVar16 = pfVar16 + 2;
              pfVar17 = (float *)((longlong)pfVar17 + 0x23);
              lVar20 = lVar20 + -1;
              fVar25 = fVar25 * (fVar12 - fVar5 / fVar4);
            } while (lVar20 != 0);
          }
          if (fVar11 < *pfVar22) {
            *(float *)(param_2 + lVar18 * 4) = fVar25;
          }
          iVar13 = *param_1;
          iVar19 = iVar19 + 1;
          lVar18 = lVar18 + 1;
          lVar23 = lVar23 + 0x23;
          pfVar22 = pfVar22 + 2;
        } while (iVar19 < iVar13);
      }
    }
    operator_delete__(pvVar15);
  }
  return;
}

