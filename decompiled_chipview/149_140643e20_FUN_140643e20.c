
double FUN_140643e20(longlong param_1,float param_2)

{
  double dVar1;
  int iVar2;
  uint uVar3;
  longlong lVar4;
  longlong lVar5;
  ulonglong uVar6;
  double *pdVar7;
  int iVar8;
  longlong lVar9;
  longlong lVar10;
  float fVar11;
  float fVar12;
  float fVar13;
  double dVar14;
  double dVar15;
  float fVar16;
  double dVar17;
  
  if ((float)(double)((ulonglong)
                      (double)(param_2 -
                              *(float *)((longlong)*(int *)(param_1 + 0x6fc) * 0x20 + 0x10 +
                                        *(longlong *)(param_1 + 0x2a8))) & DAT_140a95f50) <
      DAT_140987428) {
    return *(double *)(param_1 + 0x6cc);
  }
  lVar10 = (longlong)*(int *)(param_1 + 0x6a8);
  fVar12 = ((float)*(int *)(param_1 + 0x248) * param_2) / (float)*(int *)(param_1 + 0x6c0);
  fVar13 = (float)*(int *)(param_1 + 0x6a8);
  fVar16 = fVar12;
  if (fVar12 < fVar13) {
    fVar16 = fVar13;
  }
  iVar2 = *(int *)(param_1 + 0x6ac);
  fVar11 = (float)iVar2;
  if ((fVar16 <= (float)iVar2) && (fVar11 = fVar12, fVar12 < fVar13)) {
    fVar11 = fVar13;
  }
  lVar9 = (longlong)(int)fVar11;
  dVar15 = 0.0;
  dVar14 = 0.0;
  dVar17 = 0.0;
  if (lVar10 <= lVar9) {
    lVar5 = lVar10;
    if (3 < (lVar9 - lVar10) + 1) {
      lVar4 = ((lVar9 - lVar10) - 3U >> 2) + 1;
      lVar5 = lVar10 + lVar4 * 4;
      pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + 0x10);
      do {
        lVar4 = lVar4 + -1;
        dVar17 = pdVar7[-2] / DAT_140984ab0 + dVar17 + pdVar7[-1] / DAT_140984ab0 +
                 *pdVar7 / DAT_140984ab0 + pdVar7[1] / DAT_140984ab0;
        pdVar7 = pdVar7 + 4;
      } while (lVar4 != 0);
    }
    if (lVar5 <= lVar9) {
      lVar9 = (lVar9 - lVar5) + 1;
      pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + (lVar5 - lVar10) * 8);
      do {
        dVar1 = *pdVar7;
        pdVar7 = pdVar7 + 1;
        lVar9 = lVar9 + -1;
        dVar17 = dVar17 + dVar1 / DAT_140984ab0;
      } while (lVar9 != 0);
    }
  }
  iVar8 = (int)fVar11 + 1;
  lVar9 = (longlong)iVar8;
  if (iVar8 <= iVar2) {
    if (3 < (iVar2 - iVar8) + 1) {
      lVar5 = lVar9 - lVar10;
      uVar3 = ((iVar2 - iVar8) - 3U >> 2) + 1;
      uVar6 = (ulonglong)uVar3;
      iVar8 = iVar8 + uVar3 * 4;
      lVar9 = lVar9 + (ulonglong)uVar3 * 4;
      pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + 0x10 + lVar5 * 8);
      do {
        uVar6 = uVar6 - 1;
        dVar14 = pdVar7[-2] / DAT_140984ab0 + dVar14 + pdVar7[-1] / DAT_140984ab0 +
                 *pdVar7 / DAT_140984ab0 + pdVar7[1] / DAT_140984ab0;
        pdVar7 = pdVar7 + 4;
        dVar15 = dVar14;
      } while (uVar6 != 0);
    }
    if (iVar8 <= iVar2) {
      pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + (lVar9 - lVar10) * 8);
      uVar6 = (ulonglong)((iVar2 - iVar8) + 1);
      do {
        dVar14 = *pdVar7;
        pdVar7 = pdVar7 + 1;
        uVar6 = uVar6 - 1;
        dVar15 = dVar15 + dVar14 / DAT_140984ab0;
      } while (uVar6 != 0);
    }
  }
  if (dVar17 + dVar15 <= DAT_1409a9478) {
    return 0.0;
  }
  return dVar17 / (dVar17 + dVar15);
}

