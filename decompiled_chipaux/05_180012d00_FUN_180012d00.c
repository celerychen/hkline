
undefined4 FUN_180012d00(undefined8 param_1,short param_2,undefined8 param_3)

{
  short sVar1;
  int iVar2;
  
  if (((param_2 == 0) || (param_2 == 1)) || (param_2 == 2)) {
    iVar2 = FUN_1800a3230(param_3,param_2);
    if (((iVar2 == 0) && (sVar1 = FUN_180012920(param_1,param_2,param_3), sVar1 != 1)) &&
       (sVar1 != 0xc)) {
      if (sVar1 == 2) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 3) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 4) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 5) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 0xd) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 0xe) {
        return DAT_1800eb7f8;
      }
      if (sVar1 == 0xf) {
        return DAT_1800eb7f8;
      }
      if (sVar1 != 0x10) {
        if (sVar1 == 0x17) {
          return DAT_1800eb7f8;
        }
        if (sVar1 != 0x16) {
          return DAT_1800eb804;
        }
        return DAT_1800eb7f8;
      }
      return DAT_1800eb7f8;
    }
  }
  else {
    if (((param_2 == 0x1b) || (param_2 == 0x3e)) || ((param_2 == 0xc || (param_2 == 0x46)))) {
      return DAT_1800eb7fc;
    }
    if ((((param_2 == 0x47) || (param_2 == 0x1f)) || (param_2 == 0x20)) || (param_2 == 0x31)) {
      return DAT_1800eb800;
    }
    if (param_2 == 0x2c) {
      return DAT_1800eb804;
    }
    if (param_2 == 0x55) {
      return DAT_1800eb7f8;
    }
  }
  return DAT_1800eb734;
}

