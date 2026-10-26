
int FUN_1800a08a0(longlong param_1,byte *param_2)

{
  byte bVar1;
  short sVar2;
  uint *puVar3;
  void *pvVar4;
  undefined8 *puVar5;
  longlong lVar6;
  longlong lVar7;
  ulonglong uVar8;
  short *psVar9;
  byte *pbVar10;
  longlong *plVar11;
  uint uVar12;
  int iVar13;
  undefined8 local_res10;
  int local_res18;
  ulonglong local_res20;
  
  bVar1 = *param_2;
  if ((((4 < bVar1) || (sVar2 = *(short *)(param_2 + 1), sVar2 < 0)) || (4999 < sVar2)) ||
     ((DAT_180435c20 == 3 &&
      ((*(byte *)((&DAT_1804345e8)[bVar1] + 0x13dc + (longlong)sVar2 * 0x13e0) & 8) != 0)))) {
    return 0;
  }
  local_res10 = (longlong)sVar2;
  uVar12 = *(uint *)((&DAT_1804345e8)[bVar1] + 0x13dc + local_res10 * 0x13e0);
  if ((uVar12 & 8) == 0) {
    iVar13 = 0;
    local_res20 = 0;
    local_res18 = 1;
    lVar6 = (longlong)DAT_180339ed8 - (longlong)DAT_180339ed0 >> 0x3f;
    lVar7 = ((longlong)DAT_180339ed8 - (longlong)DAT_180339ed0) / 3 + lVar6;
    pbVar10 = DAT_180339ed0;
    if (lVar7 != lVar6) {
      do {
        if ((*pbVar10 == bVar1) && (*(short *)(pbVar10 + 1) == sVar2)) {
          return 0;
        }
        iVar13 = iVar13 + 1;
        pbVar10 = pbVar10 + 3;
      } while ((ulonglong)(longlong)iVar13 < (ulonglong)(lVar7 - lVar6));
    }
    if (((&DAT_180339ef0)[((ulonglong)bVar1 * 0x1389 + local_res10) * 0x21] == '\0') &&
       ((uVar12 >> 10 & 1) != 0)) {
      puVar3 = *(uint **)((&DAT_1804345e8)[bVar1] + 0x13cc + local_res10 * 0x13e0);
      if (puVar3 == (uint *)0x0) goto LAB_1800a09ec;
      uVar8 = (ulonglong)*puVar3;
      local_res10._3_5_ = (uint5)(sVar2 >> 0xf);
      local_res10 = (ulonglong)local_res10._3_5_ << 0x18;
      if (uVar8 != 0) {
        psVar9 = (short *)((longlong)puVar3 + 0x19);
        do {
          sVar2 = *(short *)((longlong)psVar9 + -3);
          local_res10 = CONCAT71(local_res10._1_7_,0xff);
          if (sVar2 == 6) {
            local_res10 = (ulonglong)local_res10._1_7_ << 8;
LAB_1800a0a49:
            local_res10._0_3_ = CONCAT21(*psVar9 + -30000,(undefined1)local_res10);
            FUN_18009d9d0((longlong)&DAT_180339ef1 +
                          ((ulonglong)*param_2 * 0x1389 + (longlong)*(short *)(param_2 + 1)) * 0x21,
                          &local_res10);
          }
          else {
            if (sVar2 == 7) {
              local_res10 = CONCAT71(local_res10._1_7_,1);
              goto LAB_1800a0a49;
            }
            if (sVar2 == 8) {
              local_res10 = CONCAT71(local_res10._1_7_,2);
              goto LAB_1800a0a49;
            }
          }
          psVar9 = psVar9 + 0x20;
          uVar8 = uVar8 - 1;
        } while (uVar8 != 0);
      }
      (&DAT_180339ef0)[((ulonglong)*param_2 * 0x1389 + (longlong)*(short *)(param_2 + 1)) * 0x21] =
           1;
    }
    if ((&DAT_180339ef0)[((ulonglong)*param_2 * 0x1389 + (longlong)*(short *)(param_2 + 1)) * 0x21]
        == '\0') {
      pvVar4 = operator_new(0x1521f2);
      if (pvVar4 == (void *)0x0) {
        puVar5 = (undefined8 *)0x0;
      }
      else {
        puVar5 = (undefined8 *)FUN_18009b120(pvVar4);
      }
      FUN_1800a5d20((longlong)*(short *)(param_2 + 1) * 0x13e0 + (&DAT_1804345e8)[*param_2]);
      iVar13 = FUN_18009e090(puVar5,(longlong)*(short *)(param_2 + 1) * 0x13e0 +
                                    (&DAT_1804345e8)[*param_2]);
      if (iVar13 == 0) {
        FUN_1800a5f10((longlong)*(short *)(param_2 + 1) * 0x13e0 + (&DAT_1804345e8)[*param_2]);
        iVar13 = 0;
      }
      else {
        FUN_1800a5f10((longlong)*(short *)(param_2 + 1) * 0x13e0 + (&DAT_1804345e8)[*param_2]);
        iVar13 = local_res18;
      }
    }
    else {
      FUN_18009d9d0(&DAT_180339ed0,param_2);
      lVar6 = ((ulonglong)*param_2 * 0x1389 + (longlong)*(short *)(param_2 + 1)) * 0x21;
      plVar11 = (longlong *)((longlong)&DAT_180339ef1 + lVar6);
      lVar7 = *(longlong *)((longlong)&DAT_180339ef9 + lVar6) - *plVar11;
      lVar6 = lVar7 >> 0x3f;
      iVar13 = local_res18;
      if (lVar7 / 3 + lVar6 != lVar6) {
        lVar6 = 0;
        do {
          local_res10._0_3_ =
               CONCAT12(*(undefined1 *)(lVar6 + 2 + *plVar11),*(undefined2 *)(lVar6 + *plVar11));
          iVar13 = FUN_1800a08a0(param_1,&local_res10);
          if (iVar13 == 0) break;
          uVar12 = (int)local_res20 + 1;
          local_res20 = (ulonglong)uVar12;
          lVar6 = lVar6 + 3;
          lVar7 = ((ulonglong)*param_2 * 0x1389 + (longlong)*(short *)(param_2 + 1)) * 0x21;
          plVar11 = (longlong *)((longlong)&DAT_180339ef1 + lVar7);
        } while ((ulonglong)(longlong)(int)uVar12 <
                 (ulonglong)((*(longlong *)((longlong)&DAT_180339ef9 + lVar7) - *plVar11) / 3));
      }
      puVar5 = (undefined8 *)0x0;
      if (DAT_180339ed0 != DAT_180339ed8) {
        DAT_180339ed8 = DAT_180339ed8 + -3;
      }
    }
    if ((*(uint *)((&DAT_1804345e8)[*param_2] + 0x13dc + (longlong)*(short *)(param_2 + 1) * 0x13e0)
        & 0x100) != 0) {
      puVar3 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
      *puVar3 = *puVar3 | 0x100;
    }
    if ((*(uint *)((&DAT_1804345e8)[*param_2] + 0x13dc + (longlong)*(short *)(param_2 + 1) * 0x13e0)
        & 0x80000) != 0) {
      puVar3 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
      *puVar3 = *puVar3 | 0x80000;
    }
    if (puVar5 != (undefined8 *)0x0) {
      (**(code **)*puVar5)(puVar5,1);
    }
  }
  else {
LAB_1800a09ec:
    iVar13 = 1;
  }
  return iVar13;
}

