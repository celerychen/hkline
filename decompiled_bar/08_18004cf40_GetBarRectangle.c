
/* private: class CRect __cdecl CChartGanttSerie::GetBarRectangle(unsigned int)const __ptr64 */

long * __thiscall CChartGanttSerie::GetBarRectangle(CChartGanttSerie *this,uint param_1)

{
  longlong lVar1;
  double dVar2;
  double dVar3;
  long lVar4;
  long lVar5;
  long lVar6;
  int iVar7;
  ulonglong uVar8;
  int iVar9;
  undefined4 in_register_00000014;
  long *plVar10;
  int iVar11;
  ulonglong in_R8;
  
                    /* 0x4cf40  1630  ?GetBarRectangle@CChartGanttSerie@@AEBA?AVCRect@@I@Z */
  plVar10 = (long *)CONCAT44(in_register_00000014,param_1);
  uVar8 = in_R8 & 0xffffffff;
  lVar1 = *(longlong *)(this + 0xa0);
  dVar2 = *(double *)(lVar1 + 8 + uVar8 * 0x18);
  dVar3 = *(double *)(lVar1 + 0x10 + uVar8 * 0x18);
  lVar4 = CChartAxis::ValueToScreen
                    (*(CChartAxis **)(this + 0x18),*(double *)(lVar1 + uVar8 * 0x18),-1);
  lVar5 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),dVar2,-1);
  lVar6 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),dVar3,-1);
  iVar9 = *(int *)(this + 0xf8) + lVar6;
  iVar11 = lVar6 - *(int *)(this + 0xf8);
  lVar6 = lVar5;
  if (lVar4 < lVar5) {
    lVar6 = lVar4;
  }
  iVar7 = iVar9;
  if (iVar11 < iVar9) {
    iVar7 = iVar11;
  }
  *plVar10 = lVar6;
  if (lVar5 < lVar4) {
    lVar5 = lVar4;
  }
  plVar10[1] = iVar7;
  plVar10[2] = lVar5;
  if (iVar9 < iVar11) {
    iVar9 = iVar11;
  }
  plVar10[3] = iVar9;
  return plVar10;
}

