
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: int __cdecl CMainCalcInterface::PopupMainDlg(struct HWND__ * __ptr64) __ptr64 */

int __thiscall CMainCalcInterface::PopupMainDlg(CMainCalcInterface *this,HWND__ *param_1)

{
  AFX_MODULE_STATE *pAVar1;
  undefined1 auStack_e18 [32];
  undefined8 local_df8;
  AFX_MAINTAIN_STATE2 local_df0 [40];
  CDialog local_dc8 [3504];
  ulonglong local_18;
  
                    /* 0xa6e40  29  ?PopupMainDlg@CMainCalcInterface@@QEAAHPEAUHWND__@@@Z */
  local_df8 = 0xfffffffffffffffe;
  local_18 = DAT_1803397c8 ^ (ulonglong)auStack_e18;
  pAVar1 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_df0,pAVar1);
  FUN_180070290(local_dc8,0);
  CDialog::DoModal(local_dc8);
  CloseAll(this);
  FUN_180070450(local_dc8);
  AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_df0);
  return 1;
}

