
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140644570(longlong param_1,CDC *param_2)

{
  short sVar1;
  undefined8 uVar2;
  undefined8 *puVar3;
  int iVar4;
  tagRECT *ptVar5;
  int iVar6;
  longlong lVar7;
  int iVar8;
  short sVar9;
  short sVar10;
  short sVar11;
  ulong *puVar12;
  double dVar13;
  undefined1 auStack_528 [32];
  LONG local_508;
  int local_500;
  undefined8 local_4f8;
  char *local_4f0;
  char *local_4e8;
  double local_4e0;
  undefined8 local_4d8;
  undefined1 local_4c8 [8];
  undefined1 local_4c0 [8];
  tagRECT local_4b8 [6];
  char local_458 [1024];
  ulonglong local_58;
  
  dVar13 = DAT_140984ab0;
  local_58 = DAT_140c095f0 ^ (ulonglong)auStack_528;
  if ((0x13f < *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc)) &&
     (0xb3 < *(int *)(param_1 + 0x10) - *(int *)(param_1 + 8))) {
    sVar10 = *(short *)(param_1 + 0x14) - *(short *)(param_1 + 0xc);
    ptVar5 = local_4b8;
    sVar11 = sVar10 + -0x69;
    puVar12 = &DAT_140bfe798;
    puVar3 = (undefined8 *)(param_1 + 0x608);
    sVar9 = 0;
    do {
      iVar4 = *(int *)(param_1 + 0x10) - *(int *)(param_1 + 8);
      ptVar5->left = iVar4 + -0x82;
      ptVar5->right = iVar4 + -4;
      iVar4 = (int)sVar11 + sVar9 * -0x11;
      ptVar5->bottom = iVar4;
      sVar1 = *(short *)(param_1 + 0x710);
      ptVar5->top = iVar4 + -0x11;
      if (sVar1 == 1) {
        lVar7 = (longlong)(5 - sVar9);
        if (**(int **)(param_1 + 0x638 + lVar7 * 8) != 0) {
          CDC::FillSolidRect(param_2,ptVar5,(&DAT_140bfe780)[lVar7]);
          sprintf(local_458,&DAT_140a55ed8);
          local_4e8 = local_458;
          local_4f0 = "%s";
          local_4f8 = 0;
          local_500 = DAT_140dad270;
          local_508 = ptVar5->top;
          FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,ptVar5->left + 6);
        }
      }
      else if ((sVar1 == 2) && (*(int *)*puVar3 != 0)) {
        CDC::FillSolidRect(param_2,ptVar5,*puVar12);
        sprintf(local_458,&DAT_140a55ef0);
        local_4e8 = local_458;
        local_4f0 = "%s";
        local_4f8 = 0;
        local_500 = DAT_140dad270;
        local_508 = ptVar5->top;
        FUN_140337f70(&DAT_1410f4580,local_4c0,param_2,ptVar5->left + 6);
      }
      sVar9 = sVar9 + 1;
      puVar3 = puVar3 + 1;
      puVar12 = puVar12 + 1;
      ptVar5 = ptVar5 + 1;
    } while (sVar9 < 6);
    iVar4 = FUN_14020ac00((longlong)*(int *)(param_1 + 0x6fc) * 0x20 +
                          *(longlong *)(param_1 + 0x2a8),_DAT_140da021c);
    local_508 = (iVar4 % 10000) % 100;
    sprintf(local_458,"%04d/%02d/%02d");
    local_4f0 = &DAT_140a55ec8;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    local_508 = (int)sVar11;
    puVar3 = (undefined8 *)FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
    local_4e8 = local_458;
    local_4f0 = "%s";
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    local_508 = (int)sVar11;
    FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,(int)*puVar3 + 10);
    local_4f0 = &DAT_140a55eb8;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    iVar6 = (int)(short)(sVar10 + -0x58);
    local_508 = iVar6;
    puVar3 = (undefined8 *)FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
    local_4e8._0_4_ = 1;
    local_4f0 = (char *)((ulonglong)local_4f0 & 0xffffffff00000000);
    local_4f8._0_4_ = DAT_140dad200;
    local_508 = (*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8)) + -8;
    iVar4 = (int)*puVar3;
    iVar8 = iVar4 + 10;
    local_500 = iVar6 + 0x10;
    FUN_140337780(&DAT_1410f4580,param_2,iVar8,iVar6);
    local_4e8 = (char *)CONCAT44(local_4e8._4_4_,1);
    local_4f0 = (char *)((ulonglong)local_4f0 & 0xffffffff00000000);
    local_4f8 = CONCAT44(local_4f8._4_4_,DAT_140dad204);
    local_508 = (LONG)((double)(((*(int *)(param_1 + 0x10) - iVar4) - *(int *)(param_1 + 8)) + -0x12
                               ) * *(double *)(param_1 + 0x6cc) + (double)iVar8);
    local_500 = iVar6 + 0x10;
    FUN_140337780(&DAT_1410f4580,param_2,iVar8,iVar6);
    local_4e8 = (char *)(*(double *)(param_1 + 0x6cc) * dVar13);
    local_4f0 = "%3.1f%%";
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    local_508 = iVar6;
    FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,
                  ((*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8)) + 2 + iVar4) / 2 + -0xe);
    local_4e8 = (char *)(double)DAT_140da0234;
    local_4f0 = &DAT_140a55ea0;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    local_508 = (int)(short)(sVar10 + -0x47);
    puVar3 = (undefined8 *)FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
    uVar2 = *puVar3;
    dVar13 = (double)FUN_140643e20(param_1);
    if (DAT_14097e61c < (float)dVar13) {
      local_4e8 = (char *)(double)((float)dVar13 * DAT_14097f0b4);
      local_4f0 = "%.1f%%";
      local_4f8 = 0;
      local_500 = DAT_140dad294;
      local_508 = (int)(short)(sVar10 + -0x47);
      FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,(int)uVar2 + 10);
    }
    local_508 = (LONG)(short)(sVar10 + -0x36);
    local_4e8 = (char *)(double)*(float *)(param_1 + 0x728);
    local_4f0 = &DAT_140a55e88;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
    local_4d8 = *(undefined8 *)(param_1 + 0x6e0);
    local_508 = (LONG)(short)(sVar10 + -0x25);
    local_4e0 = (double)*(float *)(param_1 + 0x6dc);
    local_4e8 = (char *)(double)*(float *)(param_1 + 0x6d8);
    local_4f0 = &DAT_140a55e68;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
    local_4d8 = *(undefined8 *)(param_1 + 0x6f0);
    local_508 = (LONG)(short)(sVar10 + -0x14);
    local_4e0 = (double)*(float *)(param_1 + 0x6ec);
    local_4e8 = (char *)(double)*(float *)(param_1 + 0x6e8);
    local_4f0 = &DAT_140a55e48;
    local_4f8 = 0;
    local_500 = DAT_140dad294;
    FUN_140337f70(&DAT_1410f4580,local_4c8,param_2,4);
  }
  return;
}

