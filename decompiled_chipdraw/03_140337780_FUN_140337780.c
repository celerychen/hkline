
void FUN_140337780(undefined8 param_1,CDC *param_2,undefined4 param_3,undefined4 param_4,
                  undefined4 param_5,undefined4 param_6,COLORREF param_7,int param_8,int param_9)

{
  HPEN pHVar1;
  CPen *pCVar2;
  undefined8 uVar3;
  undefined **local_30;
  undefined8 local_28;
  
  uVar3 = 0xfffffffffffffffe;
  local_28 = 0;
  local_30 = CPen::vftable;
  pHVar1 = CreatePen(param_8,param_9,param_7);
  CGdiObject::Attach((CGdiObject *)&local_30,pHVar1);
  pCVar2 = CDC::SelectObject(param_2,(CPen *)&local_30);
  FUN_140337700(param_1,param_2,param_3,param_4,param_5,param_6,uVar3);
  CDC::SelectObject(param_2,pCVar2);
  CGdiObject::DeleteObject((CGdiObject *)&local_30);
  local_30 = CPen::vftable;
  CImageList::~CImageList((CImageList *)&local_30);
  return;
}

