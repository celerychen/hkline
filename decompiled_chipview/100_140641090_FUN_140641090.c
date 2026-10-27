
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_140641090(longlong param_1,longlong param_2)

{
  longlong lVar1;
  undefined1 auStack_438 [32];
  char local_418;
  undefined1 local_417 [1023];
  ulonglong local_18;
  
  if ((param_2 != 0) &&
     (local_18 = DAT_140c095f0 ^ (ulonglong)auStack_438, *(int *)(param_1 + 0x72) != 0)) {
    local_418 = '\0';
    memset(local_417,0,0x3ff);
    sprintf(&local_418,"%d#%s");
    if ((*(int *)(param_1 + 0xa0) != 0) &&
       ((*(longlong *)(param_1 + 0x18) != 0 &&
        (lVar1 = *(longlong *)(*(longlong *)(param_1 + 0x18) + 0x40), lVar1 != 0)))) {
      (*DAT_141152be8)(lVar1,&local_418,1);
    }
  }
  return;
}

