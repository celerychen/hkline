
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: void __cdecl CChartBarSerie::DrawBar(void * __ptr64,class CDC * __ptr64,class CBrush *
   __ptr64,class CBrush * __ptr64,class CRect,int)const __ptr64 */

void __thiscall
CChartBarSerie::DrawBar
          (CChartBarSerie *this,longlong param_1,CDC *param_2,undefined8 *param_3,undefined8 param_4
          ,LPRECT param_6,uint param_7)

{
  undefined4 uVar1;
  undefined4 uVar2;
  undefined8 *puVar3;
  double dVar4;
  undefined4 uVar5;
  undefined4 uVar6;
  undefined4 uVar7;
  undefined4 uVar8;
  undefined8 uVar9;
  undefined8 uVar10;
  undefined8 uVar11;
  undefined8 uVar12;
  undefined8 uVar13;
  undefined8 uVar14;
  undefined8 uVar15;
  undefined4 uVar16;
  longlong lVar17;
  CChartBarSerie *pCVar18;
  int iVar19;
  int iVar20;
  int iVar21;
  int iVar22;
  HBRUSH hbr;
  undefined4 *puVar23;
  ulong uVar24;
  ulong uVar25;
  int iVar26;
  int iVar27;
  undefined1 auStackY_268 [32];
  undefined1 local_238 [16];
  undefined8 local_228;
  undefined8 uStack_220;
  undefined **local_218;
  int iStack_210;
  int iStack_20c;
  int local_208;
  int local_200 [2];
  LPRECT local_1f8;
  longlong local_1f0;
  int local_1e8;
  CChartBarSerie *local_1e0;
  undefined8 local_1d8;
  int local_1d0;
  int local_1cc;
  undefined8 local_1c8;
  int local_1c0;
  int local_1bc;
  undefined8 local_1b8;
  int local_1b0;
  int local_1ac;
  undefined8 local_1a8;
  int local_1a0;
  int local_19c;
  int local_198;
  int local_188;
  undefined8 local_180;
  undefined **local_178;
  undefined8 local_170;
  undefined4 local_168;
  undefined **local_160;
  undefined8 local_158;
  undefined4 local_150;
  undefined8 local_148;
  undefined **local_140;
  undefined8 local_138;
  undefined4 local_130;
  undefined **local_128;
  undefined8 local_120;
  undefined4 local_118;
  undefined **local_110;
  undefined8 local_108;
  undefined4 local_100;
  RECT local_f8;
  tagRECT local_e8;
  undefined8 local_d8;
  undefined8 local_d0;
  undefined8 local_c8;
  undefined8 local_c0;
  int local_b8;
  int iStack_b4;
  int local_b0;
  int iStack_ac;
  int local_a8;
  int iStack_a4;
  int local_a0;
  int iStack_9c;
  int local_98;
  int iStack_94;
  int local_90;
  int iStack_8c;
  int local_88;
  int iStack_84;
  int local_80;
  int iStack_7c;
  ulonglong local_78;
  
                    /* 0x1cce0  1283
                       ?DrawBar@CChartBarSerie@@AEBAXPEAXPEAVCDC@@PEAVCBrush@@2VCRect@@H@Z */
  uVar2 = DAT_18027de80;
  local_148 = 0xfffffffffffffffe;
  local_78 = DAT_180373300 ^ (ulonglong)auStackY_268;
  local_1f8 = param_6;
  local_1f0 = param_1;
  local_1e0 = this;
  if (this[0x150] == (CChartBarSerie)0x0) {
    uVar24 = *(ulong *)(this + 0x4c);
    uVar25 = *(ulong *)(this + 0x114);
    CBrush::CBrush((CBrush *)&local_228,*(ulong *)(this + 0x120));
    if ((-1 < (int)param_7) && (this[0x11c] != (CChartBarSerie)0x0)) {
      dVar4 = CChartXYSerie::GetYPointValue((CChartXYSerie *)this,param_7);
      if (dVar4 < 0.0) {
        param_3 = &local_228;
        uVar24 = *(ulong *)(this + 0x120);
        uVar25 = *(ulong *)(this + 0x124);
      }
    }
    if (this[0x49] != (CChartBarSerie)0x0) {
      CBrush::CBrush((CBrush *)&local_218,*(ulong *)(this + 0x50));
      local_e8.left = param_6->left;
      local_e8.top = param_6->top;
      local_e8.right = param_6->right;
      local_e8.bottom = param_6->bottom;
      OffsetRect(&local_e8,*(int *)(this + 0x54),*(int *)(this + 0x54));
      FillRect(*(HDC *)(param_2 + 8),&local_e8,(HBRUSH)CONCAT44(iStack_20c,iStack_210));
      local_218 = CBrush::vftable;
      CImageList::~CImageList((CImageList *)&local_218);
    }
    InflateRect(param_6,-*(int *)(this + 0x108),0);
    local_f8.left = param_6->left;
    local_f8.top = param_6->top;
    local_f8.right = param_6->right;
    local_f8.bottom = param_6->bottom;
    if (this[0x110] == (CChartBarSerie)0x0) {
      if (param_3 == (undefined8 *)0x0) {
        hbr = (HBRUSH)0x0;
      }
      else {
        hbr = (HBRUSH)param_3[1];
      }
      FillRect(*(HDC *)(param_2 + 8),&local_f8,hbr);
    }
    else {
      CGradient::DrawGradient
                (param_2,(CRect *)&local_f8,uVar24,uVar25,*(EGradientType *)(this + 0x118));
    }
    DeleteObject(uStack_220);
    local_228 = CBrush::vftable;
    CImageList::~CImageList((CImageList *)&local_228);
  }
  else if (param_1 != 0) {
    uVar5 = param_6->left;
    uVar6 = param_6->top;
    uVar7 = param_6->right;
    uVar8 = param_6->bottom;
    local_208 = (int)(uVar7 - uVar5) / 3;
    iStack_210 = uVar7 - local_208;
    iVar27 = (int)(uVar8 - uVar6) / 2;
    if (local_208 < (int)(uVar8 - uVar6)) {
      iVar27 = local_208;
    }
    iStack_b4 = uVar6 + iVar27;
    local_228 = (undefined **)CONCAT44(iStack_b4,uVar5);
    local_218 = (undefined **)CONCAT44(iStack_b4,uVar5);
    iStack_20c = uVar8;
    iVar26 = uVar5 + -4 + local_208;
    local_1e8 = iStack_b4 - iVar27;
    local_208 = iStack_210 + -4 + local_208;
    iVar27 = uVar8 - iVar27;
    local_d8 = 0;
    local_d0 = 0;
    local_c8 = 0;
    local_c0 = 0;
    local_b8 = uVar5;
    local_b0 = uVar5;
    iStack_ac = uVar8;
    iStack_a4 = uVar8;
    local_198 = iVar26;
    local_188 = iVar27;
    local_a8 = iStack_210;
    local_a0 = iStack_210;
    iStack_9c = iStack_b4;
    local_98 = iVar26;
    iStack_94 = local_1e8;
    local_90 = iVar26;
    iStack_8c = iVar27;
    local_88 = local_208;
    iStack_84 = iVar27;
    local_80 = local_208;
    iStack_7c = local_1e8;
    uStack_220._0_4_ = iStack_210;
    uStack_220._4_4_ = uVar8;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_200,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x154]),this[0x155]),
                                     this[0x156]),DAT_18027de80);
    uVar16 = DAT_18027de7c;
    uVar1 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_200,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x158]),this[0x159]),
                                     this[0x15a]),DAT_18027de7c);
    local_1cc = param_6->bottom - param_6->top;
    local_1d8._0_4_ = param_6->left;
    local_1d8._4_4_ = param_6->top;
    local_1d0 = param_6->right - param_6->left;
    local_160 = Gdiplus::LinearGradientBrush::vftable;
    local_180 = 0;
    local_150 = GdipCreateLineBrushFromRectI(&local_1d8,*puVar23,uVar1,1);
    local_158 = local_180;
    local_200[0] = iVar27 - local_1e8;
    puVar3 = *(undefined8 **)(param_1 + 0x10);
    iVar27 = GdipFillRectangleI(*puVar3,local_180,iVar26);
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x164]),this[0x165]),
                                     this[0x166]),uVar16);
    uVar1 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x168]),this[0x169]),
                                     this[0x16a]),uVar2);
    local_1bc = param_6->bottom - param_6->top;
    local_1c8._0_4_ = param_6->left;
    local_1c8._4_4_ = param_6->top;
    local_1c0 = param_6->right - param_6->left;
    local_140 = Gdiplus::LinearGradientBrush::vftable;
    local_1d8 = 0;
    local_130 = GdipCreateLineBrushFromRectI(&local_1c8,uVar1,*puVar23,1);
    local_138 = local_1d8;
    uVar9 = CONCAT44(iStack_b4,local_b8);
    uVar10 = CONCAT44(iStack_ac,local_b0);
    uVar12 = CONCAT44(iStack_8c,local_90);
    uVar13 = CONCAT44(iStack_94,local_98);
    puVar3 = *(undefined8 **)(param_1 + 0x10);
    local_d8 = uVar9;
    local_d0 = uVar10;
    local_c8 = uVar12;
    local_c0 = uVar13;
    iVar27 = GdipFillPolygonI(*puVar3,local_1d8,&local_d8,4);
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x154]),this[0x155]),
                                     this[0x156]),uVar16);
    uVar1 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(this[0x151],this[0x158]),this[0x159]),
                                     this[0x15a]),uVar2);
    uVar11 = CONCAT44(iStack_a4,local_a8);
    uVar14 = CONCAT44(iStack_84,local_88);
    local_19c = local_1f8->bottom - local_1f8->top;
    local_1a8._0_4_ = local_1f8->left;
    local_1a8._4_4_ = local_1f8->top;
    local_1a0 = local_1f8->right - local_1f8->left;
    local_110 = Gdiplus::LinearGradientBrush::vftable;
    local_1c8 = 0;
    local_d8 = uVar10;
    local_d0 = uVar11;
    local_c8 = uVar14;
    local_c0 = uVar12;
    local_100 = GdipCreateLineBrushFromRectI(&local_1a8,uVar1,*puVar23,1);
    local_108 = local_1c8;
    puVar3 = *(undefined8 **)(local_1f0 + 0x10);
    iVar27 = GdipFillPolygonI(*puVar3,local_1c8,&local_d8,4);
    pCVar18 = local_1e0;
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(local_1e0[0x151],local_1e0[0x16c]),
                                              local_1e0[0x16d]),local_1e0[0x16e]),uVar16);
    uVar1 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(pCVar18[0x151],pCVar18[0x170]),pCVar18[0x171]
                                             ),pCVar18[0x172]),uVar2);
    local_1ac = local_1f8->bottom - local_1f8->top;
    local_1b8._0_4_ = local_1f8->left;
    local_1b8._4_4_ = local_1f8->top;
    local_1b0 = local_1f8->right - local_1f8->left;
    local_178 = Gdiplus::LinearGradientBrush::vftable;
    local_1a8 = 0;
    local_168 = GdipCreateLineBrushFromRectI(&local_1b8,uVar1,*puVar23,1);
    local_170 = local_1a8;
    uVar12 = CONCAT44(iStack_9c,local_a0);
    uVar15 = CONCAT44(iStack_7c,local_80);
    puVar3 = *(undefined8 **)(local_1f0 + 0x10);
    local_d8 = uVar12;
    local_d0 = uVar11;
    local_c8 = uVar14;
    local_c0 = uVar15;
    iVar27 = GdipFillPolygonI(*puVar3,local_1a8,&local_d8,4);
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(local_1e0[0x151],local_1e0[0x174]),
                                              local_1e0[0x175]),local_1e0[0x176]),uVar16);
    uVar1 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(local_1e0[0x151],local_1e0[0x178]),
                                              local_1e0[0x179]),local_1e0[0x17a]),uVar2);
    iStack_20c = local_1f8->bottom - local_1f8->top;
    local_218 = *(undefined ***)local_1f8;
    iStack_210 = local_1f8->right - local_1f8->left;
    local_128 = Gdiplus::LinearGradientBrush::vftable;
    local_1b8 = 0;
    local_118 = GdipCreateLineBrushFromRectI(&local_218,uVar1,*puVar23,1);
    lVar17 = local_1f0;
    local_120 = local_1b8;
    puVar3 = *(undefined8 **)(local_1f0 + 0x10);
    local_d8 = uVar9;
    local_d0 = uVar12;
    local_c8 = uVar15;
    local_c0 = uVar13;
    iVar27 = GdipFillPolygonI(*puVar3,local_1b8,&local_d8,4);
    pCVar18 = local_1e0;
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    puVar23 = (undefined4 *)
              FUN_1802003e0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(local_1e0[0x151],local_1e0[0x15c]),
                                              local_1e0[0x15d]),local_1e0[0x15e]),0);
    uVar2 = *puVar23;
    puVar23 = (undefined4 *)
              FUN_1802004d0(local_238,
                            CONCAT31(CONCAT21(CONCAT11(pCVar18[0x151],pCVar18[0x160]),pCVar18[0x161]
                                             ),pCVar18[0x162]),0);
    iStack_20c = local_1f8->bottom - local_1f8->top;
    local_218 = *(undefined ***)local_1f8;
    iStack_210 = local_1f8->right - local_1f8->left;
    local_1f0 = 0;
    GdipCreateLineBrushFromRectI(&local_218,uVar2,*puVar23,1);
    local_1f8 = (LPRECT)local_1f0;
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    local_d8 = uVar9;
    local_d0 = uVar10;
    local_c8 = uVar11;
    local_c0 = uVar12;
    iVar27 = GdipFillPolygonI(*puVar3,local_1f0,&local_d8,4);
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    uVar2 = DAT_18027de78;
    local_e8.left = 0;
    local_e8.top = 0;
    local_e8.right =
         GdipCreatePen1((((byte)pCVar18[0x4c] | 0x3c00) << 8 | (uint)(byte)pCVar18[0x4d]) << 8 |
                        (uint)(byte)pCVar18[0x4e],DAT_18027de78,0,&local_e8);
    iVar22 = local_188;
    iVar26 = local_198;
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar19 = GdipDrawLineI(*puVar3,local_e8._0_8_,local_198,local_188);
    iVar27 = uStack_220._4_4_;
    if (iVar19 != 0) {
      *(int *)(puVar3 + 1) = iVar19;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar19 = GdipDrawLineI(*puVar3,local_e8._0_8_,(ulonglong)local_228 & 0xffffffff,uStack_220._4_4_
                          );
    if (iVar19 != 0) {
      *(int *)(puVar3 + 1) = iVar19;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar19 = GdipDrawLineI(*puVar3,local_e8._0_8_,iVar26,iVar22);
    if (iVar19 != 0) {
      *(int *)(puVar3 + 1) = iVar19;
    }
    local_f8.left = 0;
    local_f8.top = 0;
    local_f8.right =
         GdipCreatePen1((((byte)pCVar18[0x4c] | 0xffff8000) << 8 | (uint)(byte)pCVar18[0x4d]) << 8 |
                        (uint)(byte)pCVar18[0x4e],uVar2,0,&local_f8);
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar20 = GdipDrawLineI(*puVar3,local_f8._0_8_,(ulonglong)local_228 & 0xffffffff,local_228._4_4_)
    ;
    iVar21 = local_1e8;
    iVar19 = local_208;
    if (iVar20 != 0) {
      *(int *)(puVar3 + 1) = iVar20;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar20 = GdipDrawLineI(*puVar3,local_f8._0_8_,(int)uStack_220,local_228._4_4_);
    if (iVar20 != 0) {
      *(int *)(puVar3 + 1) = iVar20;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar20 = GdipDrawLineI(*puVar3,local_f8._0_8_,iVar19,iVar21);
    if (iVar20 != 0) {
      *(int *)(puVar3 + 1) = iVar20;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar21 = GdipDrawLineI(*puVar3,local_f8._0_8_,iVar26,iVar21);
    iVar26 = (int)uStack_220;
    if (iVar21 != 0) {
      *(int *)(puVar3 + 1) = iVar21;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar22 = GdipDrawLineI(*puVar3,local_f8._0_8_,iVar19,iVar22);
    if (iVar22 != 0) {
      *(int *)(puVar3 + 1) = iVar22;
    }
    puVar3 = *(undefined8 **)(lVar17 + 0x10);
    iVar27 = GdipDrawLineI(*puVar3,local_f8._0_8_,iVar26,iVar27);
    if (iVar27 != 0) {
      *(int *)(puVar3 + 1) = iVar27;
    }
    GdipDeletePen(local_f8._0_8_);
    GdipDeletePen(local_e8._0_8_);
    GdipDeleteBrush(local_1f8);
    GdipDeleteBrush(local_1b8);
    GdipDeleteBrush(local_1a8);
    GdipDeleteBrush(local_1c8);
    GdipDeleteBrush(local_1d8);
    GdipDeleteBrush(local_180);
  }
  return;
}

