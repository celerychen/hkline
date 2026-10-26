
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_18003a270(longlong param_1,int param_2)

{
  char cVar1;
  void *_Dst;
  longlong *plVar2;
  CChartLegend *this;
  longlong *plVar3;
  bool bVar4;
  bool bVar5;
  int iVar6;
  CChartSerie *pCVar7;
  CChartSurfaceSerie *this_00;
  char *pcVar8;
  undefined8 uVar9;
  basic_string<char,std::char_traits<char>,std::allocator<char>_> *pbVar10;
  CChartPointsSerie *this_01;
  CChartBarSerie *this_02;
  CChartFixedLineSerie *this_03;
  longlong *plVar11;
  uint uVar12;
  int iVar13;
  double dVar14;
  double dVar15;
  undefined1 auStack_1e8 [32];
  undefined4 local_1c8;
  int local_1c4;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_1c0 [8];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_1b8 [8];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_1b0 [8];
  undefined8 local_1a8;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_1a0 [8];
  tagRECT local_198;
  undefined1 local_188;
  undefined7 uStack_187;
  undefined8 local_178;
  ulonglong local_170;
  undefined1 local_160;
  undefined7 uStack_15f;
  undefined8 local_150;
  ulonglong local_148;
  undefined1 local_138;
  undefined7 uStack_137;
  undefined8 local_128;
  ulonglong local_120;
  undefined1 local_110;
  undefined7 uStack_10f;
  undefined8 local_100;
  ulonglong local_f8;
  undefined1 local_e8;
  undefined7 uStack_e7;
  undefined8 local_d8;
  ulonglong local_d0;
  undefined1 local_c0;
  undefined7 uStack_bf;
  undefined8 local_b0;
  ulonglong local_a8;
  undefined1 local_98;
  undefined7 uStack_97;
  undefined8 local_88;
  ulonglong local_80;
  undefined1 local_70;
  undefined7 uStack_6f;
  undefined8 local_60;
  ulonglong local_58;
  ulonglong local_48;
  
  local_1a8 = 0xfffffffffffffffe;
  local_48 = DAT_180373300 ^ (ulonglong)auStack_1e8;
  CTDXCheckBoxList::CleanItemData(*(CTDXCheckBoxList **)(param_1 + 0x110));
  _Dst = *(void **)(param_1 + 0x120);
  if (_Dst != *(void **)(param_1 + 0x128)) {
    memmove(_Dst,*(void **)(param_1 + 0x128),0);
    *(void **)(param_1 + 0x128) = _Dst;
  }
  if (0 < *(int *)(param_1 + 0xf0)) {
    iVar13 = 0;
    local_198.left = 0;
    local_198.top = 0;
    local_198.right = 0;
    local_198.bottom = 0;
    GetWindowRect(*(HWND *)(param_1 + 0x40),&local_198);
    local_1c4 = FUN_180038f50(param_1);
    if (param_2 == 1) {
      plVar11 = (longlong *)**(longlong **)(param_1 + 0xe8);
      if (plVar11 != *(longlong **)(param_1 + 0xe8)) {
        do {
          pCVar7 = CChartCtrl::GetSerie(*(CChartCtrl **)(param_1 + 0x100),*(uint *)(plVar11 + 3));
          if (pCVar7 != (CChartSerie *)0x0) {
            iVar6 = (**(code **)(*(longlong *)pCVar7 + 0x20))(pCVar7);
            bVar4 = CChartSerie::GetSencondVerticalAxis(pCVar7);
            bVar5 = CChartSerie::GetSencondHorizontalAxis(pCVar7);
            this_03 = CChartCtrl::CreateFixedLineSerie
                                (*(CChartCtrl **)(param_1 + 0x100),bVar5,bVar4);
            if (this_03 != (CChartFixedLineSerie *)0x0) {
              local_1c8 = *(undefined4 *)(this_03 + 0x78);
              FUN_180041050(param_1 + 0x120,&local_1c8);
              CTDXCheckBoxList::SetDate
                        (*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,(__int64)this_03);
              pcVar8 = (char *)CChartSerie::GetName(pCVar7);
              if (0xf < *(ulonglong *)(pcVar8 + 0x18)) {
                pcVar8 = *(char **)pcVar8;
              }
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_1a0,pcVar8);
              CTDXCheckBoxList::ChangeItem(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13);
              if (0xf < local_a8) {
                operator_delete((void *)CONCAT71(uStack_bf,local_c0));
              }
              local_a8 = 0xf;
              uVar12 = 0;
              local_b0 = 0;
              local_c0 = 0;
              bVar4 = CTDXCheckBoxList::IsItemSelect(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13)
              ;
              CChartSerie::SetVisible((CChartSerie *)this_03,bVar4);
              iVar13 = iVar13 + 1;
              CChartLineSerie::SetWidth((CChartLineSerie *)this_03,2);
              pbVar10 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                        CChartSerie::GetName(pCVar7);
              CChartSerie::SetName((CChartSerie *)this_03,pbVar10);
              if (0xf < local_58) {
                operator_delete((void *)CONCAT71(uStack_6f,local_70));
              }
              local_58 = 0xf;
              local_60 = 0;
              local_70 = 0;
              CChartFixedLineSerie::SetPointType(this_03,1);
              CChartFixedLineSerie::SetPointSize(this_03,0,0);
              if (0 < iVar6) {
                do {
                  dVar14 = CChartXYSerie::GetYPointValue((CChartXYSerie *)pCVar7,uVar12);
                  dVar15 = CChartXYSerie::GetXPointValue((CChartXYSerie *)pCVar7,uVar12);
                  CChartXYSerie::AddPoint((CChartXYSerie *)this_03,dVar15,dVar14);
                  uVar12 = uVar12 + 1;
                } while ((int)uVar12 < iVar6);
              }
            }
          }
          if (*(char *)((longlong)plVar11 + 0x21) == '\0') {
            plVar2 = (longlong *)plVar11[2];
            if (*(char *)((longlong)plVar2 + 0x21) == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x21);
              plVar11 = plVar2;
              plVar2 = (longlong *)*plVar2;
              while (cVar1 == '\0') {
                cVar1 = *(char *)(*plVar2 + 0x21);
                plVar11 = plVar2;
                plVar2 = (longlong *)*plVar2;
              }
            }
            else {
              cVar1 = *(char *)(plVar11[1] + 0x21);
              plVar3 = (longlong *)plVar11[1];
              plVar2 = plVar11;
              while ((plVar11 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar11[2]))) {
                cVar1 = *(char *)(plVar11[1] + 0x21);
                plVar3 = (longlong *)plVar11[1];
                plVar2 = plVar11;
              }
            }
          }
        } while (plVar11 != *(longlong **)(param_1 + 0xe8));
      }
      this = *(CChartLegend **)(*(longlong *)(param_1 + 0x100) + 0x300);
      CChartLegend::SetVisible(this,(bool)this[0x84]);
    }
    else if (param_2 == 2) {
      plVar11 = (longlong *)**(longlong **)(param_1 + 0xe8);
      if (plVar11 != *(longlong **)(param_1 + 0xe8)) {
        do {
          pCVar7 = CChartCtrl::GetSerie(*(CChartCtrl **)(param_1 + 0x100),*(uint *)(plVar11 + 3));
          if (pCVar7 != (CChartSerie *)0x0) {
            iVar6 = (**(code **)(*(longlong *)pCVar7 + 0x20))(pCVar7);
            bVar4 = CChartSerie::GetSencondVerticalAxis(pCVar7);
            bVar5 = CChartSerie::GetSencondHorizontalAxis(pCVar7);
            this_02 = CChartCtrl::CreateBarSerie(*(CChartCtrl **)(param_1 + 0x100),bVar5,bVar4);
            if (this_02 != (CChartBarSerie *)0x0) {
              local_1c8 = *(undefined4 *)(this_02 + 0x78);
              FUN_180041050(param_1 + 0x120,&local_1c8);
              CTDXCheckBoxList::SetDate
                        (*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,(__int64)this_02);
              pcVar8 = (char *)CChartSerie::GetName(pCVar7);
              if (0xf < *(ulonglong *)(pcVar8 + 0x18)) {
                pcVar8 = *(char **)pcVar8;
              }
              uVar9 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                      CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                                (local_1b0,pcVar8);
              CTDXCheckBoxList::ChangeItem(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,uVar9);
              if (0xf < local_148) {
                operator_delete((void *)CONCAT71(uStack_15f,local_160));
              }
              local_148 = 0xf;
              uVar12 = 0;
              local_150 = 0;
              local_160 = 0;
              bVar4 = CTDXCheckBoxList::IsItemSelect(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13)
              ;
              CChartSerie::SetVisible((CChartSerie *)this_02,bVar4);
              iVar13 = iVar13 + 1;
              CChartBarSerie::SetBorderWidth(this_02,1);
              CChartBarSerie::SetBarWidth(this_02,local_1c4);
              pbVar10 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                        CChartSerie::GetName(pCVar7);
              CChartSerie::SetName((CChartSerie *)this_02,pbVar10);
              if (0xf < local_f8) {
                operator_delete((void *)CONCAT71(uStack_10f,local_110));
              }
              local_f8 = 0xf;
              local_100 = 0;
              local_110 = 0;
              this_02[0x70] = (CChartBarSerie)0x1;
              *(undefined8 *)(this_02 + 0x68) = 0;
              CChartBarSerie::SetStacked(this_02,false);
              CChartBarSerie::SetGroupId(this_02,DAT_18036be08);
              CChartBarSerie::m_iInterSpace = 0;
              CChartBarSerie::ShowGradient(this_02,false);
              if (0 < iVar6) {
                do {
                  dVar14 = CChartXYSerie::GetYPointValue((CChartXYSerie *)pCVar7,uVar12);
                  dVar15 = CChartXYSerie::GetXPointValue((CChartXYSerie *)pCVar7,uVar12);
                  CChartXYSerie::AddPoint((CChartXYSerie *)this_02,dVar15,dVar14);
                  uVar12 = uVar12 + 1;
                } while ((int)uVar12 < iVar6);
              }
            }
          }
          if (*(char *)((longlong)plVar11 + 0x21) == '\0') {
            plVar2 = (longlong *)plVar11[2];
            if (*(char *)((longlong)plVar2 + 0x21) == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x21);
              plVar11 = plVar2;
              plVar2 = (longlong *)*plVar2;
              while (cVar1 == '\0') {
                cVar1 = *(char *)(*plVar2 + 0x21);
                plVar11 = plVar2;
                plVar2 = (longlong *)*plVar2;
              }
            }
            else {
              cVar1 = *(char *)(plVar11[1] + 0x21);
              plVar3 = (longlong *)plVar11[1];
              plVar2 = plVar11;
              while ((plVar11 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar11[2]))) {
                cVar1 = *(char *)(plVar11[1] + 0x21);
                plVar3 = (longlong *)plVar11[1];
                plVar2 = plVar11;
              }
            }
          }
        } while (plVar11 != *(longlong **)(param_1 + 0xe8));
      }
    }
    else if (param_2 == 3) {
      plVar11 = (longlong *)**(longlong **)(param_1 + 0xe8);
      if (plVar11 != *(longlong **)(param_1 + 0xe8)) {
        do {
          pCVar7 = CChartCtrl::GetSerie(*(CChartCtrl **)(param_1 + 0x100),*(uint *)(plVar11 + 3));
          if (pCVar7 != (CChartSerie *)0x0) {
            iVar6 = (**(code **)(*(longlong *)pCVar7 + 0x20))(pCVar7);
            bVar4 = CChartSerie::GetSencondVerticalAxis(pCVar7);
            bVar5 = CChartSerie::GetSencondHorizontalAxis(pCVar7);
            this_01 = CChartCtrl::CreatePointsSerie(*(CChartCtrl **)(param_1 + 0x100),bVar5,bVar4);
            if (this_01 != (CChartPointsSerie *)0x0) {
              local_1c8 = *(undefined4 *)(this_01 + 0x78);
              FUN_180041050(param_1 + 0x120,&local_1c8);
              CTDXCheckBoxList::SetDate
                        (*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,(__int64)this_01);
              pcVar8 = (char *)CChartSerie::GetName(pCVar7);
              if (0xf < *(ulonglong *)(pcVar8 + 0x18)) {
                pcVar8 = *(char **)pcVar8;
              }
              uVar9 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                      CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                                (local_1b8,pcVar8);
              CTDXCheckBoxList::ChangeItem(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,uVar9);
              if (0xf < local_80) {
                operator_delete((void *)CONCAT71(uStack_97,local_98));
              }
              local_80 = 0xf;
              uVar12 = 0;
              local_88 = 0;
              local_98 = 0;
              bVar4 = CTDXCheckBoxList::IsItemSelect(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13)
              ;
              CChartSerie::SetVisible((CChartSerie *)this_01,bVar4);
              iVar13 = iVar13 + 1;
              pbVar10 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                        CChartSerie::GetName(pCVar7);
              CChartSerie::SetName((CChartSerie *)this_01,pbVar10);
              if (0xf < local_170) {
                operator_delete((void *)CONCAT71(uStack_187,local_188));
              }
              local_170 = 0xf;
              local_178 = 0;
              local_188 = 0;
              CChartPointsSerie::SetPointType(this_01,2);
              CChartPointsSerie::SetPointSize(this_01,6,6);
              if (0 < iVar6) {
                do {
                  dVar14 = CChartXYSerie::GetYPointValue((CChartXYSerie *)pCVar7,uVar12);
                  dVar15 = CChartXYSerie::GetXPointValue((CChartXYSerie *)pCVar7,uVar12);
                  CChartXYSerie::AddPoint((CChartXYSerie *)this_01,dVar15,dVar14);
                  uVar12 = uVar12 + 1;
                } while ((int)uVar12 < iVar6);
              }
            }
          }
          if (*(char *)((longlong)plVar11 + 0x21) == '\0') {
            plVar2 = (longlong *)plVar11[2];
            if (*(char *)((longlong)plVar2 + 0x21) == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x21);
              plVar11 = plVar2;
              plVar2 = (longlong *)*plVar2;
              while (cVar1 == '\0') {
                cVar1 = *(char *)(*plVar2 + 0x21);
                plVar11 = plVar2;
                plVar2 = (longlong *)*plVar2;
              }
            }
            else {
              cVar1 = *(char *)(plVar11[1] + 0x21);
              plVar3 = (longlong *)plVar11[1];
              plVar2 = plVar11;
              while ((plVar11 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar11[2]))) {
                cVar1 = *(char *)(plVar11[1] + 0x21);
                plVar3 = (longlong *)plVar11[1];
                plVar2 = plVar11;
              }
            }
          }
        } while (plVar11 != *(longlong **)(param_1 + 0xe8));
      }
    }
    else if ((param_2 == 4) &&
            (plVar11 = (longlong *)**(longlong **)(param_1 + 0xe8),
            plVar11 != *(longlong **)(param_1 + 0xe8))) {
      do {
        pCVar7 = CChartCtrl::GetSerie(*(CChartCtrl **)(param_1 + 0x100),*(uint *)(plVar11 + 3));
        if (pCVar7 != (CChartSerie *)0x0) {
          iVar6 = (**(code **)(*(longlong *)pCVar7 + 0x20))(pCVar7);
          bVar4 = CChartSerie::GetSencondVerticalAxis(pCVar7);
          bVar5 = CChartSerie::GetSencondHorizontalAxis(pCVar7);
          this_00 = CChartCtrl::CreateSurfaceSerie(*(CChartCtrl **)(param_1 + 0x100),bVar5,bVar4);
          if (this_00 != (CChartSurfaceSerie *)0x0) {
            local_1c8 = *(undefined4 *)(this_00 + 0x78);
            FUN_180041050(param_1 + 0x120,&local_1c8);
            CTDXCheckBoxList::SetDate
                      (*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,(__int64)this_00);
            pcVar8 = (char *)CChartSerie::GetName(pCVar7);
            if (0xf < *(ulonglong *)(pcVar8 + 0x18)) {
              pcVar8 = *(char **)pcVar8;
            }
            uVar9 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                    CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_1c0,pcVar8);
            CTDXCheckBoxList::ChangeItem(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13,uVar9);
            if (0xf < local_d0) {
              operator_delete((void *)CONCAT71(uStack_e7,local_e8));
            }
            local_d0 = 0xf;
            uVar12 = 0;
            local_d8 = 0;
            local_e8 = 0;
            bVar4 = CTDXCheckBoxList::IsItemSelect(*(CTDXCheckBoxList **)(param_1 + 0x110),iVar13);
            CChartSerie::SetVisible((CChartSerie *)this_00,bVar4);
            iVar13 = iVar13 + 1;
            pbVar10 = (basic_string<char,std::char_traits<char>,std::allocator<char>_> *)
                      CChartSerie::GetName(pCVar7);
            CChartSerie::SetName((CChartSerie *)this_00,pbVar10);
            if (0xf < local_120) {
              operator_delete((void *)CONCAT71(uStack_137,local_138));
            }
            local_120 = 0xf;
            local_128 = 0;
            local_138 = 0;
            CChartSurfaceSerie::SetFillStyle(this_00,0);
            if (0 < iVar6) {
              do {
                dVar14 = CChartXYSerie::GetYPointValue((CChartXYSerie *)pCVar7,uVar12);
                dVar15 = CChartXYSerie::GetXPointValue((CChartXYSerie *)pCVar7,uVar12);
                CChartXYSerie::AddPoint((CChartXYSerie *)this_00,dVar15,dVar14);
                uVar12 = uVar12 + 1;
              } while ((int)uVar12 < iVar6);
            }
          }
        }
        if (*(char *)((longlong)plVar11 + 0x21) == '\0') {
          plVar2 = (longlong *)plVar11[2];
          if (*(char *)((longlong)plVar2 + 0x21) == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x21);
            plVar11 = plVar2;
            plVar2 = (longlong *)*plVar2;
            while (cVar1 == '\0') {
              cVar1 = *(char *)(*plVar2 + 0x21);
              plVar11 = plVar2;
              plVar2 = (longlong *)*plVar2;
            }
          }
          else {
            cVar1 = *(char *)(plVar11[1] + 0x21);
            plVar3 = (longlong *)plVar11[1];
            plVar2 = plVar11;
            while ((plVar11 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar11[2]))) {
              cVar1 = *(char *)(plVar11[1] + 0x21);
              plVar3 = (longlong *)plVar11[1];
              plVar2 = plVar11;
            }
          }
        }
      } while (plVar11 != *(longlong **)(param_1 + 0xe8));
    }
    FUN_180039f60(param_1);
  }
  return;
}

