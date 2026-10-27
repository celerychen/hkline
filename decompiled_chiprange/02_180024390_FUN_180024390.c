
void FUN_180024390(int *param_1,longlong param_2,undefined8 param_3,undefined8 param_4,
                  undefined8 param_5)

{
  float fVar1;
  float fVar2;
  float fVar3;
  ulonglong uVar4;
  float fVar5;
  int iVar6;
  float *pfVar7;
  longlong lVar8;
  int iVar9;
  float fVar10;
  float fVar11;
  uint local_res8;
  
  FUN_180024000(param_1,param_2,param_3,param_4,param_5);
  fVar5 = DAT_1800eb8f8;
  uVar4 = DAT_1800eb860;
  fVar3 = DAT_1800eb6c8;
  iVar6 = *param_1;
  iVar9 = 0;
  lVar8 = 0;
  if (3 < iVar6) {
    fVar1 = *(float *)PTR_DAT_180142038;
    do {
      if (*(float *)(param_2 + lVar8 * 4) != fVar1) goto LAB_180024454;
      if (*(float *)(param_2 + 4 + lVar8 * 4) != fVar1) {
        iVar9 = iVar9 + 1;
        goto LAB_180024454;
      }
      if (*(float *)(param_2 + 8 + lVar8 * 4) != fVar1) {
        iVar9 = iVar9 + 2;
        goto LAB_180024454;
      }
      if (*(float *)(param_2 + 0xc + lVar8 * 4) != fVar1) {
        iVar9 = iVar9 + 3;
        goto LAB_180024454;
      }
      iVar9 = iVar9 + 4;
      lVar8 = lVar8 + 4;
    } while (iVar9 < iVar6 + -3);
  }
  if (iVar9 < iVar6) {
    pfVar7 = (float *)(param_2 + lVar8 * 4);
    do {
      if (*pfVar7 != *(float *)PTR_DAT_180142038) break;
      iVar9 = iVar9 + 1;
      pfVar7 = pfVar7 + 1;
    } while (iVar9 < iVar6);
  }
LAB_180024454:
  if (iVar9 < iVar6) {
    fVar1 = *(float *)(param_2 + (longlong)iVar9 * 4);
    if ((fVar1 - (float)(double)((ulonglong)(double)fVar1 & DAT_1800eb860) * DAT_1800eb8f8) -
        DAT_1800eb6c8 < *(float *)(*(longlong *)(param_1 + 0x3e83) + 0x13 + (longlong)iVar9 * 0x23))
    {
      local_res8 = 0;
    }
    else {
      local_res8 = 1;
    }
  }
  iVar9 = iVar9 + 1;
  if (iVar9 < iVar6) {
    pfVar7 = (float *)(param_2 + (longlong)iVar9 * 4);
    lVar8 = (longlong)iVar9 * 0x23;
    do {
      fVar1 = *pfVar7;
      fVar2 = *(float *)(lVar8 + 0x13 + *(longlong *)(param_1 + 0x3e83));
      fVar10 = (float)(double)((ulonglong)(double)fVar1 & uVar4) * fVar5;
      fVar11 = (fVar1 - fVar10) - fVar3;
      if ((fVar2 < fVar10 + fVar1 + fVar3) || (local_res8 == 0)) {
        if ((fVar11 < fVar2) || (local_res8 != 0)) {
          iVar6 = 0;
        }
        else {
          iVar6 = 1;
        }
        *pfVar7 = (float)-iVar6;
      }
      else {
        *pfVar7 = 1.0;
      }
      iVar9 = iVar9 + 1;
      lVar8 = lVar8 + 0x23;
      pfVar7 = pfVar7 + 1;
      local_res8 = (uint)(fVar2 <= fVar11);
    } while (iVar9 < *param_1);
  }
  return;
}

