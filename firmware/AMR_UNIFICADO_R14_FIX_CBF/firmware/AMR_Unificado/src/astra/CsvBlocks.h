// Unidad privada astra / CsvBlocks.h
#pragma once
// dependencia global: stddef.h
// dependencia global: string.h
namespace CsvBlocks {
constexpr size_t BLOCK=1024, ROW=256;
// format(i,buf,cap) returns snprintf-compatible length. All rows are immutable
// between the length and send passes. A failed send never destroys capture data.
template<class Format> bool length(const char* header,size_t count,Format format,size_t& result){
 char row[ROW];result=strlen(header);if(result>BLOCK)return false;
 for(size_t i=0;i<count;++i){const int n=format(i,row,sizeof(row));if(n<0||size_t(n)>=sizeof(row))return false;result+=size_t(n);}
 return true;
}
template<class Format,class Send> bool stream(const char* header,size_t count,Format format,Send send){
 char block[BLOCK],row[ROW];size_t used=strlen(header);if(used>BLOCK)return false;memcpy(block,header,used);
 for(size_t i=0;i<count;++i){int n=format(i,row,sizeof(row));if(n<0||size_t(n)>=sizeof(row))return false;
   if(used+size_t(n)>BLOCK){if(!send(block,used))return false;used=0;}
   memcpy(block+used,row,size_t(n));used+=size_t(n);
 }
 return !used||send(block,used);
}
}
