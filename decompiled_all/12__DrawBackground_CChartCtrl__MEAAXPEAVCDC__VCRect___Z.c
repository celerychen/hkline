
/* protected: virtual void __cdecl CChartCtrl::DrawBackground(class CDC * __ptr64,class CRect)
   __ptr64 */

void __thiscall CChartCtrl::DrawBackground(CChartCtrl *this,CDC *param_1,RECT *param_3)

{
  ulong uVar1;
  HBRUSH pHVar2;
  undefined **local_38;
  HBRUSH local_30;
  undefined8 local_28;
  
                    /* 0x27100  1281  ?DrawBackground@CChartCtrl@@MEAAXPEAVCDC@@VCRect@@@Z */
  local_28 = 0xfffffffffffffffe;
  local_30 = (HBRUSH)0x0;
  local_38 = CBrush::vftable;
  pHVar2 = CreateSolidBrush(*(COLORREF *)(this + 0x2a0));
  CGdiObject::Attach((CGdiObject *)&local_38,pHVar2);
  if (this[0x291] == (CChartCtrl)0x0) {
    (**(code **)(*(longlong *)param_1 + 0x68))(param_1,*(undefined4 *)(this + 0x2a0));
    FillRect(*(HDC *)(param_1 + 8),param_3,local_30);
  }
  else {
    CGradient::DrawGradient
              (param_1,(CRect *)param_3,*(ulong *)(this + 0x294),*(ulong *)(this + 0x298),
               *(EGradientType *)(this + 0x29c));
  }
  uVar1 = CWnd::GetStyle((CWnd *)this);
  if ((uVar1 >> 0x17 & 1) != 0) {
    DrawEdge(*(HDC *)(param_1 + 8),param_3,*(UINT *)(this + 0x2a8),0xf);
  }
  local_38 = CBrush::vftable;
  CImageList::~CImageList((CImageList *)&local_38);
  return;
}

