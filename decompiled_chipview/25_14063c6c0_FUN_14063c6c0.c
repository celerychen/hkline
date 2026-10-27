
undefined8 FUN_14063c6c0(longlong param_1,uint param_2,undefined8 param_3,undefined8 param_4)

{
  int iVar1;
  CRuntimeClass *pCVar2;
  HDC pHVar3;
  CDC *pCVar4;
  HBITMAP pHVar5;
  CGdiObject *pCVar6;
  char *pcVar7;
  undefined8 uVar8;
  void *pvVar9;
  int iVar10;
  undefined8 in_stack_ffffffffffffff50;
  undefined4 uVar11;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_88 [8];
  undefined8 local_80;
  undefined1 local_78 [8];
  undefined **local_70;
  void *local_68;
  undefined8 local_58;
  undefined8 uStack_50;
  CDC local_48 [8];
  HDC__ *local_40;
  
  uVar11 = (undefined4)((ulonglong)in_stack_ffffffffffffff50 >> 0x20);
  local_80 = 0xfffffffffffffffe;
  if (param_2 < 0xfce) {
    if (param_2 == 0xfcd) {
      if (*(longlong *)(param_1 + 0x280) != 0) {
        (**(code **)(**(longlong **)(param_1 + 0x280) + 0x20))
                  (*(longlong **)(param_1 + 0x280),param_3,param_4);
      }
      return 1;
    }
    if (param_2 == 2) {
      if (*(longlong *)(param_1 + 0x280) == 0) {
        return 1;
      }
      (**(code **)(**(longlong **)(param_1 + 0x280) + 0xc0))();
      return 1;
    }
    if (param_2 == 5) {
      FUN_1406364f0(param_1,5);
      FUN_14063c5d0(param_1);
      return 1;
    }
    if (param_2 == 0xf) {
      pvVar9 = (void *)0x0;
      iVar10 = 0;
      if (*(int *)(param_1 + 0x2c) != 0) {
        pCVar2 = (CRuntimeClass *)FUN_1400d5350();
        iVar1 = CObject::IsKindOf(*(CObject **)(param_1 + 0x18),pCVar2);
        iVar10 = 0;
        if (iVar1 != 0) {
          iVar10 = *(int *)(*(longlong *)(param_1 + 0x18) + 0x81d8);
        }
      }
      if (((*(int *)(param_1 + 0x290) == 0) || (iVar10 != 0)) || (*(int *)(param_1 + 0x294) != 0)) {
        pHVar3 = GetDC(*(HWND *)(*(longlong *)(param_1 + 0x18) + 0x40));
        pCVar4 = CDC::FromHandle(pHVar3);
        if ((pCVar4 != (CDC *)0x0) && (*(longlong *)(pCVar4 + 8) != 0)) {
          CDC::CDC(local_48);
          local_68 = (void *)0x0;
          local_70 = CBitmap::vftable;
          pHVar3 = CreateCompatibleDC(*(HDC *)(pCVar4 + 8));
          CDC::Attach(local_48,pHVar3);
          pHVar5 = CreateCompatibleBitmap
                             (*(HDC *)(pCVar4 + 8),*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8),
                              *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc));
          CGdiObject::Attach((CGdiObject *)&local_70,pHVar5);
          pCVar6 = CDC::SelectGdiObject(local_40,local_68);
          FUN_140337a70(&DAT_1410f4580,local_48,param_1 + 0x50,6);
          if (iVar10 != 0) {
            CDC::SetBkMode(local_48,1);
            uVar8 = FUN_140333ca0(&DAT_1410f4580,local_48,0xc);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_88);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                      (local_88,&DAT_140a54fa8,param_1 + 0x298);
            local_58 = *(undefined8 *)(param_1 + 0x50);
            uStack_50 = *(undefined8 *)(param_1 + 0x58);
            pcVar7 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                               ((CSimpleStringT<char,1> *)local_88);
            FUN_1403380e0(&DAT_1410f4580,local_78,local_48,&local_58,DAT_140dad294,
                          CONCAT44(uVar11,0x25),pcVar7);
            FUN_140333ce0(&DAT_1410f4580,local_48,uVar8);
            ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
            ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_88);
          }
          CDC::SetBkMode(local_48,1);
          BitBlt(*(HDC *)(pCVar4 + 8),*(int *)(param_1 + 8),*(int *)(param_1 + 0xc),
                 *(int *)(param_1 + 0x10) - *(int *)(param_1 + 8),
                 *(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc),local_40,0,0,0xcc0020);
          if (pCVar6 != (CGdiObject *)0x0) {
            pvVar9 = *(void **)(pCVar6 + 8);
          }
          CDC::SelectGdiObject(local_40,pvVar9);
          CGdiObject::DeleteObject((CGdiObject *)&local_70);
          CDC::DeleteDC(local_48);
          ReleaseDC(*(HWND *)(*(longlong *)(param_1 + 0x18) + 0x40),*(HDC *)(pCVar4 + 8));
          local_70 = CBitmap::vftable;
          CImageList::~CImageList((CImageList *)&local_70);
          CDC::~CDC(local_48);
          return 1;
        }
        return 0;
      }
      if (*(longlong *)(param_1 + 0x280) != 0) {
        (**(code **)(**(longlong **)(param_1 + 0x280) + 0xb0))();
      }
      goto LAB_14063ca1e;
    }
  }
  else {
    if (param_2 == 0x13dc) {
      FUN_1406364f0(param_1,0x13dc);
      if (*(int *)(param_1 + 0x290) == 0) {
        return 1;
      }
      if (*(longlong *)(param_1 + 0x280) == 0) {
        return 1;
      }
      if (*(longlong *)(param_1 + 0x68) == 0) {
        return 1;
      }
      (**(code **)(**(longlong **)(param_1 + 0x280) + 0x28))();
      return 1;
    }
    if (param_2 == 0x13dd) {
      if (*(longlong *)(param_1 + 0x280) == 0) {
        return 0xffffffff;
      }
      uVar8 = (**(code **)(**(longlong **)(param_1 + 0x280) + 0x38))();
      return uVar8;
    }
    if (param_2 == 0x1a60) {
      if (*(longlong *)(param_1 + 0x280) == 0) {
        return 1;
      }
      (**(code **)(**(longlong **)(param_1 + 0x280) + 0x50))(*(longlong **)(param_1 + 0x280),0x1a60)
      ;
      return 1;
    }
  }
  if (*(longlong *)(param_1 + 0x280) != 0) {
    (**(code **)(**(longlong **)(param_1 + 0x280) + 0x50))();
  }
LAB_14063ca1e:
  uVar8 = FUN_1406364f0(param_1,param_2,param_3,param_4);
  return uVar8;
}

