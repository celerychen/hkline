
void FUN_1403375f0(undefined8 param_1,CDC *param_2,int param_3,int param_4,int param_5,int param_6,
                  COLORREF param_7,int param_8,int param_9)

{
  HPEN pHVar1;
  CPen *pCVar2;
  undefined1 local_20 [8];
  undefined **local_18;
  undefined8 local_10;
  
  local_10 = 0;
  local_18 = CPen::vftable;
  pHVar1 = CreatePen(param_8,param_9,param_7);
  CGdiObject::Attach((CGdiObject *)&local_18,pHVar1);
  pCVar2 = CDC::SelectObject(param_2,(CPen *)&local_18);
  CDC::MoveTo(param_2,(int)local_20,param_3);
  CDC::LineTo(param_2,param_5,param_6);
  if (1 < param_9) {
    SetPixel(*(HDC *)(param_2 + 8),param_3,param_4 + -1,param_7);
  }
  CDC::SelectObject(param_2,pCVar2);
  CGdiObject::DeleteObject((CGdiObject *)&local_18);
  local_18 = CPen::vftable;
  CImageList::~CImageList((CImageList *)&local_18);
  return;
}

