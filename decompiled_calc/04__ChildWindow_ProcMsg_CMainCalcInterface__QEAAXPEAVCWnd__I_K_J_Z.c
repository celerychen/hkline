
/* public: void __cdecl CMainCalcInterface::ChildWindow_ProcMsg(class CWnd * __ptr64,unsigned
   int,unsigned __int64,__int64) __ptr64 */

void __thiscall
CMainCalcInterface::ChildWindow_ProcMsg
          (CMainCalcInterface *this,CWnd *param_1,uint param_2,__uint64 param_3,__int64 param_4)

{
  AFX_MODULE_STATE *pAVar1;
  AFX_MAINTAIN_STATE2 local_30 [40];
  
                    /* 0xa4a00  10  ?ChildWindow_ProcMsg@CMainCalcInterface@@QEAAXPEAVCWnd@@I_K_J@Z
                        */
  pAVar1 = (AFX_MODULE_STATE *)FUN_1800c19f8();
  AFX_MAINTAIN_STATE2::AFX_MAINTAIN_STATE2(local_30,pAVar1);
  if (param_1 != (CWnd *)0x0) {
    if (param_2 == 5) {
      CWnd::SetWindowPos(param_1,(CWnd *)0x0,((uint)param_3 & 0xffff) - 1,
                         ((uint)(param_3 >> 0x10) & 0xffff) - 1,((uint)param_4 & 0xffff) + 1,
                         ((uint)((ulonglong)param_4 >> 0x10) & 0xffff) + 1,0x40);
    }
    else {
      SendMessageA(*(HWND *)(param_1 + 0x40),param_2,param_3,param_4);
    }
  }
  AFX_MAINTAIN_STATE2::~AFX_MAINTAIN_STATE2(local_30);
  return;
}

