
/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_14063fdb0(longlong *param_1,uint param_2,longlong param_3,undefined8 param_4)

{
  char cVar1;
  short sVar2;
  SHORT SVar3;
  int iVar4;
  undefined4 uVar5;
  HDC pHVar6;
  CDC *pCVar7;
  HBITMAP pHVar8;
  CGdiObject *pCVar9;
  undefined8 uVar10;
  longlong lVar11;
  char *pcVar12;
  CWinThread *pCVar13;
  longlong lVar14;
  HMENU pHVar15;
  CWnd *pCVar16;
  undefined8 uVar17;
  int iVar18;
  void *pvVar19;
  int iVar20;
  short sVar21;
  bool bVar22;
  tagPOINT tStack_27478;
  void *pvStack_27470;
  undefined8 uStack_27468;
  undefined8 uStack_27460;
  undefined4 uStack_27458;
  undefined4 uStack_27454;
  undefined4 uStack_27450;
  undefined4 uStack_2744c;
  int iStack_27438;
  undefined8 uStack_27430;
  CMenu aCStack_27428 [176];
  CDialog aCStack_27378 [280];
  CListCtrl aCStack_27260 [220];
  undefined1 auStack_27184 [160068];
  
  uStack_27430 = 0xfffffffffffffffe;
  sVar21 = (short)param_4;
  sVar2 = (short)((ulonglong)param_4 >> 0x10);
  if (0x203 < param_2) {
    if (param_2 != 0x205) {
      if (param_2 == 0x880) {
        *(undefined4 *)((longlong)param_1 + 0x274) = 0xffffffff;
        *(undefined4 *)(param_1 + 0x51) = 0xffffffff;
        iVar4 = *(int *)((longlong)param_1 + 0x2ac);
        lVar14 = param_1[0x56];
        uVar5 = FUN_1401bb7c0(param_1 + 0x57,(int)param_1[0x55],param_1 + 0xc);
        *(undefined4 *)((longlong)param_1 + 0x2ac) = uVar5;
        uVar5 = FUN_1401bb7c0(param_1 + 0x58,4,param_1 + 0xc);
        *(undefined4 *)(param_1 + 0x56) = uVar5;
        if (((*(int *)((longlong)param_1 + 0x29c) != 0) && ((int)param_1[0x54] == 0)) &&
           (0 < *(int *)((longlong)param_1 + 0x2ac))) {
          *(int *)((longlong)param_1 + 0x264) = *(int *)((longlong)param_1 + 0x2ac) + -1;
        }
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
        if ((((*(int *)((longlong)param_1 + 0x2c) != 0) &&
             (*(int *)((longlong)param_1 + 0x29c) != 0)) &&
            (((int)param_1[0x54] == 0 &&
             ((iVar18 = FUN_1404c4aa0(param_1[3]), iVar18 != 0 &&
              (iVar18 = FUN_14063e4b0(param_1), iVar18 != (int)param_1[0x4c])))))) &&
           ((lVar11 = param_1[3], lVar11 != 0 &&
            ((*(int *)(lVar11 + 0xef0) == 0 && (*(int *)(lVar11 + 0xef8) == 0)))))) {
          FUN_1400cba40(lVar11,(int)param_1[5]);
          tStack_27478.x = 0;
          tStack_27478.y = 0;
          FUN_1400e6f60(lVar11,(int)param_1[5],0,0);
        }
        uVar5 = FUN_14063e4b0(param_1);
        *(undefined4 *)(param_1 + 0x4c) = uVar5;
        if (((param_3 == 1) && (0 < DAT_140d1be79)) &&
           ((iVar18 = *(int *)((longlong)param_1 + 0x2ac), iVar4 < iVar18 ||
            (((int)param_1[0x55] == 0 && ((int)lVar14 < (int)param_1[0x56])))))) {
          if (DAT_140d1be79 == 3) {
            if ((iVar18 < 1) || (iVar18 <= iVar4)) {
              iVar18 = (int)param_1[0x56];
              if (iVar18 < 1) {
                return 1;
              }
              if (iVar18 <= (int)lVar14) {
                return 1;
              }
              lVar14 = param_1[0x58];
            }
            else {
              lVar14 = param_1[0x57];
            }
            lVar14 = (longlong)iVar18 * 0x34 + -0x34 + lVar14;
            if (((lVar14 != 0) &&
                (lVar11 = FUN_14002c8c0(DAT_141005018,lVar14 + 6,*(undefined2 *)(lVar14 + 4)),
                lVar11 != 0)) && (iVar4 = FUN_1401bae70(lVar14), -1 < iVar4)) {
              pcVar12 = (char *)FUN_1401bb120(iVar4,(int)*(short *)(lVar14 + 0x32) / 100 +
                                                    *(char *)(lVar14 + 0x31) * 0x3c);
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                        ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                         &tStack_27478,pcVar12);
              ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                        ((CSimpleStringT<char,1> *)&tStack_27478);
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                        ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                         &DAT_1410f59d8,"%s %s",lVar11 + 0x1f);
              if (DAT_14109f308 != 0) {
                PostMessageA(*(HWND *)(DAT_14109f308 + 0x40),0x1d11,2,0);
              }
              ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
              ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                        ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                         &tStack_27478);
            }
          }
          else if (DAT_140d1be79 == 2) {
            PlaySoundA(&DAT_140d1be91,(HMODULE)0x0,0x20001);
          }
          else {
            TDXBeep(0);
          }
        }
        return 1;
      }
      if (param_2 == 0x13dc) {
        FUN_1406364f0(param_1,0x13dc);
        if ((int)param_1[0x55] != 3) {
          return 1;
        }
        *(undefined4 *)((longlong)param_1 + 0x274) = 0xffffffff;
        uVar5 = FUN_1401bb7c0(param_1 + 0x57,3,param_1 + 0xc,0 < *(int *)((longlong)param_1 + 0x2a4)
                             );
        *(undefined4 *)((longlong)param_1 + 0x2ac) = uVar5;
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
        return 1;
      }
      if (param_2 == 0x13dd) {
        uVar17 = FUN_14002caa0(DAT_141005018,param_1 + 0x49,
                               (int)*(char *)((longlong)param_1 + 0x25f),1);
        return uVar17;
      }
      if (param_2 == 0x13de) {
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
        return 1;
      }
      goto LAB_140640f29;
    }
LAB_140640a91:
    iStack_27438 = (int)sVar2;
    tStack_27478.y = iStack_27438 - *(int *)((longlong)param_1 + 0xc);
    tStack_27478.x = (int)sVar21 - (int)param_1[1];
    lVar14 = 0;
    *(undefined4 *)((longlong)param_1 + 0x28c) = 0;
    if (((int)param_1[0x55] == 0) && (DAT_140d1ca59 != '\0')) {
      *(uint *)((longlong)param_1 + 0x28c) = (uint)((int)param_1[0x52] < tStack_27478.y);
    }
    lVar11 = param_1[0xb];
    if (*(int *)((longlong)param_1 + 0x28c) == 1) {
      uStack_27454 = (undefined4)param_1[0x52];
      uStack_27468._0_4_ = (undefined4)param_1[10];
      uStack_27468 = CONCAT44(uStack_27454,(undefined4)uStack_27468);
      uStack_27460._0_4_ = (undefined4)lVar11;
      uStack_27460._4_4_ = (undefined4)((ulonglong)lVar11 >> 0x20);
      uVar5 = (undefined4)param_1[0x56];
      uVar17 = 1;
      uStack_27458 = (undefined4)uStack_27468;
      uStack_27450 = (undefined4)uStack_27460;
      uStack_2744c = uStack_27460._4_4_;
      uStack_27460 = lVar11;
    }
    else {
      uStack_27458 = (undefined4)param_1[10];
      uStack_27454 = *(undefined4 *)((longlong)param_1 + 0x54);
      uStack_27468 = param_1[10];
      uStack_27450 = (undefined4)param_1[0xb];
      uStack_2744c = *(undefined4 *)((longlong)param_1 + 0x5c);
      uStack_27460 = param_1[0xb];
      if (((int)param_1[0x55] == 0) && (DAT_140d1ca59 != '\0')) {
        uStack_2744c = (undefined4)param_1[0x52];
        uStack_27460 = CONCAT44(uStack_2744c,uStack_27450);
      }
      uVar5 = *(undefined4 *)((longlong)param_1 + 0x2ac);
      uVar17 = 0;
    }
    iVar4 = FUN_1401be8a0(*(undefined4 *)((longlong)param_1 + 0x2c),uVar17,uVar5);
    if (iVar4 == -0x11) {
      if ((((0 < DAT_140d13d0b) && (DAT_140d14099 != 0)) && (DAT_140d0c73a != 0)) &&
         (DAT_140d13d4d != 4)) {
        if (DAT_14109f308 != 0) {
          PostMessageA(*(HWND *)(DAT_14109f308 + 0x40),0x850,7,0);
        }
        uVar17 = ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
                 CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
                           ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)
                            &uStack_27468,"http://www.treeid/cloudpadcode_MRZLJK");
        FUN_140254de0(DAT_14109f308,uVar17,1,0);
      }
    }
    else if (iVar4 == -0x10) {
      bVar22 = DAT_140c8bfe0 == '\0';
      pCVar13 = AfxGetThread();
      if (pCVar13 != (CWinThread *)0x0) {
        lVar14 = (**(code **)(*(longlong *)pCVar13 + 0xf8))(pCVar13);
      }
      SendMessageA(*(HWND *)(lVar14 + 0x40),0x111,0x7da3,0);
      if (bVar22) {
        (**(code **)(*param_1 + 8))(param_1,0x880,0,0);
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
      }
    }
    else if (iVar4 == -0xf) {
      if (*(int *)((longlong)param_1 + 0x29c) == 0) {
        pCVar13 = AfxGetThread();
        if (pCVar13 != (CWinThread *)0x0) {
          lVar14 = (**(code **)(*(longlong *)pCVar13 + 0xf8))(pCVar13);
        }
        SendMessageA(*(HWND *)(lVar14 + 0x40),0x111,0x787,0);
      }
      else {
        *(uint *)(param_1 + 0x54) = (uint)((int)param_1[0x54] == 0);
        (**(code **)(*param_1 + 8))(param_1,0xf,0);
      }
    }
    else if (iVar4 == -0xe) {
      pCVar13 = AfxGetThread();
      if (pCVar13 != (CWinThread *)0x0) {
        lVar14 = (**(code **)(*(longlong *)pCVar13 + 0xf8))(pCVar13);
      }
      SendMessageA(*(HWND *)(lVar14 + 0x40),0x111,0x786,0);
      if (*(int *)((longlong)param_1 + 0x2c) == 0) {
        FUN_1400bf0e0(param_1[3],0,0xffffffff,1);
      }
    }
    else {
      if (iVar4 < -9) {
        *(int *)(param_1 + 0x55) = -10 - iVar4;
        *(undefined4 *)((longlong)param_1 + 0x274) = 0xffffffff;
        uVar5 = FUN_1401bb7c0(param_1 + 0x57,-10 - iVar4,param_1 + 0xc,
                              0 < *(int *)((longlong)param_1 + 0x2a4));
        *(undefined4 *)((longlong)param_1 + 0x2ac) = uVar5;
      }
      else if (*(int *)((longlong)param_1 + 0x28c) == 1) {
        *(undefined4 *)((longlong)param_1 + 0x264) = 0xffffffff;
        *(int *)(param_1 + 0x4f) = iVar4;
      }
      else {
        *(int *)((longlong)param_1 + 0x264) = iVar4;
        *(undefined4 *)(param_1 + 0x4f) = 0xffffffff;
      }
      (**(code **)(*param_1 + 8))(param_1,0xf,0);
      if ((param_2 == 0x205) && (*(int *)((longlong)param_1 + 0x2c) != 0)) {
        tStack_27478.y = iStack_27438;
        tStack_27478.x = (int)sVar21;
        FUN_1404f68c0(aCStack_27428,0);
        pHVar15 = CreatePopupMenu();
        CMenu::Attach(aCStack_27428,pHVar15);
        FUN_1405043d0(aCStack_27428,0,0x25f3,&DAT_14099a2c4);
        FUN_1405043d0(aCStack_27428,0,0x25f4,&DAT_14099a2d0);
        FUN_1405043d0(aCStack_27428,0x800,0,0);
        FUN_1405043d0(aCStack_27428,0,0x25f5,&DAT_14099a2e0);
        ClientToScreen(*(HWND *)(param_1[3] + 0x40),&tStack_27478);
        pCVar16 = (CWnd *)FUN_1404c22c0(param_1[3]);
        CMenu::TrackPopupMenu
                  (aCStack_27428,0x4002,tStack_27478.x,tStack_27478.y,pCVar16,(tagRECT *)0x0);
        FUN_1404ff080(aCStack_27428);
      }
    }
    goto LAB_140640f29;
  }
  if (param_2 == 0x203) {
    tStack_27478.y = (int)sVar2 - *(int *)((longlong)param_1 + 0xc);
    tStack_27478.x = (int)sVar21 - (int)param_1[1];
    if ((((int)param_1[0x55] == 0) && (DAT_140d1ca59 != '\0')) &&
       ((int)param_1[0x52] < tStack_27478.y)) {
      *(undefined4 *)((longlong)param_1 + 0x28c) = 1;
    }
    lVar14 = param_1[0xb];
    if (*(int *)((longlong)param_1 + 0x28c) == 1) {
      uStack_27454 = (undefined4)param_1[0x52];
      uStack_27468._0_4_ = (undefined4)param_1[10];
      uStack_27468 = CONCAT44(uStack_27454,(undefined4)uStack_27468);
      uStack_27460._0_4_ = (undefined4)lVar14;
      uStack_27460._4_4_ = (undefined4)((ulonglong)lVar14 >> 0x20);
      lVar11 = param_1[0x58];
      uVar5 = (undefined4)param_1[0x56];
      uVar17 = 1;
      uStack_27458 = (undefined4)uStack_27468;
      uStack_27450 = (undefined4)uStack_27460;
      uStack_2744c = uStack_27460._4_4_;
      uStack_27460 = lVar14;
    }
    else {
      uStack_27458 = (undefined4)param_1[10];
      uStack_27454 = *(undefined4 *)((longlong)param_1 + 0x54);
      uStack_27468 = param_1[10];
      uStack_27450 = (undefined4)param_1[0xb];
      uStack_2744c = *(undefined4 *)((longlong)param_1 + 0x5c);
      uStack_27460 = param_1[0xb];
      if (((int)param_1[0x55] == 0) && (DAT_140d1ca59 != '\0')) {
        uStack_2744c = (undefined4)param_1[0x52];
        uStack_27460 = CONCAT44(uStack_2744c,uStack_27450);
      }
      lVar11 = param_1[0x57];
      uVar5 = *(undefined4 *)((longlong)param_1 + 0x2ac);
      uVar17 = 0;
    }
    iVar4 = FUN_1401be8a0(*(undefined4 *)((longlong)param_1 + 0x2c),uVar17,uVar5,lVar11);
    if (iVar4 < -9) goto LAB_140640f29;
    if (*(int *)((longlong)param_1 + 0x28c) == 1) {
      *(undefined4 *)((longlong)param_1 + 0x264) = 0xffffffff;
      *(int *)(param_1 + 0x4f) = iVar4;
    }
    else {
      *(int *)((longlong)param_1 + 0x264) = iVar4;
      *(undefined4 *)(param_1 + 0x4f) = 0xffffffff;
    }
    *(undefined1 *)((longlong)param_1 + 0x25f) = 0xff;
    *(undefined1 *)(param_1 + 0x49) = 0;
    (**(code **)(*param_1 + 8))(param_1,0xf,0);
    cVar1 = *(char *)((longlong)param_1 + 0x25f);
    if (cVar1 == -1) goto LAB_140640f29;
    if (cVar1 == '\0') {
      FUN_1403c5fb0(1,param_1 + 0x49,0);
      goto LAB_140640f29;
    }
    if (cVar1 == '\x01') {
LAB_14063ff0e:
      FUN_1403c5fb0(2,param_1 + 0x49,0);
      goto LAB_140640f29;
    }
    if (cVar1 != '\x02') {
      FUN_1403c5fb0(CONCAT22(cVar1 >> 7,cVar1 + 0x1e),param_1 + 0x49,0);
      goto LAB_140640f29;
    }
  }
  else {
    if (param_2 == 0xf) {
      if ((int)param_1[0xb] - (int)param_1[10] < 1) {
        if ((int)param_1[0x53] != 0) {
          *(undefined4 *)(param_1 + 0x53) = 0;
          DAT_1410052f8 = DAT_1410052f8 + -1;
        }
        return 1;
      }
      if ((int)param_1[0x53] == 0) {
        *(undefined4 *)(param_1 + 0x53) = 1;
        DAT_1410052f8 = DAT_1410052f8 + 1;
      }
      pHVar6 = GetDC(*(HWND *)(param_1[3] + 0x40));
      pCVar7 = CDC::FromHandle(pHVar6);
      if ((pCVar7 != (CDC *)0x0) && (*(longlong *)(pCVar7 + 8) != 0)) {
        CDC::CDC((CDC *)&uStack_27458);
        pvVar19 = (void *)0x0;
        pvStack_27470 = (void *)0x0;
        tStack_27478 = (tagPOINT)CBitmap::vftable;
        pHVar6 = CreateCompatibleDC(*(HDC *)(pCVar7 + 8));
        CDC::Attach((CDC *)&uStack_27458,pHVar6);
        pHVar8 = CreateCompatibleBitmap
                           (*(HDC *)(pCVar7 + 8),(int)param_1[2] - (int)param_1[1],
                            *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc));
        CGdiObject::Attach((CGdiObject *)&tStack_27478,pHVar8);
        pCVar9 = CDC::SelectGdiObject((HDC__ *)CONCAT44(uStack_2744c,uStack_27450),pvStack_27470);
        FUN_140337a70(&DAT_1410f4580,&uStack_27458,param_1 + 10,6);
        CDC::SetBkMode((CDC *)&uStack_27458,1);
        uVar17 = FUN_140333ca0(&DAT_1410f4580,&uStack_27458,3);
        uVar10 = FUN_140333c20(&DAT_1410f4580,&uStack_27458,0);
        if (*(int *)((longlong)param_1 + 0x2c) == 0) {
          FUN_140334390(&DAT_1410f4580,&uStack_27458,0,0);
          FUN_140334390(&DAT_1410f4580,&uStack_27458,0);
        }
        FUN_14063dff0(param_1,&uStack_27458);
        FUN_140333c40(&DAT_1410f4580,&uStack_27458,uVar10);
        FUN_140333ce0(&DAT_1410f4580,&uStack_27458,uVar17);
        BitBlt(*(HDC *)(pCVar7 + 8),(int)param_1[1],*(int *)((longlong)param_1 + 0xc),
               (int)param_1[2] - (int)param_1[1],
               *(int *)((longlong)param_1 + 0x14) - *(int *)((longlong)param_1 + 0xc),
               (HDC)CONCAT44(uStack_2744c,uStack_27450),0,0,0xcc0020);
        if (pCVar9 != (CGdiObject *)0x0) {
          pvVar19 = *(void **)(pCVar9 + 8);
        }
        CDC::SelectGdiObject((HDC__ *)CONCAT44(uStack_2744c,uStack_27450),pvVar19);
        CGdiObject::DeleteObject((CGdiObject *)&tStack_27478);
        CDC::DeleteDC((CDC *)&uStack_27458);
        ReleaseDC(*(HWND *)(param_1[3] + 0x40),*(HDC *)(pCVar7 + 8));
        tStack_27478 = (tagPOINT)CBitmap::vftable;
        CImageList::~CImageList((CImageList *)&tStack_27478);
        CDC::~CDC((CDC *)&uStack_27458);
        return 1;
      }
      return 0;
    }
    if (param_2 == 0x100) {
      iVar4 = (int)param_3;
      if (iVar4 == 0x21) {
LAB_14064016d:
        SVar3 = GetKeyState(0x11);
        if ((iVar4 == 0x26) && (SVar3 < 0)) {
          return 1;
        }
        if ((((int)param_1[0x55] != 0) || (DAT_140d1ca59 == '\0')) ||
           (*(int *)((longlong)param_1 + 0x28c) != 1)) {
          iVar18 = *(int *)((longlong)param_1 + 0x264);
          iVar20 = *(int *)((longlong)param_1 + 0x26c);
          if ((iVar20 <= iVar18) && (iVar18 < (int)param_1[0x4e] + iVar20)) {
            if (iVar18 < 1) {
              return 1;
            }
            if (iVar4 == 0x26) {
              iVar18 = iVar18 + -1;
              if (iVar18 < iVar20) {
                *(int *)((longlong)param_1 + 0x274) = *(int *)((longlong)param_1 + 0x274) + -1;
              }
            }
            else {
              iVar18 = iVar18 - (int)param_1[0x4d];
              if (iVar18 < iVar20) {
                iVar4 = *(int *)((longlong)param_1 + 0x274) - (int)param_1[0x4d];
                iVar20 = (int)param_1[0x4e] + -1;
                if (iVar4 < iVar20) {
                  iVar4 = iVar20;
                }
                *(int *)((longlong)param_1 + 0x274) = iVar4;
              }
              if (iVar18 < 0) {
                iVar18 = 0;
              }
              *(undefined4 *)(param_1 + 0x4f) = 0xffffffff;
            }
            *(int *)((longlong)param_1 + 0x264) = iVar18;
            goto LAB_1406402d4;
          }
          iVar18 = (int)param_1[0x4e] + -1 + iVar20;
LAB_1406402c4:
          *(int *)((longlong)param_1 + 0x264) = iVar18;
          goto LAB_1406402ca;
        }
        iVar18 = (int)param_1[0x4f];
        iVar20 = (int)param_1[0x50];
        if ((iVar20 <= iVar18) && (iVar18 < *(int *)((longlong)param_1 + 0x284) + iVar20)) {
          if (iVar18 < 1) {
            return 1;
          }
          if (iVar4 == 0x26) {
            iVar18 = iVar18 + -1;
            if (iVar18 < iVar20) {
              *(int *)(param_1 + 0x51) = (int)param_1[0x51] + -1;
            }
          }
          else {
            iVar18 = iVar18 - *(int *)((longlong)param_1 + 0x27c);
            if (iVar18 < iVar20) {
              iVar4 = (int)param_1[0x51] - *(int *)((longlong)param_1 + 0x27c);
              iVar20 = *(int *)((longlong)param_1 + 0x284) + -1;
              if (iVar4 < iVar20) {
                iVar4 = iVar20;
              }
              *(int *)((longlong)param_1 + 0x274) = iVar4;
            }
            if (iVar18 < 0) {
              iVar18 = 0;
            }
            *(undefined4 *)((longlong)param_1 + 0x264) = 0xffffffff;
          }
          *(int *)(param_1 + 0x4f) = iVar18;
          goto LAB_1406402d4;
        }
        iVar18 = *(int *)((longlong)param_1 + 0x284) + -1 + iVar20;
LAB_140640232:
        *(int *)(param_1 + 0x4f) = iVar18;
      }
      else {
        if (iVar4 != 0x22) {
          if (iVar4 == 0x26) goto LAB_14064016d;
          if (iVar4 != 0x28) goto LAB_140640f29;
        }
        SVar3 = GetKeyState(0x11);
        if ((iVar4 == 0x28) && (SVar3 < 0)) {
          return 1;
        }
        if ((((int)param_1[0x55] != 0) || (DAT_140d1ca59 == '\0')) ||
           (*(int *)((longlong)param_1 + 0x28c) != 1)) {
          iVar18 = *(int *)((longlong)param_1 + 0x264);
          iVar20 = *(int *)((longlong)param_1 + 0x26c);
          if ((iVar20 <= iVar18) && (iVar18 < iVar20 + (int)param_1[0x4e])) {
            iVar20 = *(int *)((longlong)param_1 + 0x2ac) + -1;
            if (iVar20 <= iVar18) {
              return 1;
            }
            if (iVar4 == 0x28) {
              if (*(int *)((longlong)param_1 + 0x274) < iVar18 + 1) {
                *(int *)((longlong)param_1 + 0x274) = *(int *)((longlong)param_1 + 0x274) + 1;
              }
              *(int *)((longlong)param_1 + 0x264) = iVar18 + 1;
              goto LAB_1406402d4;
            }
            iVar18 = (int)param_1[0x4d] + iVar18;
            if (*(int *)((longlong)param_1 + 0x274) < iVar18) {
              iVar4 = (int)param_1[0x4d] + *(int *)((longlong)param_1 + 0x274);
              if (iVar20 < iVar4) {
                iVar4 = iVar20;
              }
              *(int *)((longlong)param_1 + 0x274) = iVar4;
            }
            if (iVar20 < iVar18) {
              iVar18 = iVar20;
            }
            goto LAB_1406402c4;
          }
          *(int *)((longlong)param_1 + 0x264) = iVar20;
LAB_1406402ca:
          *(undefined4 *)(param_1 + 0x4f) = 0xffffffff;
          goto LAB_1406402d4;
        }
        iVar18 = (int)param_1[0x4f];
        iVar20 = (int)param_1[0x50];
        if ((iVar20 <= iVar18) && (iVar18 < iVar20 + *(int *)((longlong)param_1 + 0x284))) {
          iVar20 = (int)param_1[0x56] + -1;
          if (iVar20 <= iVar18) {
            return 1;
          }
          if (iVar4 == 0x28) {
            if ((int)param_1[0x51] < iVar18 + 1) {
              *(int *)(param_1 + 0x51) = (int)param_1[0x51] + 1;
            }
            *(int *)(param_1 + 0x4f) = iVar18 + 1;
            goto LAB_1406402d4;
          }
          iVar18 = *(int *)((longlong)param_1 + 0x27c) + iVar18;
          if ((int)param_1[0x51] < iVar18) {
            iVar4 = *(int *)((longlong)param_1 + 0x27c) + (int)param_1[0x51];
            if (iVar20 < iVar4) {
              iVar4 = iVar20;
            }
            *(int *)(param_1 + 0x51) = iVar4;
          }
          if (iVar20 < iVar18) {
            iVar18 = iVar20;
          }
          goto LAB_140640232;
        }
        *(int *)(param_1 + 0x4f) = iVar20;
      }
      *(undefined4 *)((longlong)param_1 + 0x264) = 0xffffffff;
LAB_1406402d4:
      (**(code **)(*param_1 + 8))(param_1,0xf,0);
      return 1;
    }
    if (param_2 != 0x111) {
      if (param_2 == 0x113) {
        if ((((*(int *)((longlong)param_1 + 0x2c) != 0) && (param_3 == 0x1115)) &&
            (iVar4 = FUN_14020cd50(), iVar4 != -1)) &&
           ((iVar4 != (int)param_1[0xc] && ((int)param_1[0x55] == 3)))) {
          (**(code **)(*param_1 + 8))(param_1,0x880,0,0);
        }
        return 1;
      }
      if (param_2 != 0x201) goto LAB_140640f29;
      goto LAB_140640a91;
    }
    if (param_3 != 0x25f3) {
      if (param_3 == 0x25f4) {
        uVar5 = FUN_14063e4b0();
        FUN_140278720(uVar5);
      }
      else if (param_3 == 0x25f5) {
        FUN_140048670(aCStack_27378,param_1[3]);
        FUN_14063f930(param_1,auStack_27184,32000);
        DAT_14109f320 = aCStack_27378;
        CDialog::DoModal(aCStack_27378);
        DAT_14109f320 = (CDialog *)0x0;
        CListCtrl::~CListCtrl(aCStack_27260);
        CDialog::~CDialog(aCStack_27378);
      }
      goto LAB_140640f29;
    }
    cVar1 = *(char *)((longlong)param_1 + 0x25f);
    if (cVar1 == -1) goto LAB_140640f29;
    if (*(int *)((longlong)param_1 + 0x2c) != 0) {
      FUN_14063e4b0();
      FUN_14025a960(param_1 + 0x49,(int)*(char *)((longlong)param_1 + 0x25f),0,0);
      goto LAB_140640f29;
    }
    if (cVar1 == '\0') {
      FUN_1403c5fb0(1,param_1 + 0x49);
      goto LAB_140640f29;
    }
    if (cVar1 == '\x01') goto LAB_14063ff0e;
    if (cVar1 != '\x02') {
      FUN_1403c5fb0(CONCAT22(cVar1 >> 7,cVar1 + 0x1e),param_1 + 0x49);
      goto LAB_140640f29;
    }
  }
  FUN_1403c5fb0(10,param_1 + 0x49,0);
LAB_140640f29:
  uVar17 = FUN_1406364f0(param_1,param_2,param_3,param_4);
  return uVar17;
}

