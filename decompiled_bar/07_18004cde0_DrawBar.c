
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: void __cdecl CChartGanttSerie::DrawBar(class CDC * __ptr64,class CBrush * __ptr64,class
   CBrush * __ptr64,class CRect) __ptr64 */

void __thiscall
CChartGanttSerie::DrawBar
          (CChartGanttSerie *this,CDC *param_1,longlong param_2,longlong param_3,RECT *param_5)

{
  HBRUSH hbr;
  HBRUSH hbr_00;
  undefined1 auStackY_a8 [32];
  undefined **local_78;
  HBRUSH local_70;
  tagRECT local_68;
  tagRECT local_58;
  ulonglong local_48;
  
                    /* 0x4cde0  1284
                       ?DrawBar@CChartGanttSerie@@AEAAXPEAVCDC@@PEAVCBrush@@1VCRect@@@Z */
  local_48 = DAT_180373300 ^ (ulonglong)auStackY_a8;
  if (this[0x49] != (CChartGanttSerie)0x0) {
    CBrush::CBrush((CBrush *)&local_78,*(ulong *)(this + 0x50));
    local_58.left = param_5->left;
    local_58.top = param_5->top;
    local_58.right = param_5->right;
    local_58.bottom = param_5->bottom;
    OffsetRect(&local_58,*(int *)(this + 0x54),*(int *)(this + 0x54));
    FillRect(*(HDC *)(param_1 + 8),&local_58,local_70);
    local_78 = CBrush::vftable;
    CImageList::~CImageList((CImageList *)&local_78);
  }
  hbr = (HBRUSH)0x0;
  hbr_00 = hbr;
  if (param_3 != 0) {
    hbr_00 = *(HBRUSH *)(param_3 + 8);
  }
  FillRect(*(HDC *)(param_1 + 8),param_5,hbr_00);
  local_68.left = param_5->left;
  local_68.top = param_5->top;
  local_68.right = param_5->right;
  local_68.bottom = param_5->bottom;
  InflateRect(&local_68,-*(int *)(this + 0xfc),-*(int *)(this + 0xfc));
  if (this[0x104] == (CChartGanttSerie)0x0) {
    if (param_2 != 0) {
      hbr = *(HBRUSH *)(param_2 + 8);
    }
    FillRect(*(HDC *)(param_1 + 8),&local_68,hbr);
  }
  else {
    CGradient::DrawGradient
              (param_1,(CRect *)&local_68,*(ulong *)(this + 0x4c),*(ulong *)(this + 0x108),
               *(EGradientType *)(this + 0x10c));
  }
  return;
}

