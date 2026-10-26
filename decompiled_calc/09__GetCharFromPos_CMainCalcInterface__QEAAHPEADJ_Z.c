
/* public: int __cdecl CMainCalcInterface::GetCharFromPos(char * __ptr64,long) __ptr64 */

int __thiscall
CMainCalcInterface::GetCharFromPos(CMainCalcInterface *this,char *param_1,long param_2)

{
  int iVar1;
  bool bVar2;
  
                    /* 0xa3750  15  ?GetCharFromPos@CMainCalcInterface@@QEAAHPEADJ@Z */
  bVar2 = param_2 < 0;
  if (bVar2) {
    param_2 = -param_2;
  }
  iVar1 = FUN_18007af40(param_1,param_2,bVar2);
  return iVar1;
}

