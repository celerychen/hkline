
/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: int __cdecl CMainCalcInterface::PopupDlg(struct HWND__ * __ptr64,unsigned char,long)
   __ptr64 */

int __thiscall
CMainCalcInterface::PopupDlg(CMainCalcInterface *this,HWND__ *param_1,uchar param_2,long param_3)

{
  uint uVar1;
  longlong lVar2;
  bool bVar3;
  AFX_MODULE_STATE *pAVar4;
  __int64 _Var5;
  char *_Source;
  uint uVar6;
  longlong lVar7;
  undefined8 uVar8;
  undefined1 auStack_4a38 [32];
  int local_4a18;
  int local_4a08 [2];
  undefined8 local_4a00;
  CMainCalcInterface *local_49f8;
  AFX_MAINTAIN_STATE2 local_49f0 [32];
  undefined8 local_49d0;
  tm local_49c8;
  CDialog local_4998 [284];
  undefined4 local_487c;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_4878 [8];
  undefined8 local_4870;
  undefined8 local_4868;
  undefined4 local_4860;
  CEdit local_485c [216];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_4784 [8];
  undefined8 local_477c;
  __time64_t local_4774;
  int local_476c;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_4768 [16];
  undefined2 local_4758;
  undefined1 local_4756;
  char local_4755 [5029];
  undefined8 local_33b0;
  undefined8 local_33a8;
  undefined4 local_33a0;
  byte local_337c;
  CDialog local_3378 [280];
  undefined4 local_3260;
  undefined2 local_3254;
  uchar local_3252;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_19d8 [6544];
  ulonglong local_48;
  undefined8 uStack_40;
  
                    /* 0xa6ed0  28  ?PopupDlg@CMainCalcInterface@@QEAAHPEAUHWND__@@EJ@Z */
  uStack_40 = 0x1800a6eee;
  local_49d0 = 0xfffffffffffffffe;
  local_48 = DAT_1803397c8 ^ (ulonglong)auStack_4a38;
  local_49f8 = this;
  pAVar4 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_49f0,pAVar4);
  uVar6 = 0;
  bVar3 = false;
  lVar7 = (longlong)param_3 * 0x13e0;
  lVar2 = (&DAT_1804345e8)[param_2];
  uVar1 = *(uint *)(lVar7 + lVar2 + 0x13dc);
  if ((uVar1 >> 0xf & 1) != 0) {
    FUN_180079400(param_1,&DAT_180125c58,0x30);
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
    return 0;
  }
  if ((uVar1 & 8) != 0) {
    FUN_180079400(param_1,&DAT_180125c40,0x30);
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
    return 0;
  }
  if ((uVar1 >> 10 & 1) != 0) {
    FUN_180079400(param_1,&DAT_180125c20,0x30);
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
    return 0;
  }
  if ((((uVar1 & 1) != 0) && ((uVar1 & 4) != 0)) && ((uVar1 >> 0x15 & 1) != 0)) {
    FUN_180079400(param_1,&DAT_180125c08,0x30);
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
    return 0;
  }
  local_4758 = 0;
  memset(&local_4756,0,0x13de);
  memcpy(&local_4758,(void *)(lVar7 + lVar2),0x13e0);
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_4a00,"");
  if ((local_337c & 4) != 0) {
    if (DAT_180339948 != 0) {
      FUN_180079400(param_1,&DAT_1800f29a8,0x30);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_4a00);
      AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
      return 0;
    }
    FUN_180097290(local_4998,0);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator=
              (local_4784,local_4755);
    local_487c = 1;
    local_4870 = local_33b0;
    local_4868 = local_33a8;
    local_4860 = local_33a0;
    local_4a08[0] = -1;
    FUN_1800682a0(&local_4758,local_4a08,0);
    if (local_4a08[0] < 0x1312d01) {
      local_4774 = _time64((__time64_t *)0x0);
      local_4774 = local_4774 + 0x1e13380;
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format(local_4768,"");
    }
    else {
      local_49c8.tm_mday = local_4a08[0] % 100;
      local_49c8.tm_mon = (local_4a08[0] / 100) % 100;
      if (local_4a08[0] / 10000 < 0x76c) {
                    /* WARNING: Subroutine does not return */
        FUN_180004180(0x80004005);
      }
      if (0xb < local_49c8.tm_mon - 1U) {
                    /* WARNING: Subroutine does not return */
        FUN_180004180(0x80004005);
      }
      if (0x1e < local_49c8.tm_mday - 1U) {
                    /* WARNING: Subroutine does not return */
        FUN_180004180(0x80004005);
      }
      local_49c8.tm_sec = 0;
      local_49c8.tm_min = 0;
      local_49c8.tm_hour = 0;
      local_49c8.tm_mon = local_49c8.tm_mon + -1;
      local_49c8.tm_year = local_4a08[0] / 10000 + -0x76c;
      local_49c8.tm_isdst = -1;
      local_4774 = _mktime64(&local_49c8);
      if (local_4774 == -1) {
                    /* WARNING: Subroutine does not return */
        FUN_180004180(0x80070057);
      }
      local_4a18 = local_4a08[0] % 100;
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                (local_4768,&DAT_1800f19d8,(ulonglong)(uint)(local_4a08[0] / 10000),
                 (ulonglong)(uint)((local_4a08[0] / 100) % 100));
      bVar3 = true;
    }
    _Var5 = CDialog::DoModal(local_4998);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
              ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_4a00,"%s",
               local_477c);
    if (_Var5 == 1) {
      if (bVar3) {
        uVar8 = 0;
      }
      else {
        if ((local_476c != 0) || (local_4a08[0] < 0x1312d01)) goto LAB_1800a72f9;
        uVar8 = 1;
      }
      FUN_180067f60(&local_4758,local_4774,uVar8,0);
    }
LAB_1800a72f9:
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_4768);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
              ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_477c);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_4784);
    CEdit::~CEdit(local_485c);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_4878);
    CDialog::~CDialog(local_4998);
    if (_Var5 != 1) goto LAB_1800a7424;
  }
  _Source = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                      ((CSimpleStringT<char,1> *)&local_4a00);
  strncpy((char *)(lVar7 + 0x13a8 + (&DAT_1804345e8)[param_2]),_Source,0x14);
  FUN_1800a1d50(lVar7 + 0x13a8 + (&DAT_1804345e8)[param_2]);
  FUN_1800a5d20(lVar7 + (&DAT_1804345e8)[param_2]);
  FUN_1800671f0(local_3378);
  local_3260 = 1;
  memset(&local_3254,0,0x13e0);
  local_3254 = (undefined2)param_3;
  local_3252 = param_2;
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
            (local_19d8,"%s",local_4a00);
  _Var5 = CDialog::DoModal(local_3378);
  if (_Var5 == 1) {
    CloseAll(local_49f8);
  }
  uVar6 = (uint)(_Var5 == 1);
  FUN_1800a5f10((&DAT_1804345e8)[param_2] + lVar7);
  FUN_180065c30(local_3378);
LAB_1800a7424:
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_4a00);
  AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_49f0);
  return uVar6;
}

