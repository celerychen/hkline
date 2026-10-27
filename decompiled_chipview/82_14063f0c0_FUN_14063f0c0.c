
longlong FUN_14063f0c0(longlong param_1)

{
  void *pvVar1;
  char *local_res8 [4];
  undefined **local_28 [4];
  
  *(undefined8 *)(param_1 + 0x10) = 0;
  pvVar1 = operator_new(0x28);
  if (pvVar1 != (void *)0x0) {
    *(void **)(param_1 + 8) = pvVar1;
    *(void **)pvVar1 = pvVar1;
    *(longlong *)(*(longlong *)(param_1 + 8) + 8) = *(longlong *)(param_1 + 8);
    *(longlong *)(*(longlong *)(param_1 + 8) + 0x10) = *(longlong *)(param_1 + 8);
    *(undefined1 *)(*(longlong *)(param_1 + 8) + 0x20) = 1;
    *(undefined1 *)(*(longlong *)(param_1 + 8) + 0x21) = 1;
    return param_1;
  }
  local_res8[0] = (char *)0x0;
  std::exception::exception((exception *)local_28,local_res8);
  local_28[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
  _CxxThrowException(local_28,(ThrowInfo *)&DAT_140bc5930);
}

