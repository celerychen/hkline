
/* public: class CCalcBase * __ptr64 __cdecl CMainCalcInterface::NewOneCalc(int,long) __ptr64 */

CCalcBase * __thiscall
CMainCalcInterface::NewOneCalc(CMainCalcInterface *this,int param_1,long param_2)

{
  void *pvVar1;
  CCalcBase *pCVar2;
  
                    /* 0xa36e0  27  ?NewOneCalc@CMainCalcInterface@@QEAAPEAVCCalcBase@@HJ@Z */
  pvVar1 = operator_new(0xfee3);
  if (pvVar1 == (void *)0x0) {
    pCVar2 = (CCalcBase *)0x0;
  }
  else {
    pCVar2 = (CCalcBase *)FUN_18008fbd0(pvVar1,param_1);
  }
  return pCVar2;
}

