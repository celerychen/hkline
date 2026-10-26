
/* public: void __cdecl CMainCalcInterface::ChildWindow_Delete(class CWnd * __ptr64 & __ptr64)
   __ptr64 */

void __thiscall CMainCalcInterface::ChildWindow_Delete(CMainCalcInterface *this,CWnd **param_1)

{
  CWnd *pCVar1;
  AFX_MODULE_STATE *pAVar2;
  undefined8 in_R8;
  undefined8 in_R9;
  undefined8 uVar3;
  AFX_MAINTAIN_STATE2 local_30 [40];
  
                    /* 0xa4990  9  ?ChildWindow_Delete@CMainCalcInterface@@QEAAXAEAPEAVCWnd@@@Z */
  uVar3 = 0xfffffffffffffffe;
  pAVar2 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_30,pAVar2);
  pCVar1 = *param_1;
  if ((pCVar1 != (CWnd *)0x0) && (*(longlong *)(pCVar1 + 0x40) != 0)) {
    (**(code **)(*(longlong *)pCVar1 + 0xd0))();
    pCVar1 = *param_1;
    if (pCVar1 != (CWnd *)0x0) {
      (**(code **)(*(longlong *)pCVar1 + 8))(pCVar1,1,in_R8,in_R9,uVar3);
    }
    *param_1 = (CWnd *)0x0;
  }
  AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_30);
  return;
}

