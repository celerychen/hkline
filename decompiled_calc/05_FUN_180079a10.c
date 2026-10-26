
undefined8 FUN_180079a10(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,"FINVALUE(",0);
  if (((((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"GPJYVALUE(",0), iVar1 == 0)) &&
       (iVar1 = FUN_180079910(param_1,"BKJYVALUE(",0), iVar1 == 0)) &&
      ((iVar1 = FUN_180079910(param_1,"SCJYVALUE(",0), iVar1 == 0 &&
       (iVar1 = FUN_180079910(param_1,"FINONE(",0), iVar1 == 0)))) &&
     ((iVar1 = FUN_180079910(param_1,"GPJYONE(",0), iVar1 == 0 &&
      ((iVar1 = FUN_180079910(param_1,"BKJYONE(",0), iVar1 == 0 &&
       (iVar1 = FUN_180079910(param_1,"SCJYONE(",0), iVar1 == 0)))))) {
    return 0;
  }
  return 1;
}

