
void * FUN_140645330(undefined8 param_1,ulonglong param_2)

{
  void *pvVar1;
  char *local_res10 [3];
  undefined **local_28 [5];
  
  if (param_2 == 0) {
    return (void *)0x0;
  }
  if ((param_2 < 0x2000000000000000) && (pvVar1 = operator_new(param_2 * 8), pvVar1 != (void *)0x0))
  {
    return pvVar1;
  }
  local_res10[0] = (char *)0x0;
  std::exception::exception((exception *)local_28,local_res10);
  local_28[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
  _CxxThrowException(local_28,(ThrowInfo *)&DAT_140bc5930);
}

