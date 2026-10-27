
void FUN_140643390(longlong param_1)

{
  float *pfVar1;
  longlong lVar2;
  double dVar3;
  float fVar4;
  double dVar5;
  int iVar6;
  uint uVar7;
  longlong lVar8;
  ulonglong uVar9;
  undefined8 *puVar10;
  int *piVar11;
  int iVar12;
  longlong lVar13;
  int iVar14;
  int iVar15;
  double dVar16;
  
  dVar5 = DAT_140a95f30;
  iVar6 = 0;
  puVar10 = (undefined8 *)(param_1 + 0x56c);
  iVar12 = 0;
  lVar8 = 6;
  do {
    memset((void *)puVar10[-1],0,8000);
    memset((void *)*puVar10,0,8000);
    memset((void *)puVar10[-0x16],0,8000);
    memset((void *)puVar10[-0x15],0,8000);
    iVar14 = *(int *)((longlong)puVar10 + -0xc);
    if (iVar12 < iVar14) {
      iVar12 = iVar14;
    }
    if (iVar12 < *(int *)((longlong)puVar10 + -0xb4)) {
      iVar12 = *(int *)((longlong)puVar10 + -0xb4);
    }
    if (0 < *(int *)(param_1 + 0x6fc) - iVar14) {
      memcpy((void *)puVar10[-1],*(void **)(param_1 + 0x4a8),8000);
    }
    fVar4 = DAT_140987428;
    puVar10 = (undefined8 *)((longlong)puVar10 + 0x1c);
    lVar8 = lVar8 + -1;
  } while (lVar8 != 0);
  iVar14 = *(int *)(param_1 + 0x6fc);
  uVar9 = (ulonglong)iVar14;
  if (iVar14 - iVar12 < iVar14) {
    lVar8 = uVar9 << 5;
    dVar3 = dVar5;
    do {
      if ((int)uVar9 < 1) {
        return;
      }
      lVar2 = *(longlong *)(param_1 + 0x2a8);
      pfVar1 = (float *)(lVar8 + 0xc + lVar2);
      if ((fVar4 < *pfVar1 || fVar4 == *pfVar1) &&
         (pfVar1 = (float *)(lVar8 + 8 + lVar2), fVar4 < *pfVar1 || fVar4 == *pfVar1)) {
        piVar11 = (int *)(param_1 + 0x560);
        lVar13 = 6;
        iVar15 = (int)(((float)*(int *)(param_1 + 0x248) * *(float *)(lVar8 + 8 + lVar2)) /
                       (float)*(int *)(param_1 + 0x6c0) - (float)*(int *)(param_1 + 0x6a8));
        iVar14 = (int)(((float)*(int *)(param_1 + 0x248) * *(float *)(lVar8 + 0xc + lVar2)) /
                       (float)*(int *)(param_1 + 0x6c0) - (float)*(int *)(param_1 + 0x6a8));
        do {
          if ((0 < *(int *)(param_1 + 0x6fc) - *piVar11) && (iVar6 < *piVar11)) {
            dVar16 = (double)FUN_1406420c0(param_1,uVar9 & 0xffffffff);
            FUN_140642120(param_1,*(undefined8 *)(piVar11 + 1),dVar16 * dVar3,iVar15,iVar14);
          }
          if ((0 < *(int *)(param_1 + 0x6fc) - piVar11[-0x2a]) && (iVar6 < piVar11[-0x2a])) {
            dVar16 = (double)FUN_1406420c0(param_1,uVar9 & 0xffffffff);
            FUN_140642550(param_1,*(undefined8 *)(piVar11 + -0x29),dVar16 * dVar3,iVar15,iVar14);
          }
          piVar11 = piVar11 + 7;
          lVar13 = lVar13 + -1;
        } while (lVar13 != 0);
        dVar16 = (double)FUN_140642960(param_1,uVar9 & 0xffffffff);
        dVar3 = dVar3 * (dVar5 - dVar16);
      }
      uVar7 = (int)uVar9 - 1;
      uVar9 = (ulonglong)uVar7;
      lVar8 = lVar8 + -0x20;
      iVar6 = iVar6 + 1;
    } while (*(int *)(param_1 + 0x6fc) - iVar12 < (int)uVar7);
  }
  return;
}

