
/* WARNING: Removing unreachable block (ram,0x00018005305b) */
/* public: bool __cdecl CChartSerie::ValueToScreen(double,double,class CPoint & __ptr64,void *
   __ptr64,int)const __ptr64 */

bool __thiscall
CChartSerie::ValueToScreen
          (CChartSerie *this,double param_1,double param_2,CPoint *param_3,void *param_4,int param_5
          )

{
  char cVar1;
  long lVar2;
  
                    /* 0x53010  4894  ?ValueToScreen@CChartSerie@@QEBA_NNNAEAVCPoint@@PEAXH@Z */
  cVar1 = (**(code **)(**(longlong **)(this + 0x18) + 0x10))(*(longlong **)(this + 0x18),param_4);
  if (cVar1 == '\0') {
    lVar2 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),param_1,-1);
  }
  else {
    lVar2 = 0;
  }
  *(long *)param_3 = lVar2;
  lVar2 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),param_2,param_5);
  *(long *)(param_3 + 4) = lVar2;
  return true;
}

