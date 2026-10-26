
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* public: void __cdecl CChartCtrl::RefreshCtrl(void) __ptr64 */

void __thiscall CChartCtrl::RefreshCtrl(CChartCtrl *this)

{
  CDC *this_00;
  HDC pHVar1;
  HBITMAP pHVar2;
  CChartCtrl *pCVar3;
  longlong lVar4;
  undefined1 auStack_88 [32];
  undefined1 local_68 [8];
  undefined8 uStack_60;
  undefined8 local_58;
  CClientDC local_50 [8];
  HDC local_48;
  tagRECT local_28;
  ulonglong local_18;
  
                    /* 0x26f40  3757  ?RefreshCtrl@CChartCtrl@@QEAAXXZ */
  if (this != (CChartCtrl *)0x0) {
    local_58 = 0xfffffffffffffffe;
    local_18 = DAT_180373300 ^ (ulonglong)auStack_88;
    if (*(longlong *)(this + 0x40) != 0) {
      if (*(int *)(this + 0x268) < 1) {
        this[0x26c] = (CChartCtrl)0x1;
      }
      else {
        CClientDC::CClientDC(local_50,(CWnd *)this);
        local_28.left = 0;
        local_28.top = 0;
        local_28.right = 0;
        local_28.bottom = 0;
        GetClientRect(*(HWND *)(this + 0x40),&local_28);
        *(LONG *)(this + 0x2ac) = local_28.left;
        *(LONG *)(this + 0x2b0) = local_28.top;
        *(LONG *)(this + 0x2b4) = local_28.right;
        *(LONG *)(this + 0x2b8) = local_28.bottom;
        this_00 = (CDC *)(this + 0x270);
        if ((this_00 == (CDC *)0x0) || (*(longlong *)(this + 0x278) == 0)) {
          uStack_60 = (void *)0x0;
          local_68 = (undefined1  [8])CBitmap::vftable;
          pHVar1 = CreateCompatibleDC(local_48);
          CDC::Attach(this_00,pHVar1);
          pHVar2 = CreateCompatibleBitmap
                             (local_48,local_28.right - local_28.left,local_28.bottom - local_28.top
                             );
          CGdiObject::Attach((CGdiObject *)local_68,pHVar2);
          CDC::SelectGdiObject(*(HDC__ **)(this + 0x278),uStack_60);
          local_68 = (undefined1  [8])CBitmap::vftable;
          CImageList::~CImageList((CImageList *)local_68);
        }
        local_68._4_4_ = local_28.top;
        local_68._0_4_ = local_28.left;
        uStack_60 = (void *)CONCAT44(local_28.bottom,local_28.right);
        (**(code **)(*(longlong *)this + 0x310))(this,this_00,local_68);
        InflateRect(&local_28,-3,-3);
        local_68._0_4_ = local_28.left;
        local_68._4_4_ = local_28.top;
        uStack_60._0_4_ = local_28.right;
        uStack_60._4_4_ = local_28.bottom;
        (**(code **)(*(longlong *)this + 0x308))(this,this_00,local_68);
        pCVar3 = this + 0x2e0;
        lVar4 = 4;
        do {
          if (*(CChartAxis **)pCVar3 != (CChartAxis *)0x0) {
            CChartAxis::UpdateScrollBarPos(*(CChartAxis **)pCVar3);
          }
          pCVar3 = pCVar3 + 8;
          lVar4 = lVar4 + -1;
        } while (lVar4 != 0);
        InvalidateRect(*(HWND *)(this + 0x40),(RECT *)0x0,1);
        CClientDC::~CClientDC(local_50);
      }
    }
  }
  return;
}

