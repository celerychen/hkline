
void FUN_1800a1d80(char param_1)

{
  uint *puVar1;
  char cVar2;
  int iVar3;
  int iVar4;
  int iVar5;
  int iVar6;
  char *pcVar7;
  char *pcVar8;
  char *pcVar9;
  longlong lVar10;
  ulonglong uVar11;
  char *pcVar12;
  char *pcVar13;
  longlong lVar14;
  longlong lVar15;
  longlong lVar16;
  longlong lVar17;
  longlong lVar18;
  int iVar19;
  
  iVar3 = DAT_18043461c;
  iVar4 = DAT_180434618;
  iVar5 = DAT_180434614;
  if (param_1 == '\0') {
    iVar6 = DAT_18026d4d0;
    if (5000 < DAT_18026d4d0) {
      iVar6 = 5000;
    }
    iVar19 = 0;
    lVar18 = (longlong)iVar6;
    if (0 < iVar6) {
      lVar15 = 0;
      do {
        pcVar8 = (char *)0x0;
        pcVar7 = pcVar8;
        if (*(char **)((longlong)&PTR_s_MA1_MA_CLOSE_M1___MA2_MA_CLOSE_M_18015350c + lVar15) !=
            (char *)0x0) {
          lVar10 = -1;
          pcVar12 = *(char **)((longlong)&PTR_s_MA1_MA_CLOSE_M1___MA2_MA_CLOSE_M_18015350c + lVar15)
          ;
          do {
            if (lVar10 == 0) break;
            lVar10 = lVar10 + -1;
            cVar2 = *pcVar12;
            pcVar12 = pcVar12 + 1;
          } while (cVar2 != '\0');
          if (lVar10 != -2) {
            operator_delete__(*(void **)(lVar15 + 0x13bc + DAT_1804345e8));
            uVar11 = 0xffffffffffffffff;
            *(undefined8 *)(lVar15 + 0x13bc + DAT_1804345e8) = 0;
            pcVar7 = *(char **)((longlong)&PTR_s_MA1_MA_CLOSE_M1___MA2_MA_CLOSE_M_18015350c + lVar15
                               );
            do {
              if (uVar11 == 0) break;
              uVar11 = uVar11 - 1;
              cVar2 = *pcVar7;
              pcVar7 = pcVar7 + 1;
            } while (cVar2 != '\0');
            pcVar7 = operator_new__(~uVar11);
            pcVar12 = *(char **)((longlong)&PTR_s_MA1_MA_CLOSE_M1___MA2_MA_CLOSE_M_18015350c +
                                lVar15);
            pcVar13 = pcVar7;
            do {
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
              *pcVar13 = cVar2;
              pcVar13 = pcVar13 + 1;
            } while (cVar2 != '\0');
          }
        }
        pcVar12 = pcVar8;
        if (*(char **)((longlong)&PTR_DAT_180153514 + lVar15) != (char *)0x0) {
          lVar10 = -1;
          pcVar12 = *(char **)((longlong)&PTR_DAT_180153514 + lVar15);
          do {
            if (lVar10 == 0) break;
            lVar10 = lVar10 + -1;
            cVar2 = *pcVar12;
            pcVar12 = pcVar12 + 1;
          } while (cVar2 != '\0');
          pcVar12 = (char *)0x0;
          if (lVar10 != -2) {
            operator_delete__(*(void **)(lVar15 + 0x13c4 + DAT_1804345e8));
            uVar11 = 0xffffffffffffffff;
            *(undefined8 *)(lVar15 + 0x13c4 + DAT_1804345e8) = 0;
            pcVar12 = *(char **)((longlong)&PTR_DAT_180153514 + lVar15);
            do {
              if (uVar11 == 0) break;
              uVar11 = uVar11 - 1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            pcVar12 = operator_new__(~uVar11);
            pcVar13 = *(char **)((longlong)&PTR_DAT_180153514 + lVar15);
            pcVar9 = pcVar12;
            do {
              cVar2 = *pcVar13;
              pcVar13 = pcVar13 + 1;
              *pcVar9 = cVar2;
              pcVar9 = pcVar9 + 1;
            } while (cVar2 != '\0');
          }
        }
        if (*(char **)((longlong)&DAT_180153524 + lVar15) != (char *)0x0) {
          lVar10 = -1;
          pcVar8 = *(char **)((longlong)&DAT_180153524 + lVar15);
          do {
            if (lVar10 == 0) break;
            lVar10 = lVar10 + -1;
            cVar2 = *pcVar8;
            pcVar8 = pcVar8 + 1;
          } while (cVar2 != '\0');
          pcVar8 = (char *)0x0;
          if (lVar10 != -2) {
            operator_delete__(*(void **)(lVar15 + 0x13d4 + DAT_1804345e8));
            uVar11 = 0xffffffffffffffff;
            *(undefined8 *)(lVar15 + 0x13d4 + DAT_1804345e8) = 0;
            pcVar8 = *(char **)((longlong)&DAT_180153524 + lVar15);
            do {
              if (uVar11 == 0) break;
              uVar11 = uVar11 - 1;
              cVar2 = *pcVar8;
              pcVar8 = pcVar8 + 1;
            } while (cVar2 != '\0');
            pcVar8 = operator_new__(~uVar11);
            pcVar13 = *(char **)((longlong)&DAT_180153524 + lVar15);
            pcVar9 = pcVar8;
            do {
              cVar2 = *pcVar13;
              pcVar13 = pcVar13 + 1;
              *pcVar9 = cVar2;
              pcVar9 = pcVar9 + 1;
            } while (cVar2 != '\0');
          }
        }
        memcpy((void *)((longlong)iVar19 * 0x13e0 + DAT_1804345e8),
               &DAT_180152150 + (longlong)iVar19 * 0x13e0,0x13e0);
        *(char **)(lVar15 + 0x13bc + DAT_1804345e8) = pcVar7;
        lVar17 = 0x10;
        *(char **)(lVar15 + 0x13c4 + DAT_1804345e8) = pcVar12;
        *(char **)(lVar15 + 0x13d4 + DAT_1804345e8) = pcVar8;
        *(undefined1 *)(lVar15 + 2 + DAT_1804345e8) = 0;
        puVar1 = (uint *)(lVar15 + 0x13dc + DAT_1804345e8);
        *puVar1 = *puVar1 | 1;
        *(undefined1 *)(lVar15 + 0x10 + DAT_1804345e8) = 0;
        *(undefined1 *)(lVar15 + 0x42 + DAT_1804345e8) = 0;
        lVar10 = lVar15;
        do {
          lVar16 = 5;
          *(undefined1 *)(lVar10 + 0x58 + DAT_1804345e8) = 0;
          lVar14 = lVar10;
          do {
            lVar16 = lVar16 + -1;
            *(undefined4 *)(lVar14 + 0x69 + DAT_1804345e8) =
                 *(undefined4 *)(lVar10 + 0x65 + DAT_1804345e8);
            *(undefined4 *)(lVar14 + 0x6d + DAT_1804345e8) =
                 *(undefined4 *)(lVar10 + 0x65 + DAT_1804345e8);
            *(undefined4 *)(lVar14 + 0x71 + DAT_1804345e8) =
                 *(undefined4 *)(lVar10 + 0x65 + DAT_1804345e8);
            *(undefined4 *)(lVar14 + 0x75 + DAT_1804345e8) =
                 *(undefined4 *)(lVar10 + 0x65 + DAT_1804345e8);
            *(undefined4 *)(lVar14 + 0x79 + DAT_1804345e8) =
                 *(undefined4 *)(lVar10 + 0x65 + DAT_1804345e8);
            lVar14 = lVar14 + 0x14;
          } while (lVar16 != 0);
          lVar10 = lVar10 + 0x84;
          lVar17 = lVar17 + -1;
        } while (lVar17 != 0);
        lVar17 = 100;
        lVar10 = lVar15;
        do {
          if (*(int *)(lVar10 + 0x8a2 + DAT_1804345e8) == 0) {
            *(undefined4 *)(lVar10 + 0x8a2 + DAT_1804345e8) = 1;
          }
          if (*(int *)(lVar10 + 0x89e + DAT_1804345e8) == 0) {
            *(undefined4 *)(lVar10 + 0x89e + DAT_1804345e8) = 0xffffffff;
          }
          lVar10 = lVar10 + 0x1c;
          lVar17 = lVar17 + -1;
        } while (lVar17 != 0);
        iVar19 = iVar19 + 1;
        lVar15 = lVar15 + 0x13e0;
        lVar18 = lVar18 + -1;
        iVar5 = DAT_180434614;
        iVar4 = DAT_180434618;
        iVar3 = DAT_18043461c;
      } while (lVar18 != 0);
    }
  }
  else {
    iVar6 = DAT_180434610;
    if (param_1 == '\x01') {
      iVar5 = DAT_18026d4d4;
      if (2000 < DAT_18026d4d4) {
        iVar5 = 2000;
      }
      iVar19 = 0;
      lVar18 = (longlong)iVar5;
      if (0 < iVar5) {
        lVar15 = 0;
        do {
          pcVar8 = (char *)0x0;
          pcVar7 = pcVar8;
          if (*(char **)((longlong)&PTR_s_UP3_UPNDAY_CLOSE_N___18026e89c + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&PTR_s_UP3_UPNDAY_CLOSE_N___18026e89c + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13bc + DAT_1804345f0));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13bc + DAT_1804345f0) = 0;
              pcVar7 = *(char **)((longlong)&PTR_s_UP3_UPNDAY_CLOSE_N___18026e89c + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar7;
                pcVar7 = pcVar7 + 1;
              } while (cVar2 != '\0');
              pcVar7 = operator_new__(~uVar11);
              pcVar12 = *(char **)((longlong)&PTR_s_UP3_UPNDAY_CLOSE_N___18026e89c + lVar15);
              pcVar13 = pcVar7;
              do {
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
                *pcVar13 = cVar2;
                pcVar13 = pcVar13 + 1;
              } while (cVar2 != '\0');
            }
          }
          pcVar12 = pcVar8;
          if (*(char **)((longlong)&PTR_DAT_18026e8a4 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&PTR_DAT_18026e8a4 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            pcVar12 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13c4 + DAT_1804345f0));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13c4 + DAT_1804345f0) = 0;
              pcVar12 = *(char **)((longlong)&PTR_DAT_18026e8a4 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
              } while (cVar2 != '\0');
              pcVar12 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&PTR_DAT_18026e8a4 + lVar15);
              pcVar9 = pcVar12;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          if (*(char **)((longlong)&DAT_18026e8b4 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar8 = *(char **)((longlong)&DAT_18026e8b4 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar8;
              pcVar8 = pcVar8 + 1;
            } while (cVar2 != '\0');
            pcVar8 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13d4 + DAT_1804345f0));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13d4 + DAT_1804345f0) = 0;
              pcVar8 = *(char **)((longlong)&DAT_18026e8b4 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar8;
                pcVar8 = pcVar8 + 1;
              } while (cVar2 != '\0');
              pcVar8 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&DAT_18026e8b4 + lVar15);
              pcVar9 = pcVar8;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          memcpy((void *)((longlong)iVar19 * 0x13e0 + DAT_1804345f0),
                 &DAT_18026d4e0 + (longlong)iVar19 * 0x13e0,0x13e0);
          *(char **)(lVar15 + 0x13bc + DAT_1804345f0) = pcVar7;
          lVar17 = 0x10;
          *(char **)(lVar15 + 0x13c4 + DAT_1804345f0) = pcVar12;
          *(char **)(lVar15 + 0x13d4 + DAT_1804345f0) = pcVar8;
          *(undefined1 *)(lVar15 + 2 + DAT_1804345f0) = 1;
          puVar1 = (uint *)(lVar15 + 0x13dc + DAT_1804345f0);
          *puVar1 = *puVar1 | 1;
          *(undefined1 *)(lVar15 + 0x10 + DAT_1804345f0) = 0;
          *(undefined1 *)(lVar15 + 0x42 + DAT_1804345f0) = 0;
          lVar10 = lVar15;
          do {
            lVar16 = 5;
            *(undefined1 *)(lVar10 + 0x58 + DAT_1804345f0) = 0;
            lVar14 = lVar10;
            do {
              lVar16 = lVar16 + -1;
              *(undefined4 *)(lVar14 + 0x69 + DAT_1804345f0) =
                   *(undefined4 *)(DAT_1804345f0 + 0x65 + lVar10);
              *(undefined4 *)(lVar14 + 0x6d + DAT_1804345f0) =
                   *(undefined4 *)(DAT_1804345f0 + 0x65 + lVar10);
              *(undefined4 *)(lVar14 + 0x71 + DAT_1804345f0) =
                   *(undefined4 *)(DAT_1804345f0 + 0x65 + lVar10);
              *(undefined4 *)(lVar14 + 0x75 + DAT_1804345f0) =
                   *(undefined4 *)(DAT_1804345f0 + 0x65 + lVar10);
              *(undefined4 *)(lVar14 + 0x79 + DAT_1804345f0) =
                   *(undefined4 *)(DAT_1804345f0 + 0x65 + lVar10);
              lVar14 = lVar14 + 0x14;
            } while (lVar16 != 0);
            lVar10 = lVar10 + 0x84;
            lVar17 = lVar17 + -1;
          } while (lVar17 != 0);
          lVar17 = 100;
          lVar10 = lVar15;
          do {
            lVar17 = lVar17 + -1;
            *(undefined4 *)(lVar10 + 0x8a2 + DAT_1804345e8) = 1;
            *(undefined4 *)(lVar10 + 0x89e + DAT_1804345e8) = 0xffffffff;
            lVar10 = lVar10 + 0x1c;
          } while (lVar17 != 0);
          iVar19 = iVar19 + 1;
          lVar15 = lVar15 + 0x13e0;
          lVar18 = lVar18 + -1;
          iVar6 = DAT_180434610;
          iVar4 = DAT_180434618;
          iVar3 = DAT_18043461c;
        } while (lVar18 != 0);
      }
    }
    else if (param_1 == '\x02') {
      iVar4 = DAT_18026d4d8;
      if (500 < DAT_18026d4d8) {
        iVar4 = 500;
      }
      iVar19 = 0;
      lVar18 = (longlong)iVar4;
      if (0 < iVar4) {
        lVar15 = 0;
        do {
          pcVar8 = (char *)0x0;
          pcVar7 = pcVar8;
          if (*(char **)((longlong)&PTR_s_DIFF__EMA_CLOSE_SHORT____EMA_CLO_1802f4b1c + lVar15) !=
              (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&PTR_s_DIFF__EMA_CLOSE_SHORT____EMA_CLO_1802f4b1c +
                                lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13bc + DAT_1804345f8));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13bc + DAT_1804345f8) = 0;
              pcVar7 = *(char **)((longlong)&PTR_s_DIFF__EMA_CLOSE_SHORT____EMA_CLO_1802f4b1c +
                                 lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar7;
                pcVar7 = pcVar7 + 1;
              } while (cVar2 != '\0');
              pcVar7 = operator_new__(~uVar11);
              pcVar12 = *(char **)((longlong)&PTR_s_DIFF__EMA_CLOSE_SHORT____EMA_CLO_1802f4b1c +
                                  lVar15);
              pcVar13 = pcVar7;
              do {
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
                *pcVar13 = cVar2;
                pcVar13 = pcVar13 + 1;
              } while (cVar2 != '\0');
            }
          }
          pcVar12 = pcVar8;
          if (*(char **)((longlong)&PTR_DAT_1802f4b24 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&PTR_DAT_1802f4b24 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            pcVar12 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13c4 + DAT_1804345f8));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13c4 + DAT_1804345f8) = 0;
              pcVar12 = *(char **)((longlong)&PTR_DAT_1802f4b24 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
              } while (cVar2 != '\0');
              pcVar12 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&PTR_DAT_1802f4b24 + lVar15);
              pcVar9 = pcVar12;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          if (*(char **)((longlong)&DAT_1802f4b34 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar8 = *(char **)((longlong)&DAT_1802f4b34 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar8;
              pcVar8 = pcVar8 + 1;
            } while (cVar2 != '\0');
            pcVar8 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13d4 + DAT_1804345f8));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13d4 + DAT_1804345f8) = 0;
              pcVar8 = *(char **)((longlong)&DAT_1802f4b34 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar8;
                pcVar8 = pcVar8 + 1;
              } while (cVar2 != '\0');
              pcVar8 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&DAT_1802f4b34 + lVar15);
              pcVar9 = pcVar8;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          memcpy((void *)((longlong)iVar19 * 0x13e0 + DAT_1804345f8),
                 &DAT_1802f3760 + (longlong)iVar19 * 0x13e0,0x13e0);
          *(char **)(lVar15 + 0x13bc + DAT_1804345f8) = pcVar7;
          lVar17 = 0x10;
          *(char **)(lVar15 + 0x13c4 + DAT_1804345f8) = pcVar12;
          *(char **)(lVar15 + 0x13d4 + DAT_1804345f8) = pcVar8;
          *(undefined1 *)(lVar15 + 2 + DAT_1804345f8) = 2;
          puVar1 = (uint *)(lVar15 + 0x13dc + DAT_1804345f8);
          *puVar1 = *puVar1 | 1;
          *(undefined1 *)(lVar15 + 0x10 + DAT_1804345f8) = 0;
          *(undefined1 *)(lVar15 + 0x42 + DAT_1804345f8) = 0;
          lVar10 = lVar15;
          do {
            lVar16 = 5;
            *(undefined1 *)(lVar10 + 0x58 + DAT_1804345f8) = 0;
            lVar14 = lVar10;
            do {
              lVar16 = lVar16 + -1;
              *(undefined4 *)(lVar14 + 0x69 + DAT_1804345f8) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_1804345f8);
              *(undefined4 *)(lVar14 + 0x6d + DAT_1804345f8) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_1804345f8);
              *(undefined4 *)(lVar14 + 0x71 + DAT_1804345f8) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_1804345f8);
              *(undefined4 *)(lVar14 + 0x75 + DAT_1804345f8) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_1804345f8);
              *(undefined4 *)(lVar14 + 0x79 + DAT_1804345f8) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_1804345f8);
              lVar14 = lVar14 + 0x14;
            } while (lVar16 != 0);
            lVar10 = lVar10 + 0x84;
            lVar17 = lVar17 + -1;
          } while (lVar17 != 0);
          lVar17 = 100;
          lVar10 = lVar15;
          do {
            lVar17 = lVar17 + -1;
            *(undefined4 *)(lVar10 + 0x8a2 + DAT_1804345e8) = 1;
            *(undefined4 *)(lVar10 + 0x89e + DAT_1804345e8) = 0xffffffff;
            lVar10 = lVar10 + 0x1c;
          } while (lVar17 != 0);
          iVar19 = iVar19 + 1;
          lVar15 = lVar15 + 0x13e0;
          lVar18 = lVar18 + -1;
          iVar6 = DAT_180434610;
          iVar5 = DAT_180434614;
          iVar3 = DAT_18043461c;
        } while (lVar18 != 0);
      }
    }
    else if (param_1 == '\x03') {
      iVar3 = DAT_18026d4dc;
      if (500 < DAT_18026d4dc) {
        iVar3 = 500;
      }
      iVar19 = 0;
      lVar18 = (longlong)iVar3;
      if (0 < iVar3) {
        lVar15 = 0;
        do {
          pcVar8 = (char *)0x0;
          pcVar7 = pcVar8;
          if (*(char **)((longlong)&PTR_s_KSTAR_CLOSE_OPEN__HIGH>LOW__18030753c + lVar15) !=
              (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&PTR_s_KSTAR_CLOSE_OPEN__HIGH>LOW__18030753c + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13bc + DAT_180434600));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13bc + DAT_180434600) = 0;
              pcVar7 = *(char **)((longlong)&PTR_s_KSTAR_CLOSE_OPEN__HIGH>LOW__18030753c + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar7;
                pcVar7 = pcVar7 + 1;
              } while (cVar2 != '\0');
              pcVar7 = operator_new__(~uVar11);
              pcVar12 = *(char **)((longlong)&PTR_s_KSTAR_CLOSE_OPEN__HIGH>LOW__18030753c + lVar15);
              pcVar13 = pcVar7;
              do {
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
                *pcVar13 = cVar2;
                pcVar13 = pcVar13 + 1;
              } while (cVar2 != '\0');
            }
          }
          pcVar12 = pcVar8;
          if (*(char **)((longlong)&DAT_180307544 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar12 = *(char **)((longlong)&DAT_180307544 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar12;
              pcVar12 = pcVar12 + 1;
            } while (cVar2 != '\0');
            pcVar12 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13c4 + DAT_180434600));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13c4 + DAT_180434600) = 0;
              pcVar12 = *(char **)((longlong)&DAT_180307544 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar12;
                pcVar12 = pcVar12 + 1;
              } while (cVar2 != '\0');
              pcVar12 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&DAT_180307544 + lVar15);
              pcVar9 = pcVar12;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          if (*(char **)((longlong)&DAT_180307554 + lVar15) != (char *)0x0) {
            lVar10 = -1;
            pcVar8 = *(char **)((longlong)&DAT_180307554 + lVar15);
            do {
              if (lVar10 == 0) break;
              lVar10 = lVar10 + -1;
              cVar2 = *pcVar8;
              pcVar8 = pcVar8 + 1;
            } while (cVar2 != '\0');
            pcVar8 = (char *)0x0;
            if (lVar10 != -2) {
              operator_delete__(*(void **)(lVar15 + 0x13d4 + DAT_180434600));
              uVar11 = 0xffffffffffffffff;
              *(undefined8 *)(lVar15 + 0x13d4 + DAT_180434600) = 0;
              pcVar8 = *(char **)((longlong)&DAT_180307554 + lVar15);
              do {
                if (uVar11 == 0) break;
                uVar11 = uVar11 - 1;
                cVar2 = *pcVar8;
                pcVar8 = pcVar8 + 1;
              } while (cVar2 != '\0');
              pcVar8 = operator_new__(~uVar11);
              pcVar13 = *(char **)((longlong)&DAT_180307554 + lVar15);
              pcVar9 = pcVar8;
              do {
                cVar2 = *pcVar13;
                pcVar13 = pcVar13 + 1;
                *pcVar9 = cVar2;
                pcVar9 = pcVar9 + 1;
              } while (cVar2 != '\0');
            }
          }
          memcpy((void *)((longlong)iVar19 * 0x13e0 + DAT_180434600),
                 &DAT_180306180 + (longlong)iVar19 * 0x13e0,0x13e0);
          *(char **)(lVar15 + 0x13bc + DAT_180434600) = pcVar7;
          lVar17 = 0x10;
          *(char **)(lVar15 + 0x13c4 + DAT_180434600) = pcVar12;
          *(char **)(lVar15 + 0x13d4 + DAT_180434600) = pcVar8;
          *(undefined1 *)(lVar15 + 2 + DAT_180434600) = 3;
          puVar1 = (uint *)(lVar15 + 0x13dc + DAT_180434600);
          *puVar1 = *puVar1 | 1;
          *(undefined1 *)(lVar15 + 0x10 + DAT_180434600) = 0;
          *(undefined1 *)(lVar15 + 0x42 + DAT_180434600) = 0;
          lVar10 = lVar15;
          do {
            lVar16 = 5;
            *(undefined1 *)(lVar10 + 0x58 + DAT_180434600) = 0;
            lVar14 = lVar10;
            do {
              lVar16 = lVar16 + -1;
              *(undefined4 *)(lVar14 + 0x69 + DAT_180434600) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_180434600);
              *(undefined4 *)(lVar14 + 0x6d + DAT_180434600) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_180434600);
              *(undefined4 *)(lVar14 + 0x71 + DAT_180434600) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_180434600);
              *(undefined4 *)(lVar14 + 0x75 + DAT_180434600) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_180434600);
              *(undefined4 *)(lVar14 + 0x79 + DAT_180434600) =
                   *(undefined4 *)(lVar10 + 0x65 + DAT_180434600);
              lVar14 = lVar14 + 0x14;
            } while (lVar16 != 0);
            lVar10 = lVar10 + 0x84;
            lVar17 = lVar17 + -1;
          } while (lVar17 != 0);
          lVar17 = 100;
          lVar10 = lVar15;
          do {
            lVar17 = lVar17 + -1;
            *(undefined4 *)(lVar10 + 0x8a2 + DAT_1804345e8) = 1;
            *(undefined4 *)(lVar10 + 0x89e + DAT_1804345e8) = 0xffffffff;
            lVar10 = lVar10 + 0x1c;
          } while (lVar17 != 0);
          iVar19 = iVar19 + 1;
          lVar15 = lVar15 + 0x13e0;
          lVar18 = lVar18 + -1;
          iVar6 = DAT_180434610;
          iVar5 = DAT_180434614;
          iVar4 = DAT_180434618;
        } while (lVar18 != 0);
      }
    }
  }
  DAT_18043461c = iVar3;
  DAT_180434618 = iVar4;
  DAT_180434614 = iVar5;
  DAT_180434610 = iVar6;
  return;
}

