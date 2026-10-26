
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: int __cdecl CMainCalcInterface::AutoImportExport(int,char const * __ptr64,char const *
   __ptr64,int & __ptr64,int & __ptr64) __ptr64 */

int __thiscall
CMainCalcInterface::AutoImportExport
          (CMainCalcInterface *this,int param_1,char *param_2,char *param_3,int *param_4,
          int *param_5)

{
  char cVar1;
  int iVar2;
  int iVar3;
  long lVar4;
  AFX_MODULE_STATE *pAVar5;
  undefined8 uVar6;
  CStringT<char,class_StrTraitMFC_DLL<char,class_ATL::ChTraitsCRT<char>_>_> *pCVar7;
  undefined8 uVar8;
  longlong lVar9;
  ulonglong uVar10;
  char *pcVar11;
  char *pcVar12;
  undefined1 uVar13;
  bool bVar14;
  undefined1 auStack_1d8 [32];
  int *local_1b8;
  undefined2 local_1b0;
  undefined4 local_1a8;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_198 [8];
  int local_190 [2];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_188 [8];
  AFX_MAINTAIN_STATE2 local_180 [32];
  undefined8 local_160;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *local_158;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_150 [8];
  char local_148 [256];
  ulonglong local_48;
  
                    /* 0xa7470  7  ?AutoImportExport@CMainCalcInterface@@QEAAHHPEBD0AEAH1@Z */
  local_160 = 0xfffffffffffffffe;
  local_48 = DAT_1803397c8 ^ (ulonglong)auStack_1d8;
  uVar13 = local_48 == 0;
  local_190[0] = param_1;
  pAVar5 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_180,pAVar5);
  lVar9 = 0xe;
  pcVar11 = param_2;
  pcVar12 = "_directshare_";
  do {
    if (lVar9 == 0) break;
    lVar9 = lVar9 + -1;
    uVar13 = *pcVar11 == *pcVar12;
    pcVar11 = pcVar11 + 1;
    pcVar12 = pcVar12 + 1;
  } while ((bool)uVar13);
  if ((bool)uVar13) {
    iVar3 = *param_4;
    if ((iVar3 < 5) && (-1 < iVar3)) {
      iVar2 = *param_5;
      if ((iVar2 < (int)(&DAT_180434610)[iVar3]) && (-1 < iVar2)) {
        lVar9 = (longlong)iVar2 * 0x13e0 + (&DAT_1804345e8)[iVar3];
        if (lVar9 == 0) {
          AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
          return 0;
        }
        FUN_1800a5d20(lVar9);
        local_148[0] = '\0';
        memset(local_148 + 1,0,0xfe);
        sprintf(local_148,"http://www.treeid/shareformula %d|%s",(ulonglong)*(byte *)(lVar9 + 2),
                lVar9 + 3);
        uVar10 = 0xffffffffffffffff;
        pcVar11 = local_148;
        do {
          if (uVar10 == 0) break;
          uVar10 = uVar10 - 1;
          cVar1 = *pcVar11;
          pcVar11 = pcVar11 + 1;
        } while (cVar1 != '\0');
        if ((~uVar10 - 1 != 0) && (DAT_180339938 != (code *)0x0)) {
          local_1a8 = 0;
          local_1b0 = 2;
          local_1b8 = (int *)CONCAT62(local_1b8._2_6_,0xf);
          (*DAT_180339938)(0,0xffffffff,local_148,~uVar10 - 1 & 0xffffffff);
        }
        FUN_1800a5f10(lVar9);
        AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
        return 1;
      }
    }
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
    iVar3 = 0;
  }
  else {
    lVar9 = 0x11;
    pcVar11 = param_2;
    pcVar12 = "_directplatform_";
    do {
      if (lVar9 == 0) break;
      lVar9 = lVar9 + -1;
      uVar13 = *pcVar11 == *pcVar12;
      pcVar11 = pcVar11 + 1;
      pcVar12 = pcVar12 + 1;
    } while ((bool)uVar13);
    if ((bool)uVar13) {
      iVar3 = *param_4;
      if ((iVar3 < 5) && (-1 < iVar3)) {
        iVar2 = *param_5;
        if ((iVar2 < (int)(&DAT_180434610)[iVar3]) && (-1 < iVar2)) {
          lVar9 = (longlong)iVar2 * 0x13e0 + (&DAT_1804345e8)[iVar3];
          if (lVar9 == 0) {
            AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
            return 0;
          }
          FUN_1800a5d20(lVar9);
          local_148[0] = '\0';
          memset(local_148 + 1,0,0xfe);
          sprintf(local_148,"http://www.treeid/shareformula2%d|%s",(ulonglong)*(byte *)(lVar9 + 2),
                  lVar9 + 3);
          uVar10 = 0xffffffffffffffff;
          pcVar11 = local_148;
          do {
            if (uVar10 == 0) break;
            uVar10 = uVar10 - 1;
            cVar1 = *pcVar11;
            pcVar11 = pcVar11 + 1;
          } while (cVar1 != '\0');
          if ((~uVar10 - 1 != 0) && (DAT_180339938 != (code *)0x0)) {
            local_1a8 = 0;
            local_1b0 = 2;
            local_1b8 = (int *)CONCAT62(local_1b8._2_6_,0xf);
            (*DAT_180339938)(0,0xffffffff,local_148,~uVar10 - 1 & 0xffffffff);
          }
          FUN_1800a5f10(lVar9);
          AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
          return 1;
        }
      }
      AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
      iVar3 = 0;
    }
    else {
      lVar4 = 0;
      bVar14 = true;
      lVar9 = 7;
      pcVar11 = param_2;
      pcVar12 = "_json_";
      do {
        if (lVar9 == 0) break;
        lVar9 = lVar9 + -1;
        bVar14 = *pcVar11 == *pcVar12;
        pcVar11 = pcVar11 + 1;
        pcVar12 = pcVar12 + 1;
      } while (bVar14);
      if (local_190[0] == 0) {
        if (bVar14) {
          uVar6 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_198,param_3);
          iVar3 = FUN_18007ffc0(uVar6,param_4,param_5);
        }
        else {
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_188,"");
          iVar3 = _strnicmp(param_2,"_expire",7);
          if (iVar3 == 0) {
            lVar4 = atol(param_2 + 7);
          }
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                    ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)local_190,
                     param_2);
          iVar3 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Find
                            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                             local_190,"_productid",0);
          if (-1 < iVar3) {
            pCVar7 = (CStringT<char,class_StrTraitMFC_DLL<char,class_ATL::ChTraitsCRT<char>_>_> *)
                     ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Mid
                               ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                                local_190,(int)local_198);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator=
                      (local_188,pCVar7);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_198);
          }
          local_158 = local_198;
          uVar6 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_198,param_3);
          uVar8 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                            (local_150,
                             (CStringT<char,class_StrTraitMFC_DLL<char,class_ATL::ChTraitsCRT<char>_>_>
                              *)local_188);
          local_1b8 = param_5;
          iVar3 = FUN_18007e990(lVar4,uVar8,uVar6,param_4);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                    ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)local_190);
          ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
          ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_188);
        }
        DAT_1803398b0 = 1;
      }
      else if (bVar14) {
        uVar6 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_198,param_3);
        iVar3 = FUN_18007d650(uVar6,(char)*param_4,*param_5);
      }
      else {
        uVar6 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_198,param_3);
        iVar3 = FUN_18007c060(uVar6,(char)*param_4,*param_5,0);
      }
      AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_180);
    }
  }
  return iVar3;
}

