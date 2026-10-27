
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140643120(longlong param_1)

{
  float fVar1;
  float fVar2;
  float fVar3;
  float *pfVar4;
  int iVar5;
  undefined8 *puVar6;
  longlong lVar7;
  int iVar8;
  int iVar9;
  float fVar10;
  double dVar11;
  double dVar12;
  
  iVar5 = 0;
  iVar9 = *(int *)(param_1 + 0x298) - *(int *)(param_1 + 0x29c);
  iVar8 = 1;
  dVar12 = 0.0;
  *(undefined4 *)(param_1 + 0x248) = 100;
  *(undefined4 *)(param_1 + 0x6c0) = 1;
  *(undefined4 *)(param_1 + 0x6c4) = 1;
  *(undefined8 *)(param_1 + 0x6a8) = 0;
  fVar3 = DAT_140987428;
  fVar2 = DAT_14097f0b4;
  fVar1 = DAT_14097f0b0;
  if (0 < *(int *)(param_1 + 0x2b0)) {
    pfVar4 = (float *)(*(longlong *)(param_1 + 0x2a8) + 8);
    do {
      if (fVar3 <= *pfVar4) {
        fVar10 = (*pfVar4 * fVar2 + fVar1) / (float)*(int *)(param_1 + 0x6c0);
        dVar11 = (double)fVar10;
        if ((double)*(int *)(param_1 + 0x6ac) < dVar11) {
          *(int *)(param_1 + 0x6ac) = (int)fVar10;
          dVar12 = dVar11;
        }
      }
      iVar5 = iVar5 + 1;
      pfVar4 = pfVar4 + 8;
    } while (iVar5 < *(int *)(param_1 + 0x2b0));
  }
  iVar5 = *(int *)(param_1 + 0x6ac) + 1;
  if (iVar5 < iVar9) {
    dVar12 = dVar12 * _DAT_1409a92f0;
    dVar11 = _DAT_1409a92f0 * 0.0;
    *(undefined4 *)(param_1 + 0x248) = 1000;
    *(int *)(param_1 + 0x6ac) = (int)dVar12;
    *(int *)(param_1 + 0x6a8) = (int)dVar11;
    iVar5 = ((int)dVar12 - (int)dVar11) + 1;
  }
  if (1000 < iVar5) {
    iVar5 = (iVar5 + 999) / 1000;
    *(int *)(param_1 + 0x6c0) = iVar5;
    *(int *)(param_1 + 0x6a8) = *(int *)(param_1 + 0x6a8) / iVar5;
    *(int *)(param_1 + 0x6ac) = *(int *)(param_1 + 0x6ac) / iVar5;
  }
  if (1000 < iVar9) {
    do {
      iVar8 = iVar8 + 1;
    } while (1000 < iVar9 / iVar8);
    *(int *)(param_1 + 0x6c4) = iVar8;
  }
  puVar6 = (undefined8 *)(param_1 + 0x318);
  lVar7 = 0x32;
  do {
    memset((void *)*puVar6,0,8000);
    puVar6 = puVar6 + 1;
    lVar7 = lVar7 + -1;
  } while (lVar7 != 0);
  memset(*(void **)(param_1 + 0x4a8),0,8000);
  memset((void *)(param_1 + 0x2b4),0,100);
  lVar7 = 6;
  puVar6 = (undefined8 *)(param_1 + 0x4bc);
  do {
    memset((void *)puVar6[1],0,8000);
    memset((void *)*puVar6,0,8000);
    puVar6[2] = 0;
    memset((void *)puVar6[0x16],0,8000);
    memset((void *)puVar6[0x15],0,8000);
    puVar6[0x17] = 0;
    puVar6 = (undefined8 *)((longlong)puVar6 + 0x1c);
    lVar7 = lVar7 + -1;
  } while (lVar7 != 0);
  return;
}

