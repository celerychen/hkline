
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140643610(longlong param_1)

{
  int iVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  double dVar5;
  longlong lVar6;
  double *pdVar7;
  int iVar8;
  ulonglong uVar9;
  uint uVar10;
  longlong lVar11;
  ulonglong uVar12;
  double dVar13;
  double dVar14;
  double dVar15;
  double dVar16;
  double dVar17;
  double dVar18;
  float fVar19;
  float fVar20;
  float fVar21;
  float fVar22;
  undefined1 auStack_198 [32];
  double local_178;
  double local_170;
  double local_168;
  double local_160;
  double local_158;
  double local_150;
  double local_148;
  double local_140;
  double local_138;
  double local_130;
  double local_128;
  double local_120;
  double local_118;
  double local_110;
  double local_108;
  double local_100;
  double local_f8;
  double local_f0;
  double local_e8;
  double local_e0;
  double local_d8;
  double local_d0;
  ulonglong local_c8;
  
  dVar5 = DAT_140984ab0;
  local_c8 = DAT_140c095f0 ^ (ulonglong)auStack_198;
  iVar1 = *(int *)(param_1 + 0x248);
  iVar2 = *(int *)(param_1 + 0x6c0);
  iVar3 = *(int *)(param_1 + 0x6a8);
  uVar12 = (ulonglong)iVar3;
  local_130 = (double)iVar1;
  dVar16 = (double)iVar3;
  dVar14 = (local_130 *
           (double)*(float *)((longlong)*(int *)(param_1 + 0x6fc) * 0x20 + 0x10 +
                             *(longlong *)(param_1 + 0x2a8))) / (double)iVar2;
  dVar17 = dVar14;
  if (dVar14 < dVar16) {
    dVar17 = dVar16;
  }
  iVar4 = *(int *)(param_1 + 0x6ac);
  dVar13 = (double)iVar4;
  if ((dVar17 <= (double)iVar4) && (dVar13 = dVar14, dVar14 < dVar16)) {
    dVar13 = dVar16;
  }
  dVar14 = 0.0;
  lVar11 = (longlong)(int)dVar13;
  dVar17 = 0.0;
  if ((longlong)uVar12 <= lVar11) {
    uVar9 = uVar12;
    if (3 < (longlong)((lVar11 - uVar12) + 1)) {
      lVar6 = ((lVar11 - uVar12) - 3 >> 2) + 1;
      uVar9 = uVar12 + lVar6 * 4;
      pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + 0x10);
      do {
        lVar6 = lVar6 + -1;
        dVar17 = pdVar7[-2] / DAT_140984ab0 + dVar17 + pdVar7[-1] / DAT_140984ab0 +
                 *pdVar7 / DAT_140984ab0 + pdVar7[1] / DAT_140984ab0;
        pdVar7 = pdVar7 + 4;
      } while (lVar6 != 0);
    }
    if ((longlong)uVar9 <= lVar11) {
      lVar11 = (lVar11 - uVar9) + 1;
      pdVar7 = (double *)
               (*(longlong *)(param_1 + 0x4a8) + (uVar9 - (longlong)*(int *)(param_1 + 0x6a8)) * 8);
      do {
        dVar16 = *pdVar7;
        pdVar7 = pdVar7 + 1;
        lVar11 = lVar11 + -1;
        dVar17 = dVar17 + dVar16 / DAT_140984ab0;
      } while (lVar11 != 0);
    }
  }
  iVar8 = (int)dVar13 + 1;
  dVar16 = dVar14;
  if (iVar8 <= iVar4) {
    pdVar7 = (double *)(*(longlong *)(param_1 + 0x4a8) + ((longlong)iVar8 - uVar12) * 8);
    uVar9 = (ulonglong)((iVar4 - iVar8) + 1);
    dVar16 = 0.0;
    do {
      dVar13 = *pdVar7;
      pdVar7 = pdVar7 + 1;
      uVar9 = uVar9 - 1;
      dVar16 = dVar16 + dVar13 / DAT_140984ab0;
    } while (uVar9 != 0);
  }
  dVar16 = dVar16 + dVar17;
  if (dVar16 <= DAT_1409a9478) {
    *(undefined8 *)(param_1 + 0x6cc) = 0;
  }
  else {
    *(double *)(param_1 + 0x6cc) = dVar17 / dVar16;
  }
  dVar16 = dVar16 * DAT_140984aa8;
  *(undefined8 *)(param_1 + 0x6e0) = 0;
  *(undefined8 *)(param_1 + 0x6f0) = 0;
  *(undefined8 *)(param_1 + 0x6e8) = 0;
  *(undefined8 *)(param_1 + 0x6d8) = 0;
  memset(&local_128,0,0x60);
  dVar17 = DAT_140a95f30;
  if (iVar4 < iVar3) {
    local_178 = local_120;
    local_148 = local_128;
  }
  else {
    pdVar7 = *(double **)(param_1 + 0x4a8);
    iVar8 = iVar2 * iVar3;
    fVar19 = 0.0;
    fVar20 = 0.0;
    fVar21 = 0.0;
    local_160 = local_f0;
    fVar22 = 0.0;
    local_138 = local_e8;
    local_150 = local_100;
    local_140 = local_f8;
    local_168 = local_110;
    local_170 = local_108;
    local_178 = local_120;
    dVar18 = dVar16 * DAT_1409ac370;
    local_158 = local_118;
    uVar9 = uVar12;
    dVar13 = DAT_140995228;
    do {
      lVar11 = uVar9 - (longlong)*(int *)(param_1 + 0x6a8);
      local_128 = local_128 + *(double *)(*(longlong *)(param_1 + 0x564) + lVar11 * 8) / dVar5;
      local_140 = local_140 + *(double *)(*(longlong *)(param_1 + 0x4bc) + lVar11 * 8) / dVar5;
      local_178 = local_178 + *(double *)(*(longlong *)(param_1 + 0x580) + lVar11 * 8) / dVar5;
      local_f0 = local_160 + *(double *)(*(longlong *)(param_1 + 0x4d8) + lVar11 * 8) / dVar5;
      local_158 = local_158 + *(double *)(*(longlong *)(param_1 + 0x59c) + lVar11 * 8) / dVar5;
      local_e8 = local_138 + *(double *)(*(longlong *)(param_1 + 0x4f4) + lVar11 * 8) / dVar5;
      local_110 = local_168 + *(double *)(*(longlong *)(param_1 + 0x5b8) + lVar11 * 8) / dVar5;
      local_e0 = local_e0 + *(double *)(*(longlong *)(param_1 + 0x510) + lVar11 * 8) / dVar5;
      local_170 = local_170 + *(double *)(*(longlong *)(param_1 + 0x5d4) + lVar11 * 8) / dVar5;
      local_d8 = local_d8 + *(double *)(*(longlong *)(param_1 + 0x52c) + lVar11 * 8) / dVar5;
      local_150 = local_150 + *(double *)(*(longlong *)(param_1 + 0x5f0) + lVar11 * 8) / dVar5;
      dVar14 = dVar14 + *pdVar7 / dVar5;
      local_d0 = local_d0 + *(double *)(*(longlong *)(param_1 + 0x548) + lVar11 * 8) / dVar5;
      if ((fVar22 == 0.0) &&
         (*(double *)(param_1 + 0x6e0) = *(double *)(param_1 + 0x6e0) + dVar17,
         DAT_1409bee70 <= dVar14 / dVar18)) {
        fVar22 = (float)iVar8 / (float)iVar1;
        *(float *)(param_1 + 0x6d8) = fVar22;
      }
      if ((fVar20 == 0.0) &&
         (*(double *)(param_1 + 0x6f0) = *(double *)(param_1 + 0x6f0) + dVar17,
         DAT_1409de670 <= dVar14 / dVar18)) {
        fVar20 = (float)iVar8 / (float)iVar1;
        *(float *)(param_1 + 0x6e8) = fVar20;
      }
      dVar15 = (double)((ulonglong)(dVar14 - dVar16) & DAT_140a95f50) / dVar18;
      if (dVar15 < dVar13) {
        *(float *)(param_1 + 0x728) = (float)((double)iVar8 / local_130);
        dVar13 = dVar15;
      }
      if (fVar21 == 0.0) {
        if (_DAT_1409bee68 <= dVar14 / dVar18) {
          fVar21 = (float)iVar8 / (float)iVar1;
          *(float *)(param_1 + 0x6dc) = fVar21;
        }
      }
      else {
        *(double *)(param_1 + 0x6e0) = *(double *)(param_1 + 0x6e0) + dVar17;
      }
      if (fVar19 == 0.0) {
        if (DAT_140a55dc0 <= dVar14 / dVar18) {
          fVar19 = (float)iVar8 / (float)iVar1;
          *(float *)(param_1 + 0x6ec) = fVar19;
        }
      }
      else {
        *(double *)(param_1 + 0x6f0) = *(double *)(param_1 + 0x6f0) + dVar17;
      }
      uVar10 = (int)uVar12 + 1;
      uVar12 = (ulonglong)uVar10;
      iVar8 = iVar8 + iVar2;
      uVar9 = uVar9 + 1;
      pdVar7 = pdVar7 + 1;
      local_168 = local_110;
      local_160 = local_f0;
      local_148 = local_128;
      local_138 = local_e8;
      local_f8 = local_140;
      local_100 = local_150;
      local_108 = local_170;
      local_118 = local_158;
    } while ((int)uVar10 <= iVar4);
  }
  dVar16 = dVar16 * DAT_1409ac370;
  dVar17 = (double)((iVar4 - iVar3) + 1);
  *(double *)(param_1 + 0x6e0) = dVar5 - (*(double *)(param_1 + 0x6e0) * dVar5) / dVar17;
  *(double *)(param_1 + 0x6f0) = dVar5 - (*(double *)(param_1 + 0x6f0) * dVar5) / dVar17;
  *(double *)(param_1 + 0x4cc) = local_f8 / dVar16;
  *(double *)(param_1 + 0x4e8) = local_f0 / dVar16;
  *(double *)(param_1 + 0x574) = local_148 / dVar16;
  *(double *)(param_1 + 0x5ac) = local_118 / dVar16;
  *(double *)(param_1 + 0x504) = local_e8 / dVar16;
  *(double *)(param_1 + 0x590) = local_178 / dVar16;
  *(double *)(param_1 + 0x5c8) = local_110 / dVar16;
  *(double *)(param_1 + 0x520) = local_e0 / dVar16;
  *(double *)(param_1 + 0x5e4) = local_108 / dVar16;
  *(double *)(param_1 + 0x53c) = local_d8 / dVar16;
  *(double *)(param_1 + 0x600) = local_100 / dVar16;
  *(double *)(param_1 + 0x558) = local_d0 / dVar16;
  return;
}

