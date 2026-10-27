
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140644c60(longlong param_1)

{
  float *pfVar1;
  float fVar2;
  float fVar3;
  int iVar4;
  int iVar5;
  float fVar6;
  uint uVar7;
  float fVar8;
  double dVar9;
  int iVar10;
  int iVar11;
  double *pdVar12;
  longlong lVar13;
  ulonglong uVar14;
  int iVar15;
  longlong lVar16;
  undefined2 *puVar17;
  longlong lVar18;
  undefined8 *puVar19;
  uint uVar20;
  double dVar21;
  undefined8 uVar22;
  double dVar23;
  double dVar24;
  double dVar25;
  
  iVar10 = (*(int *)(param_1 + 0x298) - *(int *)(param_1 + 0x29c)) / *(int *)(param_1 + 0x6c4);
  if ((((0 < iVar10) &&
       (_DAT_140984ae8 < *(double *)(param_1 + 0x6b0) ||
        _DAT_140984ae8 == *(double *)(param_1 + 0x6b0))) &&
      (*(int *)(param_1 + 0x6fc) < *(int *)(param_1 + 0x2b0))) &&
     (*(int *)(param_1 + 0x2b0) < 0x5dc1)) {
    memset(*(void **)(param_1 + 0x4a8),0,8000);
    iVar11 = FUN_1406428e0(param_1);
    dVar24 = DAT_140a95f30;
    fVar8 = DAT_140987428;
    fVar6 = DAT_14097e61c;
    if (iVar11 <= *(int *)(param_1 + 0x6fc)) {
      do {
        lVar18 = *(longlong *)(param_1 + 0x2a0);
        lVar16 = (longlong)iVar11;
        pfVar1 = (float *)(lVar18 + lVar16 * 4);
        if (fVar8 < *pfVar1 || fVar8 == *pfVar1) {
LAB_140644d5b:
          dVar21 = (double)FUN_140642960(param_1);
          dVar21 = dVar24 - dVar21;
          lVar18 = 0x18;
          do {
            lVar13 = lVar18 + 0x50;
            *(double *)(lVar18 + -0x18 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + -0x18 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + -0x10 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + -0x10 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + -8 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + -8 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 8 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 8 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 0x10 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 0x10 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 0x18 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 0x18 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 0x20 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 0x20 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 0x28 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 0x28 + *(longlong *)(param_1 + 0x4a8));
            *(double *)(lVar18 + 0x30 + *(longlong *)(param_1 + 0x4a8)) =
                 dVar21 * *(double *)(lVar18 + 0x30 + *(longlong *)(param_1 + 0x4a8));
            lVar18 = lVar13;
          } while (lVar13 < 0x1f58);
          fVar2 = *(float *)(lVar16 * 0x20 + 0xc + *(longlong *)(param_1 + 0x2a8));
          if ((fVar8 <= fVar2) &&
             (fVar3 = *(float *)(lVar16 * 0x20 + 8 + *(longlong *)(param_1 + 0x2a8)), fVar8 <= fVar3
             )) {
            iVar15 = *(int *)(param_1 + 0x248);
            iVar4 = *(int *)(param_1 + 0x6c0);
            iVar5 = *(int *)(param_1 + 0x6a8);
            uVar22 = FUN_1406420c0(param_1,iVar11);
            FUN_140642550(param_1,*(undefined8 *)(param_1 + 0x4a8),uVar22,
                          (int)(((float)iVar15 * fVar3) / (float)iVar4 - (float)iVar5),
                          (int)(((float)iVar15 * fVar2) / (float)iVar4 - (float)iVar5));
            iVar15 = 100;
            puVar17 = (undefined2 *)(param_1 + 0x2b4);
            puVar19 = (undefined8 *)(param_1 + 0x318);
            do {
              if (iVar15 == iVar11) {
                memcpy((void *)*puVar19,*(void **)(param_1 + 0x4a8),8000);
                *puVar17 = (short)iVar11;
              }
              iVar15 = iVar15 + 100;
              puVar19 = puVar19 + 1;
              puVar17 = puVar17 + 1;
            } while (iVar15 < 0x13ec);
          }
        }
        else if (iVar11 != 0) {
          fVar2 = *(float *)(lVar18 + -4 + lVar16 * 4);
          if (fVar2 < fVar6) {
            fVar2 = fVar6;
          }
          *(float *)(lVar18 + lVar16 * 4) = fVar2;
          goto LAB_140644d5b;
        }
        iVar11 = iVar11 + 1;
      } while (iVar11 <= *(int *)(param_1 + 0x6fc));
    }
    FUN_140643390(param_1);
    memset(*(void **)(param_1 + 0x4b0),0,8000);
    iVar11 = -1;
    uVar20 = iVar10 + 2;
    iVar15 = 0;
    dVar25 = 0.0;
    dVar24 = ((double)*(int *)(param_1 + 0x248) * *(double *)(param_1 + 0x6b8)) /
             (double)*(int *)(param_1 + 0x6c0);
    *(double *)(param_1 + 0x720) =
         (*(double *)(param_1 + 0x6b0) - *(double *)(param_1 + 0x6b8)) / (double)iVar10;
    dVar9 = DAT_140a95f20;
    dVar21 = DAT_14098b338;
    if (0 < (int)uVar20) {
      lVar18 = 0;
      do {
        dVar23 = (((double)iVar15 * *(double *)(param_1 + 0x720) + *(double *)(param_1 + 0x6b8)) *
                 (double)*(int *)(param_1 + 0x248)) / (double)*(int *)(param_1 + 0x6c0);
        while (((dVar24 <= dVar23 && (0.0 <= dVar24)) && (dVar24 < dVar9))) {
          iVar10 = (int)dVar24;
          if (iVar11 != iVar10) {
            lVar16 = (longlong)iVar10;
            *(double *)(lVar18 + *(longlong *)(param_1 + 0x4b0)) =
                 *(double *)(*(longlong *)(param_1 + 0x4a8) + lVar16 * 8) +
                 *(double *)(lVar18 + *(longlong *)(param_1 + 0x4b0));
            *(double *)(*(longlong *)(param_1 + 0x56c) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x564) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x56c) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x4c4) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x4bc) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x4c4) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x588) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x580) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x588) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x4e0) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x4d8) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x4e0) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x5a4) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x59c) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x5a4) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x4fc) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x4f4) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x4fc) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x5c0) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x5b8) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x5c0) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x518) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x510) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x518) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x5dc) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x5d4) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x5dc) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x534) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x52c) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x534) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x5f8) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x5f0) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x5f8) + lVar18);
            *(double *)(*(longlong *)(param_1 + 0x550) + lVar18) =
                 *(double *)(*(longlong *)(param_1 + 0x548) + lVar16 * 8) +
                 *(double *)(*(longlong *)(param_1 + 0x550) + lVar18);
            iVar11 = iVar10;
          }
          dVar24 = dVar23 + dVar21;
        }
        iVar15 = iVar15 + 1;
        lVar18 = lVar18 + 8;
      } while (iVar15 < (int)uVar20);
    }
    fVar6 = *(float *)((longlong)*(int *)(param_1 + 0x6fc) * 0x20 + 0x10 +
                      *(longlong *)(param_1 + 0x2a8));
    *(undefined8 *)(param_1 + 0x290) = 0;
    uVar7 = 1000;
    if ((int)uVar20 < 1000) {
      uVar7 = uVar20;
    }
    uVar14 = (ulonglong)uVar7;
    *(double *)(param_1 + 0x718) =
         (double)(*(int *)(param_1 + 0x298) - *(int *)(param_1 + 0x704)) /
         ((double)fVar6 - *(double *)(param_1 + 0x6b8));
    if (0 < (int)uVar7) {
      pdVar12 = *(double **)(param_1 + 0x4b0);
      do {
        dVar24 = *pdVar12;
        if (dVar25 < dVar24) {
          *(double *)(param_1 + 0x290) = dVar24;
          dVar25 = dVar24;
        }
        pdVar12 = pdVar12 + 1;
        uVar14 = uVar14 - 1;
      } while (uVar14 != 0);
    }
    *(undefined4 *)(param_1 + 0x6f8) = 1;
    FUN_140643610(param_1);
  }
  return;
}

