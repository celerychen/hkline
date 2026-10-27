
void FUN_14063d100(longlong param_1)

{
  longlong lVar1;
  longlong *plVar2;
  
  if (((*(int *)(param_1 + 0x98) != 0) && (*(longlong *)(param_1 + 0x18) != 0)) &&
     (lVar1 = *(longlong *)(*(longlong *)(param_1 + 0x18) + 0x40), lVar1 != 0)) {
    (*DAT_140c47d50)(lVar1,2,0);
  }
  if (*(longlong **)(param_1 + 0x18) != (longlong *)0x0) {
    (**(code **)(**(longlong **)(param_1 + 0x18) + 0xd0))();
    plVar2 = *(longlong **)(param_1 + 0x18);
    if (plVar2 != (longlong *)0x0) {
      (**(code **)(*plVar2 + 8))(plVar2,1);
    }
    *(undefined8 *)(param_1 + 0x18) = 0;
  }
  return;
}

