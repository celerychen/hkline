
void FUN_140648120(longlong param_1)

{
  short sVar1;
  float fVar2;
  int iVar3;
  undefined4 uVar4;
  undefined4 uVar5;
  float fVar6;
  
  uVar5 = 0;
  uVar4 = FUN_140221f20(*(undefined8 *)(param_1 + 0x68),*(undefined4 *)(param_1 + 0x250),1,
                        (*(ushort *)(param_1 + 0x2d8) & 0x6000) == 0x4000,0);
  *(undefined4 *)(param_1 + 0x3c8) = uVar4;
  uVar4 = FUN_140221f20(*(undefined8 *)(param_1 + 0x68),*(undefined4 *)(param_1 + 0x250),0,
                        (*(ushort *)(param_1 + 0x2d8) & 0x6000) == 0x4000,0);
  *(undefined4 *)(param_1 + 0x3d0) = uVar4;
  fVar2 = DAT_14097e61c;
  sVar1 = *(short *)(*(char **)(param_1 + 0x68) + 0x118);
  if (((sVar1 == 0) || (sVar1 == 1)) || (sVar1 == 2)) {
    fVar6 = *(float *)(param_1 + 0x260);
    if (fVar6 < DAT_14097e61c) {
      fVar6 = *(float *)(param_1 + 0x250);
    }
    if (((*(int *)(param_1 + 0xfc) == 6) || (uVar4 = 0, *(int *)(param_1 + 0xfc) == 0x11)) &&
       (uVar4 = uVar5, (*(ushort *)(param_1 + 0x2d8) & 0x6000) == 0x4000)) {
      iVar3 = strncmp(*(char **)(param_1 + 0x68),"519",3);
      if (iVar3 != 0) {
        if ((float)(double)((ulonglong)
                            (double)(*(float *)(param_1 + 0x3c8) -
                                    (float)((double)(int)((double)((float)((double)(int)((double)*(
                                                  float *)(param_1 + 0x250) * DAT_1409bee88 *
                                                  DAT_140a95f20 + DAT_140984aa8 + DAT_14098b338) /
                                                  DAT_140a95f20) + *(float *)(param_1 + 0x250)) *
                                                  DAT_140a95f20 + DAT_140984aa8 + DAT_14098b338) /
                                           DAT_140a95f20)) & DAT_140a95f50) < fVar2) {
          uVar4 = 1;
        }
      }
    }
    uVar5 = FUN_140221f20(*(undefined8 *)(param_1 + 0x68),fVar6,1,0,uVar4);
    *(undefined4 *)(param_1 + 0x3cc) = uVar5;
    uVar5 = FUN_140221f20(*(undefined8 *)(param_1 + 0x68),fVar6,0,0,uVar4);
    *(undefined4 *)(param_1 + 0x3d4) = uVar5;
  }
  return;
}

