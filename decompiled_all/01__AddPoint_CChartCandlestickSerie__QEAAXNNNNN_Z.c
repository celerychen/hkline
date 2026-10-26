
/* public: void __cdecl CChartCandlestickSerie::AddPoint(double,double,double,double,double) __ptr64
    */

void __thiscall
CChartCandlestickSerie::AddPoint
          (CChartCandlestickSerie *this,double param_1,double param_2,double param_3,double param_4,
          double param_5)

{
  CDC *pCVar1;
  
                    /* 0x20530  928  ?AddPoint@CChartCandlestickSerie@@QEAAXNNNNN@Z */
  FUN_180021f80(this + 0x80);
  if (this[0x48] != (CChartCandlestickSerie)0x0) {
    CChartSerie::RefreshAutoAxes((CChartSerie *)this,false);
    pCVar1 = CChartCtrl::GetDC(*(CChartCtrl **)(this + 8));
    (**(code **)(*(longlong *)this + 0x78))(this,pCVar1);
    InvalidateRect(*(HWND *)(*(longlong *)(this + 8) + 0x40),(RECT *)0x0,1);
  }
  return;
}

