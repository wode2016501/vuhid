        // 3. 处理修饰键组合
       /*
        char ctrl_c[] = {
            0x01, // 字节0：修饰键状态（位掩码）
            0x00, // 字节1：保留字节（必须为0）
            0x06, // 字节2：第一个按键（C键的HID扫描码）
            0x00, // 字节3：第二个按键
            0x00, // 字节4：第三个按键
            0x00, // 字节5：第四个按键
            0x00, // 字节6：第五个按键
            0x00  // 字节7：第六个按键
        };
            详细说明：

            字节0 - 修饰键状态：
            0x01 = 0000 0001（二进制）
            位0：左Ctrl（1表示按下）
            位1：左Shift
            位2：左Alt
            位3：左GUI（Windows/Cmd键）
            位4：右Ctrl
            位5：右Shift
            位6：右Alt
            位7：右GUI

            字节1 - 保留字节：
            必须为0

            字节2-7 - 普通按键：
            最多可以同时报告6个普通按键
            0x06 是'C'键的HID扫描码
            未使用的按键位置填0

在C语言中，可以使用位运算操作符来设置二进制的特定位。以下是几种常见的方法：

1. **设置某一位为1**：
   使用按位或操作符(|)和左移操作符(<<)：
   ```c
   number |= (1 << bit_position);
   ```
   例如，设置第3位(从0开始计数)为1：
   ```c
   number |= (1 << 3);
   ```

2. **设置某一位为0**：
   使用按位与操作符(&)、按位取反操作符(~)和左移操作符(<<)：
   ```c
   number &= ~(1 << bit_position);
   ```
   例如，设置第3位为0：
   ```c
   number &= ~(1 << 3);
   ```

3. **切换某一位的值**：
   使用按位异或操作符(^)和左移操作符(<<)：
   ```c
   number ^= (1 << bit_position);
   ```
   例如，切换第3位的值：
   ```c
   number ^= (1 << 3);
   ```

4. **检查某一位是否为1**：
   使用按位与操作符(&)和左移操作符(<<)：
   ```c
   if (number & (1 << bit_position)) {
       // 该位为1
   }
   ```

这些操作利用了位运算的高效性，在嵌入式开发、系统编程等领域非常常见。需要注意的是，位位置通常从0开始计数，最右边为第0位。

      */

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/uhid.h>

// ASCII到HID扫描码的映射表
char ascii_to_hid[] = {
    // 字母
    ['a'] = 0x04,
    ['b'] = 0x05,
    ['c'] = 0x06,
    ['d'] = 0x07,
    ['e'] = 0x08,
    ['f'] = 0x09,
    ['g'] = 0x0A,
    ['h'] = 0x0B,
    ['i'] = 0x0C,
    ['j'] = 0x0D,
    ['k'] = 0x0E,
    ['l'] = 0x0F,
    ['m'] = 0x10,
    ['n'] = 0x11,
    ['o'] = 0x12,
    ['p'] = 0x13,
    ['q'] = 0x14,
    ['r'] = 0x15,
    ['s'] = 0x16,
    ['t'] = 0x17,
    ['u'] = 0x18,
    ['v'] = 0x19,
    ['w'] = 0x1A,
    ['x'] = 0x1B,
    ['y'] = 0x1C,
    ['z'] = 0x1D,

    // 数字
    ['1'] = 0x1E,
    ['2'] = 0x1F,
    ['3'] = 0x20,
    ['4'] = 0x21,
    ['5'] = 0x22,
    ['6'] = 0x23,
    ['7'] = 0x24,
    ['8'] = 0x25,
    ['9'] = 0x26,
    ['0'] = 0x27,

    // 大写字母
    ['A'] = 0x04,
    ['B'] = 0x05,
    ['C'] = 0x06,
    ['D'] = 0x07,
    ['E'] = 0x08,
    ['F'] = 0x09,
    ['G'] = 0x0A,
    ['H'] = 0x0B,
    ['I'] = 0x0C,
    ['J'] = 0x0D,
    ['K'] = 0x0E,
    ['L'] = 0x0F,
    ['M'] = 0x10,
    ['N'] = 0x11,
    ['O'] = 0x12,
    ['P'] = 0x13,
    ['Q'] = 0x14,
    ['R'] = 0x15,
    ['S'] = 0x16,
    ['T'] = 0x17,
    ['U'] = 0x18,
    ['V'] = 0x19,
    ['W'] = 0x1A,
    ['X'] = 0x1B,
    ['Y'] = 0x1C,
    ['Z'] = 0x1D,

    // 特殊字符
    ['!'] = 0x1E,
    ['@'] = 0x1F,
    ['#'] = 0x20,
    ['$'] = 0x21,
    ['%'] = 0x22,
    ['^'] = 0x23,
    ['&'] = 0x24,
    ['*'] = 0x25,
    ['('] = 0x26,
    [')'] = 0x27,

    // 标点符号
    ['-'] = 0x2D,
    ['='] = 0x2E,
    ['['] = 0x2F,
    [']'] = 0x30,
    ['\\'] = 0x31,
    ['#'] = 0x32,
    [';'] = 0x33,
    ['\''] = 0x34,
    ['`'] = 0x35,
    [','] = 0x36,
    ['.'] = 0x37,
    ['/'] = 0x38,

    // 空格和回车
    [' '] = 0x2C,
    ['\r'] = 0x28, // 回车键
    ['\n'] = 0x28, // 换行键
    ['\t'] = 0x2B, // Tab键

    // 退格和删除
    ['\b'] = 0x2A, // 退格键
    [127] = 0x29,  // Delete键

    // 功能键
    [27] = 0x29, // ESC键

    // 方向键
    [0x80] = 0x50, // 左箭头
    [0x81] = 0x51, // 右箭头
    [0x82] = 0x52, // 上箭头
    [0x83] = 0x53, // 下箭头

    // 修饰键
    [0x84] = 0xE0, // Left Control
    [0x85] = 0xE1, // Left Shift
    [0x86] = 0xE2, // Left Alt
    [0x87] = 0xE3, // Left GUI (Windows/Cmd)
    [0x88] = 0xE4, // Right Control
    [0x89] = 0xE5, // Right Shift
    [0x8A] = 0xE6, // Right Alt
    [0x8B] = 0xE7, // Right GUI (Windows/Cmd)
};

// 键盘报告描述符
char KEYBOARD_REPORT_DESC[] = {
    0x05, 0x01, // USAGE_PAGE (Generic Desktop)
    0x09, 0x06, // USAGE (Keyboard)
    0xA1, 0x01, // COLLECTION (Application)
    0x05, 0x07, // USAGE_PAGE (Keyboard)
    0x19, 0xE0, // USAGE_MINIMUM (Keyboard LeftControl)
    0x29, 0xE7, // USAGE_MAXIMUM (Keyboard Right GUI)
    0x15, 0x00, // LOGICAL_MINIMUM (0)
    0x25, 0x01, // LOGICAL_MAXIMUM (1)
    0x75, 0x01, // REPORT_SIZE (1)
    0x95, 0x08, // REPORT_COUNT (8)
    0x81, 0x02, // INPUT (Data,Var,Abs)
    0x95, 0x01, // REPORT_COUNT (1)
    0x75, 0x08, // REPORT_SIZE (8)
    0x81, 0x03, // INPUT (Const,Var,Abs)
    0x95, 0x06, // REPORT_COUNT (6)
    0x75, 0x08, // REPORT_SIZE (8)
    0x15, 0x00, // LOGICAL_MINIMUM (0)
    0x25, 0x65, // LOGICAL_MAXIMUM (101)
    0x05, 0x07, // USAGE_PAGE (Keyboard)
    0x19, 0x00, // USAGE_MINIMUM (No Event)
    0x29, 0x65, // USAGE_MAXIMUM (Keyboard Application)
    0x81, 0x00, // INPUT (Data,Ary,Abs)
    0xC0        // END_COLLECTION
};

int create_device(int fd, char *name, char *report_desc, size_t report_desc_size)
{
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_CREATE;
    strncpy((char *)ev.u.create.name, name, sizeof(ev.u.create.name) - 1);
    ev.u.create.rd_data = report_desc;
    ev.u.create.rd_size = report_desc_size;
    ev.u.create.bus = BUS_USB;
    ev.u.create.vendor = 0x1234;
    ev.u.create.product = 0x5678;
    ev.u.create.version = 1;
    ev.u.create.country = 0;

    if (write(fd, &ev, sizeof(ev)) < 0)
    {
        perror("write UHID_CREATE");
        return -1;
    }
    return 0;
}

int send_report(int fd, const char *report, size_t report_size)
{
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_INPUT;
    ev.u.input.size = report_size;
    memcpy(ev.u.input.data, report, report_size);

    if (write(fd, &ev, sizeof(ev)) < 0)
    {
        perror("write UHID_INPUT");
        return -1;
    }
    return 0;
}

int main()
{
    int fd = open("/dev/uhid", O_RDWR);
    if (fd < 0)
    {
        perror("open /dev/uhid");
        return 1;
    }

    // 创建键盘设备
    if (create_device(fd, "Virtual Keyboard", KEYBOARD_REPORT_DESC, sizeof(KEYBOARD_REPORT_DESC)) < 0)
    {
        close(fd);
        return 1;
    }

    printf("请输入要发送的字符（输入q退出）:\n");

    char input;
    while (1)
    {
        // 读取用户输入
        if (read(0, &input, 1) <= 0)
            break;

        if (input == 'q')
            break;

        // 检查是否是支持的字符
        if (input == '\n' | input < 0 || input >= sizeof(ascii_to_hid) || ascii_to_hid[(int)input] == 0)
        {
            printf("不支持的字符: %c\n", input);
            continue;
        }

        // 创建按键报告
        char key_press[] = {0x00, 0x00, ascii_to_hid[(int)input], 0x00, 0x00, 0x00, 0x00, 0x00};
        char key_release[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        // 3. 处理修饰键组合
        // 例如：Ctrl+C
        char ctrl_c[] = {
            0x01, // 左Ctrl按下
            0x00,
            0x06, // C键
            0x00, 0x00, 0x00, 0x00, 0x00};
        // Ctrl+Alt+Delete
        char ctrl_alt_del[] = {
            0x05, // 0x01(Ctrl) | 0x04(Alt) = 0x05
            0x00,
            0x29, // Delete键的扫描码
            0x00, 0x00, 0x00, 0x00, 0x00};

        // Shift+A
        char shift_a[] = {
            0x02, // 左Shift按下
            0x00,
            0x04, // A键的扫描码
            0x00, 0x00, 0x00, 0x00, 0x00};

        // Ctrl+Shift+S
        char ctrl_shift_s[] = {
            0x03, // 0x01(Ctrl) | 0x02(Shift) = 0x03
            0x00,
            0x16, // S键的扫描码
            0x00, 0x00, 0x00, 0x00, 0x00};

        // 发送按键按下事件
        if (send_report(fd, key_press, sizeof(key_press)) < 0)
        {
            close(fd);
            return 1;
        }

        // 等待一小段时间
        // usleep(500);  // 50毫秒

        // 发送按键1释放事件
        if (send_report(fd, key_release, sizeof(key_release)) < 0)
        {
            close(fd);
            return 1;
        }
    }

    close(fd);
    return 0;
}
