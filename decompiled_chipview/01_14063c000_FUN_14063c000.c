
void * FUN_14063c000(void *param_1,byte param_2)

{
  void *pvVar1;
  
  pvVar1 = param_1;
  FUN_14063bd20();
  if ((param_2 & 1) != 0) {
    operator_delete(pvVar1);
  }
  return param_1;
}

