
void FUN_140641a20(CWnd *param_1,tagMSG *param_2)

{
  UINT UVar1;
  
  UVar1 = param_2->message;
  if (((UVar1 == 0x102) || (UVar1 == 0x100)) || (UVar1 == 0x104)) {
    DAT_141349b48 = param_2->hwnd;
  }
  CWnd::PreTranslateMessage(param_1,param_2);
  return;
}

