
undefined8 FUN_18007a140(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,&DAT_1800f3a04,0);
  if (((((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"SELL(",0), iVar1 == 0)) &&
       (iVar1 = FUN_180079910(param_1,"SELLSHORT(",0), iVar1 == 0)) &&
      ((iVar1 = FUN_180079910(param_1,"BUYSHORT(",0), iVar1 == 0 &&
       (iVar1 = FUN_180079910(param_1,"BUYSHORT_BUY(",0), iVar1 == 0)))) &&
     ((iVar1 = FUN_180079910(param_1,"SELL_SELLSHORT(",0), iVar1 == 0 &&
      ((iVar1 = FUN_180079910(param_1,"CLOSEALLD(",0), iVar1 == 0 &&
       (iVar1 = FUN_180079910(param_1,"CLOSEALLK(",0), iVar1 == 0)))))) {
    return 0;
  }
  return 1;
}

