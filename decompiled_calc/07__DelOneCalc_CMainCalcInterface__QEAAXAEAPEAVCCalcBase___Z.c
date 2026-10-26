
/* public: void __cdecl CMainCalcInterface::DelOneCalc(class CCalcBase * __ptr64 & __ptr64) __ptr64
    */

void __thiscall CMainCalcInterface::DelOneCalc(CMainCalcInterface *this,CCalcBase **param_1)

{
  CCalcBase *pCVar1;
  
                    /* 0xa3720  13  ?DelOneCalc@CMainCalcInterface@@QEAAXAEAPEAVCCalcBase@@@Z */
  pCVar1 = *param_1;
  if (pCVar1 != (CCalcBase *)0x0) {
    (*(code *)**(undefined8 **)pCVar1)(pCVar1,1);
    *param_1 = (CCalcBase *)0x0;
  }
  return;
}

