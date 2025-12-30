#ifndef USB_KEYBOARD_MAP_H
#define USB_KEYBOARD_MAP_H

// 映射表大小：覆盖到 0x58 (Keypad Enter) 也就足够常规使用了
#define HID_MAP_SIZE 128

/*
 * HID Usage ID 到 ASCII 的映射表 (普通状态)
 * 索引 (Index) 就是 USB HID 数据包里的 Keycode
 */
const char hid_map_normal[HID_MAP_SIZE] = {
    0,    0,    0,    0,    'a',  'b',  'c',  'd',  'e',  'f',  // 0x00 - 0x09
    'g',  'h',  'i',  'j',  'k',  'l',  'm',  'n',  'o',  'p',  // 0x0a - 0x13
    'q',  'r',  's',  't',  'u',  'v',  'w',  'x',  'y',  'z',  // 0x14 - 0x1d
    '1',  '2',  '3',  '4',  '5',  '6',  '7',  '8',  '9',  '0',  // 0x1e - 0x27
    '\n', 0x1b, 0x08, '\t', ' ',  '-',  '=',  '[',  ']',  '\\', // 0x28 - 0x31 (Enter, Esc, BS, Tab, Spc, -, =, [, ], \)
    '#',  ';',  '\'', '`',  ',',  '.',  '/',  0,    0,    0,    // 0x32 - 0x3b (Non-US #, ;, ', `, ,, ., /) -> F1..F3
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    // 0x3c - 0x45 (F4..F12, PrtScr, Scroll, Pause)
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    // 0x46 - 0x4f (Insert, Home, PgUp, Del, End, PgDn, Right, Left, Down, Up)
    0,    0,    0,    0,    '/',  '*',  '-',  '+',  '\n', '1',  // 0x50 - 0x59 (Keypad...)
    '2',  '3',  '4',  '5',  '6',  '7',  '8',  '9',  '0',  '.'   // 0x5a - 0x63
};

/*
 * HID Usage ID 到 ASCII 的映射表 (Shift 按下状态)
 * 对应上面的 Shift 组合键
 */
const char hid_map_shift[HID_MAP_SIZE] = {
    0,    0,    0,    0,    'A',  'B',  'C',  'D',  'E',  'F',  // 0x00 - 0x09
    'G',  'H',  'I',  'J',  'K',  'L',  'M',  'N',  'O',  'P',  // 0x0a - 0x13
    'Q',  'R',  'S',  'T',  'U',  'V',  'W',  'X',  'Y',  'Z',  // 0x14 - 0x1d
    '!',  '@',  '#',  '$',  '%',  '^',  '&',  '*',  '(',  ')',  // 0x1e - 0x27
    '\n', 0x1b, 0x08, '\t', ' ',  '_',  '+',  '{',  '}',  '|',  // 0x28 - 0x31
    '~',  ':',  '\"', '~',  '<',  '>',  '?',  0,    0,    0,    // 0x32 - 0x3b
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    // F1..F12
    0,    0,    0,    0,    0,    0,    0,    0,    0,    0,    // Nav keys
    0,    0,    0,    0,    '/',  '*',  '-',  '+',  '\n', '1',  // Keypad (通常Shift不影响小键盘数字，除非NumLock，这里简化处理)
    '2',  '3',  '4',  '5',  '6',  '7',  '8',  '9',  '0',  '.'   
};

#endif
