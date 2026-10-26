
/* protected: virtual void __cdecl CChartAxis::GetSeriesMinMax(double & __ptr64,double & __ptr64)
   __ptr64 */

void __thiscall CChartAxis::GetSeriesMinMax(CChartAxis *this,double *param_1,double *param_2)

{
  longlong lVar1;
  longlong *plVar2;
  double local_res8;
  double local_res10;
  
                    /* 0x8410  2363  ?GetSeriesMinMax@CChartAxis@@MEAAXAEAN0@Z */
  *param_1 = 0.0;
  *param_2 = 0.0;
  local_res8 = 0.0;
  local_res10 = 0.0;
  plVar2 = (longlong *)**(longlong **)(this + 0xd8);
  if (plVar2 != *(longlong **)(this + 0xd8)) {
    if (this[0x10] == (CChartAxis)0x0) {
      (**(code **)(*(longlong *)plVar2[2] + 0x30))();
    }
    else {
      (**(code **)(*(longlong *)plVar2[2] + 0x38))();
    }
  }
  if (plVar2 != (longlong *)*(longlong *)(this + 0xd8)) {
    do {
      lVar1 = *(longlong *)plVar2[2];
      if (this[0x10] == (CChartAxis)0x0) {
        (**(code **)(lVar1 + 0x30))((longlong *)plVar2[2],&local_res8,&local_res10);
      }
      else {
        (**(code **)(lVar1 + 0x38))();
      }
      if (local_res8 < *param_1) {
        *param_1 = local_res8;
      }
      if (*param_2 <= local_res10 && local_res10 != *param_2) {
        *param_2 = local_res10;
      }
      plVar2 = (longlong *)*plVar2;
    } while (plVar2 != (longlong *)*(longlong *)(this + 0xd8));
  }
  return;
}

