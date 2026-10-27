
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_1800290e0(int *param_1,float *param_2)

{
  float fVar1;
  char cVar2;
  short sVar3;
  uint uVar4;
  int iVar5;
  int iVar6;
  int iVar7;
  int iVar8;
  longlong lVar9;
  ulonglong uVar10;
  int *piVar11;
  ulonglong uVar12;
  ulonglong uVar13;
  int *piVar14;
  char *pcVar15;
  longlong lVar16;
  char *pcVar17;
  undefined4 *puVar18;
  undefined2 uVar19;
  bool bVar20;
  float fVar21;
  char acStack_fde8 [64776];
  undefined8 uStack_e0;
  undefined1 auStack_d8 [32];
  char *local_b8;
  undefined2 local_b0;
  undefined1 local_a8;
  longlong local_98;
  uint local_90;
  undefined4 local_88;
  undefined2 local_84;
  undefined1 local_82;
  undefined4 local_78;
  undefined2 local_74;
  undefined1 local_72;
  ulonglong local_68;
  longlong local_60;
  char local_58 [24];
  ulonglong local_40;
  
  local_40 = DAT_1803397c8 ^ (ulonglong)auStack_d8;
  sVar3 = *(short *)((longlong)param_1 + 0xfda7);
  if ((((sVar3 != 0x2f) && (sVar3 != 0x1c)) && (sVar3 != 0x1d)) &&
     ((sVar3 != 0x1e && (sVar3 != 0x42)))) {
    uVar13 = 0;
    uVar19 = 0xffff;
    local_90 = 0;
    if (sVar3 == 0) {
      pcVar17 = "399001";
    }
    else {
      pcVar17 = "999999";
      if (sVar3 == 2) {
        pcVar17 = "899050";
      }
    }
    if (sVar3 == 0) {
      lVar9 = 7;
      bVar20 = true;
      piVar11 = param_1 + 0x3f64;
      pcVar15 = "399006";
      do {
        if (lVar9 == 0) break;
        lVar9 = lVar9 + -1;
        bVar20 = (char)*piVar11 == *pcVar15;
        piVar11 = (int *)((longlong)piVar11 + 1);
        pcVar15 = pcVar15 + 1;
      } while (bVar20);
      if (bVar20) {
        pcVar17 = "399006";
        goto LAB_18002924d;
      }
    }
    if (sVar3 == 1) {
      lVar9 = 7;
      bVar20 = true;
      piVar11 = param_1 + 0x3f64;
      pcVar15 = "000688";
      do {
        if (lVar9 == 0) break;
        lVar9 = lVar9 + -1;
        bVar20 = (char)*piVar11 == *pcVar15;
        piVar11 = (int *)((longlong)piVar11 + 1);
        pcVar15 = pcVar15 + 1;
      } while (bVar20);
      if (bVar20) {
        pcVar17 = "000688";
        goto LAB_18002924d;
      }
    }
    if (((sVar3 == 0) && ((char)param_1[0x3f64] == '3')) &&
       (*(char *)((longlong)param_1 + 0xfd91) != '9')) {
      pcVar17 = "399006";
    }
    else if (((sVar3 == 1) && ((char)param_1[0x3f64] == '6')) &&
            ((*(char *)((longlong)param_1 + 0xfd91) == '8' &&
             ((*(char *)((longlong)param_1 + 0xfd92) == '8' ||
              (*(char *)((longlong)param_1 + 0xfd92) == '9')))))) {
      pcVar17 = "000688";
    }
    else if ((sVar3 == 0x1b) ||
            ((((sVar3 == 0x1f || (sVar3 == 0x30)) || (sVar3 == 0x31)) || (sVar3 == 0x47)))) {
      uVar19 = 0x1b;
      pcVar17 = "HSI";
    }
LAB_18002924d:
    uStack_e0 = 0x18002925d;
    FUN_180003fb0(param_1,*param_1 * 10);
    local_a8 = 0;
    uStack_e0 = 0x180029289;
    local_b8 = pcVar17;
    local_b0 = uVar19;
    iVar5 = FUN_180011a10(param_1,param_1[1],*(undefined8 *)(param_1 + 0x3e85),*param_1 * 10);
    lVar9 = (longlong)iVar5;
    if (0 < iVar5) {
      uStack_e0 = 0x1800292a5;
      memset(param_2,0,(longlong)*param_1 << 2);
      local_68 = 0;
      if (0 < *param_1) {
        local_98 = 0;
        uVar10 = uVar13;
        uVar12 = uVar13;
        fVar21 = DAT_1800eb6c8;
        local_60 = lVar9;
        do {
          iVar5 = (int)uVar12;
          if ((longlong)uVar13 < lVar9) {
            lVar9 = *(longlong *)(param_1 + 0x3e83);
            lVar16 = *(longlong *)(param_1 + 0x3e85);
            local_78 = *(undefined4 *)(local_98 + lVar9);
            puVar18 = (undefined4 *)(uVar13 * 0x23 + lVar16);
            local_74 = *(undefined2 *)(local_98 + 4 + lVar9);
            local_72 = *(undefined1 *)(local_98 + 6 + lVar9);
            do {
              local_88 = *puVar18;
              local_84 = *(undefined2 *)(puVar18 + 1);
              local_82 = *(undefined1 *)((longlong)puVar18 + 6);
              uStack_e0 = 0x18002934c;
              iVar6 = FUN_1800023f0((longlong)param_1 + 0xfda9,&local_88,&local_78,param_1[1]);
              iVar7 = (int)uVar10;
              if ((iVar6 != 0) ||
                 (*(int *)((longlong)iVar7 * 0x23 + lVar16) ==
                  *(int *)((longlong)iVar5 * 0x23 + *(longlong *)(param_1 + 0x3e83)))) {
                fVar1 = *(float *)(uVar13 * 0x23 + 0x17 + lVar16);
                *param_2 = fVar1;
                if ((fVar1 < fVar21) && (iVar5 != 0)) {
                  *param_2 = param_2[-1];
                }
                local_68 = uVar13 + 1;
                local_90 = iVar7 + 1;
                break;
              }
              uVar13 = uVar13 + 1;
              uVar10 = (ulonglong)(iVar7 + 1);
              puVar18 = (undefined4 *)((longlong)puVar18 + 0x23);
            } while ((longlong)uVar13 < local_60);
            uVar10 = (ulonglong)local_90;
            lVar9 = local_60;
            uVar13 = local_68;
          }
          local_98 = local_98 + 0x23;
          uVar12 = (ulonglong)(iVar5 + 1U);
          param_2 = param_2 + 1;
        } while ((int)(iVar5 + 1U) < *param_1);
      }
    }
    return;
  }
  iVar6 = 0;
  iVar5 = 0;
  if (sVar3 == 0) {
    local_b8 = "399001";
  }
  else {
    local_b8 = "999999";
    if (sVar3 == 2) {
      local_b8 = "899050";
    }
  }
  if (sVar3 == 0) {
    lVar9 = 7;
    bVar20 = true;
    piVar11 = param_1 + 0x3f64;
    pcVar17 = "399006";
    do {
      if (lVar9 == 0) break;
      lVar9 = lVar9 + -1;
      bVar20 = (char)*piVar11 == *pcVar17;
      piVar11 = (int *)((longlong)piVar11 + 1);
      pcVar17 = pcVar17 + 1;
    } while (bVar20);
    if (!bVar20) goto LAB_180029434;
LAB_180029594:
    local_b8 = "399006";
  }
  else {
LAB_180029434:
    if (sVar3 == 1) {
      lVar9 = 7;
      bVar20 = true;
      piVar11 = param_1 + 0x3f64;
      pcVar17 = "000688";
      do {
        if (lVar9 == 0) break;
        lVar9 = lVar9 + -1;
        bVar20 = (char)*piVar11 == *pcVar17;
        piVar11 = (int *)((longlong)piVar11 + 1);
        pcVar17 = pcVar17 + 1;
      } while (bVar20);
      if (!bVar20) goto LAB_18002945d;
      local_b8 = "000688";
      iVar5 = iVar6;
    }
    else {
LAB_18002945d:
      if (((sVar3 == 0) && ((char)param_1[0x3f64] == '3')) &&
         (*(char *)((longlong)param_1 + 0xfd91) != '9')) goto LAB_180029594;
      if ((((sVar3 == 1) && ((char)param_1[0x3f64] == '6')) &&
          (*(char *)((longlong)param_1 + 0xfd91) == '8')) &&
         ((*(char *)((longlong)param_1 + 0xfd92) == '8' ||
          (*(char *)((longlong)param_1 + 0xfd92) == '9')))) {
        local_b8 = "000688";
      }
      else {
        if (((sVar3 == 0x1b) || (sVar3 == 0x1f)) ||
           ((sVar3 == 0x30 || ((sVar3 == 0x31 || (sVar3 == 0x47)))))) {
          uVar19 = 0x1b;
          local_b8 = "HSI";
          iVar5 = iVar6;
          goto LAB_18002959f;
        }
        if (((sVar3 == 0x2f) || (((sVar3 == 0x1c || (sVar3 == 0x1d)) || (sVar3 == 0x1e)))) ||
           (sVar3 == 0x42)) {
          piVar11 = param_1 + 0x3f64;
          uVar13 = 0xffffffffffffffff;
          local_58[0] = '\0';
          local_58[1] = '\0';
          local_58[2] = '\0';
          local_58[3] = '\0';
          local_58[4] = '\0';
          local_58[5] = '\0';
          local_58[6] = '\0';
          local_58[7] = '\0';
          local_58[8] = '\0';
          piVar14 = piVar11;
          do {
            if (uVar13 == 0) break;
            uVar13 = uVar13 - 1;
            iVar5 = *piVar14;
            piVar14 = (int *)((longlong)piVar14 + 1);
          } while ((char)iVar5 != '\0');
          local_58[9] = '\0';
          local_58[10] = '\0';
          local_58[0xb] = '\0';
          local_58[0xc] = '\0';
          local_58[0xd] = '\0';
          local_58[0xe] = '\0';
          local_58[0xf] = '\0';
          local_58[0x10] = '\0';
          local_58[0x11] = '\0';
          local_58[0x12] = '\0';
          local_58[0x13] = '\0';
          local_58[0x14] = '\0';
          local_58[0x15] = '\0';
          local_58[0x16] = '\0';
          iVar5 = iVar6;
          if (~uVar13 != 1) {
            do {
              cVar2 = (char)*piVar11;
              if (('/' < cVar2) && (cVar2 < ':')) break;
              iVar5 = iVar5 + 1;
              *(char *)((longlong)piVar11 + (longlong)(acStack_fde8 + -(longlong)param_1)) = cVar2;
              piVar11 = (int *)((longlong)piVar11 + 1);
            } while ((ulonglong)(longlong)iVar5 < ~uVar13 - 1);
          }
          lVar9 = -1;
          pcVar17 = local_58;
          do {
            pcVar15 = pcVar17;
            if (lVar9 == 0) break;
            lVar9 = lVar9 + -1;
            pcVar15 = pcVar17 + 1;
            cVar2 = *pcVar17;
            pcVar17 = pcVar15;
          } while (cVar2 != '\0');
          local_b8 = local_58;
          *(undefined2 *)(pcVar15 + -1) = DAT_1800eba38;
          pcVar15[1] = DAT_1800eba3a;
        }
      }
    }
  }
  uVar19 = 0xffff;
LAB_18002959f:
  uStack_e0 = 0x1800295af;
  FUN_180003fb0(param_1,*param_1 * 10);
  local_a8 = 0;
  uStack_e0 = 0x1800295da;
  local_b0 = uVar19;
  iVar7 = FUN_180011a10(param_1,param_1[1],*(undefined8 *)(param_1 + 0x3e85),*param_1 * 10);
  uVar13 = (ulonglong)iVar7;
  if (iVar7 < 1) {
    return;
  }
  uStack_e0 = 0x1800295f6;
  memset(param_2,0,(longlong)*param_1 << 2);
  lVar9 = (longlong)iVar5;
  if (*param_1 < 1) {
    return;
  }
  local_98 = 0;
  fVar21 = DAT_1800eb6c8;
  local_68 = uVar13;
  local_60 = lVar9;
  do {
    if (lVar9 < (longlong)uVar13) {
      lVar16 = *(longlong *)(param_1 + 0x3e83);
      local_88 = *(undefined4 *)(lVar16 + local_98);
      puVar18 = (undefined4 *)(lVar9 * 0x23 + *(longlong *)(param_1 + 0x3e85));
      local_84 = *(undefined2 *)(lVar16 + 4 + local_98);
      local_82 = *(undefined1 *)(lVar16 + 6 + local_98);
      lVar16 = lVar9;
      iVar7 = iVar5;
      do {
        local_78 = *puVar18;
        local_74 = *(undefined2 *)(puVar18 + 1);
        local_72 = *(undefined1 *)((longlong)puVar18 + 6);
        uStack_e0 = 0x18002969c;
        iVar8 = FUN_1800023f0((longlong)param_1 + 0xfda9,&local_78,&local_88,param_1[1]);
        uVar13 = local_68;
        if (iVar8 != 0) {
          uVar4 = *(uint *)(lVar16 * 0x23 + 0x17 + *(longlong *)(param_1 + 0x3e85));
LAB_180029701:
          *param_2 = (float)uVar4;
          if (((float)uVar4 < fVar21) && (iVar6 != 0)) {
            *param_2 = param_2[-1];
          }
          local_60 = lVar16 + 1;
          iVar5 = iVar7 + 1;
          lVar9 = local_60;
          break;
        }
        if (*(int *)((longlong)iVar7 * 0x23 + *(longlong *)(param_1 + 0x3e85)) ==
            *(int *)((longlong)iVar6 * 0x23 + *(longlong *)(param_1 + 0x3e83))) {
          uVar4 = *(uint *)(lVar16 * 0x23 + 0x17 + *(longlong *)(param_1 + 0x3e85));
          goto LAB_180029701;
        }
        lVar16 = lVar16 + 1;
        iVar7 = iVar7 + 1;
        puVar18 = (undefined4 *)((longlong)puVar18 + 0x23);
        lVar9 = local_60;
      } while (lVar16 < (longlong)local_68);
    }
    local_98 = local_98 + 0x23;
    iVar6 = iVar6 + 1;
    param_2 = param_2 + 1;
    if (*param_1 <= iVar6) {
      return;
    }
  } while( true );
}

