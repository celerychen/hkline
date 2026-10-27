
void FUN_1800230d0(int *param_1,longlong param_2,longlong param_3,longlong param_4,longlong param_5)

{
  float *pfVar1;
  float *pfVar2;
  float fVar3;
  float fVar4;
  int iVar5;
  int iVar6;
  float *pfVar7;
  longlong lVar8;
  longlong lVar9;
  float *pfVar10;
  int iVar11;
  longlong lVar12;
  longlong lVar13;
  longlong lVar14;
  int iVar15;
  float fVar16;
  float fVar17;
  float fVar18;
  float fVar19;
  float fVar20;
  float fVar21;
  float fVar22;
  float fVar23;
  
  iVar5 = *param_1;
  FUN_180001180(param_3,iVar5);
  FUN_180001180(param_4,iVar5);
  iVar5 = FUN_180001180();
  fVar4 = DAT_1800eb768;
  fVar3 = DAT_1800eb6c8;
  lVar9 = (longlong)iVar5;
  if (-1 < iVar5) {
    pfVar10 = (float *)(param_4 + -4 + lVar9 * 4);
    param_2 = param_2 - param_4;
    iVar11 = iVar5;
    do {
      if (*param_1 <= iVar11) {
        return;
      }
      iVar15 = (int)(*(float *)((param_5 - param_4) + 4 + (longlong)pfVar10) + fVar4);
      if ((iVar15 < 1) || ((iVar11 - iVar5) + 1 < iVar15)) {
        *(undefined4 *)(param_2 + 4 + (longlong)pfVar10) = *(undefined4 *)PTR_DAT_180142038;
      }
      else {
        lVar14 = (longlong)iVar15;
        lVar8 = 0;
        fVar22 = 0.0;
        fVar20 = 0.0;
        fVar21 = 0.0;
        fVar19 = 0.0;
        fVar18 = 0.0;
        if (3 < lVar14) {
          lVar12 = 2;
          lVar13 = param_3 - param_4;
          pfVar7 = pfVar10;
          do {
            if (lVar9 < lVar8) goto LAB_18002328a;
            fVar18 = fVar18 + *(float *)(lVar13 + 4 + (longlong)pfVar7);
            fVar19 = fVar19 + pfVar7[1];
            if (lVar9 < lVar12 + -1) goto LAB_18002328a;
            fVar18 = fVar18 + *(float *)(lVar13 + (longlong)pfVar7);
            fVar19 = fVar19 + *pfVar7;
            if (lVar9 < lVar12) goto LAB_18002328a;
            fVar18 = fVar18 + *(float *)(lVar13 + -4 + (longlong)pfVar7);
            fVar19 = fVar19 + pfVar7[-1];
            if (lVar9 < lVar12 + 1) goto LAB_18002328a;
            fVar18 = fVar18 + *(float *)(lVar13 + -8 + (longlong)pfVar7);
            fVar19 = fVar19 + pfVar7[-2];
            lVar8 = lVar8 + 4;
            lVar12 = lVar12 + 4;
            pfVar7 = pfVar7 + -4;
          } while (lVar8 < lVar14 + -3);
        }
        if (lVar8 < lVar14) {
          pfVar7 = (float *)(param_4 + (lVar9 - lVar8) * 4);
          do {
            if (lVar9 < lVar8) break;
            fVar18 = fVar18 + *(float *)((longlong)pfVar7 + (param_3 - param_4));
            fVar19 = fVar19 + *pfVar7;
            lVar8 = lVar8 + 1;
            pfVar7 = pfVar7 + -1;
          } while (lVar8 < lVar14);
        }
LAB_18002328a:
        iVar6 = 0;
        lVar8 = 0;
        fVar23 = (float)iVar15;
        fVar18 = fVar18 / fVar23;
        fVar19 = fVar19 / fVar23;
        if (3 < lVar14) {
          lVar12 = param_3 - param_4;
          pfVar7 = pfVar10;
          do {
            if (iVar11 < iVar6) goto LAB_180023405;
            fVar16 = *(float *)((longlong)pfVar7 + lVar12 + 4) - fVar18;
            fVar17 = pfVar7[1] - fVar19;
            fVar20 = fVar20 + fVar16 * fVar16;
            fVar22 = fVar22 + fVar17 * fVar17;
            fVar21 = fVar21 + fVar16 * fVar17;
            if (iVar11 < iVar6 + 1) goto LAB_180023405;
            fVar16 = *(float *)((longlong)pfVar7 + lVar12) - fVar18;
            fVar17 = *pfVar7 - fVar19;
            fVar20 = fVar20 + fVar16 * fVar16;
            fVar22 = fVar22 + fVar17 * fVar17;
            fVar21 = fVar21 + fVar16 * fVar17;
            if (iVar11 < iVar6 + 2) goto LAB_180023405;
            fVar16 = *(float *)((longlong)pfVar7 + lVar12 + -4) - fVar18;
            fVar17 = pfVar7[-1] - fVar19;
            fVar20 = fVar20 + fVar16 * fVar16;
            fVar22 = fVar22 + fVar17 * fVar17;
            fVar21 = fVar21 + fVar16 * fVar17;
            if (iVar11 < iVar6 + 3) goto LAB_180023405;
            pfVar2 = (float *)((longlong)pfVar7 + lVar12 + -8);
            pfVar1 = pfVar7 + -2;
            lVar8 = lVar8 + 4;
            iVar6 = iVar6 + 4;
            pfVar7 = pfVar7 + -4;
            fVar16 = *pfVar2 - fVar18;
            fVar17 = *pfVar1 - fVar19;
            fVar20 = fVar20 + fVar16 * fVar16;
            fVar22 = fVar22 + fVar17 * fVar17;
            fVar21 = fVar21 + fVar16 * fVar17;
          } while (lVar8 < lVar14 + -3);
        }
        if (lVar8 < lVar14) {
          pfVar7 = (float *)(param_4 + (lVar9 - lVar8) * 4);
          do {
            if (iVar11 < iVar6) break;
            pfVar1 = (float *)((param_3 - param_4) + (longlong)pfVar7);
            fVar16 = *pfVar7;
            lVar8 = lVar8 + 1;
            iVar6 = iVar6 + 1;
            pfVar7 = pfVar7 + -1;
            fVar17 = *pfVar1 - fVar18;
            fVar16 = fVar16 - fVar19;
            fVar20 = fVar20 + fVar17 * fVar17;
            fVar22 = fVar22 + fVar16 * fVar16;
            fVar21 = fVar21 + fVar17 * fVar16;
          } while (lVar8 < lVar14);
        }
LAB_180023405:
        fVar18 = (float)FUN_180022a40(fVar20 / fVar23);
        fVar19 = (float)FUN_180022a40(fVar22 / fVar23);
        if (fVar19 * fVar18 <= fVar3) {
          if (iVar11 == 0) {
            *(undefined4 *)(param_2 + 4 + (longlong)pfVar10) =
                 *(undefined4 *)(param_2 + 4 + (longlong)pfVar10);
          }
          else {
            *(undefined4 *)(param_2 + 4 + (longlong)pfVar10) =
                 *(undefined4 *)(param_2 + (longlong)pfVar10);
          }
        }
        else {
          *(float *)(param_2 + 4 + (longlong)pfVar10) = ((fVar21 / fVar23) / fVar18) / fVar19;
        }
      }
      lVar9 = lVar9 + 1;
      pfVar10 = pfVar10 + 1;
      iVar11 = iVar11 + 1;
    } while (-1 < iVar11);
  }
  return;
}

