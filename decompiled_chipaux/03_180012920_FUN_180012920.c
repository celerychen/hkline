
undefined4 FUN_180012920(undefined8 param_1,short param_2,char *param_3)

{
  char cVar1;
  long lVar2;
  
  if (param_2 == 0) {
    cVar1 = *param_3;
    if (cVar1 == '0') {
      cVar1 = param_3[1];
      if (cVar1 == '0') {
        cVar1 = param_3[2];
        if (((cVar1 != '2') && (cVar1 != '3')) && (cVar1 != '4')) {
          return 0;
        }
        return 8;
      }
      if (cVar1 == '3') {
        return 1;
      }
    }
    else {
      if (cVar1 == '1') {
        switch(param_3[1]) {
        case '0':
        case '9':
          return 2;
        case '1':
        case '4':
          return 3;
        case '2':
          return 4;
        case '3':
          goto switchD_180012bac_caseD_33;
        case '5':
        case '6':
        case '7':
        case '8':
          return 6;
        default:
          return 10;
        }
      }
      if (cVar1 == '2') {
        cVar1 = param_3[1];
        if (cVar1 == '3') {
          return 1;
        }
        if (cVar1 != '8') {
          if (cVar1 != '0') {
            return 10;
          }
          return 7;
        }
        return 1;
      }
      if (cVar1 != '3') {
        return 10;
      }
      cVar1 = param_3[1];
      if (cVar1 == '0') {
        return 9;
      }
    }
    if (cVar1 != '8') {
      return 10;
    }
    return 1;
  }
  if (param_2 == 1) {
    switch(*param_3) {
    case '0':
      lVar2 = atol(param_3);
      if (lVar2 < 1000) {
        return 0x14;
      }
      return 0xd;
    case '1':
      if ((((param_3[1] == '1') && (cVar1 = param_3[2], cVar1 != '2')) && (cVar1 != '4')) &&
         (cVar1 != '5')) {
        return 0xf;
      }
      return 0xe;
    case '2':
      return 0x10;
    default:
      return 0x14;
    case '5':
      if ((param_3[1] == '8') && ((param_3[2] == '0' || (param_3[2] == '2')))) {
        return 0xc;
      }
      return 0x11;
    case '6':
      if ((param_3[1] == '8') && ((param_3[2] == '8' || (param_3[2] == '9')))) {
        return 0x13;
      }
      return 0xb;
    case '7':
      if ((param_3[1] != '5') && (param_3[1] != '7')) {
        return 0x14;
      }
      return 0xd;
    case '9':
      goto switchD_180012a1c_caseD_39;
    }
  }
  if (param_2 != 2) {
    return 10;
  }
  cVar1 = *param_3;
  if (cVar1 == '4') {
    if (param_3[1] != '3') {
      return 0x19;
    }
    return 0x15;
  }
  if (cVar1 != '8') {
    if (cVar1 != '9') {
      return 0x19;
    }
    cVar1 = param_3[1];
    if ((cVar1 == '2') && (param_3[2] == '0')) {
      return 0x15;
    }
    if (cVar1 == '5') {
      return 0x18;
    }
    if (cVar1 != '1') {
      return 0x19;
    }
    return 0x17;
  }
  cVar1 = param_3[1];
  if (cVar1 == '3') {
    return 0x15;
  }
  if (cVar1 == '7') {
    return 0x15;
  }
  if (cVar1 == '1') {
    return 0x16;
  }
  if (cVar1 != '2') {
    return 0x19;
  }
  if (param_3[2] == '0') {
    return 0x19;
  }
  return 0x17;
switchD_180012bac_caseD_33:
  if (param_3[2] != '1') {
    return 3;
  }
  return 5;
switchD_180012a1c_caseD_39:
  if (param_3[1] != '0') {
    return 0x14;
  }
  if (param_3[2] != '0') {
    return 0x14;
  }
  return 0x12;
}

