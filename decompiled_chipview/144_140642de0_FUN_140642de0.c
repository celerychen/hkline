
void FUN_140642de0(longlong param_1)

{
  int iVar1;
  CSimpleStringT<char,1> *this;
  char *pcVar2;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_res10 [24];
  CFile local_30 [40];
  
  CFile::CFile(local_30);
  this = (CSimpleStringT<char,1> *)FUN_14002f700(local_res10,&DAT_1410f3e18,"cbset.dat");
  pcVar2 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(this);
  iVar1 = CFile::Open(local_30,pcVar2,0x1041,(CFileException *)0x0);
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_res10);
  if (iVar1 != 0) {
    CFile::Write(local_30,(void *)(param_1 + 0x668),0x3e);
    CFile::Close(local_30);
  }
  CFile::~CFile(local_30);
  return;
}

