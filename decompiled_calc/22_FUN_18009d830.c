
void FUN_18009d830(_Container_base0 *param_1,ulonglong param_2)

{
  void *pvVar1;
  longlong lVar2;
  code *pcVar3;
  longlong lVar4;
  undefined1 local_res10;
  undefined8 uVar5;
  
  uVar5 = 0xfffffffffffffffe;
  if (0x5555555555555555 < param_2) {
    std::_Xlength_error("vector<T> too long");
    pcVar3 = (code *)swi(3);
    (*pcVar3)();
    return;
  }
  if ((ulonglong)((*(longlong *)(param_1 + 0x10) - *(longlong *)param_1) / 3) < param_2) {
    lVar4 = FUN_18009d640(param_1 + 0x18,param_2);
    local_res10 = (undefined1)lVar4;
    FUN_18009d7c0(*(undefined8 *)param_1,*(undefined8 *)(param_1 + 8),lVar4,param_1 + 0x18,0,
                  local_res10,uVar5);
    pvVar1 = *(void **)param_1;
    lVar2 = *(longlong *)(param_1 + 8);
    if (pvVar1 != (void *)0x0) {
      operator_delete(pvVar1);
    }
    std::_Container_base0::_Orphan_all(param_1);
    *(ulonglong *)(param_1 + 0x10) = lVar4 + param_2 * 3;
    *(longlong *)(param_1 + 8) = lVar4 + ((lVar2 - (longlong)pvVar1) / 3) * 3;
    *(longlong *)param_1 = lVar4;
  }
  return;
}

