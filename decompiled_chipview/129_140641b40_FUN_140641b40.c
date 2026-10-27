
undefined4 * FUN_140641b40(undefined4 *param_1)

{
  void *pvVar1;
  
  *param_1 = 0;
  *(undefined8 *)(param_1 + 5) = 0;
  pvVar1 = operator_new__(8000);
  *(void **)(param_1 + 1) = pvVar1;
  pvVar1 = operator_new__(8000);
  *(void **)(param_1 + 3) = pvVar1;
  memset(*(void **)(param_1 + 1),0,8000);
  memset(*(void **)(param_1 + 3),0,8000);
  return param_1;
}

