
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined4 FUN_180067080(longlong param_1,undefined2 *param_2,undefined2 *param_3,char *param_4)

{
  char cVar1;
  undefined4 uVar2;
  longlong lVar3;
  char *pcVar4;
  char *pcVar5;
  undefined1 auStack_1f8 [32];
  char local_1d8 [416];
  ulonglong local_38;
  
  local_38 = DAT_1803397c8 ^ (ulonglong)auStack_1f8;
  if (*(int *)(param_1 + 8) == 0) {
    uVar2 = *(undefined4 *)(param_1 + 8);
  }
  else {
    local_1d8[0] = '\0';
    *param_2 = *(undefined2 *)(param_1 + 0xc);
    *param_3 = *(undefined2 *)(param_1 + 0xe);
    memset(local_1d8 + 1,0,400);
    sprintf(param_4,&DAT_1800f12b8);
    _snprintf(local_1d8,400,&DAT_1800f12a8);
    lVar3 = -1;
    pcVar5 = param_4;
    do {
      pcVar4 = pcVar5;
      if (lVar3 == 0) break;
      lVar3 = lVar3 + -1;
      pcVar4 = pcVar5 + 1;
      cVar1 = *pcVar5;
      pcVar5 = pcVar4;
    } while (cVar1 != '\0');
    lVar3 = 0;
    do {
      cVar1 = local_1d8[lVar3];
      pcVar4[lVar3 + -1] = cVar1;
      lVar3 = lVar3 + 1;
    } while (cVar1 != '\0');
    _snprintf(local_1d8,400,&DAT_1800f1290);
    lVar3 = -1;
    pcVar5 = param_4;
    do {
      pcVar4 = pcVar5;
      if (lVar3 == 0) break;
      lVar3 = lVar3 + -1;
      pcVar4 = pcVar5 + 1;
      cVar1 = *pcVar5;
      pcVar5 = pcVar4;
    } while (cVar1 != '\0');
    lVar3 = 0;
    do {
      cVar1 = local_1d8[lVar3];
      pcVar4[lVar3 + -1] = cVar1;
      lVar3 = lVar3 + 1;
    } while (cVar1 != '\0');
    sprintf(local_1d8,&DAT_1800f1270);
    lVar3 = -1;
    do {
      pcVar5 = param_4;
      if (lVar3 == 0) break;
      lVar3 = lVar3 + -1;
      pcVar5 = param_4 + 1;
      cVar1 = *param_4;
      param_4 = pcVar5;
    } while (cVar1 != '\0');
    lVar3 = 0;
    do {
      cVar1 = local_1d8[lVar3];
      pcVar5[lVar3 + -1] = cVar1;
      lVar3 = lVar3 + 1;
    } while (cVar1 != '\0');
    uVar2 = *(undefined4 *)(param_1 + 8);
  }
  return uVar2;
}

