
longlong * FUN_14063deb0(longlong *param_1)

{
  char cVar1;
  longlong *plVar2;
  longlong lVar3;
  longlong lVar4;
  longlong *plVar5;
  
  plVar2 = (longlong *)*param_1;
  if (*(char *)((longlong)plVar2 + 0x21) != '\0') {
    *param_1 = plVar2[2];
    return param_1;
  }
  lVar3 = *plVar2;
  if (*(char *)(lVar3 + 0x21) != '\0') {
    plVar2 = (longlong *)plVar2[1];
    cVar1 = *(char *)((longlong)plVar2 + 0x21);
    while ((cVar1 == '\0' && (*param_1 == *plVar2))) {
      *param_1 = (longlong)plVar2;
      plVar2 = (longlong *)plVar2[1];
      cVar1 = *(char *)((longlong)plVar2 + 0x21);
    }
    plVar5 = (longlong *)*param_1;
    if (*(char *)(*param_1 + 0x21) == '\0') {
      plVar5 = plVar2;
    }
    *param_1 = (longlong)plVar5;
    return param_1;
  }
  cVar1 = *(char *)(*(longlong *)(lVar3 + 0x10) + 0x21);
  lVar4 = *(longlong *)(lVar3 + 0x10);
  while (cVar1 == '\0') {
    cVar1 = *(char *)(*(longlong *)(lVar4 + 0x10) + 0x21);
    lVar3 = lVar4;
    lVar4 = *(longlong *)(lVar4 + 0x10);
  }
  *param_1 = lVar3;
  return param_1;
}

