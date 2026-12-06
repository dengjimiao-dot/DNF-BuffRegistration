#pragma once
#include <windows.h>
#include <string>
#include <string_view>
#include <cwchar>
namespace buffreg::client::ui {
inline UINT ParseWindowHotkey(std::wstring_view input){
 std::wstring key(input);const auto first=key.find_first_not_of(L" \t\r\n");if(first==std::wstring::npos)return VK_F11;
 key=key.substr(first,key.find_last_not_of(L" \t\r\n")-first+1);
 for(auto& c:key)if(c>=L'a' && c<=L'z')c-=L'a'-L'A';
 if(key.size()==1 && ((key[0]>=L'A' && key[0]<=L'Z') || (key[0]>=L'0' && key[0]<=L'9')))return static_cast<UINT>(key[0]);
 if(key.rfind(L"VK_",0)==0)key.erase(0,3);
 if(key.empty())return VK_F11;
 if(key.size()>=2 && key[0]==L'F'){wchar_t* end=nullptr;const auto n=wcstoul(key.c_str()+1,&end,10);if(end && !*end && n>=1 && n<=24)return VK_F1+static_cast<UINT>(n)-1;}
 if(key.size()==7 && key.rfind(L"NUMPAD",0)==0 && key[6]>=L'0' && key[6]<=L'9')return VK_NUMPAD0+static_cast<UINT>(key[6]-L'0');
 struct Name{const wchar_t* name;UINT code;};
 static constexpr Name names[]={
 {L"ESC",VK_ESCAPE},{L"ESCAPE",VK_ESCAPE},{L"TAB",VK_TAB},{L"SPACE",VK_SPACE},{L"ENTER",VK_RETURN},{L"RETURN",VK_RETURN},
 {L"BACKSPACE",VK_BACK},{L"BACK",VK_BACK},{L"INSERT",VK_INSERT},{L"DELETE",VK_DELETE},{L"HOME",VK_HOME},{L"END",VK_END},
 {L"PAGEUP",VK_PRIOR},{L"PAGEDOWN",VK_NEXT},{L"PRIOR",VK_PRIOR},{L"NEXT",VK_NEXT},{L"UP",VK_UP},{L"DOWN",VK_DOWN},{L"LEFT",VK_LEFT},{L"RIGHT",VK_RIGHT},
 {L"CTRL",VK_CONTROL},{L"CONTROL",VK_CONTROL},{L"SHIFT",VK_SHIFT},{L"ALT",VK_MENU},{L"MENU",VK_MENU},
 {L"LCTRL",VK_LCONTROL},{L"RCTRL",VK_RCONTROL},{L"LCONTROL",VK_LCONTROL},{L"RCONTROL",VK_RCONTROL},{L"LSHIFT",VK_LSHIFT},{L"RSHIFT",VK_RSHIFT},{L"LALT",VK_LMENU},{L"RALT",VK_RMENU},{L"LMENU",VK_LMENU},{L"RMENU",VK_RMENU},
 {L"CAPSLOCK",VK_CAPITAL},{L"NUMLOCK",VK_NUMLOCK},{L"SCROLLLOCK",VK_SCROLL},{L"PAUSE",VK_PAUSE},{L"PRINTSCREEN",VK_SNAPSHOT},{L"LWIN",VK_LWIN},{L"RWIN",VK_RWIN},{L"APPS",VK_APPS},
 {L"ADD",VK_ADD},{L"SUBTRACT",VK_SUBTRACT},{L"MULTIPLY",VK_MULTIPLY},{L"DIVIDE",VK_DIVIDE},{L"DECIMAL",VK_DECIMAL},
 {L"OEM_1",VK_OEM_1},{L"OEM_PLUS",VK_OEM_PLUS},{L"OEM_COMMA",VK_OEM_COMMA},{L"OEM_MINUS",VK_OEM_MINUS},{L"OEM_PERIOD",VK_OEM_PERIOD},{L"OEM_2",VK_OEM_2},{L"OEM_3",VK_OEM_3},{L"OEM_4",VK_OEM_4},{L"OEM_5",VK_OEM_5},{L"OEM_6",VK_OEM_6},{L"OEM_7",VK_OEM_7},{L"OEM_102",VK_OEM_102}};
 for(const auto& name:names)if(key==name.name)return name.code;
 wchar_t* end=nullptr;const bool hex=key.size()>2 && key[0]==L'0' && key[1]==L'X';
 if((key[0]>=L'0' && key[0]<=L'9')){const auto n=wcstoul(key.c_str(),&end,hex?16:10);if(end && !*end && n>=8 && n<=254)return static_cast<UINT>(n);}
 return VK_F11;
}
inline bool MatchesWindowHotkey(UINT configured,WPARAM key,LPARAM flags)noexcept{
 if(configured==VK_LSHIFT || configured==VK_RSHIFT)return key==VK_SHIFT && ((static_cast<unsigned long>(flags)>>16)&0xff)==(configured==VK_RSHIFT?0x36u:0x2au);
 if(configured==VK_LCONTROL || configured==VK_RCONTROL)return key==VK_CONTROL && ((flags&(1u<<24))!=0)==(configured==VK_RCONTROL);
 if(configured==VK_LMENU || configured==VK_RMENU)return key==VK_MENU && ((flags&(1u<<24))!=0)==(configured==VK_RMENU);
 return configured==key;
}

}
