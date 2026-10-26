
/* public: long __cdecl CChartAxis::ValueToScreen(double,int)const __ptr64 */

long __thiscall CChartAxis::ValueToScreen(CChartAxis *this,double param_1,int param_2)

{
  int iVar1;
  int iVar2;
  long lVar3;
  
                    /* 0x7a40  4892  ?ValueToScreen@CChartAxis@@QEBAJNH@Z */
  if (*(double *)(this + 0x20) == *(double *)(this + 0x28)) {
    iVar1 = *(int *)(this + 0x44);
    iVar2 = (int)((double)(int)(double)((ulonglong)
                                        ((double)(*(int *)(this + 0x48) - iVar1) * DAT_18027c690) &
                                       DAT_18027c680) * (param_1 / *(double *)(this + 0x20)));
    if (this[0x10] == (CChartAxis)0x0) {
      return iVar1 - iVar2;
    }
    return iVar2 + iVar1;
  }
  if (this[0x41] != (CChartAxis)0x0) {
                    /* WARNING: Could not recover jumptable at 0x000180007aa5. Too many branches */
                    /* WARNING: Treating indirect jump as call */
    lVar3 = (**(code **)(*(longlong *)this + 0x40))();
    return lVar3;
  }
                    /* WARNING: Could not recover jumptable at 0x000180007aa1. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  lVar3 = (**(code **)(*(longlong *)this + 0x48))();
  return lVar3;
}

