
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140646d50(short param_1,double *param_2,double *param_3,double *param_4,double *param_5,
                  double *param_6,double *param_7,double *param_8)

{
  double dVar1;
  double dVar2;
  double dVar3;
  float fVar4;
  double dVar5;
  double dVar6;
  double dVar7;
  double *pdVar8;
  double *pdVar9;
  short sVar10;
  int iVar11;
  longlong lVar12;
  int iVar13;
  bool bVar14;
  undefined1 auStack_1a8 [32];
  undefined8 local_188;
  double *local_178;
  double *local_170;
  double *local_168;
  double *local_160;
  undefined1 local_158 [4];
  float local_154;
  ulonglong local_b8;
  
  local_b8 = DAT_140c095f0 ^ (ulonglong)auStack_1a8;
  dVar1 = 0.0;
  iVar13 = 0;
  *param_8 = 0.0;
  *param_7 = 0.0;
  *param_6 = 0.0;
  *param_5 = 0.0;
  *param_4 = 0.0;
  *param_3 = 0.0;
  *param_2 = 0.0;
  local_160 = param_5;
  local_178 = param_7;
  local_168 = param_8;
  local_170 = param_4;
  iVar11 = FUN_14018ab60(DAT_141005018,10);
  pdVar9 = local_160;
  pdVar8 = local_170;
  dVar7 = DAT_140a312e8;
  dVar6 = DAT_1409873c0;
  fVar4 = DAT_14097e61c;
  dVar2 = dVar1;
  dVar3 = dVar1;
  if (0 < iVar11) {
    do {
      lVar12 = FUN_14018ffd0(DAT_141005018,iVar13);
      if (lVar12 != 0) {
        if (param_1 == 0) {
          bVar14 = *(short *)(lVar12 + 0x118) == 0;
LAB_140646ea4:
          if (!bVar14) goto LAB_140647003;
        }
        else {
          if (param_1 == 1) {
            bVar14 = *(short *)(lVar12 + 0x118) == 1;
            goto LAB_140646ea4;
          }
          if (param_1 == 2) {
            bVar14 = *(short *)(lVar12 + 0x118) == 2;
            goto LAB_140646ea4;
          }
        }
        sVar10 = FUN_14020b570(*(undefined2 *)(lVar12 + 0x118),lVar12);
        if (((((sVar10 == 8) || (sVar10 == 9)) || (sVar10 == 0)) ||
            ((sVar10 == 0xb || (sVar10 == 0x13)))) || (sVar10 == 0x15)) {
          local_188 = 0;
          FUN_140191fb0(DAT_141005018,lVar12,local_158,0);
          *param_2 = (double)((*(float *)(lVar12 + 0x84) - *(float *)(lVar12 + 0x98)) -
                             *(float *)(lVar12 + 0x94)) + *param_2;
          *param_3 = (double)*(float *)(lVar12 + 0x56) + *param_3;
          *pdVar8 = (double)((*(float *)(lVar12 + 0x84) - *(float *)(lVar12 + 0x98)) -
                            *(float *)(lVar12 + 0x94)) * dVar6 * (double)local_154 + *pdVar8;
          *pdVar9 = (double)*(float *)(lVar12 + 0x56) * dVar6 * (double)local_154 + *pdVar9;
          if ((0.0 < *(float *)(lVar12 + 0xf8)) && (fVar4 < local_154)) {
            dVar2 = dVar2 + (double)*(float *)(lVar12 + 0x84) * dVar6 * (double)local_154;
            dVar3 = dVar3 + (double)*(float *)(lVar12 + 0xc0) * dVar6;
            dVar1 = dVar1 + ((double)*(float *)(lVar12 + 0xec) * dVar6 * dVar7) /
                            (double)*(float *)(lVar12 + 0xf8);
          }
        }
      }
LAB_140647003:
      iVar13 = iVar13 + 1;
      iVar11 = FUN_14018ab60(DAT_141005018,10);
      dVar5 = _DAT_140984ae8;
    } while (iVar13 < iVar11);
    if (_DAT_140984ae8 < dVar1) {
      *param_6 = dVar2 / dVar1;
    }
    if (dVar5 < dVar3) {
      *local_178 = dVar2 / dVar3;
      *local_168 = dVar1 / dVar3;
    }
  }
  return;
}

