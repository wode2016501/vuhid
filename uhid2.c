#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <linux/uhid.h>

// 鼠标报告描述符
char MOUSE_REPORT_DESC[] = {
    0x05, 0x01,       // USAGE_PAGE (Generic Desktop)
    0x09, 0x02,       // USAGE (Mouse)
    0xa1, 0x01,       // COLLECTION (Application)
    0x09, 0x01,       //   USAGE (Pointer)
    0xa1, 0x00,       //   COLLECTION (Physical)
    0x05, 0x09,       //     USAGE_PAGE (Button)
    0x19, 0x01,       //     USAGE_MINIMUM (Button 1)
    0x29, 0x03,       //     USAGE_MAXIMUM (Button 3)
    0x15, 0x00,       //     LOGICAL_MINIMUM (0)
    0x25, 0x01,       //     LOGICAL_MAXIMUM (1)
    0x75, 0x01,       //     REPORT_SIZE (1)
    0x95, 0x03,       //     REPORT_COUNT (3)
    0x81, 0x02,       //     INPUT (Data,Var,Abs)
    0x95, 0x01,       //     REPORT_COUNT (1)
    0x05, 0x01,       //     USAGE_PAGE (Generic Desktop)
    0x09, 0x30,       //     USAGE (X)
    0x09, 0x31,       //     USAGE (Y)
    0x16, 0x00,       //     LOGICAL_MINIMUM (0)
    0x26, 0xff, 0x7f, //     LOGICAL_MAXIMUM (32767)
    0x75, 0x10,       //     REPORT_SIZE (16)
    0x95, 0x02,       //     REPORT_COUNT (2)
    0x81, 0x06,       //     INPUT (Data,Var,Rel)
    0xc0,             //   END_COLLECTION
    0xc0              // END_COLLECTION
};

// 键盘报告描述符
char KEYBOARD_REPORT_DESC[] = {
    0x05, 0x01,        // USAGE_PAGE (Generic Desktop)
    0x09, 0x06,        // USAGE (Keyboard)
    0xA1, 0x01,        // COLLECTION (Application)
    0x05, 0x07,        // USAGE_PAGE (Keyboard)
    0x19, 0xE0,        // USAGE_MINIMUM (Keyboard LeftControl)
    0x29, 0xE7,        // USAGE_MAXIMUM (Keyboard Right GUI)
    0x15, 0x00,        // LOGICAL_MINIMUM (0)
    0x25, 0x01,        // LOGICAL_MAXIMUM (1)
    0x75, 0x01,        // REPORT_SIZE (1)
    0x95, 0x08,        // REPORT_COUNT (8)
    0x81, 0x02,        // INPUT (Data,Var,Abs)
    0x95, 0x01,        // REPORT_COUNT (1)
    0x75, 0x08,        // REPORT_SIZE (8)
    0x81, 0x03,        // INPUT (Const,Var,Abs)
    0x95, 0x06,        // REPORT_COUNT (6)
    0x75, 0x08,        // REPORT_SIZE (8)
    0x15, 0x00,        // LOGICAL_MINIMUM (0)
    0x25, 0x65,        // LOGICAL_MAXIMUM (101)
    0x05, 0x07,        // USAGE_PAGE (Keyboard)
    0x19, 0x00,        // USAGE_MINIMUM (No Event)
    0x29, 0x65,        // USAGE_MAXIMUM (Keyboard Application)
    0x81, 0x00,        // INPUT (Data,Ary,Abs)
    0xC0               // END_COLLECTION
};

int create_device(int fd, const char* name, const char* report_desc, size_t report_desc_size) {
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_CREATE;
    strncpy((char*)ev.u.create.name, name, sizeof(ev.u.create.name) - 1);
    ev.u.create.rd_data = report_desc;
    ev.u.create.rd_size = report_desc_size;
    ev.u.create.bus = BUS_USB;
    ev.u.create.vendor = 0x1234;
    ev.u.create.product = 0x5678;
    ev.u.create.version = 1;
    ev.u.create.country = 0;

    if (write(fd, &ev, sizeof(ev)) < 0) {
        perror("write UHID_CREATE");
        return -1;
    }
    return 0;
}

int send_report(int fd, const char* report, size_t report_size) {
    struct uhid_event ev;
    memset(&ev, 0, sizeof(ev));

    ev.type = UHID_INPUT;
    ev.u.input.size = report_size;
    memcpy(ev.u.input.data, report, report_size);

    if (write(fd, &ev, sizeof(ev)) < 0) {
        perror("write UHID_INPUT");
        return -1;
    }
    return 0;
}

int main() {
    // 为鼠标设备打开文件描述符
    int mouse_fd = open("/dev/uhid", O_RDWR);
    if (mouse_fd < 0) {
        perror("open /dev/uhid for mouse");
        return 1;
    }

    // 为键盘设备打开文件描述符
    int keyboard_fd = open("/dev/uhid", O_RDWR);
    if (keyboard_fd < 0) {
        perror("open /dev/uhid for keyboard");
        close(mouse_fd);
        return 1;
    }

    // 创建鼠标设备
    if (create_device(mouse_fd, "Virtual Mouse", MOUSE_REPORT_DESC, sizeof(MOUSE_REPORT_DESC)) < 0) {
        close(mouse_fd);
        close(keyboard_fd);
        return 1;
    }

    // 创建键盘设备
    if (create_device(keyboard_fd, "Virtual Keyboard", KEYBOARD_REPORT_DESC, sizeof(KEYBOARD_REPORT_DESC)) < 0) {
        close(mouse_fd);
        close(keyboard_fd);
        return 1;
    }

    // 发送鼠标移动事件
    char mouse_report[] = {0x01, 0x40, 0x40}; // 按钮1按下，X=+40, Y=+40
    if (send_report(mouse_fd, mouse_report, sizeof(mouse_report)) < 0) {
        close(mouse_fd);
        close(keyboard_fd);
        return 1;
    }

    // 发送键盘按键事件（按下'A'键）
    char keyboard_report[] = {0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00};
    if (send_report(keyboard_fd, keyboard_report, sizeof(keyboard_report)) < 0) {
        close(mouse_fd);
        close(keyboard_fd);
        return 1;
    }

    close(mouse_fd);
    close(keyboard_fd);
    return 0;
}
