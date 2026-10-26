
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Removing unreachable block (ram,0x00018009dba7) */

undefined8
FUN_18009da80(undefined8 param_1,
             CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *param_2,
             undefined4 *param_3)

{
  char cVar1;
  byte bVar2;
  int iVar3;
  int iVar4;
  CSimpleStringT<char,1> *this;
  char *pcVar5;
  byte *pbVar6;
  undefined8 **ppuVar7;
  byte *pbVar8;
  byte *pbVar9;
  undefined8 uVar10;
  char *pcVar11;
  uint uVar12;
  ulonglong uVar13;
  undefined1 *_Src;
  undefined8 *puVar14;
  undefined8 *puVar15;
  undefined8 *puVar16;
  longlong lVar17;
  bool bVar18;
  undefined1 auStack_168 [32];
  CSimpleStringT<char,1> local_148 [8];
  undefined8 *local_140;
  undefined8 *local_138;
  undefined8 *local_130;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_128 [8];
  undefined8 local_120;
  short local_118;
  byte local_116;
  undefined7 uStack_115;
  ulonglong local_106;
  ulonglong local_fe;
  undefined1 local_e8;
  undefined7 uStack_e7;
  ulonglong local_d8;
  ulonglong local_d0;
  short local_c0;
  undefined1 local_be;
  undefined7 uStack_bd;
  undefined8 local_ae;
  ulonglong local_a6;
  undefined4 local_94;
  char local_88;
  undefined8 local_87;
  undefined8 local_7f;
  undefined8 local_77;
  undefined8 local_6f;
  undefined8 local_67;
  undefined8 local_5f;
  undefined8 local_57;
  undefined4 local_4f;
  undefined2 local_4b;
  undefined1 local_49;
  ulonglong local_48;
  
  local_120 = 0xfffffffffffffffe;
  local_48 = DAT_1803397c8 ^ (ulonglong)auStack_168;
  EnterCriticalSection((LPCRITICAL_SECTION)&DAT_180339908);
  *param_3 = 0;
  iVar3 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::FindOneOf
                    (param_2,"\'");
  do {
    if (iVar3 == -1) {
      LeaveCriticalSection((LPCRITICAL_SECTION)&DAT_180339908);
      return 1;
    }
    iVar4 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Find
                      (param_2,"\'",iVar3 + 1);
    if (iVar4 == -1) {
LAB_18009e046:
      LeaveCriticalSection((LPCRITICAL_SECTION)&DAT_180339908);
      return 0;
    }
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Mid
              (param_2,(int)local_148,iVar3);
    this = (CSimpleStringT<char,1> *)
           ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Mid
                     (param_2,(int)local_128,iVar3 + 1);
    pcVar5 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(this);
    local_d0 = 0xf;
    local_d8 = 0;
    local_e8 = 0;
    uVar13 = 0xffffffffffffffff;
    pcVar11 = pcVar5;
    do {
      if (uVar13 == 0) break;
      uVar13 = uVar13 - 1;
      cVar1 = *pcVar11;
      pcVar11 = pcVar11 + 1;
    } while (cVar1 != '\0');
    FUN_180045060(&local_e8,pcVar5,~uVar13 - 1);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_128);
    uVar13 = local_d8;
    local_fe = 0xf;
    local_106 = 0;
    local_116 = 0;
    local_118 = (short)local_d8;
    if (local_d8 == 0xffffffffffffffff) {
      std::_Xlength_error("string too long");
      goto LAB_18009e046;
    }
    if (local_d8 < 0x10) {
      if (local_d8 == 0) {
        local_106 = 0;
        local_116 = 0;
      }
    }
    else {
      FUN_180042c90(&local_116,local_d8,0);
    }
    if (uVar13 != 0) {
      _Src = &local_e8;
      if (0xf < local_d0) {
        _Src = (undefined1 *)CONCAT71(uStack_e7,local_e8);
      }
      pbVar6 = &local_116;
      if (0xf < local_fe) {
        pbVar6 = (byte *)CONCAT71(uStack_115,local_116);
      }
      memcpy(pbVar6,_Src,uVar13);
      local_106 = uVar13;
      pbVar6 = &local_116;
      if (0xf < local_fe) {
        pbVar6 = (byte *)CONCAT71(uStack_115,local_116);
      }
      pbVar6[uVar13] = 0;
    }
    iVar3 = DAT_1803398c8;
    puVar16 = (undefined8 *)DAT_1803398c0[1];
    pbVar6 = (byte *)CONCAT71(uStack_115,local_116);
    cVar1 = *(char *)((longlong)puVar16 + 0x49);
    puVar15 = puVar16;
    local_130 = DAT_1803398c0;
    while (puVar14 = puVar15, cVar1 == '\0') {
      if (*(short *)(puVar14 + 3) == local_118) {
        pbVar9 = &local_116;
        if (0xf < local_fe) {
          pbVar9 = pbVar6;
        }
        pbVar8 = (byte *)((longlong)puVar14 + 0x1a);
        if (0xf < *(ulonglong *)((longlong)puVar14 + 0x32)) {
          pbVar8 = *(byte **)pbVar8;
        }
        lVar17 = (longlong)pbVar9 - (longlong)pbVar8;
        do {
          bVar2 = *pbVar8;
          uVar12 = (uint)pbVar8[lVar17];
          if (bVar2 != uVar12) break;
          pbVar8 = pbVar8 + 1;
        } while (uVar12 != 0);
        bVar18 = (int)(bVar2 - uVar12) < 0;
      }
      else {
        bVar18 = *(short *)(puVar14 + 3) < local_118;
      }
      if (bVar18) {
        puVar15 = (undefined8 *)puVar14[2];
        puVar14 = local_130;
      }
      else {
        puVar15 = (undefined8 *)*puVar14;
      }
      cVar1 = *(char *)((longlong)puVar15 + 0x49);
      local_130 = puVar14;
    }
    if (local_130 == DAT_1803398c0) {
LAB_18009dd26:
      local_138 = DAT_1803398c0;
      ppuVar7 = &local_138;
    }
    else {
      if (local_118 == *(short *)(local_130 + 3)) {
        puVar15 = (undefined8 *)((longlong)local_130 + 0x1a);
        if (0xf < *(ulonglong *)((longlong)local_130 + 0x32)) {
          puVar15 = (undefined8 *)*puVar15;
        }
        pbVar9 = &local_116;
        if (0xf < local_fe) {
          pbVar9 = pbVar6;
        }
        lVar17 = (longlong)puVar15 - (longlong)pbVar9;
        do {
          bVar2 = *pbVar9;
          uVar12 = (uint)pbVar9[lVar17];
          if (bVar2 != uVar12) break;
          pbVar9 = pbVar9 + 1;
        } while (uVar12 != 0);
        bVar18 = (int)(bVar2 - uVar12) < 0;
      }
      else {
        bVar18 = local_118 < *(short *)(local_130 + 3);
      }
      if (bVar18) goto LAB_18009dd26;
      ppuVar7 = &local_130;
    }
    if (*ppuVar7 == DAT_1803398c0) {
      cVar1 = *(char *)((longlong)puVar16 + 0x49);
      puVar15 = DAT_1803398c0;
      while (puVar14 = puVar16, cVar1 == '\0') {
        if (*(short *)(puVar14 + 3) == local_118) {
          pbVar9 = &local_116;
          if (0xf < local_fe) {
            pbVar9 = pbVar6;
          }
          pbVar8 = (byte *)((longlong)puVar14 + 0x1a);
          if (0xf < *(ulonglong *)((longlong)puVar14 + 0x32)) {
            pbVar8 = *(byte **)pbVar8;
          }
          lVar17 = (longlong)pbVar9 - (longlong)pbVar8;
          do {
            bVar2 = *pbVar8;
            uVar12 = (uint)pbVar8[lVar17];
            if (bVar2 != uVar12) break;
            pbVar8 = pbVar8 + 1;
          } while (uVar12 != 0);
          bVar18 = (int)(bVar2 - uVar12) < 0;
        }
        else {
          bVar18 = *(short *)(puVar14 + 3) < local_118;
        }
        if (bVar18) {
          puVar16 = (undefined8 *)puVar14[2];
          puVar14 = puVar15;
        }
        else {
          puVar16 = (undefined8 *)*puVar14;
        }
        cVar1 = *(char *)((longlong)puVar16 + 0x49);
        puVar15 = puVar14;
      }
      if (puVar15 == DAT_1803398c0) {
LAB_18009de18:
        local_a6 = 0xf;
        local_ae = 0;
        local_be = 0;
        local_c0 = local_118;
        FUN_180044930(&local_be,&local_116,0,0xffffffffffffffff);
        local_94 = 0;
        uVar10 = FUN_1800498e0(&DAT_1803398b8,&local_c0);
        FUN_180049e30(&DAT_1803398b8,&local_140,puVar15,uVar10);
        puVar15 = local_140;
        if (0xf < local_a6) {
          operator_delete((void *)CONCAT71(uStack_bd,local_be));
        }
      }
      else {
        if (local_118 == *(short *)(puVar15 + 3)) {
          puVar16 = (undefined8 *)((longlong)puVar15 + 0x1a);
          if (0xf < *(ulonglong *)((longlong)puVar15 + 0x32)) {
            puVar16 = (undefined8 *)*puVar16;
          }
          pbVar9 = &local_116;
          if (0xf < local_fe) {
            pbVar9 = pbVar6;
          }
          lVar17 = (longlong)puVar16 - (longlong)pbVar9;
          do {
            bVar2 = *pbVar9;
            uVar12 = (uint)pbVar9[lVar17];
            if (bVar2 != uVar12) break;
            pbVar9 = pbVar9 + 1;
          } while (uVar12 != 0);
          bVar18 = (int)(bVar2 - uVar12) < 0;
        }
        else {
          bVar18 = local_118 < *(short *)(puVar15 + 3);
        }
        if (bVar18) goto LAB_18009de18;
      }
      *(int *)((longlong)puVar15 + 0x44) = iVar3;
      if ((&local_118 < DAT_1803398e0) && (DAT_1803398d8 <= &local_118)) {
        lVar17 = ((longlong)&local_118 - (longlong)DAT_1803398d8) +
                 SUB168(SEXT816(-0x3cf3cf3cf3cf3cf3) *
                        SEXT816((longlong)&local_118 - (longlong)DAT_1803398d8),8);
        if (DAT_1803398e0 == DAT_1803398e8) {
          FUN_18004f760(&DAT_1803398d8,1);
        }
        FUN_1800456c0(&DAT_1803398f0,DAT_1803398e0,
                      DAT_1803398d8 + ((lVar17 >> 5) - (lVar17 >> 0x3f)) * 0x15);
        DAT_1803398e0 = DAT_1803398e0 + 0x15;
      }
      else {
        if (DAT_1803398e0 == DAT_1803398e8) {
          FUN_18004f760(&DAT_1803398d8,1);
        }
        FUN_180046130(&DAT_1803398f0,DAT_1803398e0,&local_118);
        DAT_1803398e0 = DAT_1803398e0 + 0x15;
      }
    }
    else {
      iVar3 = *(int *)((longlong)*ppuVar7 + 0x44);
    }
    local_88 = '\0';
    local_87 = 0;
    local_7f = 0;
    local_77 = 0;
    local_6f = 0;
    local_67 = 0;
    local_5f = 0;
    local_57 = 0;
    local_4f = 0;
    local_4b = 0;
    local_49 = 0;
    sprintf(&local_88,"%d",(ulonglong)(iVar3 + 1));
    pcVar11 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(local_148);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Replace
              (param_2,pcVar11,&local_88);
    iVar3 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::FindOneOf
                      (param_2,"\'");
    *param_3 = 1;
    if (0xf < local_fe) {
      operator_delete((void *)CONCAT71(uStack_115,local_116));
    }
    local_fe = 0xf;
    local_106 = 0;
    local_116 = 0;
    if (0xf < local_d0) {
      operator_delete((void *)CONCAT71(uStack_e7,local_e8));
    }
    local_d0 = 0xf;
    local_d8 = 0;
    local_e8 = 0;
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
              ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)local_148);
  } while( true );
}

