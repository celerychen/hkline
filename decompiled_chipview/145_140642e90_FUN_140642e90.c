
void FUN_140642e90(longlong param_1,undefined8 param_2)

{
  double dVar1;
  double dVar2;
  float fVar3;
  double dVar4;
  int iVar5;
  undefined4 uVar6;
  int iVar7;
  longlong lVar8;
  int iVar9;
  int iVar10;
  int iVar11;
  float fVar12;
  double dVar13;
  
  dVar4 = DAT_1409a9478;
  fVar3 = DAT_140987428;
  if (((0x13 < *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc)) &&
      (*(int *)(param_1 + 0x6f8) != 0)) && (0 < *(int *)(param_1 + 0x6fc))) {
    dVar2 = 0.0;
    iVar11 = (*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8)) + -2;
    iVar10 = 0;
    lVar8 = 0;
    iVar5 = (*(int *)(param_1 + 0x298) - *(int *)(param_1 + 0x29c)) / *(int *)(param_1 + 0x6c4) + 2;
    if (0 < iVar5) {
      do {
        dVar13 = (double)iVar10 * *(double *)(param_1 + 0x720) + *(double *)(param_1 + 0x6b8);
        fVar12 = (float)*(double *)(*(longlong *)(param_1 + 0x4b0) + lVar8 * 8);
        iVar9 = (int)((double)*(int *)(param_1 + 0x298) -
                     (dVar13 - *(double *)(param_1 + 0x6b8)) * *(double *)(param_1 + 0x718));
        if (fVar3 <= fVar12) {
          iVar7 = (int)(short)(int)((double)((float)iVar11 * fVar12) / *(double *)(param_1 + 0x290))
          ;
          uVar6 = DAT_140dad204;
          if (iVar9 <= *(int *)(param_1 + 0x704)) {
            uVar6 = DAT_140dad200;
          }
          FUN_1403375f0(&DAT_1410f4580,param_2,0,iVar9,iVar7,iVar9,uVar6,0,1);
          dVar1 = dVar2 + dVar4;
          dVar2 = dVar13;
          if ((dVar1 < (double)*(float *)(param_1 + 0x728)) &&
             ((double)*(float *)(param_1 + 0x728) < dVar13 + dVar4)) {
            FUN_1403375f0(&DAT_1410f4580,param_2,0,iVar9,iVar7,iVar9,DAT_140dad1e0,0,1);
          }
        }
        lVar8 = lVar8 + 1;
        iVar10 = iVar10 + 1;
      } while (lVar8 < iVar5);
    }
    if (*(int *)(param_1 + 0x700) < *(int *)(param_1 + 0x298)) {
      FUN_1403375f0(&DAT_1410f4580,param_2,0,*(undefined4 *)(param_1 + 0x700),iVar11,
                    *(undefined4 *)(param_1 + 0x700),DAT_140dad294,0,1);
    }
  }
  return;
}

