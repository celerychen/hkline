
/* private: class CRect __cdecl CChartBarSerie::GetBarRectangle(unsigned int,int)const __ptr64 */

int * __thiscall CChartBarSerie::GetBarRectangle(CChartBarSerie *this,uint param_1,int param_2)

{
  longlong lVar1;
  double dVar2;
  undefined8 uVar3;
  double dVar4;
  double dVar5;
  double dVar6;
  int iVar7;
  bool bVar8;
  double dVar9;
  double dVar10;
  char cVar11;
  uint uVar12;
  int iVar13;
  long lVar14;
  int iVar15;
  undefined4 in_register_00000014;
  int *piVar16;
  longlong *plVar17;
  int iVar18;
  int in_R9D;
  int iVar19;
  int iVar20;
  ulonglong uVar21;
  int local_res18;
  
                    /* 0x1dbb0  1629  ?GetBarRectangle@CChartBarSerie@@AEBA?AVCRect@@IH@Z */
  piVar16 = (int *)CONCAT44(in_register_00000014,param_1);
  lVar1 = *(longlong *)(this + 0xa0);
  uVar21 = (ulonglong)(uint)param_2;
  dVar2 = *(double *)(lVar1 + uVar21 * 0x18);
  uVar3 = *(undefined8 *)(lVar1 + 0x10 + uVar21 * 0x18);
  dVar4 = *(double *)(lVar1 + 8 + uVar21 * 0x18);
  if (dVar4 == DAT_180372788) {
    piVar16[0] = 0;
    piVar16[1] = 0;
    piVar16[2] = 0;
    piVar16[3] = 0;
  }
  else {
    plVar17 = (longlong *)**(longlong **)(this + 0x130);
    bVar8 = false;
    if ((this[0x128] != (CChartBarSerie)0x0) &&
       (bVar8 = false, (CChartBarSerie *)plVar17[2] != this)) {
      bVar8 = true;
    }
    dVar5 = 0.0;
    dVar6 = 0.0;
    if ((bVar8) &&
       (dVar5 = 0.0, dVar6 = 0.0, dVar9 = 0.0, dVar10 = 0.0, plVar17 != *(longlong **)(this + 0x130)
       )) {
      do {
        dVar6 = dVar10;
        dVar5 = dVar9;
        uVar12 = (**(code **)(*(longlong *)plVar17[2] + 0x20))();
        if ((uint)param_2 < uVar12) {
          if ((CChartBarSerie *)plVar17[2] == this) break;
          dVar5 = dVar5 + *(double *)(*(longlong *)(plVar17[2] + 0xa0) + uVar21 * 0x18);
          dVar6 = dVar6 + *(double *)(*(longlong *)(plVar17[2] + 0xa0) + 8 + uVar21 * 0x18);
        }
        plVar17 = (longlong *)*plVar17;
        dVar9 = dVar5;
        dVar10 = dVar6;
      } while (plVar17 != (longlong *)*(longlong *)(this + 0x130));
    }
    if (this[0xf8] == (CChartBarSerie)0x0) {
      if (bVar8) {
        lVar14 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),dVar6,-1);
        iVar18 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),dVar4 + dVar6,-1);
      }
      else {
        iVar18 = CChartAxis::ValueToScreen
                           (*(CChartAxis **)(this + 0x10),dVar4,*(int *)(this + 0x74));
        if (this[0x70] == (CChartBarSerie)0x0) {
          lVar14 = CChartAxis::ValueToScreen
                             (*(CChartAxis **)(this + 0x10),*(double *)(this + 0x68),-1);
        }
        else {
          iVar13 = CChartAxis::GetPosition(*(CChartAxis **)(this + 0x18));
          lVar14 = (int)((double)(*(int *)(this + 100) - *(int *)(this + 0x5c)) *
                        ((double)iVar13 / 100.0)) + *(int *)(this + 0x5c);
        }
      }
      cVar11 = (**(code **)(**(longlong **)(this + 0x18) + 0x10))(*(longlong **)(this + 0x18),uVar3)
      ;
      if (cVar11 == '\0') {
        local_res18 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),dVar2,-1);
      }
      else if (local_res18 == -1) {
        piVar16[0] = 0;
        piVar16[1] = 0;
        piVar16[2] = 0;
        piVar16[3] = 0;
        return piVar16;
      }
      local_res18 = local_res18 + in_R9D;
      iVar13 = local_res18 + *(int *)(this + 0x100);
    }
    else {
      if (bVar8) {
        local_res18 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),dVar5,-1);
        iVar13 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),dVar2 + dVar5,-1);
      }
      else {
        iVar13 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x18),dVar2,-1);
        if (this[0x70] == (CChartBarSerie)0x0) {
          local_res18 = CChartAxis::ValueToScreen
                                  (*(CChartAxis **)(this + 0x18),*(double *)(this + 0x68),-1);
        }
        else {
          iVar18 = CChartAxis::GetPosition(*(CChartAxis **)(this + 0x10));
          local_res18 = (int)((double)(*(int *)(this + 0x60) - *(int *)(this + 0x58)) *
                             ((double)iVar18 / 100.0)) + *(int *)(this + 0x58);
        }
      }
      lVar14 = CChartAxis::ValueToScreen(*(CChartAxis **)(this + 0x10),dVar4,-1);
      lVar14 = in_R9D + lVar14;
      iVar18 = lVar14 + *(int *)(this + 0x100);
    }
    iVar20 = iVar13;
    if (local_res18 < iVar13) {
      iVar20 = local_res18;
    }
    iVar19 = iVar18;
    if (lVar14 < iVar18) {
      iVar19 = lVar14;
    }
    if (iVar13 < local_res18) {
      iVar13 = local_res18;
    }
    if (iVar18 < lVar14) {
      iVar18 = lVar14;
    }
    if ((this[0x150] != (CChartBarSerie)0x0) && (dVar4 < 0.0)) {
      iVar7 = (iVar13 - iVar20) / 3;
      iVar15 = (iVar18 - iVar19) / 2;
      if (iVar7 < iVar18 - iVar19) {
        iVar15 = iVar7;
      }
      iVar19 = iVar19 - iVar15;
      iVar18 = iVar18 - iVar15;
    }
    if (iVar18 - iVar19 < 2) {
      iVar19 = iVar19 + -2 + (iVar18 - iVar19);
    }
    *piVar16 = iVar20;
    piVar16[1] = iVar19;
    piVar16[2] = iVar13;
    piVar16[3] = iVar18;
  }
  return piVar16;
}

