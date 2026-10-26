
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* protected: void __cdecl CChartCtrl::OnPaint(void) __ptr64 */

void __thiscall CChartCtrl::OnPaint(CChartCtrl *this)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  HDC pHVar4;
  HBITMAP pHVar5;
  HDC hdcSrc;
  CPen *pCVar6;
  longlong *plVar7;
  undefined1 auStackY_148 [32];
  CDC local_f8 [8];
  HDC__ *local_f0;
  undefined **local_d8;
  void *local_d0;
  undefined **local_c8;
  HGDIOBJ local_c0;
  undefined1 local_b8 [8];
  undefined8 local_b0;
  tagRECT local_a8;
  CPaintDC local_98 [8];
  HDC local_90;
  ulonglong local_28;
  
                    /* 0x28d00  3490  ?OnPaint@CChartCtrl@@IEAAXXZ */
  local_b0 = 0xfffffffffffffffe;
  local_28 = DAT_180373300 ^ (ulonglong)auStackY_148;
  CPaintDC::CPaintDC(local_98,(CWnd *)this);
  if (this[0x290] == (CChartCtrl)0x0) {
    RefreshCtrl(this);
    this[0x290] = (CChartCtrl)0x1;
  }
  hdcSrc = (HDC)0x0;
  local_a8.left = 0;
  local_a8.top = 0;
  local_a8.right = 0;
  local_a8.bottom = 0;
  GetClientRect(*(HWND *)(this + 0x40),&local_a8);
  CDC::CDC(local_f8);
  pHVar4 = CreateCompatibleDC(local_90);
  CDC::Attach(local_f8,pHVar4);
  local_d0 = (void *)0x0;
  local_d8 = CBitmap::vftable;
  pHVar5 = CreateCompatibleBitmap
                     (local_90,local_a8.right - local_a8.left,local_a8.bottom - local_a8.top);
  CGdiObject::Attach((CGdiObject *)&local_d8,pHVar5);
  CDC::SelectGdiObject(local_f0,local_d0);
  if (this != (CChartCtrl *)0xfffffffffffffd90) {
    hdcSrc = *(HDC *)(this + 0x278);
  }
  BitBlt(local_f0,0,0,local_a8.right - local_a8.left,local_a8.bottom - local_a8.top,hdcSrc,0,0,
         0xcc0020);
  if ((this[0x31c] != (CChartCtrl)0x0) && (this[0x31d] != (CChartCtrl)0x0)) {
    CPen::CPen((CPen *)&local_c8,0,1,*(ulong *)(this + 0x330));
    pCVar6 = CDC::SelectObject(local_f8,(CPen *)&local_c8);
    CDC::MoveTo(local_f8,(int)local_b8,(int)*(undefined8 *)(this + 800));
    CDC::LineTo(local_f8,*(int *)(this + 0x328),*(int *)(this + 0x324));
    CDC::LineTo(local_f8,(int)*(undefined8 *)(this + 0x328),
                (int)((ulonglong)*(undefined8 *)(this + 0x328) >> 0x20));
    CDC::LineTo(local_f8,*(int *)(this + 800),*(int *)(this + 0x32c));
    CDC::LineTo(local_f8,(int)*(undefined8 *)(this + 800),
                (int)((ulonglong)*(undefined8 *)(this + 800) >> 0x20));
    CDC::SelectObject(local_f8,pCVar6);
    DeleteObject(local_c0);
    local_c8 = CPen::vftable;
    CImageList::~CImageList((CImageList *)&local_c8);
  }
  plVar7 = (longlong *)**(longlong **)(this + 0x360);
  if (plVar7 != *(longlong **)(this + 0x360)) {
    do {
      (**(code **)(*(longlong *)plVar7[4] + 0x20))((longlong *)plVar7[4],local_f8);
      if (*(char *)((longlong)plVar7 + 0x29) == '\0') {
        plVar2 = (longlong *)plVar7[2];
        if (*(char *)((longlong)plVar2 + 0x29) == '\0') {
          cVar1 = *(char *)(*plVar2 + 0x29);
          plVar7 = plVar2;
          plVar2 = (longlong *)*plVar2;
          while (cVar1 == '\0') {
            cVar1 = *(char *)(*plVar2 + 0x29);
            plVar7 = plVar2;
            plVar2 = (longlong *)*plVar2;
          }
        }
        else {
          cVar1 = *(char *)(plVar7[1] + 0x29);
          plVar3 = (longlong *)plVar7[1];
          plVar2 = plVar7;
          while ((plVar7 = plVar3, cVar1 == '\0' && (plVar2 == (longlong *)plVar7[2]))) {
            cVar1 = *(char *)(plVar7[1] + 0x29);
            plVar3 = (longlong *)plVar7[1];
            plVar2 = plVar7;
          }
        }
      }
    } while (plVar7 != *(longlong **)(this + 0x360));
  }
  ChartDoPaintManage::DoPaintManage((ChartDoPaintManage *)(this + 0xd8),local_f8);
  BitBlt(local_90,0,0,local_a8.right - local_a8.left,local_a8.bottom - local_a8.top,local_f0,0,0,
         0xcc0020);
  CGdiObject::DeleteObject((CGdiObject *)&local_d8);
  CDC::DeleteDC(local_f8);
  local_d8 = CBitmap::vftable;
  CImageList::~CImageList((CImageList *)&local_d8);
  CDC::~CDC(local_f8);
  CPaintDC::~CPaintDC(local_98);
  return;
}

