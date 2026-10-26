
undefined8 FUN_180079df0(longlong param_1)

{
  int iVar1;
  
  if (param_1 == 0) {
    return 0;
  }
  iVar1 = FUN_180079910(param_1,"TRADENUM",1);
  if (((((((iVar1 == 0) && (iVar1 = FUN_180079910(param_1,"TRADEINNUM",1), iVar1 == 0)) &&
         (iVar1 = FUN_180079910(param_1,"TRADEOUTNUM",1), iVar1 == 0)) &&
        (((iVar1 = FUN_180079910(param_1,"LARGETRDINNUM",1), iVar1 == 0 &&
          (iVar1 = FUN_180079910(param_1,"LARGETRDOUTNUM",1), iVar1 == 0)) &&
         ((iVar1 = FUN_180079910(param_1,"L2_VOLNUM(",0), iVar1 == 0 &&
          ((iVar1 = FUN_180079910(param_1,"L2_VOL(",0), iVar1 == 0 &&
           (iVar1 = FUN_180079910(param_1,"L2_AMO(",0), iVar1 == 0)))))))) &&
       ((iVar1 = FUN_180079910(param_1,"CUR_BUYORDER",1), iVar1 == 0 &&
        (((iVar1 = FUN_180079910(param_1,"CUR_SELLORDER",1), iVar1 == 0 &&
          (iVar1 = FUN_180079910(param_1,"ACTINVOL",1), iVar1 == 0)) &&
         (iVar1 = FUN_180079910(param_1,"ACTOUTVOL",1), iVar1 == 0)))))) &&
      (((iVar1 = FUN_180079910(param_1,"LARGEINTRDVOL",1), iVar1 == 0 &&
        (iVar1 = FUN_180079910(param_1,"LARGEOUTTRDVOL",1), iVar1 == 0)) &&
       (((iVar1 = FUN_180079910(param_1,"DYNAINFO(100)",1), iVar1 == 0 &&
         ((iVar1 = FUN_180079910(param_1,"DYNAINFO(99)",1), iVar1 == 0 &&
          (iVar1 = FUN_180079910(param_1,"BIDORDERVOL",1), iVar1 == 0)))) &&
        (iVar1 = FUN_180079910(param_1,"BIDCANCELVOL",1), iVar1 == 0)))))) &&
     ((((iVar1 = FUN_180079910(param_1,&DAT_1800f3838,1), iVar1 == 0 &&
        (iVar1 = FUN_180079910(param_1,"OFFERORDERVOL",1), iVar1 == 0)) &&
       (iVar1 = FUN_180079910(param_1,"OFFERCANCELVOL",1), iVar1 == 0)) &&
      (iVar1 = FUN_180079910(param_1,"AVGOFFERPX",1), iVar1 == 0)))) {
    return 0;
  }
  return 1;
}

