
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: int __cdecl CMainCalcInterface::InitMain(char * __ptr64,char * __ptr64,char *
   __ptr64,char * __ptr64) __ptr64 */

int __thiscall
CMainCalcInterface::InitMain
          (CMainCalcInterface *this,char *param_1,char *param_2,char *param_3,char *param_4)

{
  char cVar1;
  undefined8 *puVar2;
  int iVar3;
  char *pcVar4;
  undefined8 **ppuVar5;
  undefined8 *puVar6;
  undefined8 uVar7;
  CSimpleStringT<char,1> *this_00;
  longlong lVar8;
  int *piVar9;
  longlong *plVar10;
  undefined *puVar11;
  int iVar12;
  char *pcVar13;
  undefined *puVar14;
  undefined8 *puVar15;
  uint uVar16;
  longlong *plVar17;
  int *piVar18;
  undefined1 auStackY_1e8 [32];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_1b8 [8];
  undefined8 *local_1b0;
  undefined8 *local_1a8;
  CMainCalcInterface *local_1a0;
  undefined8 local_198;
  undefined8 local_190;
  undefined8 local_188;
  undefined8 local_180;
  undefined8 local_178;
  undefined4 local_170;
  undefined4 uStack_16c;
  undefined8 local_168;
  undefined8 local_160;
  char local_158 [256];
  ulonglong local_58;
  
                    /* 0xa9260  25  ?InitMain@CMainCalcInterface@@QEAAHPEAD000@Z */
  local_198 = 0xfffffffffffffffe;
  local_58 = DAT_1803397c8 ^ (ulonglong)auStackY_1e8;
  if (DAT_180435c10 == 0) {
    if (*(int *)(this + 8) == 0) {
      local_1a0 = this;
      strncpy(&DAT_180339960,param_1,0x100);
      strncpy(&DAT_180339a60,param_2,0x100);
      strncpy(&DAT_180339c60,param_3,0x100);
      lVar8 = 0;
      do {
        pcVar4 = &DAT_180339a60 + lVar8;
        *(char *)((longlong)&DAT_180339b60 + lVar8) = *pcVar4;
        lVar8 = lVar8 + 1;
      } while (*pcVar4 != '\0');
      lVar8 = -1;
      pcVar4 = (char *)&DAT_180339b60;
      do {
        pcVar13 = pcVar4;
        if (lVar8 == 0) break;
        lVar8 = lVar8 + -1;
        pcVar13 = pcVar4 + 1;
        cVar1 = *pcVar4;
        pcVar4 = pcVar13;
      } while (cVar1 != '\0');
      *(undefined4 *)(pcVar13 + -1) = DAT_180125e10;
      *(undefined2 *)(pcVar13 + 3) = DAT_180125e14;
      pcVar13[5] = DAT_180125e16;
      DAT_180339e60 = GetPrivateProfileIntA("Public","GsNum",0,&DAT_180339c60);
      GetPrivateProfileStringA("Url","DescUrl","",&DAT_180339d60,0xfe,&DAT_180339c60);
      FUN_1800a41e0();
      FUN_1800a8e60();
      FUN_1800a9060();
      FUN_1800a78e0();
      FUN_1800a7900();
      FUN_1800a8710();
      FUN_1800a4f50();
      ResetSystem(this,0xff);
      sprintf(local_158,"%sindex.dat",&DAT_180339960);
      piVar18 = &DAT_180434610;
      piVar9 = &DAT_180434610;
      plVar17 = &DAT_1804345e8;
      plVar10 = &DAT_1804345e8;
      do {
        iVar12 = 0;
        if (0 < *piVar9) {
          do {
            FUN_1800a2b00((longlong)iVar12 * 0x13e0 + *plVar10,local_158);
            iVar12 = iVar12 + 1;
          } while (iVar12 < *piVar9);
        }
        plVar10 = plVar10 + 1;
        piVar9 = piVar9 + 1;
      } while ((longlong)plVar10 < 0x180434610);
      if (DAT_180339e68 == 0) {
        sprintf(local_158,"%sPriDefault.dat",&DAT_180339a60);
        FUN_1800a7920(local_158,1);
      }
      sprintf(local_158,"%sPriGS.dat",&DAT_180339a60);
      FUN_1800a7920(local_158,0,0);
      sprintf(local_158,"%sPriCS.dat",&DAT_180339a60);
      FUN_1800a3820(local_158);
      iVar12 = 0;
      do {
        puVar14 = (undefined *)0x0;
        if (iVar12 == 0) {
          puVar11 = &DAT_1804037a8;
        }
        else if (iVar12 == 1) {
          puVar11 = &DAT_1804037c8;
        }
        else if (iVar12 == 2) {
          puVar11 = &DAT_1804037e8;
        }
        else {
          puVar11 = &DAT_180403808;
          if (iVar12 != 3) {
            puVar11 = puVar14;
          }
        }
        if (0 < *piVar18) {
          do {
            lVar8 = (longlong)(int)puVar14 * 0x13e0;
            *(short *)(lVar8 + *plVar17) = (short)puVar14;
            if ((puVar11 != (undefined *)0x0) && ((*(byte *)(lVar8 + 0x13dc + *plVar17) & 2) != 0))
            {
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                        (local_1b8,(char *)(lVar8 + 3 + *plVar17));
              puVar6 = (undefined8 *)(*(undefined8 **)(puVar11 + 8))[1];
              cVar1 = *(char *)((longlong)puVar6 + 0x59);
              puVar2 = *(undefined8 **)(puVar11 + 8);
              while (cVar1 == '\0') {
                pcVar4 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                                   ((CSimpleStringT<char,1> *)local_1b8);
                iVar3 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Compare
                                  ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                                   (puVar6 + 3),pcVar4);
                if (iVar3 < 0) {
                  puVar15 = (undefined8 *)puVar6[2];
                  puVar6 = puVar2;
                }
                else {
                  puVar15 = (undefined8 *)*puVar6;
                }
                puVar2 = puVar6;
                puVar6 = puVar15;
                cVar1 = *(char *)((longlong)puVar15 + 0x59);
              }
              local_1b0 = puVar2;
              if (puVar2 == *(undefined8 **)(puVar11 + 8)) {
LAB_1800a959c:
                local_1a8 = *(undefined8 **)(puVar11 + 8);
                ppuVar5 = &local_1a8;
              }
              else {
                pcVar4 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                                   ((CSimpleStringT<char,1> *)(puVar2 + 3));
                iVar3 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Compare
                                  (local_1b8,pcVar4);
                if (iVar3 < 0) goto LAB_1800a959c;
                ppuVar5 = &local_1b0;
              }
              if (*ppuVar5 == *(undefined8 **)(puVar11 + 8)) {
                local_190 = 0;
                local_188 = 0;
                local_180 = 0;
                local_178 = 0;
                local_170 = 0;
                uStack_16c = 0xffffffff;
                local_168 = 0;
                local_160 = 0;
                pcVar4 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                                   ((CSimpleStringT<char,1> *)local_1b8);
                lVar8 = (longlong)&local_190 - (longlong)pcVar4;
                do {
                  cVar1 = *pcVar4;
                  pcVar4[lVar8] = cVar1;
                  pcVar4 = pcVar4 + 1;
                } while (cVar1 != '\0');
                puVar6 = (undefined8 *)FUN_18006ee80(puVar11,local_1b8);
                *puVar6 = local_190;
                puVar6[1] = local_188;
                puVar6[2] = local_180;
                puVar6[3] = local_178;
                puVar6[4] = CONCAT44(uStack_16c,local_170);
                puVar6[5] = local_168;
                puVar6[6] = local_160;
              }
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_1b8);
            }
            uVar16 = (int)puVar14 + 1;
            puVar14 = (undefined *)(ulonglong)uVar16;
          } while ((int)uVar16 < *piVar18);
        }
        iVar12 = iVar12 + 1;
        plVar17 = plVar17 + 1;
        piVar18 = piVar18 + 1;
      } while (iVar12 < 5);
      if (DAT_180339e64 == 0) {
        uVar7 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                          ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                           &local_1b0,"dlls\\");
        this_00 = (CSimpleStringT<char,1> *)FUN_1800701f0(&local_1a8,&DAT_180339a60,uVar7);
        pcVar4 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(this_00);
        CreateDirectoryA(pcVar4,(LPSECURITY_ATTRIBUTES)0x0);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                  ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_1a8);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                  ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_1b0);
        FUN_180097db0();
      }
      *(undefined4 *)(local_1a0 + 8) = 1;
    }
    iVar12 = 1;
  }
  else {
    iVar12 = 0;
  }
  return iVar12;
}

