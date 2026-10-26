
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

ulonglong FUN_1800a0d30(longlong param_1)

{
  uint *puVar1;
  short *_Dst;
  byte bVar2;
  undefined8 *puVar3;
  int3 *piVar4;
  int3 *piVar5;
  code *pcVar6;
  char cVar7;
  int iVar8;
  int iVar9;
  ulonglong uVar10;
  char *pcVar11;
  longlong lVar12;
  char *pcVar13;
  ulonglong uVar14;
  short sVar15;
  short sVar16;
  ushort uVar17;
  uint uVar18;
  longlong lVar19;
  short sVar20;
  longlong lVar21;
  ulonglong *puVar22;
  undefined1 auStack_178 [32];
  short local_158;
  int local_154;
  uint local_150;
  int3 local_14c;
  undefined2 local_148;
  undefined1 local_146;
  char local_138 [8];
  undefined8 local_130;
  char local_128;
  undefined8 local_127;
  undefined4 local_11f;
  undefined2 local_11b;
  undefined1 local_119;
  char local_118 [112];
  char local_a8 [112];
  ulonglong local_38;
  
  local_38 = DAT_1803397c8 ^ (ulonglong)auStack_178;
  iVar8 = 1;
  local_150 = 1;
  local_154 = 0;
  local_138[0] = '\0';
  local_138[1] = '\0';
  local_138[2] = '\0';
  local_138[3] = '\0';
  local_138[4] = '\0';
  local_138[5] = '\0';
  local_138[6] = '\0';
  local_138[7] = '\0';
  local_130 = 0;
  uVar10 = FUN_18009b180();
  if ((int)uVar10 == 0) {
    return uVar10;
  }
  bVar2 = *(byte *)(*(short **)(param_1 + 0x14a796) + 1);
  puVar22 = (ulonglong *)0x0;
  if (((bVar2 < 5) && (sVar20 = **(short **)(param_1 + 0x14a796), -1 < sVar20)) &&
     (puVar22 = (ulonglong *)0x0, sVar20 < 5000)) {
    puVar22 = (ulonglong *)
              ((longlong)&DAT_180339ef1 + ((ulonglong)bVar2 * 0x1389 + (longlong)sVar20) * 0x21);
  }
  local_158 = 0;
  uVar18 = 1;
  if (0 < *(short *)(param_1 + 0x14a790)) {
    do {
      sVar20 = local_158;
      lVar19 = (longlong)local_158;
      lVar21 = lVar19 * 0x20;
      pcVar11 = (char *)(lVar21 + 0x20 + param_1);
      lVar12 = -(longlong)pcVar11;
      do {
        cVar7 = *pcVar11;
        pcVar11 = pcVar11 + 1;
        pcVar11[(longlong)(&stack0xfffffffffffffec7 + lVar12)] = cVar7;
      } while (cVar7 != '\0');
      iVar8 = _stricmp("FINANCE",local_138);
      if (iVar8 == 0) {
        local_138[0] = s_FINANCE_7__1800fe338[0];
        local_138[1] = s_FINANCE_7__1800fe338[1];
        local_138[2] = s_FINANCE_7__1800fe338[2];
        local_138[3] = s_FINANCE_7__1800fe338[3];
        local_138[4] = s_FINANCE_7__1800fe338[4];
        local_138[5] = s_FINANCE_7__1800fe338[5];
        local_138[6] = s_FINANCE_7__1800fe338[6];
        local_138[7] = s_FINANCE_7__1800fe338[7];
        local_130._0_3_ = CONCAT12(s_FINANCE_7__1800fe338[10],s_FINANCE_7__1800fe338._8_2_);
      }
      else {
        iVar8 = _stricmp("DYNAINFO",local_138);
        if (iVar8 == 0) {
          local_138[0] = s_DYNAINFO_7__1800fbd60[0];
          local_138[1] = s_DYNAINFO_7__1800fbd60[1];
          local_138[2] = s_DYNAINFO_7__1800fbd60[2];
          local_138[3] = s_DYNAINFO_7__1800fbd60[3];
          local_138[4] = s_DYNAINFO_7__1800fbd60[4];
          local_138[5] = s_DYNAINFO_7__1800fbd60[5];
          local_138[6] = s_DYNAINFO_7__1800fbd60[6];
          local_138[7] = s_DYNAINFO_7__1800fbd60[7];
          local_130 = CONCAT44(local_130._4_4_,s_DYNAINFO_7__1800fbd60._8_4_);
        }
      }
      sVar15 = 0;
      if (0 < DAT_1801433f8) {
        do {
          iVar8 = _stricmp(local_138,&DAT_1801441ab + (longlong)sVar15 * 0x57);
          if ((iVar8 == 0) && ((&DAT_1801441a0)[(longlong)sVar15 * 0x57] != 'd')) {
            *(undefined2 *)(lVar21 + 0x10 + param_1) = 4;
            *(undefined4 *)(lVar21 + 0x13 + param_1) =
                 *(undefined4 *)((longlong)&DAT_1801441a7 + (longlong)sVar15 * 0x57);
            iVar9 = local_154;
            goto LAB_1800a186b;
          }
          sVar15 = sVar15 + 1;
        } while (sVar15 < DAT_1801433f8);
      }
      sVar15 = 0;
      do {
        if ((*(longlong *)((longlong)&DAT_180403640 + (longlong)sVar15 * 0x24) != 0) &&
           (puVar3 = *(undefined8 **)((longlong)&DAT_180403650 + (longlong)sVar15 * 0x24),
           puVar3 != (undefined8 *)0x0)) {
          lVar12 = *(longlong *)((longlong)puVar3 + 0xc);
          while (lVar12 != 0) {
            iVar8 = _stricmp(local_138,(char *)*puVar3);
            if (((iVar8 == 0) && (-1 < *(int *)(puVar3 + 1))) && (*(int *)(puVar3 + 1) < 5)) {
              *(undefined2 *)(lVar21 + 0x10 + param_1) = 4;
              *(int *)(lVar21 + 0x13 + param_1) = *(int *)(puVar3 + 1) + 0x57a;
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x80000;
              iVar9 = local_154;
              goto LAB_1800a186b;
            }
            lVar12 = puVar3[4];
            puVar3 = (undefined8 *)((longlong)puVar3 + 0x14);
          }
        }
        iVar9 = local_154;
        sVar15 = sVar15 + 1;
      } while (sVar15 < 10);
      iVar8 = *(int *)(lVar21 + 0x13 + param_1);
      if (iVar8 == 0x3a) {
        iVar8 = 0;
        local_154 = 1;
        if (sVar20 == 0) {
          local_150 = 0;
          iVar9 = 1;
          iVar8 = 1;
        }
        else {
          sVar15 = 0;
          if (0 < *(short *)(param_1 + 0x14a794)) {
            sVar16 = sVar15;
            do {
              iVar9 = _stricmp((char *)((longlong)sVar16 * 0x13 + 0x100410 + param_1),
                               (char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1));
              if (iVar9 == 0) {
                sprintf((char *)(param_1 + 0x151df0),&DAT_180125358);
                *(undefined4 *)(param_1 + 8) = 1;
                return 0;
              }
              sVar16 = sVar16 + 1;
            } while (sVar16 < *(short *)(param_1 + 0x14a794));
          }
          if (1 < sVar20) {
LAB_1800a19f7:
            pcVar11 = &DAT_180125238;
LAB_1800a19fe:
            sprintf((char *)(param_1 + 0x151df0),pcVar11);
            *(undefined2 *)(param_1 + 0xc) = *(undefined2 *)((longlong)sVar20 * 0x20 + -4 + param_1)
            ;
            *(undefined2 *)(param_1 + 0xe) = *(undefined2 *)((longlong)sVar20 * 0x20 + -2 + param_1)
            ;
            *(undefined4 *)(param_1 + 8) = 1;
            return 0;
          }
          if (0 < DAT_1801433f8) {
            do {
              iVar9 = _stricmp((char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1),
                               &DAT_1801441ab + (longlong)iVar8 * 0x57);
              if (iVar9 == 0) {
                pcVar11 = &DAT_180125338;
                goto LAB_1800a1942;
              }
              iVar8 = iVar8 + 1;
            } while (iVar8 < DAT_1801433f8);
          }
          if (*(char *)(*(longlong *)(param_1 + 0x14a796) + 2) == '\x02') {
            if (0 < DAT_180143048) {
              do {
                iVar8 = _stricmp(s_ENTERLONG_180142fc2 + (longlong)sVar15 * 0x22,
                                 (char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1));
                if (iVar8 == 0) {
                  *(undefined *)(lVar19 * 0x20 + -7 + param_1) =
                       (&DAT_180142fc0)[(longlong)sVar15 * 0x22];
                  break;
                }
                sVar15 = sVar15 + 1;
              } while (sVar15 < DAT_180143048);
            }
            if (sVar15 == DAT_180143048) {
              sprintf((char *)(param_1 + 0x151df0),"%s");
              *(undefined4 *)(param_1 + 8) = 1;
              return 0;
            }
          }
          lVar19 = lVar19 * 0x20;
          iVar8 = FUN_180079900(*(undefined1 *)(lVar19 + param_1));
          if ((iVar8 != 0) &&
             ((*(byte *)(lVar19 + param_1) < 0xa1 || (*(byte *)(lVar19 + param_1) == 0xff)))) {
            pcVar11 = &DAT_180125290;
LAB_1800a1942:
            sprintf((char *)(param_1 + 0x151df0),pcVar11);
            *(undefined2 *)(param_1 + 0xc) = *(undefined2 *)((longlong)sVar20 * 0x20 + -4 + param_1)
            ;
            *(undefined2 *)(param_1 + 0xe) = *(undefined2 *)((longlong)sVar20 * 0x20 + -2 + param_1)
            ;
            *(undefined4 *)(param_1 + 8) = 1;
            return 0;
          }
          *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100420 + param_1) =
               0xc;
          pcVar13 = (char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1);
          pcVar11 = (char *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100410 + param_1);
          do {
            cVar7 = *pcVar13;
            pcVar13 = pcVar13 + 1;
            *pcVar11 = cVar7;
            pcVar11 = pcVar11 + 1;
          } while (cVar7 != '\0');
          *(undefined1 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100422 + param_1) = 0;
          *(undefined2 *)(lVar19 + -0x10 + param_1) = 0xc;
          *(int *)(lVar19 + -0xd + param_1) = (int)*(short *)(param_1 + 0x14a794);
          pcVar11 = (char *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100410 + param_1);
          pcVar13 = (char *)((ulonglong)*(byte *)(*(longlong *)(param_1 + 0x14a796) + 0x889) * 0x1c
                             + 0x88a + *(longlong *)(param_1 + 0x14a796));
          do {
            cVar7 = *pcVar11;
            pcVar11 = pcVar11 + 1;
            *pcVar13 = cVar7;
            pcVar13 = pcVar13 + 1;
          } while (cVar7 != '\0');
          pcVar11 = (char *)(*(longlong *)(param_1 + 0x14a796) + 0x889);
          *pcVar11 = *pcVar11 + '\x01';
          if (100 < *(byte *)(*(longlong *)(param_1 + 0x14a796) + 0x889)) {
            sprintf(local_118,"%s");
            goto LAB_1800a1b69;
          }
          *(short *)(param_1 + 0x14a794) = *(short *)(param_1 + 0x14a794) + 1;
          iVar9 = local_154;
          iVar8 = local_154;
        }
      }
      else if (iVar8 == 0x6c) {
        iVar8 = 0;
        local_154 = 1;
        if (sVar20 == 0) {
          local_150 = 0;
          iVar9 = 1;
          iVar8 = 1;
        }
        else {
          sVar15 = 0;
          if (0 < *(short *)(param_1 + 0x14a794)) {
            do {
              iVar9 = _stricmp((char *)((longlong)sVar15 * 0x13 + 0x100410 + param_1),
                               (char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1));
              if (iVar9 == 0) {
                sprintf((char *)(param_1 + 0x151df0),&DAT_180125278);
                *(undefined4 *)(param_1 + 8) = 1;
                return 0;
              }
              sVar15 = sVar15 + 1;
            } while (sVar15 < *(short *)(param_1 + 0x14a794));
          }
          if (1 < sVar20) goto LAB_1800a19f7;
          if (0 < DAT_1801433f8) {
            do {
              iVar9 = _stricmp((char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1),
                               &DAT_1801441ab + (longlong)iVar8 * 0x57);
              if (iVar9 == 0) {
                pcVar11 = &DAT_180125260;
                goto LAB_1800a19fe;
              }
              iVar8 = iVar8 + 1;
            } while (iVar8 < DAT_1801433f8);
          }
          lVar19 = lVar19 * 0x20;
          iVar8 = FUN_180079900(*(undefined1 *)(lVar19 + param_1));
          if ((iVar8 != 0) &&
             ((*(byte *)(lVar19 + param_1) < 0xa1 || (*(byte *)(lVar19 + param_1) == 0xff)))) {
            pcVar11 = &DAT_180125290;
            goto LAB_1800a19fe;
          }
          *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100420 + param_1) = 2;
          pcVar13 = (char *)(((longlong)(sVar20 + -1) + 1) * 0x20 + param_1);
          pcVar11 = (char *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100410 + param_1);
          do {
            cVar7 = *pcVar13;
            pcVar13 = pcVar13 + 1;
            *pcVar11 = cVar7;
            pcVar11 = pcVar11 + 1;
          } while (cVar7 != '\0');
          *(undefined2 *)(lVar19 + -0x10 + param_1) = 2;
          *(int *)(lVar19 + -0xd + param_1) = (int)*(short *)(param_1 + 0x14a794);
          *(undefined1 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100422 + param_1) = 0;
          *(short *)(param_1 + 0x14a794) = *(short *)(param_1 + 0x14a794) + 1;
          iVar9 = local_154;
          iVar8 = local_154;
        }
      }
      else {
        for (sVar15 = *(short *)(param_1 + 0x14a794) - ((local_154 != 0) + 1); -1 < sVar15;
            sVar15 = sVar15 + -1) {
          iVar8 = _stricmp((char *)((longlong)sVar15 * 0x13 + 0x100410 + param_1),local_138);
          if ((iVar8 == 0) &&
             (((sVar20 == 0 || ((0 < sVar20 && (*(int *)(lVar19 * 0x20 + -0xd + param_1) != 0x22))))
              && (*(int *)(lVar19 * 0x20 + 0x33 + param_1) != 0x28)))) {
            *(undefined2 *)(lVar21 + 0x10 + param_1) = 0xe;
            *(int *)(lVar21 + 0x13 + param_1) = (int)sVar15;
            *(undefined1 *)(lVar21 + 0x12 + param_1) =
                 *(undefined1 *)((longlong)sVar15 * 0x13 + 0x100422 + param_1);
            goto LAB_1800a186b;
          }
        }
        sVar15 = 0;
        lVar12 = -1;
        pcVar11 = local_138;
        do {
          if (lVar12 == 0) break;
          lVar12 = lVar12 + -1;
          cVar7 = *pcVar11;
          pcVar11 = pcVar11 + 1;
        } while (cVar7 != '\0');
        if (0 < (int)(~(uint)lVar12 - 1)) {
          do {
            iVar8 = FUN_180079900();
            if (iVar8 == 0) break;
            lVar12 = -1;
            sVar15 = sVar15 + 1;
            pcVar11 = local_138;
            do {
              if (lVar12 == 0) break;
              lVar12 = lVar12 + -1;
              cVar7 = *pcVar11;
              pcVar11 = pcVar11 + 1;
            } while (cVar7 != '\0');
          } while ((int)sVar15 < (int)(~(uint)lVar12 - 1));
        }
        sVar16 = 0;
        lVar12 = -1;
        pcVar11 = local_138;
        do {
          if (lVar12 == 0) break;
          lVar12 = lVar12 + -1;
          cVar7 = *pcVar11;
          pcVar11 = pcVar11 + 1;
        } while (cVar7 != '\0');
        if (((int)sVar15 == ~(uint)lVar12 - 1) && (*(short *)(lVar21 + 0x10 + param_1) == 0)) {
          *(undefined4 *)(lVar21 + 0x13 + param_1) = 700;
          *(undefined1 *)(lVar21 + 0x12 + param_1) = 0x32;
          *(undefined2 *)(lVar21 + 0x10 + param_1) = 3;
        }
        if (*(char *)(*(longlong *)(param_1 + 0x14a796) + 0x48) != '\0') {
          do {
            iVar8 = _stricmp((char *)((longlong)sVar16 * 0x84 + 0x49 +
                                     *(longlong *)(param_1 + 0x14a796)),local_138);
            if (iVar8 == 0) {
              *(undefined1 *)(lVar21 + 0x12 + param_1) = 0x33;
              *(undefined2 *)(lVar21 + 0x10 + param_1) = 0xd;
              *(int *)(lVar21 + 0x13 + param_1) = (int)sVar16;
              iVar9 = local_154;
              goto LAB_1800a186b;
            }
            sVar16 = sVar16 + 1;
          } while (sVar16 < (short)(ushort)*(byte *)(*(longlong *)(param_1 + 0x14a796) + 0x48));
        }
        sVar15 = local_158;
        _Dst = (short *)(lVar21 + 0x10 + param_1);
        if ((*_Dst == 1) && (*(int *)(lVar21 + 0x13 + param_1) == 0x23)) {
          if (local_158 == 0) {
            *(undefined4 *)(param_1 + 8) = 1;
            sprintf((char *)(param_1 + 0x151df0),"%s");
            *(undefined2 *)(param_1 + 0xc) = *(undefined2 *)(param_1 + 0x1c);
            *(undefined2 *)(param_1 + 0xe) = *(undefined2 *)(param_1 + 0x1e);
            return 0;
          }
          iVar8 = (int)local_158;
          cVar7 = FUN_18009a3d0(((longlong)(iVar8 + 1) + 1) * 0x20 + param_1);
          *(char *)(lVar19 * 0x20 + -9 + param_1) = cVar7;
          if (cVar7 == -1) goto LAB_1800a1b83;
          memmove(_Dst,(void *)(lVar21 + 0x50 + param_1),
                  (longlong)((*(short *)(param_1 + 0x14a790) - iVar8) + -2) << 5);
          *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + -2;
        }
        uVar17 = 0;
        sVar20 = local_158;
        iVar9 = local_154;
        if (0 < DAT_180434610) {
          do {
            iVar8 = _stricmp(local_138,
                             (char *)((longlong)(short)uVar17 * 0x13e0 + 3 + DAT_1804345e8));
            if (iVar8 == 0) {
              pcVar11 = (char *)(((longlong)(sVar15 + 1) + 1) * 0x20 + param_1);
              iVar8 = _stricmp(pcVar11,":");
              if ((iVar8 != 0) && (iVar8 = _stricmp(pcVar11,":="), iVar8 != 0)) {
                local_146 = (undefined1)(uVar17 >> 8);
                local_14c = (uint3)uVar17 << 8;
                *_Dst = 6;
                *(undefined1 *)(lVar21 + 0x18 + param_1) = 0;
                *(int *)(lVar21 + 0x13 + param_1) = (short)uVar17 + 30000;
                local_148 = (undefined2)local_14c;
                iVar8 = FUN_1800a08a0(param_1,&local_148);
                if (iVar8 != 1) {
                  *(undefined4 *)(param_1 + 8) = 1;
                  sprintf(local_a8,"%s");
                  sprintf(local_118,"%s");
                  sprintf((char *)(param_1 + 0x151df0),&DAT_180125060);
                  return 0;
                }
                if (puVar22 != (ulonglong *)0x0) {
                  piVar4 = (int3 *)puVar22[1];
                  piVar5 = (int3 *)*puVar22;
                  uVar10 = ((longlong)piVar4 - (longlong)piVar5) / 3;
                  if (uVar10 != 0) {
                    if ((&local_14c < piVar4) && (piVar5 <= &local_14c)) {
                      if (piVar4 == (int3 *)puVar22[2]) {
                        if (0x5555555555555554 < uVar10) {
                          std::_Xlength_error("vector<T> too long");
                          pcVar6 = (code *)swi(3);
                          uVar10 = (*pcVar6)();
                          return uVar10;
                        }
                        uVar10 = uVar10 + 1;
                        uVar14 = ((longlong)puVar22[2] - (longlong)piVar5) / 3;
                        if (uVar14 < uVar10) {
                          if (0x5555555555555555 - (uVar14 >> 1) < uVar14) {
                            uVar14 = 0;
                          }
                          else {
                            uVar14 = uVar14 + (uVar14 >> 1);
                          }
                          if (uVar14 < uVar10) {
                            uVar14 = uVar10;
                          }
                          FUN_18009d830(puVar22,uVar14);
                        }
                      }
                      FUN_18009c5f0(puVar22 + 3,puVar22[1],
                                    (((longlong)&local_14c - (longlong)piVar5) / 3) * 3 + *puVar22);
                    }
                    else {
                      if (piVar4 == (int3 *)puVar22[2]) {
                        if (0x5555555555555554 < uVar10) {
                          std::_Xlength_error("vector<T> too long");
                          pcVar6 = (code *)swi(3);
                          uVar10 = (*pcVar6)();
                          return uVar10;
                        }
                        uVar10 = uVar10 + 1;
                        uVar14 = ((longlong)puVar22[2] - (longlong)piVar5) / 3;
                        if (uVar14 < uVar10) {
                          if (0x5555555555555555 - (uVar14 >> 1) < uVar14) {
                            uVar14 = 0;
                          }
                          else {
                            uVar14 = uVar14 + (uVar14 >> 1);
                          }
                          if (uVar14 < uVar10) {
                            uVar14 = uVar10;
                          }
                          FUN_18009d830(puVar22,uVar14);
                        }
                      }
                      FUN_18009c5f0(puVar22 + 3,puVar22[1],&local_14c);
                    }
                    puVar22[1] = puVar22[1] + 3;
                  }
                }
              }
            }
            uVar17 = uVar17 + 1;
            sVar20 = local_158;
            iVar9 = local_154;
            sVar15 = local_158;
          } while ((short)uVar17 < DAT_180434610);
        }
LAB_1800a186b:
        iVar8 = 1;
      }
      local_158 = sVar20 + 1;
    } while (local_158 < *(short *)(param_1 + 0x14a790));
    uVar18 = local_150;
    if (iVar9 != 0) goto LAB_1800a1ca0;
  }
  lVar12 = *(longlong *)(param_1 + 0x14a796);
  if (*(char *)(lVar12 + 2) == '\x02') {
    *(int *)(param_1 + 8) = iVar8;
    sprintf((char *)(param_1 + 0x151df0),"%s");
    return 0;
  }
  pcVar11 = (char *)((ulonglong)*(byte *)(lVar12 + 0x889) * 0x1c + 0x88a + lVar12);
  lVar12 = -1;
  pcVar13 = pcVar11;
  do {
    if (lVar12 == 0) break;
    lVar12 = lVar12 + -1;
    cVar7 = *pcVar13;
    pcVar13 = pcVar13 + 1;
  } while (cVar7 != '\0');
  if (lVar12 == -2) {
    *pcVar11 = '\0';
  }
  pcVar11 = (char *)(*(longlong *)(param_1 + 0x14a796) + 0x889);
  *pcVar11 = *pcVar11 + '\x01';
  if (100 < *(byte *)(*(longlong *)(param_1 + 0x14a796) + 0x889)) {
    sprintf(local_a8,"%s");
LAB_1800a1b69:
    sprintf((char *)(param_1 + 0x151df0),&DAT_180124b20);
LAB_1800a1b83:
    *(undefined4 *)(param_1 + 8) = 1;
    return 0;
  }
  local_127 = 0;
  local_11f = 0;
  local_11b = 0;
  local_119 = 0;
  s___AVSuperAnaly___1803330c0._20_4_ = s___AVSuperAnaly___1803330c0._20_4_ + 1;
  local_128 = '\0';
  _snprintf(&local_128,0x10,"TDXSTEP%d");
  memmove((void *)(param_1 + 0x50),(void *)(param_1 + 0x10),
          (longlong)*(short *)(param_1 + 0x14a790) << 5);
  pcVar13 = &local_128;
  pcVar11 = (char *)(param_1 + 0x20);
  *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100420 + param_1) = 0xc;
  do {
    cVar7 = *pcVar13;
    pcVar13 = pcVar13 + 1;
    pcVar13[(param_1 - (longlong)&local_128) + 0x1f] = cVar7;
  } while (cVar7 != '\0');
  pcVar13 = (char *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100410 + param_1);
  do {
    cVar7 = *pcVar11;
    pcVar11 = pcVar11 + 1;
    *pcVar13 = cVar7;
    pcVar13 = pcVar13 + 1;
  } while (cVar7 != '\0');
  *(undefined1 *)((longlong)*(short *)(param_1 + 0x14a794) * 0x13 + 0x100422 + param_1) = 0;
  *(int *)(param_1 + 0x13) = (int)*(short *)(param_1 + 0x14a794);
  *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + 2;
  *(short *)(param_1 + 0x14a794) = *(short *)(param_1 + 0x14a794) + 1;
  *(undefined2 *)(param_1 + 0x10) = 0xc;
  *(undefined4 *)(param_1 + 0x33) = 0x3a;
  *(undefined1 *)(param_1 + 0x32) = 0;
  *(undefined2 *)(param_1 + 0x40) = 0x3a;
  *(undefined2 *)(param_1 + 0x30) = 1;
LAB_1800a1ca0:
  FUN_18009a910(param_1);
  iVar8 = FUN_18009d6b0(param_1);
  uVar10 = (ulonglong)uVar18;
  if (iVar8 == 0) {
    uVar10 = 0;
  }
  return uVar10;
}

