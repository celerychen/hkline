
/* public: virtual double __cdecl CChartAxis::ScreenToValue(long)const __ptr64 */

double __thiscall CChartAxis::ScreenToValue(CChartAxis *this,long param_1)

{
  double dVar1;
  int iVar2;
  
                    /* 0x8110  3901  ?ScreenToValue@CChartAxis@@UEBANJ@Z */
  dVar1 = *(double *)(this + 0x28);
  if (*(double *)(this + 0x20) == dVar1) {
    return dVar1;
  }
  if (this[0x10] == (CChartAxis)0x0) {
    if (this[0x11] != (CChartAxis)0x0) {
      iVar2 = param_1 - *(int *)(this + 0x48);
      goto LAB_18000814a;
    }
    iVar2 = *(int *)(this + 0x44);
  }
  else {
    if (this[0x11] == (CChartAxis)0x0) {
      iVar2 = param_1 - *(int *)(this + 0x44);
      goto LAB_18000814a;
    }
    iVar2 = *(int *)(this + 0x48);
  }
  iVar2 = iVar2 - param_1;
LAB_18000814a:
  return ((double)iVar2 /
         (double)(int)(double)((ulonglong)(double)(*(int *)(this + 0x48) - *(int *)(this + 0x44)) &
                              DAT_18027c680)) * (*(double *)(this + 0x20) - dVar1) + dVar1;
}

