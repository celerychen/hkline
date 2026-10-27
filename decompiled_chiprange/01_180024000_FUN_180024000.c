
void FUN_180024000(uint *param_1,longlong param_2,longlong param_3,longlong param_4,longlong param_5
                  )

{
  float *pfVar1;
  float fVar2;
  float fVar3;
  longlong lVar4;
  bool bVar5;
  float fVar6;
  float fVar7;
  ulonglong uVar8;
  float fVar9;
  longlong lVar10;
  int iVar11;
  int iVar12;
  ulonglong uVar13;
  float *pfVar14;
  bool bVar15;
  bool bVar16;
  float fVar17;
  float fVar18;
  float fVar19;
  float fVar20;
  undefined4 local_res8 [2];
  undefined1 local_res10 [8];
  
  bVar5 = false;
  iVar11 = (int)*(float *)(param_3 + -4 + (longlong)(int)*param_1 * 4);
  if ((iVar11 < (int)*param_1) && (0 < iVar11)) {
    FUN_180015ff0(*(undefined8 *)(param_1 + 0x3e83),iVar11 + -1,iVar11,local_res8,local_res10);
    fVar7 = DAT_1800eb804;
    lVar10 = (longlong)iVar11;
    *(undefined4 *)(param_2 + -4 + lVar10 * 4) = local_res8[0];
    fVar9 = DAT_1800eb8f8;
    uVar8 = DAT_1800eb860;
    fVar6 = DAT_1800eb6c8;
    uVar13 = (ulonglong)(int)*param_1;
    fVar19 = *(float *)(param_4 + -4 + uVar13 * 4) / fVar7;
    if (iVar11 < (int)*param_1) {
      pfVar14 = (float *)(param_2 + -4 + lVar10 * 4);
      lVar10 = lVar10 * 0x23;
      fVar17 = *(float *)(*(longlong *)(param_1 + 0x3e83) + 0xb);
      do {
        iVar12 = (int)uVar13;
        fVar20 = fVar17;
        if (bVar5) {
          lVar4 = *(longlong *)(param_1 + 0x3e83);
          fVar2 = *pfVar14;
          fVar18 = *(float *)(lVar4 + 0xb + lVar10);
          if ((fVar18 - (float)(double)((ulonglong)(double)fVar18 & uVar8) * fVar9) - fVar6 < fVar2)
          {
            fVar3 = *(float *)(lVar4 + 0xf + lVar10);
            if ((float)(double)((ulonglong)(double)fVar3 & uVar8) * fVar9 + fVar3 + fVar6 <= fVar17)
            {
              fVar17 = *(float *)(param_5 + -4 + (longlong)iVar12 * 4) / fVar7;
              fVar19 = *(float *)(param_4 + -4 + (longlong)iVar12 * 4) / fVar7 + fVar19;
              fVar20 = fVar3;
              if (fVar17 <= fVar19) {
                fVar19 = fVar17;
              }
            }
            fVar17 = *(float *)(lVar4 + 0xb + lVar10);
            pfVar1 = (float *)(lVar4 + -0x18 + lVar10);
            if (fVar17 < *pfVar1 || fVar17 == *pfVar1) {
              fVar18 = *(float *)(lVar4 + -0x18 + lVar10);
            }
            fVar17 = (fVar20 - fVar2) * fVar19 + fVar2;
            goto LAB_180024321;
          }
          fVar18 = *(float *)(lVar4 + -0x14 + lVar10);
          fVar20 = *(float *)(lVar4 + 0xb + lVar10);
          bVar5 = false;
          pfVar1 = (float *)(lVar4 + 0xf + lVar10);
          fVar19 = *(float *)(param_4 + -4 + (longlong)iVar12 * 4) / fVar7;
          if (fVar18 < *pfVar1 || fVar18 == *pfVar1) {
            fVar18 = *(float *)(lVar4 + -0x14 + lVar10);
          }
          else {
            fVar18 = *(float *)(lVar4 + 0xf + lVar10);
          }
          fVar17 = (fVar20 - fVar17) * fVar19 + fVar2;
          bVar16 = fVar17 == fVar18;
          bVar15 = fVar17 < fVar18;
        }
        else {
          lVar4 = *(longlong *)(param_1 + 0x3e83);
          fVar2 = *pfVar14;
          fVar18 = *(float *)(lVar4 + 0xf + lVar10);
          if (fVar2 < (float)(double)((ulonglong)(double)fVar18 & uVar8) * fVar9 + fVar18 + fVar6) {
            fVar3 = *(float *)(lVar4 + 0xb + lVar10);
            bVar5 = false;
            if (fVar17 <= (fVar3 - (float)(double)((ulonglong)(double)fVar3 & uVar8) * fVar9) -
                          fVar6) {
              fVar17 = *(float *)(param_5 + -4 + (longlong)iVar12 * 4) / fVar7;
              fVar19 = *(float *)(param_4 + -4 + (longlong)iVar12 * 4) / fVar7 + fVar19;
              fVar20 = fVar3;
              if (fVar17 <= fVar19) {
                fVar19 = fVar17;
              }
            }
            fVar17 = *(float *)(lVar4 + -0x14 + lVar10);
            pfVar1 = (float *)(lVar4 + 0xf + lVar10);
            if (fVar17 < *pfVar1 || fVar17 == *pfVar1) {
              fVar18 = fVar17;
            }
            fVar17 = (fVar20 - fVar2) * fVar19 + fVar2;
            bVar16 = fVar17 == fVar18;
            bVar15 = fVar17 < fVar18;
          }
          else {
            fVar18 = *(float *)(lVar4 + 0xb + lVar10);
            fVar20 = *(float *)(lVar4 + 0xf + lVar10);
            pfVar1 = (float *)(lVar4 + -0x18 + lVar10);
            fVar19 = *(float *)(param_4 + -4 + (longlong)iVar12 * 4) / fVar7;
            if (fVar18 < *pfVar1 || fVar18 == *pfVar1) {
              fVar18 = *(float *)(lVar4 + -0x18 + lVar10);
              fVar17 = (fVar20 - fVar17) * fVar19 + fVar17;
            }
            else {
              fVar17 = (fVar20 - fVar17) * fVar19 + fVar17;
            }
LAB_180024321:
            bVar5 = true;
            bVar16 = fVar18 == fVar17;
            bVar15 = fVar18 < fVar17;
          }
        }
        if (bVar15 || bVar16) {
          fVar18 = fVar17;
        }
        pfVar14 = pfVar14 + 1;
        iVar11 = iVar11 + 1;
        lVar10 = lVar10 + 0x23;
        *pfVar14 = fVar18;
        uVar13 = (ulonglong)*param_1;
        fVar17 = fVar20;
      } while (iVar11 < (int)*param_1);
    }
  }
  return;
}

