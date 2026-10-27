
void FUN_140641ea0(longlong param_1)

{
  longlong lVar1;
  undefined1 auVar2 [16];
  int iVar3;
  __uint64 _Var4;
  void *_Dst;
  ulonglong uVar5;
  uint uVar6;
  ulonglong uVar7;
  undefined4 uVar8;
  double local_res8;
  undefined1 local_res10 [8];
  undefined1 local_res18 [8];
  undefined1 local_res20 [8];
  undefined8 in_stack_ffffffffffffffa8;
  undefined4 uVar9;
  undefined8 in_stack_ffffffffffffffb0;
  undefined4 uVar10;
  undefined1 local_38 [8];
  undefined1 local_30 [8];
  undefined1 local_28 [24];
  
  uVar9 = (undefined4)((ulonglong)in_stack_ffffffffffffffa8 >> 0x20);
  uVar10 = (undefined4)((ulonglong)in_stack_ffffffffffffffb0 >> 0x20);
  if (*(longlong *)(param_1 + 0x68) != 0) {
    uVar5 = 0;
    if (3000 < *(int *)(param_1 + 0x2b0)) {
      if (*(void **)(param_1 + 0x2a0) != (void *)0x0) {
        operator_delete(*(void **)(param_1 + 0x2a0));
        *(undefined8 *)(param_1 + 0x2a0) = 0;
      }
      auVar2._8_8_ = 0;
      auVar2._0_8_ = (longlong)*(int *)(param_1 + 0x2b0);
      _Var4 = SUB168(ZEXT816(4) * auVar2,0);
      if (SUB168(ZEXT816(4) * auVar2,8) != 0) {
        _Var4 = 0xffffffffffffffff;
      }
      _Dst = operator_new__(_Var4);
      *(void **)(param_1 + 0x2a0) = _Dst;
      memset(_Dst,0,(longlong)*(int *)(param_1 + 0x2b0) << 2);
    }
    iVar3 = FUN_140209ab0(*(undefined8 *)(param_1 + 0x68));
    if (iVar3 == 0) {
      lVar1 = *(longlong *)(param_1 + 0x68);
      uVar8 = *(undefined4 *)(lVar1 + 0x56);
      if (*(char *)(lVar1 + 0x11a) == '\x02') {
        uVar8 = *(undefined4 *)(lVar1 + 0x98);
      }
      else if (*(char *)(lVar1 + 0x11a) == '\r') {
        uVar8 = *(undefined4 *)(lVar1 + 0x84);
      }
      FUN_14018ad20(DAT_141005018,lVar1,*(undefined8 *)(param_1 + 0x2a8),
                    *(undefined8 *)(param_1 + 0x2a0),
                    CONCAT44(uVar9,*(undefined4 *)(param_1 + 0x2b0)),CONCAT44(uVar10,uVar8));
    }
    else {
      FUN_140646d50(*(undefined2 *)(param_1 + 0xd8),local_28,&local_res8,local_30,local_38,
                    local_res20,local_res18,local_res10);
      uVar7 = uVar5;
      if (0 < *(int *)(param_1 + 0x2b0)) {
        do {
          uVar6 = (int)uVar7 + 1;
          *(float *)(uVar5 + *(longlong *)(param_1 + 0x2a0)) = (float)local_res8;
          uVar5 = uVar5 + 4;
          uVar7 = (ulonglong)uVar6;
        } while ((int)uVar6 < *(int *)(param_1 + 0x2b0));
        return;
      }
    }
  }
  return;
}

