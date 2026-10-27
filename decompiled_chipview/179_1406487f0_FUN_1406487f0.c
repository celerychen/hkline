
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

ulonglong FUN_1406487f0(int param_1,int param_2,ulonglong param_3,longlong param_4,int param_5,
                       int param_6)

{
  bool bVar1;
  float fVar2;
  double dVar3;
  float fVar4;
  float fVar5;
  ulonglong uVar6;
  undefined1 auVar7 [16];
  undefined1 auVar9 [16];
  undefined1 auVar10 [16];
  undefined1 auVar12 [16];
  float fVar14;
  float fVar15;
  undefined1 auVar8 [16];
  undefined1 auVar11 [16];
  undefined4 uVar13;
  
  fVar4 = (float)param_3;
  if (param_4 == 0) {
    return 0;
  }
  if ((DAT_140d1bdee == 0) || (DAT_140d1bdf2 <= DAT_14097e61c)) {
    bVar1 = false;
  }
  else {
    bVar1 = true;
  }
  fVar15 = DAT_14097f0b4;
  if (param_2 != 0) {
    fVar15 = DAT_140993f18;
  }
  fVar14 = *(float *)(param_4 + 0x3c);
  if (((fVar14 < DAT_1409836a0) && (fVar14 = *(float *)(param_4 + 100), fVar14 < DAT_1409836a0)) &&
     (fVar14 = *(float *)(param_4 + 0x14), fVar14 < DAT_1409836a0)) {
    fVar14 = *(float *)(param_4 + 4);
  }
  if (param_1 == 0) {
    fVar5 = (float)(int)((double)fVar14 * _DAT_140a56260 * (double)fVar15 + DAT_140984aa8 +
                        DAT_14098b338) / fVar15;
    uVar6 = (ulonglong)(uint)fVar5;
    if ((DAT_140987428 < fVar5) &&
       ((float)(double)((ulonglong)(double)(fVar5 - fVar14) & DAT_140a95f50) < DAT_140987428)) {
      fVar2 = DAT_140988cb4 / fVar15;
      uVar6 = (ulonglong)(uint)(fVar5 - fVar2);
      if (fVar5 - fVar2 < fVar2) {
        uVar6 = (ulonglong)(uint)fVar2;
      }
    }
    if (param_5 != 0) {
      if (param_2 == 0) {
        fVar2 = fVar14 - DAT_140a224f0;
        fVar5 = fVar2;
        if (fVar2 < DAT_14097eec4) {
          fVar5 = DAT_14097eec4;
        }
        if (fVar5 <= (float)uVar6) {
          if (DAT_14097eec4 <= fVar2) goto LAB_140648c03;
          uVar6 = (ulonglong)(uint)DAT_14097eec4;
        }
      }
      else {
        fVar2 = fVar14 - DAT_14097eec4;
        fVar5 = fVar2;
        if (fVar2 < DAT_1409bebd0) {
          fVar5 = DAT_1409bebd0;
        }
        if (fVar5 <= (float)uVar6) {
          if (DAT_1409bebd0 <= fVar2) {
LAB_140648c03:
            uVar6 = CONCAT44(fVar14,fVar2);
          }
          else {
            uVar6 = (ulonglong)(uint)DAT_1409bebd0;
          }
        }
      }
    }
    fVar5 = (float)uVar6;
    if (param_6 == 0) goto LAB_140648d82;
    if (!bVar1) {
      if (DAT_140987428 <= fVar4) {
        dVar3 = DAT_140a56248;
        if (param_2 != 0) {
          dVar3 = DAT_140a56250;
        }
        uVar6 = CONCAT44(fVar5,fVar5);
        if ((double)fVar5 - dVar3 <= (double)(fVar4 + DAT_140987428)) goto LAB_140648d82;
      }
      dVar3 = DAT_140a56250;
      if (param_2 == 0) {
        dVar3 = DAT_140a56248;
      }
      uVar13 = (undefined4)(uVar6 >> 0x20);
      auVar11._8_4_ = uVar13;
      auVar11._0_8_ = uVar6;
      auVar11._12_4_ = uVar13;
      auVar10._0_4_ = (float)uVar6;
      auVar10._8_8_ = auVar11._8_8_;
      auVar10._4_4_ = auVar10._0_4_;
      auVar12._4_12_ = auVar10._4_12_;
      auVar12._0_4_ = (float)((double)auVar10._0_4_ + dVar3);
      uVar6 = auVar12._0_8_;
      goto LAB_140648d82;
    }
    fVar2 = (float)(int)((double)((DAT_140988cb4 - DAT_140d1bdf2 / DAT_14097f0b4) * fVar14 * fVar15)
                         + DAT_140984aa8 + DAT_14098b338) / fVar15;
    uVar6 = (ulonglong)(uint)fVar2;
    if ((DAT_140987428 < fVar2) &&
       ((float)(double)((ulonglong)(double)(fVar2 - fVar14) & DAT_140a95f50) < DAT_140987428)) {
      fVar15 = DAT_140988cb4 / fVar15;
      uVar6 = (ulonglong)(uint)(fVar2 - fVar15);
      if (fVar2 - fVar15 < fVar15) {
        uVar6 = (ulonglong)(uint)fVar15;
      }
    }
    if (param_5 == 0) {
LAB_140648ccc:
      fVar15 = DAT_1409aaff4;
      if (param_2 == 0) goto LAB_140648cfc;
    }
    else {
      if (param_2 != 0) {
        fVar2 = fVar14 - DAT_14097eec4;
        fVar15 = fVar2;
        if (fVar2 < DAT_1409bebd0) {
          fVar15 = DAT_1409bebd0;
        }
        if (fVar15 <= (float)uVar6) {
          if (DAT_1409bebd0 <= fVar2) {
            uVar6 = CONCAT44(fVar14,fVar2);
          }
          else {
            uVar6 = (ulonglong)(uint)DAT_1409bebd0;
          }
        }
        goto LAB_140648ccc;
      }
      fVar2 = fVar14 - DAT_140a224f0;
      fVar15 = fVar2;
      if (fVar2 < DAT_14097eec4) {
        fVar15 = DAT_14097eec4;
      }
      if (fVar15 <= (float)uVar6) {
        if (DAT_14097eec4 <= fVar2) {
          uVar6 = CONCAT44(fVar14,fVar2);
        }
        else {
          uVar6 = (ulonglong)(uint)DAT_14097eec4;
        }
      }
LAB_140648cfc:
      fVar15 = DAT_140a56258;
    }
    if ((float)uVar6 <= fVar15 + fVar5) {
      if (param_2 == 0) {
        uVar6 = (ulonglong)(uint)(DAT_140a56258 + fVar5);
      }
      else {
        uVar6 = (ulonglong)(uint)(DAT_1409aaff4 + fVar5);
      }
    }
    goto LAB_140648d82;
  }
  fVar5 = (float)(int)((double)fVar14 * _DAT_1409bee68 * (double)fVar15 + _DAT_1409bee50) / fVar15;
  uVar6 = (ulonglong)(uint)fVar5;
  if ((DAT_140987428 < fVar5) &&
     ((float)(double)((ulonglong)(double)(fVar5 - fVar14) & DAT_140a95f50) < DAT_140987428)) {
    fVar2 = DAT_140988cb4 / fVar15;
    uVar6 = (ulonglong)(uint)(fVar5 - fVar2);
    if (fVar5 - fVar2 < fVar2) {
      uVar6 = (ulonglong)(uint)fVar2;
    }
  }
  if (param_5 != 0) {
    if (param_2 == 0) {
      fVar2 = fVar14 - DAT_140a224f0;
      fVar5 = fVar2;
      if (fVar2 < DAT_14097eec4) {
        fVar5 = DAT_14097eec4;
      }
      if (fVar5 <= (float)uVar6) {
        if (DAT_14097eec4 <= fVar2) goto LAB_140648992;
        uVar6 = (ulonglong)(uint)DAT_14097eec4;
      }
    }
    else {
      fVar2 = fVar14 - DAT_14097eec4;
      fVar5 = fVar2;
      if (fVar2 < DAT_1409bebd0) {
        fVar5 = DAT_1409bebd0;
      }
      if (fVar5 <= (float)uVar6) {
        if (DAT_1409bebd0 <= fVar2) {
LAB_140648992:
          uVar6 = CONCAT44(fVar14,fVar2);
        }
        else {
          uVar6 = (ulonglong)(uint)DAT_1409bebd0;
        }
      }
    }
  }
  fVar5 = (float)uVar6;
  if (param_6 == 0) goto LAB_140648d82;
  if (!bVar1) {
    if (DAT_140987428 <= fVar4) {
      dVar3 = DAT_140a56248;
      if (param_2 != 0) {
        dVar3 = DAT_140a56250;
      }
      uVar6 = CONCAT44(fVar5,fVar5);
      if ((double)fVar5 - dVar3 <= (double)(fVar4 + DAT_140987428)) goto LAB_140648d82;
    }
    dVar3 = DAT_140a56250;
    if (param_2 == 0) {
      dVar3 = DAT_140a56248;
    }
    uVar13 = (undefined4)(uVar6 >> 0x20);
    auVar8._8_4_ = uVar13;
    auVar8._0_8_ = uVar6;
    auVar8._12_4_ = uVar13;
    auVar7._0_4_ = (float)uVar6;
    auVar7._8_8_ = auVar8._8_8_;
    auVar7._4_4_ = auVar7._0_4_;
    auVar9._4_12_ = auVar7._4_12_;
    auVar9._0_4_ = (float)((double)auVar7._0_4_ + dVar3);
    uVar6 = auVar9._0_8_;
    goto LAB_140648d82;
  }
  fVar2 = (float)(int)((double)((DAT_140988cb4 - DAT_140d1bdf2 / DAT_14097f0b4) * fVar14 * fVar15) +
                      _DAT_1409bee50) / fVar15;
  uVar6 = (ulonglong)(uint)fVar2;
  if ((DAT_140987428 < fVar2) &&
     ((float)(double)((ulonglong)(double)(fVar2 - fVar14) & DAT_140a95f50) < DAT_140987428)) {
    fVar15 = DAT_140988cb4 / fVar15;
    uVar6 = (ulonglong)(uint)(fVar2 - fVar15);
    if (fVar2 - fVar15 < fVar15) {
      uVar6 = (ulonglong)(uint)fVar15;
    }
  }
  if (param_5 == 0) {
LAB_140648a53:
    fVar15 = DAT_1409aaff4;
    if (param_2 == 0) goto LAB_140648a83;
  }
  else {
    if (param_2 != 0) {
      fVar2 = fVar14 - DAT_14097eec4;
      fVar15 = fVar2;
      if (fVar2 < DAT_1409bebd0) {
        fVar15 = DAT_1409bebd0;
      }
      if (fVar15 <= (float)uVar6) {
        if (DAT_1409bebd0 <= fVar2) {
          uVar6 = CONCAT44(fVar14,fVar2);
        }
        else {
          uVar6 = (ulonglong)(uint)DAT_1409bebd0;
        }
      }
      goto LAB_140648a53;
    }
    fVar2 = fVar14 - DAT_140a224f0;
    fVar15 = fVar2;
    if (fVar2 < DAT_14097eec4) {
      fVar15 = DAT_14097eec4;
    }
    if (fVar15 <= (float)uVar6) {
      if (DAT_14097eec4 <= fVar2) {
        uVar6 = CONCAT44(fVar14,fVar2);
      }
      else {
        uVar6 = (ulonglong)(uint)DAT_14097eec4;
      }
    }
LAB_140648a83:
    fVar15 = DAT_140a56258;
  }
  if ((float)uVar6 <= fVar15 + fVar5) {
    if (param_2 == 0) {
      uVar6 = (ulonglong)(uint)(DAT_140a56258 + fVar5);
    }
    else {
      uVar6 = (ulonglong)(uint)(DAT_1409aaff4 + fVar5);
    }
  }
LAB_140648d82:
  if ((DAT_140987428 < fVar4) && ((float)uVar6 <= fVar4)) {
    uVar6 = param_3;
  }
  return uVar6;
}

