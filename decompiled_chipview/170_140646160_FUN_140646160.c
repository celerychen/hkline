
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_140646160(longlong *param_1,uint param_2,undefined8 param_3,undefined8 param_4)

{
  POINT pt;
  BOOL BVar1;
  HDC pHVar2;
  CDC *pCVar3;
  HBITMAP pHVar4;
  CGdiObject *pCVar5;
  __int64 _Var6;
  CSimpleStringT<char,1> *pCVar7;
  undefined8 uVar8;
  longlong *plVar9;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *this;
  short *psVar10;
  int *piVar11;
  uint uVar12;
  int iVar14;
  longlong lVar15;
  int iVar16;
  void *pvVar17;
  int *piVar18;
  undefined8 *puVar19;
  undefined1 auStackY_458 [32];
  CDC local_408 [8];
  HDC__ *local_400;
  int local_3e8;
  int iStack_3e4;
  undefined **local_3e0;
  void *local_3d8;
  undefined **local_3d0;
  void *local_3c8;
  undefined8 local_3c0;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_3b8 [16];
  CGdiObject *local_3a8;
  undefined4 uStack_3a0;
  undefined4 uStack_39c;
  undefined8 local_398;
  undefined8 local_390;
  undefined1 local_388 [16];
  CDialog local_378 [280];
  CListBox local_260 [216];
  CTabCtrl local_188 [228];
  longlong local_a4;
  longlong local_9c;
  longlong local_94;
  longlong local_8c;
  longlong local_84;
  longlong local_7c;
  longlong local_74;
  undefined4 local_6c;
  undefined2 local_68;
  ulonglong local_58;
  void *pvVar13;
  
  local_390 = 0xfffffffffffffffe;
  local_58 = DAT_140c095f0 ^ (ulonglong)auStackY_458;
  if ((int)param_1[0xc] == -1) {
    if (param_2 == 0xf) {
      pHVar2 = GetDC(*(HWND *)(param_1[3] + 0x40));
      pCVar3 = CDC::FromHandle(pHVar2);
      if ((pCVar3 == (CDC *)0x0) || (*(longlong *)(pCVar3 + 8) == 0)) {
        return 0;
      }
      CDC::CDC(local_408);
      pvVar17 = (void *)0x0;
      local_3d8 = (void *)0x0;
      local_3e0 = CBitmap::vftable;
      pHVar2 = CreateCompatibleDC(*(HDC *)(pCVar3 + 8));
      CDC::Attach(local_408,pHVar2);
      pHVar4 = CreateCompatibleBitmap
                         (*(HDC *)(pCVar3 + 8),(int)param_1[2] - (int)param_1[1],
                          *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc));
      CGdiObject::Attach((CGdiObject *)&local_3e0,pHVar4);
      pCVar5 = CDC::SelectGdiObject(local_400,local_3d8);
      FUN_140337a70(&DAT_1410f4580,local_408,param_1 + 10,6);
      BitBlt(*(HDC *)(pCVar3 + 8),(int)param_1[1],*(int *)((longlong)param_1 + 0xc),
             (int)param_1[2] - (int)param_1[1],
             *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc),local_400,0,0,
             0xcc0020);
      if (pCVar5 != (CGdiObject *)0x0) {
        pvVar17 = *(void **)(pCVar5 + 8);
      }
      CDC::SelectGdiObject(local_400,pvVar17);
      CGdiObject::DeleteObject((CGdiObject *)&local_3e0);
      CDC::DeleteDC(local_408);
      ReleaseDC(*(HWND *)(param_1[3] + 0x40),*(HDC *)(pCVar3 + 8));
      local_3e0 = CBitmap::vftable;
      CImageList::~CImageList((CImageList *)&local_3e0);
      CDC::~CDC(local_408);
    }
    goto LAB_140646cdd;
  }
  if (param_2 < 0x13df) {
    if (param_2 == 0x13de) {
      (**(code **)(*param_1 + 8))(param_1,0x13fb,0,0);
      return 1;
    }
    if (param_2 == 5) {
      FUN_1406364f0(param_1,5);
      iVar14 = ((int)param_1[2] - (int)param_1[1]) + -0x14;
      iVar16 = ((int)param_1[2] - (int)param_1[1]) + -4;
      *(int *)((longlong)param_1 + 0x27c) = iVar14;
      *(undefined4 *)(param_1 + 0x50) = 2;
      *(int *)((longlong)param_1 + 0x284) = iVar16;
      *(undefined4 *)(param_1 + 0x51) = 0x12;
      ((LPRECT)((longlong)param_1 + 0x24c))->left = iVar14;
      *(undefined4 *)(param_1 + 0x4a) = 2;
      *(int *)((longlong)param_1 + 0x254) = iVar16;
      *(undefined4 *)(param_1 + 0x4b) = 0x12;
      *(int *)((longlong)param_1 + 0x25c) = iVar14;
      *(undefined4 *)(param_1 + 0x4c) = 2;
      *(int *)((longlong)param_1 + 0x264) = iVar16;
      *(undefined4 *)(param_1 + 0x4d) = 0x12;
      *(int *)((longlong)param_1 + 0x26c) = iVar14;
      *(undefined4 *)(param_1 + 0x4e) = 2;
      *(int *)((longlong)param_1 + 0x274) = iVar16;
      *(undefined4 *)(param_1 + 0x4f) = 0x12;
      OffsetRect((LPRECT)((longlong)param_1 + 0x24c),-0x36,0);
      OffsetRect((LPRECT)((longlong)param_1 + 0x25c),-0x24,0);
      OffsetRect((LPRECT)((longlong)param_1 + 0x26c),-0x12,0);
      return 1;
    }
    if (param_2 == 0xf) {
      pHVar2 = GetDC(*(HWND *)(param_1[3] + 0x40));
      pCVar3 = CDC::FromHandle(pHVar2);
      if (pCVar3 == (CDC *)0x0) {
        return 0;
      }
      if (*(longlong *)(pCVar3 + 8) == 0) {
        return 0;
      }
      CDC::CDC(local_408);
      pvVar17 = (void *)0x0;
      local_3c8 = (void *)0x0;
      local_3d0 = CBitmap::vftable;
      pHVar2 = CreateCompatibleDC(*(HDC *)(pCVar3 + 8));
      CDC::Attach(local_408,pHVar2);
      pHVar4 = CreateCompatibleBitmap
                         (*(HDC *)(pCVar3 + 8),(int)param_1[2] - (int)param_1[1],
                          *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc));
      CGdiObject::Attach((CGdiObject *)&local_3d0,pHVar4);
      pCVar5 = CDC::SelectGdiObject(local_400,local_3c8);
      local_3a8 = pCVar5;
      FUN_140337a70(&DAT_1410f4580,local_408,param_1 + 10,6);
      CDC::SetBkMode(local_408,1);
      local_398 = FUN_140333ca0(&DAT_1410f4580,local_408,0xc);
      local_3c0 = FUN_140333c20(&DAT_1410f4580,local_408,0);
      if (*(int *)((longlong)param_1 + 0x2c) == 0) {
        FUN_140334390(&DAT_1410f4580,local_408,0,0);
        FUN_140334390(&DAT_1410f4580,local_408,0);
      }
      if (((int)param_1[0xdf] == 0) || (param_1[0xd] == 0)) {
        if ((*(int *)((longlong)param_1 + 0x2c) == 0) &&
           ((((int)param_1[6] == 0 && (param_1[3] != 0)) &&
            (*(int *)(param_1[3] + 0xf48) != 0x20000)))) {
          local_3a8 = (CGdiObject *)param_1[10];
          uStack_3a0 = (undefined4)param_1[0xb];
          uStack_39c = *(undefined4 *)((longlong)param_1 + 0x5c);
          FUN_140212670(local_408,&local_3a8,&DAT_140a55fd0,0);
        }
      }
      else {
        if ((0 < (int)param_1[0x56]) && (param_1[0x55] != 0)) {
          FUN_140645900(param_1,local_408);
        }
        if (*(char *)(param_1[0xd] + 0x11a) == '\f') {
          pCVar7 = (CSimpleStringT<char,1> *)FUN_14022d1f0(&local_3e8);
          ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(pCVar7);
          FUN_140337e20(&DAT_1410f4580,local_388,local_408,2);
          this = (CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)&local_3e8;
        }
        else {
          pCVar7 = (CSimpleStringT<char,1> *)FUN_14022d4e0(local_3b8);
          ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(pCVar7);
          FUN_14022cf80(param_1[0xd]);
          FUN_140276a80(param_1[0xd],DAT_140dad28c,0xffffffff);
          FUN_140337e20(&DAT_1410f4580,&local_3e0,local_408,2);
          this = local_3b8;
        }
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(this);
        puVar19 = &DAT_140dab2d0;
        piVar11 = (int *)((longlong)param_1 + 0x24c);
        pvVar13 = pvVar17;
        piVar18 = piVar11;
        do {
          DrawIcon(local_400,*piVar11,piVar11[1],(HICON)*puVar19);
          if ((int)pvVar13 == (int)(short)param_1[0xe2]) {
            FUN_1403378a0(&DAT_1410f4580,local_408,piVar18,DAT_140dad27c);
          }
          uVar12 = (int)pvVar13 + 1;
          pvVar13 = (void *)(ulonglong)uVar12;
          piVar18 = piVar18 + 4;
          puVar19 = puVar19 + 1;
          piVar11 = piVar11 + 4;
          pCVar5 = local_3a8;
        } while ((int)uVar12 < 4);
      }
      FUN_140333c40(&DAT_1410f4580,local_408,local_3c0);
      FUN_140333ce0(&DAT_1410f4580,local_408,local_398);
      BitBlt(*(HDC *)(pCVar3 + 8),(int)param_1[1],*(int *)((longlong)param_1 + 0xc),
             (int)param_1[2] - (int)param_1[1],
             *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc),local_400,0,0,
             0xcc0020);
      if (pCVar5 != (CGdiObject *)0x0) {
        pvVar17 = *(void **)(pCVar5 + 8);
      }
      CDC::SelectGdiObject(local_400,pvVar17);
      CGdiObject::DeleteObject((CGdiObject *)&local_3d0);
      CDC::DeleteDC(local_408);
      ReleaseDC(*(HWND *)(param_1[3] + 0x40),*(HDC *)(pCVar3 + 8));
      local_3d0 = CBitmap::vftable;
      CImageList::~CImageList((CImageList *)&local_3d0);
      CDC::~CDC(local_408);
      return 1;
    }
    if (param_2 != 0x201) goto LAB_140646cdd;
    local_3e8 = (int)(short)param_4 - (int)param_1[1];
    iStack_3e4 = (int)(short)((ulonglong)param_4 >> 0x10) - *(int *)((longlong)param_1 + 0xc);
    pt.y = iStack_3e4;
    pt.x = local_3e8;
    BVar1 = PtInRect((RECT *)((longlong)param_1 + 0x27c),pt);
    if (BVar1 != 0) {
      FUN_140572840(local_378,param_1[3]);
      _Var6 = CDialog::DoModal(local_378);
      if (_Var6 == 1) {
        param_1[0xcd] = local_a4;
        param_1[0xce] = local_9c;
        param_1[0xcf] = local_94;
        param_1[0xd0] = local_8c;
        param_1[0xd1] = local_84;
        param_1[0xd2] = local_7c;
        param_1[0xd3] = local_74;
        *(undefined4 *)(param_1 + 0xd4) = local_6c;
        *(undefined2 *)((longlong)param_1 + 0x6a4) = local_68;
        plVar9 = param_1 + 0x97;
        psVar10 = (short *)((longlong)param_1 + 0x68e);
        lVar15 = 6;
        do {
          *(int *)(plVar9 + 0x15) = (int)psVar10[-6];
          *(int *)plVar9 = (int)*psVar10;
          psVar10 = psVar10 + 1;
          plVar9 = (longlong *)((longlong)plVar9 + 0x1c);
          lVar15 = lVar15 + -1;
        } while (lVar15 != 0);
        FUN_140641c50(param_1);
        FUN_140644c60(param_1);
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
      }
      CTabCtrl::~CTabCtrl(local_188);
      CListBox::~CListBox(local_260);
      CDialog::~CDialog(local_378);
      goto LAB_140646cdd;
    }
    iVar16 = 0;
    do {
      BVar1 = PtInRect((RECT *)((longlong)param_1 + (longlong)iVar16 * 0x10 + 0x24c),pt);
      if (BVar1 != 0) {
        *(short *)(param_1 + 0xe2) = (short)iVar16;
        break;
      }
      iVar16 = iVar16 + 1;
    } while (iVar16 < 3);
    if (iVar16 == 3) goto LAB_140646cdd;
LAB_1406464d8:
    FUN_140642020(param_1);
  }
  else {
    if (param_2 != 0x13fa) {
      if (param_2 == 0x13fb) {
        *(undefined4 *)(param_1 + 0xdf) = 0;
        goto LAB_140646cdd;
      }
      if ((param_2 != 0x13fc) || ((int)param_1[0xdf] == 0)) goto LAB_140646cdd;
      if ((((*(short *)((char *)param_1[0xd] + 0x118) == *(short *)(DAT_140da0248 + 0x118)) &&
           (((iVar16 = _stricmp((char *)param_1[0xd],DAT_140da0248), iVar16 == 0 &&
             ((int)param_1[0x56] == DAT_140da0218)) &&
            (*(int *)((longlong)param_1 + 0x29c) == DAT_140da0230)))) &&
          ((((int)param_1[0x53] == DAT_140da022c &&
            (*(int *)((longlong)param_1 + 0x6fc) == DAT_140da0220)) &&
           ((double)((ulonglong)((double)param_1[0xd6] - DAT_140da0238) & DAT_140a95f50) <
            DAT_1409a9478)))) &&
         ((double)((ulonglong)((double)param_1[0xd7] - DAT_140da0240) & DAT_140a95f50) <
          DAT_1409a9478)) {
        param_1[0x55] = DAT_140da0210;
        *(undefined4 *)(param_1 + 0xe0) = DAT_140da0224;
        *(undefined4 *)((longlong)param_1 + 0x704) = DAT_140da0228;
        *(undefined4 *)((longlong)param_1 + 0x6d4) = DAT_140da0234;
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
        goto LAB_140646cdd;
      }
      param_1[0xd] = (longlong)DAT_140da0248;
      *(int *)(param_1 + 0x56) = DAT_140da0218;
      *(int *)((longlong)param_1 + 0x6fc) = DAT_140da0220;
      *(int *)((longlong)param_1 + 0x29c) = DAT_140da0230;
      *(int *)(param_1 + 0x53) = DAT_140da022c;
      param_1[0x55] = DAT_140da0210;
      *(undefined4 *)(param_1 + 0xe0) = DAT_140da0224;
      *(undefined4 *)((longlong)param_1 + 0x704) = DAT_140da0228;
      *(undefined4 *)((longlong)param_1 + 0x6d4) = DAT_140da0234;
      param_1[0xd6] = (longlong)DAT_140da0238;
      param_1[0xd7] = (longlong)DAT_140da0240;
      goto LAB_1406464d8;
    }
    memset((void *)((longlong)param_1 + 0x2b4),0,100);
    plVar9 = param_1 + 99;
    lVar15 = 0x32;
    do {
      memset((void *)*plVar9,0,8000);
      plVar9 = plVar9 + 1;
      lVar15 = lVar15 + -1;
    } while (lVar15 != 0);
    param_1[0xd] = (longlong)DAT_140da0248;
    param_1[0x55] = DAT_140da0210;
    *(int *)(param_1 + 0x56) = DAT_140da0218;
    if ((DAT_140da0218 < 1) || (param_1[0x55] == 0)) {
      *(undefined4 *)(param_1 + 0xdf) = 0;
      goto LAB_140646cdd;
    }
    *(undefined4 *)(param_1 + 0xdf) = 1;
    *(int *)((longlong)param_1 + 0x6fc) = DAT_140da0220;
    *(int *)((longlong)param_1 + 0x29c) = DAT_140da0230;
    *(int *)(param_1 + 0x53) = DAT_140da022c;
    *(undefined4 *)(param_1 + 0xe0) = DAT_140da0224;
    *(undefined4 *)((longlong)param_1 + 0x704) = DAT_140da0228;
    *(undefined4 *)((longlong)param_1 + 0x6d4) = DAT_140da0234;
    param_1[0xd6] = (longlong)DAT_140da0238;
    param_1[0xd7] = (longlong)DAT_140da0240;
    FUN_140641ea0(param_1);
    FUN_140643120(param_1);
  }
  FUN_140644c60(param_1);
  (**(code **)(*param_1 + 8))(param_1,0xf,0);
LAB_140646cdd:
  uVar8 = FUN_1406364f0(param_1,param_2,param_3,param_4);
  return uVar8;
}

