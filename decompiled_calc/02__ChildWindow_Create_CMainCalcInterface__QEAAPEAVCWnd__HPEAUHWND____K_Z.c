
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: class CWnd * __ptr64 __cdecl CMainCalcInterface::ChildWindow_Create(int,struct HWND__ *
   __ptr64,unsigned long) __ptr64 */

CWnd * __thiscall
CMainCalcInterface::ChildWindow_Create
          (CMainCalcInterface *this,int param_1,HWND__ *param_2,ulong param_3)

{
  ulong uVar1;
  AFX_MODULE_STATE *pAVar2;
  CWnd *pCVar3;
  void *pvVar4;
  CWnd *this_00;
  HWND pHVar5;
  undefined1 auStackY_98 [32];
  AFX_MAINTAIN_STATE2 local_50 [32];
  undefined8 local_30;
  tagRECT local_28;
  ulonglong local_18;
  
                    /* 0xa4800  8
                       ?ChildWindow_Create@CMainCalcInterface@@QEAAPEAVCWnd@@HPEAUHWND__@@K@Z */
  local_30 = 0xfffffffffffffffe;
  local_18 = DAT_1803397c8 ^ (ulonglong)auStackY_98;
  pAVar2 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_50,pAVar2);
  pCVar3 = CWnd::FromHandle(param_2);
  this_00 = (CWnd *)0x0;
  local_28.left = 0;
  local_28.top = 0;
  local_28.right = 0;
  local_28.bottom = 0;
  GetClientRect(*(HWND *)(pCVar3 + 0x40),&local_28);
  if ((param_1 == 0) || (param_1 != 1)) {
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_50);
    this_00 = (CWnd *)0x0;
  }
  else {
    pvVar4 = operator_new(0x3330);
    if (pvVar4 != (void *)0x0) {
      this_00 = (CWnd *)FUN_1800671f0(pvVar4,0);
    }
    *(undefined4 *)(this_00 + 0x19b0) = 1;
    this_00[0x126] = (CWnd)0x0;
    *(undefined2 *)(this_00 + 0x124) = 0xffff;
    (**(code **)(*(longlong *)this_00 + 0x2d0))(this_00,0x7d1,pCVar3);
    uVar1 = CWnd::GetStyle(this_00);
    CWnd::ModifyStyle(this_00,uVar1,0x50010000,1);
    pHVar5 = SetParent(*(HWND *)(this_00 + 0x40),*(HWND *)(pCVar3 + 0x40));
    CWnd::FromHandle(pHVar5);
    CWnd::SetWindowPos(this_00,(CWnd *)0x0,local_28.left + -1,local_28.top + -1,
                       (local_28.right - local_28.left) + 1,(local_28.bottom - local_28.top) + 1,
                       0x40);
    AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_50);
  }
  return this_00;
}

