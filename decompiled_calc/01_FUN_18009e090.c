
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Removing unreachable block (ram,0x00018009eba0) */

undefined8 FUN_18009e090(longlong param_1,ushort *param_2)

{
  uint *puVar1;
  char cVar2;
  short *psVar3;
  undefined1 *puVar4;
  undefined1 *puVar5;
  code *pcVar6;
  undefined3 uVar7;
  int iVar8;
  int iVar9;
  int iVar10;
  ushort *puVar11;
  char *pcVar12;
  char *pcVar13;
  undefined8 uVar14;
  int *piVar15;
  short sVar16;
  longlong lVar17;
  ulonglong uVar18;
  longlong lVar19;
  char *pcVar20;
  ulonglong uVar21;
  char *pcVar22;
  short sVar23;
  short sVar24;
  uint uVar25;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *this;
  ulonglong uVar26;
  uint uVar27;
  undefined *puVar28;
  byte bVar29;
  ushort uVar30;
  ulonglong *puVar31;
  short sVar32;
  uint uVar33;
  bool bVar34;
  undefined1 auStack_478 [32];
  undefined4 local_458;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_448 [8];
  byte local_440;
  ushort local_43f;
  uint local_43c;
  char *local_438;
  undefined1 local_430 [4];
  undefined1 local_42c [2];
  undefined1 uStack_42a;
  uint local_428;
  uint local_424;
  char *local_420;
  undefined2 local_418;
  undefined1 local_416;
  undefined2 local_408;
  undefined1 local_406;
  ulonglong *local_3f8;
  uint local_3f0;
  longlong local_3e8;
  undefined8 local_3e0;
  undefined8 local_3d8;
  undefined8 local_3d0;
  char local_3c8 [112];
  char local_358 [112];
  char local_2e8 [160];
  char local_248 [512];
  ulonglong local_48;
  
  local_3e0 = 0xfffffffffffffffe;
  local_48 = DAT_1803397c8 ^ (ulonglong)auStack_478;
  uVar26 = 0;
  local_43c = 0;
  local_424 = 0;
  FUN_18009a540();
  FUN_18009a620(param_1);
  local_3d8 = 0;
  local_3d0 = 0;
  *(ushort **)(param_1 + 0x14a796) = param_2;
  *(undefined1 *)((longlong)param_2 + 0x889) = 0;
  lVar19 = *(longlong *)(param_1 + 0x14a796);
  pcVar13 = *(char **)(lVar19 + 0x13bc);
  lVar17 = -1;
  pcVar20 = (char *)(lVar19 + 3);
  do {
    if (lVar17 == 0) break;
    lVar17 = lVar17 + -1;
    cVar2 = *pcVar20;
    pcVar20 = pcVar20 + 1;
  } while (cVar2 != '\0');
  if (lVar17 == -2) {
    *(undefined4 *)(param_1 + 8) = 1;
    sprintf((char *)(param_1 + 0x14a7c0),"%s",&DAT_1801251d0);
    sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_1800f3574);
    puVar28 = &DAT_1801251c0;
  }
  else {
    if (pcVar13 != (char *)0x0) {
      uVar18 = 0xffffffffffffffff;
      pcVar20 = pcVar13;
      do {
        if (uVar18 == 0) break;
        uVar18 = uVar18 - 1;
        cVar2 = *pcVar20;
        pcVar20 = pcVar20 + 1;
      } while (cVar2 != '\0');
      if (0xffff < ~uVar18 - 1) {
        *(undefined4 *)(param_1 + 8) = 1;
        sprintf((char *)(param_1 + 0x14a7c0),"%s",&DAT_1800eb717);
        sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_1800f3574);
        puVar28 = &DAT_1801251a8;
        goto LAB_1800a0843;
      }
      if (pcVar13 != (char *)0x0) {
        lVar17 = -1;
        pcVar20 = pcVar13;
        do {
          if (lVar17 == 0) break;
          lVar17 = lVar17 + -1;
          cVar2 = *pcVar20;
          pcVar20 = pcVar20 + 1;
        } while (cVar2 != '\0');
        if (lVar17 != -2) {
          if ((*(byte *)(lVar19 + 0x13dc) & 2) != 0) {
            iVar8 = FUN_180079af0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xfffffeff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x100;
            }
            iVar8 = FUN_180079ce0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xfff7ffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x80000;
            }
            iVar8 = FUN_180079df0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xffffff7f;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x80;
            }
            iVar8 = FUN_18007a050(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xffdfffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x200000;
            }
            iVar8 = FUN_18007a080(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xbfffffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x40000000;
            }
            iVar8 = FUN_18007a0b0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xffffefff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x1000;
            }
            iVar8 = FUN_18007a0e0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xdfffffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x20000000;
            }
            iVar8 = FUN_1800799e0(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xfffbffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x40000;
            }
            iVar8 = FUN_180079a10(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xfdffffff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x2000000;
            }
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 & 0xfffeffff;
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 & 0xfffdffff;
            iVar8 = FUN_18007a140(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xffffdfff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x2000;
              iVar8 = FUN_18007a220(pcVar13);
              if (iVar8 != 0) {
                puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                *puVar1 = *puVar1 | 0x10000;
              }
              iVar8 = FUN_18007a390(pcVar13);
              if (iVar8 != 0) {
                puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                *puVar1 = *puVar1 | 0x20000;
              }
            }
            iVar8 = FUN_18007a440(pcVar13);
            if (iVar8 == 0) {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 & 0xffffbfff;
            }
            else {
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x4000;
            }
          }
          puVar11 = param_2 + 0x445;
          lVar19 = 100;
          do {
            puVar11[0] = 0;
            puVar11[1] = 0;
            puVar11[2] = 0;
            puVar11[3] = 0;
            puVar11[4] = 0;
            puVar11[5] = 0;
            puVar11[6] = 0;
            puVar11[7] = 0;
            puVar11 = puVar11 + 0xe;
            lVar19 = lVar19 + -1;
          } while (lVar19 != 0);
          lVar19 = -1;
          pcVar13 = *(char **)(param_2 + 0x9de);
          do {
            if (lVar19 == 0) break;
            lVar19 = lVar19 + -1;
            cVar2 = *pcVar13;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          pcVar12 = operator_new__((longlong)(int)~(uint)lVar19);
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = pcVar12;
          do {
            cVar2 = *pcVar13;
            *pcVar20 = cVar2;
            pcVar13 = pcVar13 + 1;
            pcVar20 = pcVar20 + 1;
          } while (cVar2 != '\0');
          local_438 = pcVar12;
          FUN_18009a850(param_1);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                    (local_448,*(char **)(param_2 + 0x9de));
          local_428 = 0;
          sVar23 = 0;
          this = (CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&DAT_180435b60;
          iVar8 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Compare
                            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                             &DAT_180435b60,"");
          while (iVar8 != 0) {
            pcVar13 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                                ((CSimpleStringT<char,1> *)this);
            iVar8 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Find
                              (local_448,pcVar13,0);
            if (iVar8 != -1) {
              iVar8 = FUN_18009da80(param_1,local_448);
              if (iVar8 == 0) {
                *(undefined4 *)(param_1 + 8) = 1;
                sprintf((char *)(param_1 + 0x14a7c0),"%s",&DAT_180125188);
                sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_180125188);
                sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_180125188);
                puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                *puVar1 = *puVar1 | 0x40;
                pcVar13 = *(char **)(param_2 + 0x9de);
                pcVar20 = pcVar12;
                do {
                  cVar2 = *pcVar20;
                  *pcVar13 = cVar2;
                  pcVar20 = pcVar20 + 1;
                  pcVar13 = pcVar13 + 1;
                } while (cVar2 != '\0');
                operator_delete__(pcVar12);
                ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                return 0;
              }
              if ((local_428 != 0) &&
                 (iVar8 = ATL::CSimpleStringT<char,1>::GetLength
                                    ((CSimpleStringT<char,1> *)local_448),
                 iVar8 < (int)(~(uint)lVar19 + 0x3ff))) {
                pcVar20 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                                    ((CSimpleStringT<char,1> *)local_448);
                pcVar13 = *(char **)(param_2 + 0x9de);
                do {
                  cVar2 = *pcVar20;
                  *pcVar13 = cVar2;
                  pcVar20 = pcVar20 + 1;
                  pcVar13 = pcVar13 + 1;
                } while (cVar2 != '\0');
              }
              break;
            }
            sVar23 = sVar23 + 1;
            this = (CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                   (&DAT_180435b60 + (longlong)sVar23 * 8);
            iVar8 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Compare
                              (this,"");
          }
          pcVar13 = *(char **)(*(longlong *)(param_1 + 0x14a796) + 0x13bc);
          uVar18 = 0;
          sVar23 = 0;
          lVar19 = -1;
          pcVar20 = (char *)(*(longlong *)(param_1 + 0x14a796) + 3);
          do {
            if (lVar19 == 0) break;
            lVar19 = lVar19 + -1;
            cVar2 = *pcVar20;
            pcVar20 = pcVar20 + 1;
          } while (cVar2 != '\0');
          local_420 = pcVar13;
          if (lVar19 != -2) {
            do {
              if ((*(char *)(uVar18 + 3 + *(longlong *)(param_1 + 0x14a796)) < '\0') ||
                 (iVar8 = FUN_180079900(), iVar8 == 0)) break;
              sVar23 = sVar23 + 1;
              uVar18 = (ulonglong)sVar23;
              uVar21 = 0xffffffffffffffff;
              pcVar20 = (char *)(*(longlong *)(param_1 + 0x14a796) + 3);
              do {
                if (uVar21 == 0) break;
                uVar21 = uVar21 - 1;
                cVar2 = *pcVar20;
                pcVar20 = pcVar20 + 1;
              } while (cVar2 != '\0');
            } while (uVar18 < ~uVar21 - 1);
          }
          uVar18 = 0xffffffffffffffff;
          pcVar20 = (char *)(*(longlong *)(param_1 + 0x14a796) + 3);
          do {
            if (uVar18 == 0) break;
            uVar18 = uVar18 - 1;
            cVar2 = *pcVar20;
            pcVar20 = pcVar20 + 1;
          } while (cVar2 != '\0');
          if ((longlong)sVar23 == ~uVar18 - 1) {
            *(undefined4 *)(param_1 + 8) = 1;
            sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_180125184);
            sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_180125150);
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 | 0x40;
            pcVar13 = *(char **)(param_2 + 0x9de);
            pcVar20 = pcVar12;
            do {
              cVar2 = *pcVar20;
              *pcVar13 = cVar2;
              pcVar20 = pcVar20 + 1;
              pcVar13 = pcVar13 + 1;
            } while (cVar2 != '\0');
            operator_delete__(pcVar12);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
            return 0;
          }
          sVar23 = 0;
          iVar8 = DAT_1801433f8;
          if (0 < DAT_1801433f8) {
            do {
              if (((*(byte *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc) & 1) == 0) &&
                 (iVar9 = _stricmp(&DAT_1801441ab + (longlong)sVar23 * 0x57,
                                   (char *)(*(longlong *)(param_1 + 0x14a796) + 3)),
                 iVar8 = DAT_1801433f8, iVar9 == 0)) break;
              sVar23 = sVar23 + 1;
            } while (sVar23 < iVar8);
          }
          if (sVar23 < iVar8) {
            *(undefined4 *)(param_1 + 8) = 1;
            sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_180125184);
            sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_180125110);
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 | 0x40;
            pcVar13 = *(char **)(param_2 + 0x9de);
            pcVar20 = pcVar12;
            do {
              cVar2 = *pcVar20;
              *pcVar13 = cVar2;
              pcVar20 = pcVar20 + 1;
              pcVar13 = pcVar13 + 1;
            } while (cVar2 != '\0');
            operator_delete__(pcVar12);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
            return 0;
          }
          sVar23 = 0;
          if (0 < (&DAT_180434610)[*(byte *)(*(longlong *)(param_1 + 0x14a796) + 2)]) {
            do {
              psVar3 = *(short **)(param_1 + 0x14a796);
              if ((sVar23 != *psVar3) &&
                 (iVar8 = _stricmp((char *)((&DAT_1804345e8)[*(byte *)(psVar3 + 1)] + 3 +
                                           (longlong)sVar23 * 0x13e0),(char *)((longlong)psVar3 + 3)
                                  ), iVar8 == 0)) break;
              sVar23 = sVar23 + 1;
            } while ((int)sVar23 <
                     (&DAT_180434610)[*(byte *)(*(longlong *)(param_1 + 0x14a796) + 2)]);
          }
          lVar19 = 0;
          if ((int)sVar23 < (&DAT_180434610)[*(byte *)(*(longlong *)(param_1 + 0x14a796) + 2)]) {
            *(undefined4 *)(param_1 + 8) = 1;
            sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_180125184);
            sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_1801250d8);
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 | 0x40;
            pcVar13 = *(char **)(param_2 + 0x9de);
            pcVar20 = pcVar12;
            do {
              cVar2 = *pcVar20;
              *pcVar13 = cVar2;
              pcVar20 = pcVar20 + 1;
              pcVar13 = pcVar13 + 1;
            } while (cVar2 != '\0');
            operator_delete__(pcVar12);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
            return 0;
          }
          lVar17 = 100;
          do {
            *(undefined4 *)(lVar19 + 0x89a + *(longlong *)(param_1 + 0x14a796)) = 0;
            lVar19 = lVar19 + 0x1c;
            lVar17 = lVar17 + -1;
          } while (lVar17 != 0);
          local_428 = 0xffffffff;
          bVar29 = (byte)param_2[1];
          local_43f = *param_2;
          local_440 = bVar29;
          if ((&local_440 < DAT_180339ed8) && (DAT_180339ed0 <= &local_440)) {
            lVar19 = -(longlong)DAT_180339ed0;
            if (DAT_180339ed8 == DAT_180339ee0) {
              uVar18 = ((longlong)DAT_180339ed8 - (longlong)DAT_180339ed0) / 3;
              if (0x5555555555555554 < uVar18) {
                std::_Xlength_error("vector<T> too long");
                pcVar6 = (code *)swi(3);
                uVar14 = (*pcVar6)();
                return uVar14;
              }
              uVar18 = uVar18 + 1;
              uVar21 = ((longlong)DAT_180339ee0 - (longlong)DAT_180339ed0) / 3;
              if (uVar21 < uVar18) {
                if (0x5555555555555555 - (uVar21 >> 1) < uVar21) {
                  uVar21 = 0;
                }
                else {
                  uVar21 = uVar21 + (uVar21 >> 1);
                }
                if (uVar21 < uVar18) {
                  uVar21 = uVar18;
                }
                FUN_18009d830(&DAT_180339ed0,uVar21);
              }
            }
            FUN_18009c5f0(&DAT_180339ee8,DAT_180339ed8,
                          DAT_180339ed0 + ((longlong)(&local_440 + lVar19) / 3) * 3);
            bVar29 = local_440;
          }
          else {
            if (DAT_180339ed8 == DAT_180339ee0) {
              uVar18 = ((longlong)DAT_180339ed8 - (longlong)DAT_180339ed0) / 3;
              if (0x5555555555555554 < uVar18) {
                std::_Xlength_error("vector<T> too long");
                pcVar6 = (code *)swi(3);
                uVar14 = (*pcVar6)();
                return uVar14;
              }
              uVar18 = uVar18 + 1;
              uVar21 = ((longlong)DAT_180339ee0 - (longlong)DAT_180339ed0) / 3;
              if (uVar21 < uVar18) {
                if (0x5555555555555555 - (uVar21 >> 1) < uVar21) {
                  uVar21 = 0;
                }
                else {
                  uVar21 = uVar21 + (uVar21 >> 1);
                }
                if (uVar21 < uVar18) {
                  uVar21 = uVar18;
                }
                FUN_18009d830(&DAT_180339ed0,uVar21);
              }
            }
            FUN_18009c5f0(&DAT_180339ee8,DAT_180339ed8,&local_440);
          }
          DAT_180339ed8 = DAT_180339ed8 + 3;
          local_3f8 = (ulonglong *)0x0;
          if ((bVar29 < 5) && (local_43f < 5000)) {
            lVar19 = ((ulonglong)bVar29 * 0x1389 + (longlong)(short)local_43f) * 0x21;
            (&DAT_180339ef0)[lVar19] = 0;
            local_3f8 = (ulonglong *)((longlong)&DAT_180339ef1 + lVar19);
            if (*local_3f8 != *(ulonglong *)((longlong)&DAT_180339ef9 + lVar19)) {
              *(ulonglong *)((longlong)&DAT_180339ef9 + lVar19) = *local_3f8;
            }
          }
          if (*pcVar13 != '\0') {
LAB_18009ebd0:
            uVar30 = 0;
            local_3f0 = 0;
            if (0 < DAT_180142d00) {
              do {
                uVar18 = 0xffffffffffffffff;
                pcVar20 = (&PTR_DAT_180142c00)[(short)uVar30];
                do {
                  if (uVar18 == 0) break;
                  uVar18 = uVar18 - 1;
                  cVar2 = *pcVar20;
                  pcVar20 = pcVar20 + 1;
                } while (cVar2 != '\0');
                local_3e8 = ~uVar18 - 1;
                iVar8 = _memicmp((&PTR_DAT_180142c00)[(short)uVar30],pcVar13,
                                 (longlong)(int)local_3e8);
                if ((iVar8 == 0) &&
                   (((iVar8 = _memicmp(&DAT_1800f52d4,pcVar13,2), iVar8 != 0 &&
                     (iVar8 = _memicmp(&DAT_1800f52d8,pcVar13,3), iVar8 != 0)) ||
                    ((pcVar13 != *(char **)(*(longlong *)(param_1 + 0x14a796) + 0x13bc) &&
                     ((iVar8 = FUN_1800798b0(), iVar8 == 0 && (iVar8 = FUN_1800798b0(), iVar8 == 0))
                     )))))) {
                  cVar2 = *pcVar13;
                  if (cVar2 == '{') {
                    local_424 = 1;
                    pcVar13 = pcVar13 + 1;
                    uVar30 = 0;
                  }
                  else if (cVar2 == '}') {
                    if (local_424 == 0) {
                      sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_1801250c8);
                      if (DAT_180339ed0 != DAT_180339ed8) {
                        DAT_180339ed8 = DAT_180339ed8 + -3;
                      }
                      *(undefined4 *)(param_1 + 8) = 1;
                      puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                      *puVar1 = *puVar1 | 0x40;
                      pcVar13 = *(char **)(param_2 + 0x9de);
                      pcVar20 = local_438;
                      do {
                        cVar2 = *pcVar20;
                        *pcVar13 = cVar2;
                        pcVar20 = pcVar20 + 1;
                        pcVar13 = pcVar13 + 1;
                      } while (cVar2 != '\0');
                      operator_delete__(local_438);
                      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                      return 0;
                    }
                    local_424 = 0;
                    pcVar13 = pcVar13 + 1;
                    uVar30 = 0;
                  }
                  else if (local_424 == 0) {
                    if (((int)local_3e8 != 1) ||
                       (((((cVar2 != ':' || (pcVar13[1] != '=')) &&
                          ((cVar2 != '>' || (pcVar13[1] != '=')))) &&
                         (((cVar2 != '<' || (pcVar13[1] != '=')) &&
                          (((cVar2 != '=' || (pcVar13[1] != '=')) &&
                           ((((cVar2 != '!' || (pcVar13[1] != '=')) &&
                             ((cVar2 != '<' || (pcVar13[1] != '>')))) &&
                            ((cVar2 != '&' || (pcVar13[1] != '&')))))))))) &&
                        ((cVar2 != '|' || (pcVar13[1] != '|')))))) {
                      sVar23 = (short)uVar26;
                      if (sVar23 < 1) goto LAB_18009f1c0;
                      if (*pcVar13 == '.') {
                        iVar8 = FUN_1800798e0(pcVar13[-1]);
                        if (((iVar8 == 0) && (-1 < pcVar13[-1])) &&
                           ((iVar8 = FUN_180079900(), iVar8 == 0 ||
                            (iVar8 = FUN_180079900(local_3d8 & 0xff), iVar8 != 0))))
                        goto LAB_18009f050;
                        uVar26 = 0;
                        sVar24 = 0;
                        bVar34 = SBORROW2(0,DAT_180339950);
                        sVar32 = -DAT_180339950;
                        sVar16 = DAT_180339950;
                        goto LAB_18009edd5;
                      }
                      lVar19 = (longlong)*(short *)(param_1 + 0x14a790) * 0x20;
                      sVar32 = *(short *)(lVar19 + 0x10 + param_1);
                      if ((((sVar32 == 6) || (sVar32 == 7)) || (sVar32 == 8)) &&
                         (*(int *)(lVar19 + 0x13 + param_1) != 0)) {
                        iVar8 = FUN_18009a6b0(param_1,(longlong)*(short *)(param_1 + 0x14a790),
                                              &local_3d8,pcVar13);
                        if (iVar8 == 0) {
                          if (DAT_180339ed0 != DAT_180339ed8) {
                            DAT_180339ed8 = DAT_180339ed8 + -3;
                          }
                          *(undefined4 *)(param_1 + 8) = 1;
                          puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                          *puVar1 = *puVar1 | 0x40;
                          pcVar13 = *(char **)(param_2 + 0x9de);
                          pcVar20 = local_438;
                          do {
                            cVar2 = *pcVar20;
                            *pcVar13 = cVar2;
                            pcVar20 = pcVar20 + 1;
                            pcVar13 = pcVar13 + 1;
                          } while (cVar2 != '\0');
                          operator_delete__(local_438);
                          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                          return 0;
                        }
                      }
                      else {
                        *(ulonglong *)(lVar19 + 0x20 + param_1) = local_3d8;
                        *(undefined8 *)(lVar19 + 0x28 + param_1) = local_3d0;
                        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1a + param_1)
                             = (short)local_420 -
                               *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc);
                        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1c + param_1)
                             = ((short)pcVar13 -
                               *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc)) - sVar23;
                        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1e + param_1)
                             = sVar23;
                      }
                      local_3d8 = 0;
                      local_3d0 = 0;
                      if (0x31e < *(short *)(param_1 + 0x14a790)) {
                        sprintf((char *)(param_1 + 0x151df0),&DAT_180125040,800);
                        if (DAT_180339ed0 != DAT_180339ed8) {
                          DAT_180339ed8 = DAT_180339ed8 + -3;
                        }
                        *(undefined4 *)(param_1 + 8) = 1;
                        puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                        *puVar1 = *puVar1 | 0x40;
                        pcVar13 = *(char **)(param_2 + 0x9de);
                        pcVar20 = local_438;
                        do {
                          cVar2 = *pcVar20;
                          *pcVar13 = cVar2;
                          pcVar20 = pcVar20 + 1;
                          pcVar13 = pcVar13 + 1;
                        } while (cVar2 != '\0');
                        operator_delete__(local_438);
                        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                        return 0;
                      }
                      *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + 1;
                      local_43c = 0;
                      goto LAB_18009f1c0;
                    }
                  }
                  else {
                    if (cVar2 == '\0') {
                      sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_1801250b0);
                      if (DAT_180339ed0 != DAT_180339ed8) {
                        DAT_180339ed8 = DAT_180339ed8 + -3;
                      }
                      *(undefined4 *)(param_1 + 8) = 1;
                      puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                      *puVar1 = *puVar1 | 0x40;
                      pcVar13 = *(char **)(param_2 + 0x9de);
                      pcVar20 = local_438;
                      do {
                        cVar2 = *pcVar20;
                        *pcVar13 = cVar2;
                        pcVar20 = pcVar20 + 1;
                        pcVar13 = pcVar13 + 1;
                      } while (cVar2 != '\0');
                      operator_delete__(local_438);
                      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                      return 0;
                    }
                    pcVar13 = pcVar13 + 1;
                  }
                }
                uVar30 = uVar30 + 1;
                local_3f0 = (uint)uVar30;
              } while ((short)uVar30 < DAT_180142d00);
            }
            if (local_424 == 0) goto LAB_18009f84c;
            if (*pcVar13 == '\0') {
              sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_1801250b0);
              if (DAT_180339ed0 != DAT_180339ed8) {
                DAT_180339ed8 = DAT_180339ed8 + -3;
              }
              *(undefined4 *)(param_1 + 8) = 1;
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x40;
              pcVar13 = *(char **)(param_2 + 0x9de);
              pcVar20 = local_438;
              do {
                cVar2 = *pcVar20;
                *pcVar13 = cVar2;
                pcVar20 = pcVar20 + 1;
                pcVar13 = pcVar13 + 1;
              } while (cVar2 != '\0');
              operator_delete__(local_438);
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
              return 0;
            }
            pcVar13 = pcVar13 + 1;
            pcVar20 = local_420;
            goto LAB_18009f9b0;
          }
          goto LAB_1800a0429;
        }
      }
    }
    *(undefined4 *)(param_1 + 8) = 1;
    puVar28 = &DAT_180124e38;
  }
LAB_1800a0843:
  sprintf((char *)(param_1 + 0x151df0),"%s",puVar28);
  puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
  *puVar1 = *puVar1 | 0x40;
  return 0;
LAB_18009edd5:
  if (bVar34 == sVar32 < 0) goto LAB_18009ee75;
  if ((*(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x10 + param_1) == 0) &&
     (iVar8 = _memicmp(s_EXPLORER_1801440e2 + (longlong)sVar24 * 0x22,&local_3d8,(longlong)sVar23),
     sVar16 = DAT_180339950, iVar8 == 0)) {
    *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x10 + param_1) =
         *(undefined2 *)(&DAT_1801440e0 + (longlong)sVar24 * 0x22);
    local_3d8 = 0;
    local_3d0 = 0;
    local_43c = 0;
    pcVar13 = pcVar13 + 1;
    if (sVar24 < DAT_180339950) goto LAB_18009f84c;
    goto LAB_18009ee75;
  }
  sVar24 = sVar24 + 1;
  bVar34 = SBORROW2(sVar24,sVar16);
  sVar32 = sVar24 - sVar16;
  goto LAB_18009edd5;
  while( true ) {
    lVar19 = lVar19 + -1;
    cVar2 = *pcVar13;
    pcVar13 = pcVar13 + 1;
    if (cVar2 == '\0') break;
code_r0x00018009ff14:
    if (lVar19 == 0) break;
  }
  if (lVar19 == -2) {
    sprintf((char *)(param_1 + 0x14a8c0),"%s",&DAT_180124ff8);
  }
  sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_180124fb0);
  lVar19 = -1;
  pcVar13 = (char *)(param_1 + 0x14a8c0);
  do {
    if (lVar19 == 0) break;
    lVar19 = lVar19 + -1;
    cVar2 = *pcVar13;
    pcVar13 = pcVar13 + 1;
  } while (cVar2 != '\0');
  if (lVar19 != -2) {
    _snprintf(local_248,500,&DAT_180124f30);
    lVar19 = -1;
    pcVar13 = (char *)(param_1 + 0x151df0);
    do {
      pcVar20 = pcVar13;
      if (lVar19 == 0) break;
      lVar19 = lVar19 + -1;
      pcVar20 = pcVar13 + 1;
      cVar2 = *pcVar13;
      pcVar13 = pcVar20;
    } while (cVar2 != '\0');
    lVar19 = 0;
    do {
      cVar2 = local_248[lVar19];
      pcVar20[lVar19 + -1] = cVar2;
      lVar19 = lVar19 + 1;
    } while (cVar2 != '\0');
  }
  if (DAT_180339ed0 != DAT_180339ed8) {
    DAT_180339ed8 = DAT_180339ed8 + -3;
  }
  *(undefined4 *)(param_1 + 8) = 1;
  puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
  *puVar1 = *puVar1 | 0x40;
  pcVar13 = *(char **)(param_2 + 0x9de);
  pcVar20 = local_438;
  do {
    cVar2 = *pcVar20;
    *pcVar13 = cVar2;
    pcVar20 = pcVar20 + 1;
    pcVar13 = pcVar13 + 1;
  } while (cVar2 != '\0');
  operator_delete__(local_438);
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
  return 0;
joined_r0x0001800a02fb:
  for (; pcVar20 < pcVar13; pcVar20 = pcVar20 + 1) {
    iVar8 = FUN_1800798b0(*pcVar20);
    if (iVar8 != 0) {
      _snprintf((char *)(param_1 + 0x151df0),800,&DAT_180124eb8,pcVar20);
      if (DAT_180339ed0 != DAT_180339ed8) {
        DAT_180339ed8 = DAT_180339ed8 + -3;
      }
      *(undefined4 *)(param_1 + 8) = 1;
      puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
      *puVar1 = *puVar1 | 0x40;
      pcVar13 = *(char **)(param_2 + 0x9de);
      pcVar20 = local_438;
      do {
        cVar2 = *pcVar20;
        *pcVar13 = cVar2;
        pcVar20 = pcVar20 + 1;
        pcVar13 = pcVar13 + 1;
      } while (cVar2 != '\0');
      operator_delete__(local_438);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
      return 0;
    }
  }
LAB_1800a0429:
  iVar8 = 0;
  if (*(void **)(param_2 + 0x9e6) != (void *)0x0) {
    operator_delete__(*(void **)(param_2 + 0x9e6));
    param_2[0x9e6] = 0;
    param_2[0x9e7] = 0;
    param_2[0x9e8] = 0;
    param_2[0x9e9] = 0;
  }
  piVar15 = operator_new__((longlong)*(short *)(param_1 + 0x14a792) * 0x40 + 4);
  *(int **)(param_2 + 0x9e6) = piVar15;
  *piVar15 = (int)*(short *)(param_1 + 0x14a792);
  memcpy((void *)(*(longlong *)(param_2 + 0x9e6) + 4),(void *)(param_1 + 0x6410),
         (longlong)*(short *)(param_1 + 0x14a792) << 6);
  sVar23 = 0;
  if (0 < *(short *)(param_1 + 0x14a794)) {
    do {
      iVar9 = 0;
      if (*(short *)((longlong)sVar23 * 0x13 + 0x100420 + param_1) == 0xc) {
        iVar8 = iVar8 + 1;
        if (100 < iVar8) {
          local_458 = 100;
          _snprintf((char *)(param_1 + 0x151df0),800,&DAT_180124b20,(longlong)param_2 + 3);
          if (DAT_180339ed0 != DAT_180339ed8) {
            DAT_180339ed8 = DAT_180339ed8 + -3;
          }
          *(undefined4 *)(param_1 + 8) = 1;
          if (*(void **)(param_2 + 0x9e6) != (void *)0x0) {
            operator_delete__(*(void **)(param_2 + 0x9e6));
            param_2[0x9e6] = 0;
            param_2[0x9e7] = 0;
            param_2[0x9e8] = 0;
            param_2[0x9e9] = 0;
          }
          *(uint *)(param_2 + 0x9ee) = *(uint *)(param_2 + 0x9ee) | 0x40;
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = local_438;
          do {
            cVar2 = *pcVar20;
            *pcVar13 = cVar2;
            pcVar20 = pcVar20 + 1;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          operator_delete__(local_438);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
          return 0;
        }
        if (((char)param_2[1] == '\x01') && (1 < iVar8)) {
          _snprintf((char *)(param_1 + 0x151df0),800,&DAT_180124e90,(longlong)param_2 + 3);
          if (DAT_180339ed0 != DAT_180339ed8) {
            DAT_180339ed8 = DAT_180339ed8 + -3;
          }
          *(undefined4 *)(param_1 + 8) = 1;
          if (*(void **)(param_2 + 0x9e6) != (void *)0x0) {
            operator_delete__(*(void **)(param_2 + 0x9e6));
            param_2[0x9e6] = 0;
            param_2[0x9e7] = 0;
            param_2[0x9e8] = 0;
            param_2[0x9e9] = 0;
          }
          *(uint *)(param_2 + 0x9ee) = *(uint *)(param_2 + 0x9ee) | 0x40;
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = local_438;
          do {
            cVar2 = *pcVar20;
            *pcVar13 = cVar2;
            pcVar20 = pcVar20 + 1;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          operator_delete__(local_438);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
          return 0;
        }
        if ((char)param_2[0x24] != '\0') {
          do {
            iVar10 = _stricmp((char *)((longlong)sVar23 * 0x13 + 0x100410 + param_1),
                              (char *)((longlong)iVar9 * 0x84 + 0x49 + (longlong)param_2));
            if (iVar10 == 0) {
              _snprintf((char *)(param_1 + 0x151df0),800,&DAT_180124e70,
                        (longlong)sVar23 * 0x13 + 0x100410 + param_1);
              if (DAT_180339ed0 != DAT_180339ed8) {
                DAT_180339ed8 = DAT_180339ed8 + -3;
              }
              *(undefined4 *)(param_1 + 8) = 1;
              puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
              *puVar1 = *puVar1 | 0x40;
              pcVar13 = *(char **)(param_2 + 0x9de);
              pcVar20 = local_438;
              do {
                cVar2 = *pcVar20;
                *pcVar13 = cVar2;
                pcVar20 = pcVar20 + 1;
                pcVar13 = pcVar13 + 1;
              } while (cVar2 != '\0');
              operator_delete__(local_438);
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
              return 0;
            }
            iVar9 = iVar9 + 1;
          } while (iVar9 < (int)(uint)(byte)param_2[0x24]);
        }
      }
      sVar23 = sVar23 + 1;
    } while (sVar23 < *(short *)(param_1 + 0x14a794));
    if (iVar8 != 0) {
      if ((local_440 < 5) && (local_43f < 5000)) {
        (&DAT_180339ef0)[((ulonglong)local_440 * 0x1389 + (longlong)(short)local_43f) * 0x21] = 1;
      }
      if (DAT_180339ed0 != DAT_180339ed8) {
        DAT_180339ed8 = DAT_180339ed8 + -3;
      }
      *(char *)((longlong)param_2 + 0x889) = (char)iVar8;
      *(uint *)(param_2 + 0x9ee) = *(uint *)(param_2 + 0x9ee) & 0xffffffbf;
      pcVar13 = *(char **)(param_2 + 0x9de);
      pcVar20 = local_438;
      do {
        cVar2 = *pcVar20;
        *pcVar13 = cVar2;
        pcVar20 = pcVar20 + 1;
        pcVar13 = pcVar13 + 1;
      } while (cVar2 != '\0');
      operator_delete__(local_438);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
      return 1;
    }
  }
  *(undefined4 *)(param_1 + 8) = 1;
  if (DAT_180339ed0 != DAT_180339ed8) {
    DAT_180339ed8 = DAT_180339ed8 + -3;
  }
  _snprintf((char *)(param_1 + 0x151df0),800,&DAT_180124e48,(longlong)param_2 + 3);
  if (*(void **)(param_2 + 0x9e6) != (void *)0x0) {
    operator_delete__(*(void **)(param_2 + 0x9e6));
    param_2[0x9e6] = 0;
    param_2[0x9e7] = 0;
    param_2[0x9e8] = 0;
    param_2[0x9e9] = 0;
  }
  *(uint *)(param_2 + 0x9ee) = *(uint *)(param_2 + 0x9ee) | 0x40;
  pcVar13 = *(char **)(param_2 + 0x9de);
  pcVar20 = local_438;
  do {
    cVar2 = *pcVar20;
    *pcVar13 = cVar2;
    pcVar20 = pcVar20 + 1;
    pcVar13 = pcVar13 + 1;
  } while (cVar2 != '\0');
  operator_delete__(local_438);
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
  return 0;
LAB_18009ee75:
  lVar19 = (longlong)*(short *)(param_1 + 0x14a790) * 0x20;
  if (*(int *)(lVar19 + 0x13 + param_1) == 0) {
    bVar29 = 0xff;
    sVar23 = *(short *)(lVar19 + 0x10 + param_1);
    if (sVar23 == 0) {
      bVar29 = 0;
    }
    else if (sVar23 == 7) {
      bVar29 = 1;
    }
    else if (sVar23 == 8) {
      bVar29 = 2;
    }
    if ((&DAT_180434610)[bVar29] < 1) goto LAB_18009f050;
    do {
      uVar25 = (uint)uVar26;
      iVar8 = _stricmp((char *)&local_3d8,
                       (char *)((longlong)(int)uVar25 * 0x13e0 + 3 + (&DAT_1804345e8)[bVar29]));
      if (iVar8 == 0) {
        *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x10 + param_1) = 6;
        *(uint *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x13 + param_1) = uVar25 + 30000
        ;
        local_3d8 = 0;
        local_3d0 = 0;
        local_43c = 0;
        pcVar13 = pcVar13 + 1;
        _local_42c = CONCAT21((short)uVar26,bVar29);
        uVar7 = _local_42c;
        local_408 = local_42c;
        uStack_42a = (undefined1)(uVar26 >> 8);
        local_406 = uStack_42a;
        _local_42c = uVar7;
        iVar8 = FUN_1800a08a0(param_1,&local_408);
        puVar31 = local_3f8;
        if (iVar8 != 1) {
          if (DAT_180339ed0 != DAT_180339ed8) {
            DAT_180339ed8 = DAT_180339ed8 + -3;
          }
          *(undefined4 *)(param_1 + 8) = 1;
          sprintf(local_3c8,"%s",(longlong)(int)uVar25 * 0x13e0 + 3 + (&DAT_1804345e8)[bVar29]);
          sprintf(local_358,"%s",(longlong)(int)uVar25 * 0x13e0 + 3 + (&DAT_1804345e8)[bVar29]);
          sprintf((char *)(param_1 + 0x151df0),&DAT_180125060,local_3c8,local_358);
          puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
          *puVar1 = *puVar1 | 0x40;
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = local_438;
          do {
            cVar2 = *pcVar20;
            *pcVar13 = cVar2;
            pcVar20 = pcVar20 + 1;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          operator_delete__(local_438);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
          return 0;
        }
        if (local_3f8 != (ulonglong *)0x0) {
          puVar4 = (undefined1 *)local_3f8[1];
          puVar5 = (undefined1 *)*local_3f8;
          lVar19 = (longlong)puVar4 - (longlong)puVar5 >> 0x3f;
          if (((longlong)puVar4 - (longlong)puVar5) / 3 + lVar19 != lVar19) {
            if ((local_42c < puVar4) && (puVar5 <= local_42c)) {
              if (puVar4 == (undefined1 *)local_3f8[2]) {
                FUN_18009d930(local_3f8,1);
              }
              puVar31 = local_3f8;
              FUN_18009c5f0(local_3f8 + 3,local_3f8[1],
                            ((longlong)(local_42c + -(longlong)puVar5) / 3) * 3 + *local_3f8);
            }
            else {
              if (puVar4 == (undefined1 *)local_3f8[2]) {
                FUN_18009d930(local_3f8,1);
              }
              FUN_18009c5f0(puVar31 + 3,puVar31[1],local_42c);
            }
            puVar31[1] = puVar31[1] + 3;
          }
        }
        break;
      }
      uVar25 = uVar25 + 1;
      uVar26 = (ulonglong)uVar25;
    } while ((int)uVar25 < (&DAT_180434610)[bVar29]);
    if ((&DAT_180434610)[bVar29] <= (int)uVar25) goto LAB_18009f050;
    uVar26 = (ulonglong)local_43c;
  }
  else {
LAB_18009f050:
    iVar8 = FUN_180079900(pcVar13[-1]);
    if ((iVar8 == 0) || (iVar8 = FUN_180079900(local_3d8 & 0xff), iVar8 == 0)) {
LAB_18009f1c0:
      uVar25 = local_428;
      if (*pcVar13 == '\"') {
        if ((short)local_428 < 0) {
          local_428 = (uint)*(ushort *)(param_1 + 0x14a790);
        }
        else {
          local_2e8[0] = '\0';
          memset(local_2e8 + 1,0,0x9f);
          uVar33 = uVar25 + 1;
          uVar27 = uVar33 & 0xffff;
          sVar23 = (short)uVar33;
          if (sVar23 < *(short *)(param_1 + 0x14a790)) {
            do {
              pcVar22 = (char *)(((longlong)(short)uVar27 + 1) * 0x20 + param_1);
              bVar34 = pcVar22 == (char *)0x0;
              lVar19 = 2;
              pcVar20 = pcVar22;
              pcVar12 = "#";
              do {
                if (lVar19 == 0) break;
                lVar19 = lVar19 + -1;
                bVar34 = *pcVar20 == *pcVar12;
                pcVar20 = pcVar20 + 1;
                pcVar12 = pcVar12 + 1;
              } while (bVar34);
              uVar25 = local_428;
              if (bVar34) break;
              lVar19 = -1;
              pcVar20 = local_2e8;
              do {
                pcVar12 = pcVar20;
                if (lVar19 == 0) break;
                lVar19 = lVar19 + -1;
                pcVar12 = pcVar20 + 1;
                cVar2 = *pcVar20;
                pcVar20 = pcVar12;
              } while (cVar2 != '\0');
              lVar19 = 0;
              do {
                cVar2 = pcVar22[lVar19];
                pcVar12[lVar19 + -1] = cVar2;
                lVar19 = lVar19 + 1;
              } while (cVar2 != '\0');
              uVar30 = (short)uVar27 + 1;
              uVar27 = (uint)uVar30;
            } while ((short)uVar30 < *(short *)(param_1 + 0x14a790));
          }
          uVar30 = 0;
          if (0 < DAT_180434610) {
            do {
              iVar8 = _stricmp(local_2e8,
                               (char *)((longlong)(short)uVar30 * 0x13e0 + 3 + DAT_1804345e8));
              if (iVar8 == 0) {
                lVar19 = (longlong)(short)uVar25 * 0x20;
                *(undefined8 *)(lVar19 + 0x20 + param_1) = 0;
                *(undefined8 *)(lVar19 + 0x28 + param_1) = 0;
                *(undefined2 *)(lVar19 + 0x10 + param_1) = 6;
                *(int *)(lVar19 + 0x13 + param_1) = (short)uVar30 + 30000;
                local_430._0_3_ = (uint3)uVar30 << 8;
                uVar7 = local_430._0_3_;
                local_418 = local_430._0_2_;
                local_430[2] = (undefined1)(uVar30 >> 8);
                local_416 = local_430[2];
                local_430._0_3_ = uVar7;
                iVar8 = FUN_1800a08a0(param_1,&local_418);
                puVar31 = local_3f8;
                if (iVar8 != 1) {
                  if (DAT_180339ed0 != DAT_180339ed8) {
                    DAT_180339ed8 = DAT_180339ed8 + -3;
                  }
                  *(undefined4 *)(param_1 + 8) = 1;
                  sprintf(local_358,"%s",(longlong)(short)uVar30 * 0x13e0 + 3 + DAT_1804345e8);
                  sprintf(local_3c8,"%s",(longlong)(short)uVar30 * 0x13e0 + 3 + DAT_1804345e8);
                  sprintf((char *)(param_1 + 0x151df0),&DAT_180125060,local_358,local_3c8);
                  puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
                  *puVar1 = *puVar1 | 0x40;
                  pcVar13 = *(char **)(param_2 + 0x9de);
                  pcVar20 = local_438;
                  do {
                    cVar2 = *pcVar20;
                    *pcVar13 = cVar2;
                    pcVar20 = pcVar20 + 1;
                    pcVar13 = pcVar13 + 1;
                  } while (cVar2 != '\0');
                  operator_delete__(local_438);
                  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
                  return 0;
                }
                if (local_3f8 != (ulonglong *)0x0) {
                  puVar4 = (undefined1 *)local_3f8[1];
                  puVar5 = (undefined1 *)*local_3f8;
                  uVar26 = ((longlong)puVar4 - (longlong)puVar5) / 3;
                  if (uVar26 != 0) {
                    if ((local_430 < puVar4) && (puVar5 <= local_430)) {
                      if (puVar4 == (undefined1 *)local_3f8[2]) {
                        if (0x5555555555555554 < uVar26) {
                          std::_Xlength_error("vector<T> too long");
                          pcVar6 = (code *)swi(3);
                          uVar14 = (*pcVar6)();
                          return uVar14;
                        }
                        uVar26 = uVar26 + 1;
                        uVar18 = ((longlong)local_3f8[2] - (longlong)puVar5) / 3;
                        if (uVar18 < uVar26) {
                          if (0x5555555555555555 - (uVar18 >> 1) < uVar18) {
                            uVar18 = 0;
                          }
                          else {
                            uVar18 = uVar18 + (uVar18 >> 1);
                          }
                          if (uVar18 < uVar26) {
                            uVar18 = uVar26;
                          }
                          FUN_18009d830(local_3f8,uVar18);
                        }
                      }
                      puVar31 = local_3f8;
                      FUN_18009c5f0(local_3f8 + 3,local_3f8[1],
                                    ((longlong)(local_430 + -(longlong)puVar5) / 3) * 3 + *local_3f8
                                   );
                    }
                    else {
                      if (puVar4 == (undefined1 *)local_3f8[2]) {
                        if (0x5555555555555554 < uVar26) {
                          std::_Xlength_error("vector<T> too long");
                          pcVar6 = (code *)swi(3);
                          uVar14 = (*pcVar6)();
                          return uVar14;
                        }
                        uVar26 = uVar26 + 1;
                        uVar18 = ((longlong)local_3f8[2] - (longlong)puVar5) / 3;
                        if (uVar18 < uVar26) {
                          if (0x5555555555555555 - (uVar18 >> 1) < uVar18) {
                            uVar18 = 0;
                          }
                          else {
                            uVar18 = uVar18 + (uVar18 >> 1);
                          }
                          if (uVar18 < uVar26) {
                            uVar18 = uVar26;
                          }
                          FUN_18009d830(local_3f8,uVar18);
                        }
                      }
                      FUN_18009c5f0(puVar31 + 3,puVar31[1],local_430);
                    }
                    puVar31[1] = puVar31[1] + 3;
                  }
                }
                *(short *)(param_1 + 0x14a790) = sVar23;
                local_428 = 0xffffffff;
                local_43c = 0;
                pcVar20 = pcVar13 + 1;
                if (pcVar13[1] != '.') goto LAB_18009f4fc;
                pcVar13 = pcVar13 + 2;
                uVar26 = 0;
                local_43c = 0;
                *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + -1;
                goto LAB_18009f84c;
              }
              uVar30 = uVar30 + 1;
            } while ((short)uVar30 < DAT_180434610);
          }
          pcVar12 = strstr(local_2e8,"$");
          pcVar20 = pcVar13;
          if ((pcVar12 == (char *)0x0) &&
             (*(short *)((longlong)(short)uVar25 * 0x20 + 0x30 + param_1) != 6)) {
            if (DAT_180339ed0 != DAT_180339ed8) {
              DAT_180339ed8 = DAT_180339ed8 + -3;
            }
            *(undefined4 *)(param_1 + 8) = 1;
            sprintf((char *)(param_1 + 0x151df0),"%s",&DAT_180125028);
            puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
            *puVar1 = *puVar1 | 0x40;
            pcVar13 = *(char **)(param_2 + 0x9de);
            pcVar20 = local_438;
            do {
              cVar2 = *pcVar20;
              *pcVar13 = cVar2;
              pcVar20 = pcVar20 + 1;
              pcVar13 = pcVar13 + 1;
            } while (cVar2 != '\0');
            operator_delete__(local_438);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
            return 0;
          }
LAB_18009f4fc:
          local_428 = 0xffffffff;
          pcVar13 = pcVar20;
        }
      }
      pcVar20 = local_420;
      uVar26 = 0;
      if ((*pcVar13 != ';') && (pcVar13[1] != '\0')) {
        lVar19 = (longlong)(short)local_3f0;
        iVar8 = _memicmp((&PTR_DAT_180142c00)[lVar19],&DAT_1800ef25c,2);
        if ((iVar8 == 0) ||
           (iVar8 = _memicmp((&PTR_DAT_180142c00)[lVar19],&DAT_1800f52d8,3), iVar8 == 0)) {
          uVar18 = local_3d8;
          local_3d8._4_4_ = SUB84(uVar18,4);
          local_3d8._0_4_ = (uint)CONCAT12(DAT_1800f52da,DAT_1800f52d8);
        }
        else {
          iVar8 = _memicmp((&PTR_DAT_180142c00)[lVar19],&DAT_1800f52dc,2);
          if ((iVar8 == 0) ||
             (iVar8 = _memicmp((&PTR_DAT_180142c00)[lVar19],&DAT_1800f52d4,2), iVar8 == 0)) {
            local_3d8 = CONCAT53(local_3d8._3_5_,0x524f);
          }
          else {
            iVar8 = _memicmp((&PTR_DAT_180142c00)[lVar19],&DAT_1800f52ec,2);
            if (iVar8 == 0) {
              local_3d8 = CONCAT62(local_3d8._2_6_,0x3d);
            }
            else {
              memcpy(&local_3d8,(&PTR_DAT_180142c00)[lVar19],(longlong)((int)local_3e8 + 1));
            }
          }
        }
        pcVar13 = pcVar13 + (int)local_3e8;
        lVar19 = ((longlong)*(short *)(param_1 + 0x14a790) + 1) * 0x20;
        *(ulonglong *)(lVar19 + param_1) = local_3d8;
        *(undefined8 *)(lVar19 + 8 + param_1) = local_3d0;
        *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x10 + param_1) = 1;
        if (0 < DAT_1801433f8) {
          pcVar20 = &DAT_1801441a0;
          uVar18 = uVar26;
          iVar8 = DAT_1801433f8;
          do {
            if ((*pcVar20 == 'd') &&
               (iVar9 = _stricmp(&DAT_1801441ab + (longlong)(int)uVar26 * 0x57,(char *)&local_3d8),
               iVar8 = DAT_1801433f8, iVar9 == 0)) {
              *(undefined4 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x13 + param_1) =
                   *(undefined4 *)((longlong)&DAT_1801441a7 + uVar18 * 0x57);
              *(undefined1 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x12 + param_1) = 0;
              break;
            }
            uVar25 = (int)uVar26 + 1;
            uVar26 = (ulonglong)uVar25;
            uVar18 = uVar18 + 1;
            pcVar20 = pcVar20 + 0x57;
          } while ((int)uVar25 < iVar8);
        }
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1a + param_1) =
             (short)local_420 - *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc);
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1c + param_1) =
             ((short)pcVar13 - *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc)) -
             (short)local_3e8;
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1e + param_1) =
             (short)local_3e8;
        local_3d8 = 0;
        local_3d0 = 0;
        if (0x31e < *(short *)(param_1 + 0x14a790)) {
          sprintf((char *)(param_1 + 0x151df0),&DAT_180125040,800);
          if (DAT_180339ed0 != DAT_180339ed8) {
            DAT_180339ed8 = DAT_180339ed8 + -3;
          }
          *(undefined4 *)(param_1 + 8) = 1;
          puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
          *puVar1 = *puVar1 | 0x40;
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = local_438;
          do {
            cVar2 = *pcVar20;
            *pcVar13 = cVar2;
            pcVar20 = pcVar20 + 1;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          operator_delete__(local_438);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
          return 0;
        }
        *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + 1;
        uVar26 = 0;
        local_43c = 0;
        pcVar20 = local_420;
        goto LAB_18009f9b0;
      }
      if (30000 < (ulonglong)((longlong)pcVar13 - (longlong)local_420)) {
        if (DAT_180339ed0 != DAT_180339ed8) {
          DAT_180339ed8 = DAT_180339ed8 + -3;
        }
        *(undefined4 *)(param_1 + 8) = 1;
        sprintf((char *)(param_1 + 0x151df0),&DAT_180124f08,30000);
        puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
        *puVar1 = *puVar1 | 0x40;
        pcVar13 = *(char **)(param_2 + 0x9de);
        pcVar20 = local_438;
        do {
          cVar2 = *pcVar20;
          *pcVar13 = cVar2;
          pcVar20 = pcVar20 + 1;
          pcVar13 = pcVar13 + 1;
        } while (cVar2 != '\0');
        operator_delete__(local_438);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
        return 0;
      }
      memcpy((char *)(param_1 + 0x14a8c0),local_420,(longlong)pcVar13 - (longlong)local_420);
      pcVar13[(param_1 - (longlong)pcVar20) + 0x14a8c0] = '\0';
      lVar19 = -1;
      pcVar20 = (char *)(param_1 + 0x14a8c0);
      do {
        if (lVar19 == 0) break;
        lVar19 = lVar19 + -1;
        cVar2 = *pcVar20;
        pcVar20 = pcVar20 + 1;
      } while (cVar2 != '\0');
      if ((lVar19 == -2) ||
         ((*(short *)(param_1 + 0x14a790) < 3 && ((pcVar13[-1] == '\n' || (pcVar13[-1] == '\r'))))))
      {
        if (*(short *)(param_1 + 0x14a792) == 0) {
          lVar19 = -1;
          pcVar13 = (char *)(param_1 + 0x14a8c0);
          goto code_r0x00018009ff14;
        }
      }
      else if ((0 < *(short *)(param_1 + 0x14a790)) && (iVar8 = FUN_1800a0d30(param_1), iVar8 == 0))
      {
        if (DAT_180339ed0 != DAT_180339ed8) {
          DAT_180339ed8 = DAT_180339ed8 + -3;
        }
        *(undefined4 *)(param_1 + 8) = 1;
        puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
        *puVar1 = *puVar1 | 0x40;
        pcVar13 = *(char **)(param_2 + 0x9de);
        pcVar20 = local_438;
        do {
          cVar2 = *pcVar20;
          *pcVar13 = cVar2;
          pcVar20 = pcVar20 + 1;
          pcVar13 = pcVar13 + 1;
        } while (cVar2 != '\0');
        operator_delete__(local_438);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
        return 0;
      }
      FUN_18009a620(param_1);
      if (*pcVar13 == ';') {
        pcVar13 = pcVar13 + 1;
      }
      uVar26 = (ulonglong)local_43c;
      local_420 = pcVar13;
    }
    else {
      *(undefined2 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x10 + param_1) = 3;
      *(undefined4 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x13 + param_1) = 700;
      *(undefined1 *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x12 + param_1) = 0x33;
      *(char *)((longlong)&local_3d8 + (longlong)(short)local_43c) = *pcVar13;
      uVar26 = CONCAT62((int6)(short)(local_43c >> 0x10),(short)local_43c + 1);
      local_43c = (uint)uVar26;
      pcVar13 = pcVar13 + 1;
    }
  }
LAB_18009f84c:
  pcVar20 = local_420;
  sVar23 = *(short *)(param_1 + 0x14a790);
  if (0x31e < sVar23) {
    sprintf((char *)(param_1 + 0x151df0),&DAT_180125040,800);
    if (DAT_180339ed0 != DAT_180339ed8) {
      DAT_180339ed8 = DAT_180339ed8 + -3;
    }
    *(undefined4 *)(param_1 + 8) = 1;
    puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
    *puVar1 = *puVar1 | 0x40;
    pcVar13 = *(char **)(param_2 + 0x9de);
    pcVar20 = local_438;
    do {
      cVar2 = *pcVar20;
      *pcVar13 = cVar2;
      pcVar20 = pcVar20 + 1;
      pcVar13 = pcVar13 + 1;
    } while (cVar2 != '\0');
    operator_delete__(local_438);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
    return 0;
  }
  cVar2 = *pcVar13;
  sVar32 = (short)uVar26;
  if ((((cVar2 == ' ') || (cVar2 == '\t')) || (cVar2 == '\n')) || (cVar2 == '\r')) {
    if (0 < sVar32) {
      lVar19 = (longlong)sVar23 * 0x20;
      sVar16 = *(short *)(lVar19 + 0x10 + param_1);
      if ((((sVar16 == 6) || (sVar16 == 7)) || (sVar16 == 8)) &&
         (*(int *)(lVar19 + 0x13 + param_1) != 0)) {
        iVar8 = FUN_18009a6b0(param_1,sVar23,&local_3d8,pcVar13);
        if (iVar8 == 0) {
          if (DAT_180339ed0 != DAT_180339ed8) {
            DAT_180339ed8 = DAT_180339ed8 + -3;
          }
          *(undefined4 *)(param_1 + 8) = 1;
          puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
          *puVar1 = *puVar1 | 0x40;
          pcVar13 = *(char **)(param_2 + 0x9de);
          pcVar20 = local_438;
          do {
            cVar2 = *pcVar20;
            *pcVar13 = cVar2;
            pcVar20 = pcVar20 + 1;
            pcVar13 = pcVar13 + 1;
          } while (cVar2 != '\0');
          operator_delete__(local_438);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
          return 0;
        }
      }
      else {
        *(ulonglong *)(lVar19 + 0x20 + param_1) = local_3d8;
        *(undefined8 *)(lVar19 + 0x28 + param_1) = local_3d0;
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1a + param_1) =
             (short)local_420 - *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc);
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1c + param_1) =
             ((short)pcVar13 - *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc)) - sVar32;
        *(short *)((longlong)*(short *)(param_1 + 0x14a790) * 0x20 + 0x1e + param_1) = sVar32;
      }
      local_3d8 = 0;
      local_3d0 = 0;
      if (0x31e < *(short *)(param_1 + 0x14a790)) {
        sprintf((char *)(param_1 + 0x151df0),&DAT_180125040,800);
        if (DAT_180339ed0 != DAT_180339ed8) {
          DAT_180339ed8 = DAT_180339ed8 + -3;
        }
        *(undefined4 *)(param_1 + 8) = 1;
        puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
        *puVar1 = *puVar1 | 0x40;
        pcVar13 = *(char **)(param_2 + 0x9de);
        pcVar20 = local_438;
        do {
          cVar2 = *pcVar20;
          *pcVar13 = cVar2;
          pcVar20 = pcVar20 + 1;
          pcVar13 = pcVar13 + 1;
        } while (cVar2 != '\0');
        operator_delete__(local_438);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
        return 0;
      }
      *(short *)(param_1 + 0x14a790) = *(short *)(param_1 + 0x14a790) + 1;
      uVar26 = 0;
      goto LAB_18009f988;
    }
  }
  else if (cVar2 == '{') {
    pcVar13 = pcVar13 + 1;
    local_424 = (uint)(*pcVar13 != '}');
  }
  else {
    *(char *)((longlong)&local_3d8 + (longlong)sVar32) = cVar2;
    uVar26 = CONCAT62((int6)(uVar26 >> 0x10),sVar32 + 1);
LAB_18009f988:
    local_43c = (uint)uVar26;
  }
  if (*pcVar13 == '\0') goto joined_r0x0001800a02fb;
  if (*pcVar13 == ';') {
    if (DAT_180339ed0 != DAT_180339ed8) {
      DAT_180339ed8 = DAT_180339ed8 + -3;
    }
    *(undefined4 *)(param_1 + 8) = 1;
    sprintf((char *)(param_1 + 0x151df0),&DAT_180124ed8);
    pcVar13 = *(char **)(param_2 + 0x9de);
    pcVar20 = local_438;
    do {
      cVar2 = *pcVar20;
      *pcVar13 = cVar2;
      pcVar20 = pcVar20 + 1;
      pcVar13 = pcVar13 + 1;
    } while (cVar2 != '\0');
    operator_delete__(local_438);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
  }
  else {
    pcVar13 = pcVar13 + 1;
    if ((short)uVar26 < 0x10) {
LAB_18009f9b0:
      if (*pcVar13 == '\0') goto joined_r0x0001800a02fb;
      goto LAB_18009ebd0;
    }
    sprintf((char *)(param_1 + 0x151df0),&DAT_180124ee8,0xf);
    if (DAT_180339ed0 != DAT_180339ed8) {
      DAT_180339ed8 = DAT_180339ed8 + -3;
    }
    *(undefined4 *)(param_1 + 8) = 1;
    puVar1 = (uint *)(*(longlong *)(param_1 + 0x14a796) + 0x13dc);
    *puVar1 = *puVar1 | 0x40;
    pcVar13 = *(char **)(param_2 + 0x9de);
    pcVar20 = local_438;
    do {
      cVar2 = *pcVar20;
      *pcVar13 = cVar2;
      pcVar20 = pcVar20 + 1;
      pcVar13 = pcVar13 + 1;
    } while (cVar2 != '\0');
    operator_delete__(local_438);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_448);
  }
  return 0;
}

