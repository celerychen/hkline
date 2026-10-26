
void FUN_180039f60(longlong param_1)

{
  char cVar1;
  int iVar2;
  longlong lVar3;
  longlong lVar4;
  int iVar5;
  CChartSerie *this;
  undefined8 *puVar6;
  undefined8 **ppuVar7;
  CChartBarSerie *pCVar8;
  char *pcVar9;
  CChartFixedLineSerie *this_00;
  CChartPointsSerie *this_01;
  undefined8 *puVar10;
  int iVar11;
  uint uVar12;
  ulonglong uVar14;
  int iVar15;
  ulonglong uVar16;
  undefined8 *local_res8;
  undefined8 *local_res10;
  ulonglong uVar13;
  
  lVar3 = *(longlong *)(param_1 + 0x110);
  if (((lVar3 != 0) && (*(longlong *)(param_1 + 0x100) != 0)) &&
     (iVar11 = (int)(*(longlong *)(param_1 + 0x150) - *(longlong *)(param_1 + 0x148) >> 2),
     0 < iVar11)) {
    lVar4 = *(longlong *)(lVar3 + 0x150);
    lVar3 = *(longlong *)(lVar3 + 0x148);
    iVar5 = FUN_180038f50();
    CChartCtrl::EnableRefresh(*(CChartCtrl **)(param_1 + 0x100),false);
    uVar16 = 0;
    iVar15 = (int)(lVar4 - lVar3 >> 3);
    uVar13 = uVar16;
    uVar14 = uVar16;
    if (0 < iVar15) {
      do {
        this = (CChartSerie *)
               CTDXCheckBoxList::GetData(*(CTDXCheckBoxList **)(param_1 + 0x110),(int)uVar13);
        if ((this != (CChartSerie *)0x0) && (this[0x48] != (CChartSerie)0x0)) {
          CChartSerie::SetColor(this,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
          iVar2 = *(int *)(param_1 + 0x118);
          if (iVar2 == 0) {
            puVar10 = (undefined8 *)(*(undefined8 **)(param_1 + 0xe8))[1];
            cVar1 = *(char *)((longlong)puVar10 + 0x21);
            local_res8 = *(undefined8 **)(param_1 + 0xe8);
            while (cVar1 == '\0') {
              if (*(int *)(puVar10 + 3) < *(int *)(this + 0x78)) {
                puVar6 = (undefined8 *)puVar10[2];
                puVar10 = local_res8;
              }
              else {
                puVar6 = (undefined8 *)*puVar10;
              }
              local_res8 = puVar10;
              puVar10 = puVar6;
              cVar1 = *(char *)((longlong)puVar6 + 0x21);
            }
            if ((local_res8 == *(undefined8 **)(param_1 + 0xe8)) ||
               (*(int *)(this + 0x78) < *(int *)(local_res8 + 3))) {
              local_res10 = *(undefined8 **)(param_1 + 0xe8);
              ppuVar7 = &local_res10;
            }
            else {
              ppuVar7 = &local_res8;
            }
            if (*ppuVar7 != *(undefined8 **)(param_1 + 0xe8)) {
              iVar2 = *(int *)((longlong)*ppuVar7 + 0x1c);
              if (iVar2 == 0) {
LAB_18003a1e5:
                this_01 = (CChartPointsSerie *)
                          __RTDynamicCast(this,0,&CChartSerie::RTTI_Type_Descriptor,
                                          &CChartPointsSerie::RTTI_Type_Descriptor,0);
                if (this_01 != (CChartPointsSerie *)0x0) {
                  CChartPointsSerie::SetBorderColor
                            (this_01,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
                }
              }
              else {
                if (iVar2 == 2) goto LAB_18003a142;
                if ((iVar2 == 3) &&
                   (pCVar8 = (CChartBarSerie *)
                             __RTDynamicCast(this,0,&CChartSerie::RTTI_Type_Descriptor,
                                             &CChartBarSerie::RTTI_Type_Descriptor,0),
                   pCVar8 != (CChartBarSerie *)0x0)) {
                  CChartBarSerie::SetBorderColor
                            (pCVar8,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
                  local_res8 = (undefined8 *)CONCAT44(local_res8._4_4_,9);
                  pcVar9 = (char *)FUN_1800415b0(*(longlong *)(param_1 + 0x108) + 0x100,&local_res8)
                  ;
                  if (*pcVar9 != '\0') {
                    CChartBarSerie::SetBarWidth(pCVar8,iVar5);
                  }
                }
              }
            }
          }
          else if (iVar2 == 1) {
LAB_18003a142:
            this_00 = (CChartFixedLineSerie *)
                      __RTDynamicCast(this,0,&CChartSerie::RTTI_Type_Descriptor,
                                      &CChartFixedLineSerie::RTTI_Type_Descriptor,0);
            if (this_00 != (CChartFixedLineSerie *)0x0) {
              CChartFixedLineSerie::SetPointColor
                        (this_00,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
              CChartFixedLineSerie::SetBorderColor
                        (this_00,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
            }
          }
          else if (iVar2 == 2) {
            pCVar8 = (CChartBarSerie *)
                     __RTDynamicCast(this,0,&CChartSerie::RTTI_Type_Descriptor,
                                     &CChartBarSerie::RTTI_Type_Descriptor,0);
            if (pCVar8 != (CChartBarSerie *)0x0) {
              CChartBarSerie::SetBorderColor
                        (pCVar8,*(ulong *)(*(longlong *)(param_1 + 0x148) + uVar14 * 4));
              CChartBarSerie::SetBarWidth(pCVar8,iVar5);
            }
          }
          else if (iVar2 == 3) goto LAB_18003a1e5;
          uVar14 = uVar14 + 1;
          if (uVar14 == (longlong)iVar11) {
            uVar14 = uVar16;
          }
        }
        uVar12 = (int)uVar13 + 1;
        uVar13 = (ulonglong)uVar12;
      } while ((int)uVar12 < iVar15);
    }
    CChartCtrl::EnableRefresh(*(CChartCtrl **)(param_1 + 0x100),true);
  }
  return;
}

