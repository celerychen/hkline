
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_18009a850(longlong param_1)

{
  char cVar1;
  char *_Format;
  undefined1 auStack_a8 [32];
  char local_88 [112];
  ulonglong local_18;
  
  local_18 = DAT_1803397c8 ^ (ulonglong)auStack_a8;
  sprintf(local_88,"%s");
  cVar1 = *(char *)(*(longlong *)(param_1 + 0x14a796) + 2);
  if (cVar1 == '\0') {
    _Format = &DAT_180124868;
  }
  else if (cVar1 == '\x01') {
    _Format = &DAT_180124880;
  }
  else if (cVar1 == '\x02') {
    _Format = &DAT_180124898;
  }
  else if (cVar1 == '\x03') {
    _Format = &DAT_1801248b0;
  }
  else {
    if (cVar1 != '\x04') {
      return;
    }
    _Format = &DAT_1801248c8;
  }
  _snprintf((char *)(param_1 + 0x14a7c0),0xff,_Format);
  return;
}

