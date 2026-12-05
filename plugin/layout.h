constexpr const char* names[] = {"Escape","F1","F2","F3","F4","F5","F6","F7","F8","F9","F10","F11","F12",
"Backtick","1","2","3","4","5","6","7","8","9","0","Minus","Equals","Backspace","Delete",
"Tab","Q","W","E","R","T","Y","U","I","O","P","Left Bracket","Right Bracket","Backslash","Page Up",
"Caps Lock","A","S","D","F","G","H","J","K","L","Semicolon","Quote","Enter","Page Down",
"Left Shift","Z","X","C","V","B","N","M","Comma","Period","Slash","Right Shift","Up Arrow","End",
"Left Control","Left Windows","Left Alt","Space","Fn","Right Control","Left Arrow","Down Arrow","Right Arrow"};
constexpr unsigned char keys[] = {0,12,18,24,30,36,42,48,54,60,66,72,78,
1,7,13,19,25,31,37,43,49,55,61,67,73,79,85,
2,8,14,20,26,32,38,44,50,56,62,68,74,80,86,
3,9,15,21,27,33,39,45,51,57,63,69,81,87,
4,10,16,22,28,34,40,46,52,58,64,70,82,88,
5,11,17,35,53,59,77,83,89};
static_assert(sizeof(keys)==80 && std::size(names)==80);
