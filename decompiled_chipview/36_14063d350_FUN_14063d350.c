
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_14063d350(longlong param_1,undefined8 param_2)

{
  longlong *plVar1;
  longlong lVar2;
  longlong *plVar3;
  undefined1 auStack_68 [32];
  void **local_48;
  CWnd *local_40;
  undefined4 local_38;
  undefined8 local_30;
  undefined8 local_28;
  void *local_20;
  undefined8 local_18;
  ulonglong local_10;
  
  local_28 = 0xfffffffffffffffe;
  local_10 = DAT_140c095f0 ^ (ulonglong)auStack_68;
  *(undefined8 *)(param_1 + 0x90) = param_2;
  plVar1 = *(longlong **)(param_1 + 0x18);
  if ((plVar1 == (longlong *)0x0) || (plVar1[8] == 0)) {
    plVar3 = (longlong *)0x0;
    if (plVar1 != (longlong *)0x0) {
      (**(code **)(*plVar1 + 8))(plVar1,1);
      *(undefined8 *)(param_1 + 0x18) = 0;
    }
    local_20 = operator_new(0xe8);
    if (local_20 != (void *)0x0) {
      plVar3 = (longlong *)FUN_14063d940(local_20,param_1);
    }
    *(longlong **)(param_1 + 0x18) = plVar3;
    local_20 = (void *)0x0;
    local_18 = 0;
    lVar2 = *plVar3;
    local_40 = CWnd::FromHandle(*(HWND__ **)(param_1 + 0x90));
    local_30 = 0;
    local_38 = 0x84e8;
    local_48 = &local_20;
    (**(code **)(lVar2 + 0xb8))(plVar3,0,"hidetswnd",0x50000000);
    if ((*(longlong *)(param_1 + 0x18) == 0) ||
       (*(longlong *)(*(longlong *)(param_1 + 0x18) + 0x40) == 0)) {
      return 0;
    }
  }
  return 1;
}

